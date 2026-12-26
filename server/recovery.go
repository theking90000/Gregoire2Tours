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

	"golang.org/x/crypto/bcrypt"
)

var (
	validRecovery  = regexp.MustCompile(`^[0-9]{8}$`)
	legacyRecovery = regexp.MustCompile(`^[0-9a-fA-F]{32}$`)
	recoveryDenied = problem{403, "invalid_recovery"}
)

func rotate(tx *sql.Tx, name string) (object, error) {
	var username string
	var previous []byte
	err := tx.QueryRow(`SELECT coalesce(u.username,a.name),a.recovery_hash
        FROM accounts a LEFT JOIN usernames u ON u.account=a.name WHERE a.name=?`, name).Scan(&username, &previous)
	if err != nil {
		return nil, err
	}
	var code string
	for {
		n, err := rand.Int(rand.Reader, big.NewInt(100_000_000))
		if err != nil {
			return nil, err
		}
		code = fmt.Sprintf("%08d", n.Int64())
		if len(previous) <= sha256.Size || bcrypt.CompareHashAndPassword(previous, []byte(code)) != nil {
			break
		}
	}
	hash, err := bcrypt.GenerateFromPassword([]byte(code), bcrypt.DefaultCost)
	if err != nil {
		return nil, err
	}
	if _, err = tx.Exec("UPDATE accounts SET recovery_hash=? WHERE name=?", hash, name); err != nil {
		return nil, err
	}
	if _, err = tx.Exec("DELETE FROM recovery_failures WHERE account=?", name); err != nil {
		return nil, err
	}
	return object{"recovery": code, "username": username}, nil
}

func checkRecovery(tx *sql.Tx, username, code string) (string, error) {
	var name string
	if username == "" && legacyRecovery.MatchString(code) {
		hash := sha256.Sum256([]byte(strings.ToLower(code)))
		err := tx.QueryRow("SELECT name FROM accounts WHERE recovery_hash=?", hash[:]).Scan(&name)
		if err == sql.ErrNoRows {
			return "", recoveryDenied
		}
		return name, err
	}
	if !validUsername.MatchString(username) || !validRecovery.MatchString(code) {
		return "", invalid
	}

	// Only accounts without a username may use their fallback identifier.
	var hash []byte
	var attempts int
	now := time.Now()
	err := tx.QueryRow(`SELECT a.name,a.recovery_hash,coalesce(f.attempts,0)
        FROM accounts a LEFT JOIN recovery_failures f ON f.account=a.name AND f.expires>?2
        WHERE a.name=(SELECT account FROM usernames WHERE username=?1)
           OR (a.name=lower(?1) AND NOT EXISTS (SELECT 1 FROM usernames WHERE account=a.name))`,
		username, now.Unix()).Scan(&name, &hash, &attempts)
	if err == sql.ErrNoRows {
		return "", recoveryDenied
	}
	if err != nil {
		return "", err
	}
	if len(hash) == sha256.Size {
		return "", recoveryDenied
	}
	if attempts >= 5 {
		return "", problem{429, "recovery_limited"}
	}
	if err := bcrypt.CompareHashAndPassword(hash, []byte(code)); err != nil {
		if err != bcrypt.ErrMismatchedHashAndPassword {
			return "", err
		}
		if _, err = tx.Exec(`INSERT INTO recovery_failures(account, attempts, expires) VALUES(?,?,?)
            ON CONFLICT(account) DO UPDATE SET attempts=excluded.attempts,expires=excluded.expires`,
			name, attempts+1, now.Add(30*time.Minute).Unix()); err != nil {
			return "", err
		}
		return "", recoveryDenied
	}
	return name, nil
}

func recoverAccount(tx *sql.Tx, key string, body []byte) (object, error) {
	var req struct{ Username, Recovery string }
	if !decode(body, &req) {
		return nil, invalid
	}
	name, err := checkRecovery(tx, req.Username, req.Recovery)
	if err != nil {
		return nil, err
	}
	// Invalidate previous devices and the incoming device's pending link.
	if _, err = tx.Exec("DELETE FROM links WHERE key=?", key); err != nil {
		return nil, err
	}
	if _, err = tx.Exec("DELETE FROM devices WHERE account=?", name); err != nil {
		return nil, err
	}
	if _, err = tx.Exec("INSERT INTO devices VALUES(?,?)", key, name); err != nil {
		return nil, err
	}
	return rotate(tx, name)
}
