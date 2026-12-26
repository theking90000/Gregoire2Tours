package main

import (
	"database/sql"
	"encoding/json"
)

func readProfile(tx *sql.Tx, name string) (object, error) {
	var revision int64
	var document string
	err := tx.QueryRow("SELECT revision, document FROM profiles WHERE account=?", name).Scan(&revision, &document)
	if err == sql.ErrNoRows {
		return object{"revision": 0, "profile": nil}, nil
	}
	return object{"revision": revision, "profile": document}, err
}

func writeProfile(tx *sql.Tx, name string, body []byte) (object, error) {
	var req struct {
		Revision *int64
		Profile  string
	}
	if !decode(body, &req) || req.Revision == nil || *req.Revision < 0 {
		return nil, invalid
	}
	if len(req.Profile) > 256<<10 {
		return nil, problem{413, "too_large"}
	}

	// The device checks the checksum, migrates and merges. Preserve exact
	// JSON bytes, including member order and integer counters beyond 2^53.
	var header struct {
		Document string
		Version  uint32
	}
	if json.Unmarshal([]byte(req.Profile), &header) != nil || header.Document != "profile" || header.Version == 0 {
		return nil, invalid
	}
	rev := *req.Revision
	var result sql.Result
	var err error
	if rev == 0 {
		result, err = tx.Exec("INSERT INTO profiles VALUES(?,1,?) ON CONFLICT(account) DO NOTHING", name, req.Profile)
	} else {
		result, err = tx.Exec("UPDATE profiles SET revision=revision+1, document=? WHERE account=? AND revision=?", req.Profile, name, rev)
	}
	if err != nil {
		return nil, err
	}
	if n, _ := result.RowsAffected(); n == 0 {
		return nil, conflict
	}
	return object{"revision": rev + 1}, nil
}
