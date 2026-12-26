package main

import (
	"crypto/rand"
	"crypto/sha256"
	"database/sql"
	"fmt"
	"math/big"
	"regexp"
	"strings"
	"time"
)

func dispatch(tx *sql.Tx, route, key string, body []byte) (object, error) {
	var name string
	err := tx.QueryRow("SELECT account FROM devices WHERE key=?", key).Scan(&name)
	if err != nil && err != sql.ErrNoRows {
		return nil, err
	}
	switch route {
	case "POST /v1/account", "POST /v1/recover", "POST /v1/link":
		if name != "" {
			return nil, conflict
		}
		if _, err = tx.Exec("DELETE FROM links WHERE key=? OR expires<=?", key, time.Now().Unix()); err != nil {
			return nil, err
		}
		switch route {
		case "POST /v1/link":
			return startLink(tx, key)
		case "POST /v1/recover":
			return recoverAccount(tx, key, body)
		default:
			return newAccount(tx, key, body)
		}
	}
	if name == "" {
		return nil, unauthorized
	}
	switch route {
	case "PUT /v1/username":
		return setUsername(tx, name, body)
	case "GET /v1/profile":
		return readProfile(tx, name)
	case "PUT /v1/profile":
		return writeProfile(tx, name, body)
	case "GET /v1/leaderboard":
		return leaderboard(tx, name)
	case "POST /v1/score":
		return submitScore(tx, name, body)
	case "GET /v1/devices":
		return listDevices(tx, name)
	case "POST /v1/approve":
		return approve(tx, name, body)
	case "POST /v1/revoke":
		var req struct{ Key string }
		if !decode(body, &req) || req.Key == key || req.Key == "" {
			return nil, invalid
		}
		res, err := tx.Exec("DELETE FROM devices WHERE account=? AND key=?", name, req.Key)
		if err != nil {
			return nil, err
		}
		if n, _ := res.RowsAffected(); n == 0 {
			return nil, problem{404, "device_not_found"}
		}
		return object{}, nil
	case "POST /v1/recovery":
		return rotate(tx, name)
	case "DELETE /v1/account":
		_, err := tx.Exec("DELETE FROM accounts WHERE name=?", name)
		return object{}, err
	}
	return nil, problem{404, "not_found"}
}

var validUsername = regexp.MustCompile(`^[a-zA-Z0-9_-]{3,16}$`)

func setUsername(tx *sql.Tx, name string, body []byte) (object, error) {
	var req struct{ Username string }
	if !decode(body, &req) || !validUsername.MatchString(req.Username) {
		return nil, problem{400, "invalid_username"}
	}
	// The fallback names are lowercase hexadecimal. Reserve them even when
	// their owners have picked a username, for consistency with older clients.
	res, err := tx.Exec(`INSERT INTO usernames(account,username)
        SELECT ?1,?2 WHERE NOT EXISTS (SELECT 1 FROM accounts WHERE name=lower(?2))
        AND NOT EXISTS (SELECT 1 FROM usernames WHERE username=?2 AND account<>?1)
        ON CONFLICT(account) DO UPDATE SET username=excluded.username`, name, req.Username)
	if err != nil {
		return nil, err
	}
	if n, _ := res.RowsAffected(); n == 0 {
		return nil, problem{409, "username_taken"}
	}
	return object{"username": req.Username}, nil
}

func listDevices(tx *sql.Tx, name string) (object, error) {
	var username string
	err := tx.QueryRow("SELECT username FROM usernames WHERE account=?", name).Scan(&username)
	if err != nil && err != sql.ErrNoRows {
		return nil, err
	}
	rows, err := tx.Query("SELECT key FROM devices WHERE account=? ORDER BY rowid", name)
	if err != nil {
		return nil, err
	}
	defer rows.Close()
	var keys []string
	for rows.Next() {
		var key string
		if err := rows.Scan(&key); err != nil {
			return nil, err
		}
		keys = append(keys, key)
	}
	data := object{"name": name, "devices": keys}
	if username != "" {
		data["username"] = username
	}
	return data, rows.Err()
}

