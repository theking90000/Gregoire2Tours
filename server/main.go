// Grégoire2Tours' single-process online service. No simulation runs here.
package main

import (
	"database/sql"
	"flag"
	"log"
	"net/http"
	"net/url"
	"os"
	"path/filepath"
	"strings"
	"time"

	_ "github.com/mattn/go-sqlite3"
)

const schema = `
CREATE TABLE IF NOT EXISTS accounts (
    name TEXT PRIMARY KEY NOT NULL,
    recovery_hash BLOB UNIQUE NOT NULL
);
CREATE TABLE IF NOT EXISTS recovery_failures (
    account TEXT PRIMARY KEY NOT NULL REFERENCES accounts(name) ON DELETE CASCADE,
    attempts INTEGER NOT NULL,
    expires INTEGER NOT NULL
);
CREATE TABLE IF NOT EXISTS usernames (
    account TEXT PRIMARY KEY NOT NULL REFERENCES accounts(name) ON DELETE CASCADE,
    username TEXT COLLATE NOCASE UNIQUE NOT NULL
);
CREATE TABLE IF NOT EXISTS devices (
    key TEXT PRIMARY KEY NOT NULL,
    account TEXT NOT NULL REFERENCES accounts(name) ON DELETE CASCADE
);
CREATE INDEX IF NOT EXISTS by_account ON devices(account);
CREATE TABLE IF NOT EXISTS links (
    code TEXT PRIMARY KEY NOT NULL,
    key TEXT UNIQUE NOT NULL,
    expires INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS by_expiry ON links(expires);
CREATE TABLE IF NOT EXISTS profiles (
    account TEXT PRIMARY KEY NOT NULL REFERENCES accounts(name) ON DELETE CASCADE,
    revision INTEGER NOT NULL,
    document TEXT NOT NULL
);
CREATE TABLE IF NOT EXISTS scores (
    account TEXT PRIMARY KEY NOT NULL REFERENCES accounts(name) ON DELETE CASCADE,
    score INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS ranking ON scores(score DESC, account);
`

func openStore(path string) (*sql.DB, error) {
	path, err := filepath.Abs(path)
	if err != nil {
		return nil, err
	}
	file, err := os.OpenFile(path, os.O_CREATE|os.O_RDWR, 0600)
	if err != nil {
		return nil, err
	}
	if err = file.Close(); err != nil {
		return nil, err
	}
	location := url.URL{Scheme: "file", Path: path}
	db, err := sql.Open("sqlite3", location.String()+"?_journal_mode=WAL&_foreign_keys=on&_busy_timeout=3000&_synchronous=FULL")
	if err != nil {
		return nil, err
	}
	// Serialize the short read/modify/write transactions, including revocation.
	db.SetMaxOpenConns(1)
	if _, err = db.Exec(schema); err != nil {
		db.Close()
		return nil, err
	}
	return db, nil
}

func main() {
	addr := flag.String("listen", "127.0.0.1:8080", "HTTP address behind a TLS reverse proxy")
	file := flag.String("db", "game.db", "persistent SQLite file")
	allowed := flag.String("origins", "", "comma-separated allowed browser origins")
	flag.Parse()
	db, err := openStore(*file)
	if err != nil {
		log.Fatal(err)
	}
	defer db.Close()
	api := newAPI(db)
	for _, origin := range strings.Split(*allowed, ",") {
		origin = strings.TrimSpace(origin)
		if origin != "" {
			api.origins[origin] = true
		}
	}
	server := http.Server{
		Addr: *addr, Handler: api,
		ReadHeaderTimeout: 5 * time.Second, ReadTimeout: 15 * time.Second,
		WriteTimeout: 20 * time.Second, IdleTimeout: 30 * time.Second,
		MaxHeaderBytes: 8 << 10,
	}
	log.Printf("Listening on %s", *addr)
	log.Fatal(server.ListenAndServe())
}
