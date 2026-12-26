package main

import (
	"bytes"
	"crypto/ed25519"
	"crypto/rand"
	"database/sql"
	"encoding/hex"
	"encoding/json"
	"errors"
	"io"
	"log"
	"net"
	"net/http"
	"strings"
	"sync"
	"time"
	"unicode/utf8"
)

type api struct {
	db      *sql.DB
	origins map[string]bool

	mu         sync.Mutex
	challenges map[string]challenge
	clients    map[string]*quota
	minute     int64
}

type challenge struct {
	key     string
	expires time.Time
}
type quota struct{ total, sensitive int }

func newAPI(db *sql.DB) *api {
	return &api{db: db, origins: make(map[string]bool),
		challenges: make(map[string]challenge), clients: make(map[string]*quota)}
}

// Never use a client-supplied forwarding header as a rate-limit key.
func (a *api) allow(remote, route string, now time.Time) bool {
	ip, _, err := net.SplitHostPort(remote)
	if err != nil {
		ip = remote
	}
	a.mu.Lock()
	defer a.mu.Unlock()
	if minute := now.Unix() / 60; minute != a.minute {
		a.minute = minute
		clear(a.clients)
		for id, c := range a.challenges {
			if !now.Before(c.expires) {
				delete(a.challenges, id)
			}
		}
	}
	q := a.clients[ip]
	if q == nil {
		if len(a.clients) >= 4096 {
			return false
		}
		q = &quota{}
		a.clients[ip] = q
	}
	q.total++
	switch route {
	case "POST /v1/approve", "POST /v1/link", "POST /v1/recover", "POST /v1/recovery", "POST /v1/account":
		q.sensitive++
		if q.sensitive > 12 {
			return false
		}
	}
	return q.total <= 240
}

func token(size int) string {
	b := make([]byte, size)
	if _, err := rand.Read(b); err != nil {
		panic(err)
	}
	return hex.EncodeToString(b)
}

type object map[string]any

type problem struct {
	status int
	code   string
}

func (p problem) Error() string { return p.code }

var (
	invalid      = problem{400, "invalid"}
	unauthorized = problem{401, "unauthorized"}
	conflict     = problem{409, "conflict"}
	limited      = problem{429, "rate_limited"}
)

func decode(body []byte, dst any) bool {
	trimmed := bytes.TrimSpace(body)
	if len(trimmed) == 0 || trimmed[0] != '{' || !utf8.Valid(body) {
		return false
	}
	dec := json.NewDecoder(bytes.NewReader(trimmed))
	dec.DisallowUnknownFields()
	return dec.Decode(dst) == nil && dec.Decode(new(json.RawMessage)) == io.EOF
}

func (a *api) issue(body []byte) (object, error) {
	var req struct{ Key string }
	if !decode(body, &req) || len(req.Key) != 2*ed25519.PublicKeySize || strings.ToLower(req.Key) != req.Key {
		return nil, invalid
	}
	if _, err := hex.DecodeString(req.Key); err != nil {
		return nil, invalid
	}
	a.mu.Lock()
	defer a.mu.Unlock()
	if len(a.challenges) >= 8192 {
		return nil, limited
	}
	id := token(32)
	a.challenges[id] = challenge{req.Key, time.Now().Add(time.Minute)}
	return object{"challenge": id}, nil
}

func (a *api) authenticate(r *http.Request, body []byte) string {
	id := r.Header.Get("X-Challenge")
	key := r.Header.Get("X-Key")
	a.mu.Lock()
	c, ok := a.challenges[id]
	delete(a.challenges, id)
	a.mu.Unlock()
	if !ok || c.key != key || !time.Now().Before(c.expires) {
		return ""
	}
	public, _ := hex.DecodeString(key) // validated before issuance
	sig, err := hex.DecodeString(r.Header.Get("X-Signature"))
	msg := append([]byte("g2t-v1\n"+r.Method+"\n"+r.URL.Path+"\n"+id+"\n"), body...)
	if err != nil || !ed25519.Verify(public, msg, sig) {
		return ""
	}
	return key
}

func respond(w http.ResponseWriter, data object, err error) {
	if err != nil {
		var p problem
		if !errors.As(err, &p) {
			log.Print("Request failed: internal error")
			p = problem{500, "internal"}
		}
		w.WriteHeader(p.status)
		data = object{"error": p.code}
	}
	_ = json.NewEncoder(w).Encode(data)
}

func (a *api) ServeHTTP(w http.ResponseWriter, r *http.Request) {
	h := w.Header()
	h.Set("Vary", "Origin")
	h.Set("Cache-Control", "no-store")
	h.Set("Content-Type", "application/json")
	if origin := r.Header.Get("Origin"); origin != "" {
		if !a.origins[origin] {
			respond(w, nil, problem{403, "origin"})
			return
		}
		h.Set("Access-Control-Allow-Origin", origin)
	}
	if r.Method == http.MethodOptions {
		h.Set("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE")
		h.Set("Access-Control-Allow-Headers", "Content-Type, X-Key, X-Challenge, X-Signature")
		w.WriteHeader(http.StatusNoContent)
		return
	}
	route := r.Method + " " + r.URL.Path
	if !a.allow(r.RemoteAddr, route, time.Now()) {
		respond(w, nil, limited)
		return
	}
	if r.URL.RawQuery != "" || r.URL.RawPath != "" {
		respond(w, nil, invalid)
		return
	}
	limit := int64(2048)
	if route == "PUT /v1/profile" {
		limit = 2 << 20
	}
	body, err := io.ReadAll(http.MaxBytesReader(w, r.Body, limit))
	if err != nil {
		respond(w, nil, problem{413, "too_large"})
		return
	}
	if route == "POST /v1/challenge" {
		data, err := a.issue(body)
		respond(w, data, err)
		return
	}
	// A partial or invalid signature is never downgraded to anonymous access.
	public := route == "GET /v1/leaderboard" && r.Header.Values("X-Key") == nil &&
		r.Header.Values("X-Challenge") == nil && r.Header.Values("X-Signature") == nil
	var key string
	if !public {
		key = a.authenticate(r, body)
		if key == "" {
			respond(w, nil, unauthorized)
			return
		}
	}
	switch route {
	case "POST /v1/link", "POST /v1/recovery":
		if !decode(body, &struct{}{}) {
			respond(w, nil, invalid)
			return
		}
	case "GET /v1/devices", "GET /v1/profile", "GET /v1/leaderboard", "DELETE /v1/account":
		if len(body) != 0 {
			respond(w, nil, invalid)
			return
		}
	}
	tx, err := a.db.BeginTx(r.Context(), nil)
	if err != nil {
		respond(w, nil, err)
		return
	}
	var data object
	if public {
		data, err = leaderboard(tx, "")
	} else {
		data, err = dispatch(tx, route, key, body)
	}
	// A rejected code may only have recorded a failure for this account.
	if err == nil || err == recoveryDenied {
		if commitErr := tx.Commit(); commitErr != nil {
			err = commitErr
		}
	} else {
		_ = tx.Rollback()
	}
	respond(w, data, err)
}