func newAccount(tx *sql.Tx, key string, body []byte) (object, error) {
	recovery := token(16)
	hash := sha256.Sum256([]byte(recovery))
	for range 4 {
		name := token(4)
		res, err := tx.Exec(`INSERT INTO accounts(name,recovery_hash)
            SELECT ?1,?2 WHERE NOT EXISTS (SELECT 1 FROM usernames WHERE username=?1)
            ON CONFLICT(name) DO NOTHING`, name, hash[:])
		if err != nil {
			return nil, err
		}
		if n, _ := res.RowsAffected(); n == 1 {
			if _, err = setUsername(tx, name, body); err != nil {
				return nil, err
			}
			_, err = tx.Exec("INSERT INTO devices VALUES(?,?)", key, name)
			return object{"recovery": recovery}, err
		}
	}
	return nil, conflict
}

func rotate(tx *sql.Tx, name string) (object, error) {
	code := token(16)
	hash := sha256.Sum256([]byte(code))
	_, err := tx.Exec("UPDATE accounts SET recovery_hash=? WHERE name=?", hash[:], name)
	return object{"recovery": code}, err
}

func recoverAccount(tx *sql.Tx, key string, body []byte) (object, error) {
	var req struct{ Recovery string }
	if !decode(body, &req) || len(req.Recovery) != 32 {
		return nil, invalid
	}
	hash := sha256.Sum256([]byte(strings.ToLower(req.Recovery)))
	var name string
	err := tx.QueryRow("SELECT name FROM accounts WHERE recovery_hash=?", hash[:]).Scan(&name)
	if err == sql.ErrNoRows {
		return nil, problem{403, "invalid_recovery"}
	}
	if err != nil {
		return nil, err
	}
	// Recovery assumes loss of the previous devices. Invalidate all of them.
	if _, err = tx.Exec("DELETE FROM devices WHERE account=?", name); err != nil {
		return nil, err
	}
	if _, err = tx.Exec("INSERT INTO devices VALUES(?,?)", key, name); err != nil {
		return nil, err
	}
	return rotate(tx, name)
}

var validLinkCode = regexp.MustCompile(`^[0-9]{6}$`)

func startLink(tx *sql.Tx, key string) (object, error) {
	for range 4 {
		n, err := rand.Int(rand.Reader, big.NewInt(1_000_000))
		if err != nil {
			return nil, err
		}
		code := fmt.Sprintf("%06d", n.Int64())
		res, err := tx.Exec("INSERT INTO links VALUES(?,?,?) ON CONFLICT(code) DO NOTHING", code, key, time.Now().Add(3*time.Minute).Unix())
		if err != nil {
			return nil, err
		}
		if n, _ := res.RowsAffected(); n == 1 {
			return object{"code": code}, nil
		}
	}
	return nil, conflict
}

func approve(tx *sql.Tx, name string, body []byte) (object, error) {
	var req struct{ Code string }
	if !decode(body, &req) || !validLinkCode.MatchString(req.Code) {
		return nil, invalid
	}
	var key string
	err := tx.QueryRow("DELETE FROM links WHERE code=? AND expires>? RETURNING key", req.Code, time.Now().Unix()).Scan(&key)
	if err == sql.ErrNoRows {
		return nil, problem{404, "invalid_code"}
	}
	if err != nil {
		return nil, err
	}
	res, err := tx.Exec(`INSERT INTO devices SELECT ?,? WHERE
        (SELECT COUNT(*) FROM devices WHERE account=?) < 16
        ON CONFLICT(key) DO NOTHING`, key, name, name)
	if err != nil {
		return nil, err
	}
	if n, _ := res.RowsAffected(); n == 0 {
		return nil, conflict
	}
	return object{}, nil
}
