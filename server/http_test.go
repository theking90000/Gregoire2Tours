package main

import (
	"crypto/ed25519"
	"crypto/rand"
	"encoding/hex"
	"encoding/json"
	"net/http"
	"net/http/httptest"
	"path/filepath"
	"strings"
	"testing"
	"time"
)

func testAPI(t *testing.T, path string) *api {
	t.Helper()
	db, err := openStore(path)
	if err != nil {
		t.Fatal(err)
	}
	t.Cleanup(func() { db.Close() })
	return newAPI(db)
}

type client struct {
	a       *api
	t       *testing.T
	key     string
	private ed25519.PrivateKey
}

func device(t *testing.T, a *api) client {
	public, private, err := ed25519.GenerateKey(rand.Reader)
	if err != nil {
		t.Fatal(err)
	}
	return client{a, t, hex.EncodeToString(public), private}
}

func (c client) send(req *http.Request, status int) object {
	c.t.Helper()
	w := httptest.NewRecorder()
	c.a.ServeHTTP(w, req)
	var result object
	if w.Code != status || json.Unmarshal(w.Body.Bytes(), &result) != nil {
		c.t.Fatalf("%s %s: got %d %q, want %d", req.Method, req.URL, w.Code, w.Body.String(), status)
	}
	return result
}

func (c client) signed(method, path, body string) *http.Request {
	c.t.Helper()
	ch := httptest.NewRequest("POST", "/v1/challenge", strings.NewReader(`{"key":"`+c.key+`"}`))
	nonce := c.send(ch, 200)["challenge"].(string)
	text := "g2t-v1\n" + method + "\n" + path + "\n" + nonce + "\n" + body
	req := httptest.NewRequest(method, path, strings.NewReader(body))
	req.Header.Set("X-Key", c.key)
	req.Header.Set("X-Challenge", nonce)
	req.Header.Set("X-Signature", hex.EncodeToString(ed25519.Sign(c.private, []byte(text))))
	return req
}

func (c client) call(method, path, body string, status int) object {
	c.t.Helper()
	return c.send(c.signed(method, path, body), status)
}

func TestSignedRequests(t *testing.T) {
	a := testAPI(t, filepath.Join(t.TempDir(), "game.db"))
	c := device(t, a)
	c.call("POST", "/v1/account", `{"username":"Gregoire","unexpected":true}`, 400)
	c.call("POST", "/v1/account", `{"username":"Gregoire"}`, 200)
	c.call("DELETE", "/v1/account", "{}", 400)
	req := c.signed("GET", "/v1/devices", "")
	c.send(req, 200)
	c.send(req, 401)

	req = c.signed("GET", "/v1/devices", "")
	req.URL.Path = "/v1/account"
	req.Method = "DELETE"
	c.send(req, 401)
	req = c.signed("POST", "/v1/recovery", "")
	req.Body = httptest.NewRequest("POST", "/", strings.NewReader("{}")).Body
	c.send(req, 401)

	req = c.signed("GET", "/v1/devices", "")
	a.challenges[req.Header.Get("X-Challenge")] = challenge{c.key, time.Now().Add(-1 * time.Second)}
	c.send(req, 401)
	c.call("GET", "/v1/devices", "", 200)
}

func TestRegistrationReservesUsernameAtomically(t *testing.T) {
	a := testAPI(t, filepath.Join(t.TempDir(), "game.db"))
	first, next := device(t, a), device(t, a)
	first.call("POST", "/v1/account", `{"username":"Pilote_7"}`, 200)
	for _, body := range []string{"{}", `{"username":"ab"}`, `{"username":"a b"}`} {
		if got := next.call("POST", "/v1/account", body, 400)["error"]; got != "invalid_username" {
			t.Fatal(got)
		}
	}
	if got := next.call("POST", "/v1/account", `{"username":"pilote_7"}`, 409)["error"]; got != "username_taken" {
		t.Fatal(got)
	}
	next.call("GET", "/v1/devices", "", 401)
	var count int
	if err := a.db.QueryRow("SELECT COUNT(*) FROM accounts").Scan(&count); err != nil || count != 1 {
		t.Fatal("orphaned account", count, err)
	}
	next.call("POST", "/v1/account", `{"username":"Pilote_8"}`, 200)
	if got := next.call("GET", "/v1/devices", "", 200)["username"]; got != "Pilote_8" {
		t.Fatal(got)
	}
	first.call("PUT", "/v1/username", `{"username":"Pilote_9"}`, 200)
	next.call("PUT", "/v1/username", `{"username":"Pilote_7"}`, 200)
}

func TestLinkCodeRequiresSixDigits(t *testing.T) {
	a := testAPI(t, filepath.Join(t.TempDir(), "game.db"))
	old, next := device(t, a), device(t, a)
	old.call("POST", "/v1/account", `{"username":"Gregoire"}`, 200)
	link := next.call("POST", "/v1/link", "{}", 200)["code"].(string)
	if len(link) != 6 || strings.Trim(link, "0123456789") != "" {
		t.Fatalf("unexpected link code %q", link)
	}
	if _, err := a.db.Exec("UPDATE links SET code='001234' WHERE code=?", link); err != nil {
		t.Fatal(err)
	}
	for _, code := range []string{"1234", "00123456", "00123a"} {
		old.call("POST", "/v1/approve", `{"code":"`+code+`"}`, 400)
	}
	old.call("POST", "/v1/approve", `{"code":"001234"}`, 200)
}

func TestLinkExpiresAndCanBeReplaced(t *testing.T) {
	a := testAPI(t, filepath.Join(t.TempDir(), "game.db"))
	old, next := device(t, a), device(t, a)
	old.call("POST", "/v1/account", `{"username":"Gregoire"}`, 200)
	link := next.call("POST", "/v1/link", "{}", 200)["code"].(string)
	if _, err := a.db.Exec("UPDATE links SET expires=0 WHERE code=?", link); err != nil {
		t.Fatal(err)
	}
	old.call("POST", "/v1/approve", `{"code":"`+link+`"}`, 404)
	next.call("GET", "/v1/devices", "", 401)
	link = next.call("POST", "/v1/link", "{}", 200)["code"].(string)
	old.call("POST", "/v1/approve", `{"code":"`+link+`"}`, 200)
	next.call("GET", "/v1/devices", "", 200)
}

func TestLinkRevokeRecoverAndDelete(t *testing.T) {
	path := filepath.Join(t.TempDir(), "game.db")
	a := testAPI(t, path)
	old, next := device(t, a), device(t, a)
	code := old.call("POST", "/v1/account", `{"username":"Gregoire"}`, 200)["recovery"].(string)
	old.call("POST", "/v1/link", "{}", 409)
	next.call("GET", "/v1/devices", "", 401)
	link := next.call("POST", "/v1/link", "{}", 200)["code"].(string)
	approval := `{"code":"` + link + `"}`
	old.call("POST", "/v1/approve", approval, 200)
	old.call("POST", "/v1/approve", approval, 404)
	if len(next.call("GET", "/v1/devices", "", 200)["devices"].([]any)) != 2 {
		t.Fatal("missing device")
	}
	next.call("POST", "/v1/recover", `{"username":"Gregoire","recovery":"`+code+`"}`, 409)
	old.call("POST", "/v1/revoke", `{"key":"`+next.key+`"}`, 200)
	next.call("GET", "/v1/devices", "", 401)
	code2 := old.call("POST", "/v1/recovery", "{}", 200)["recovery"].(string)

	if err := a.db.Close(); err != nil {
		t.Fatal(err)
	}
	a = testAPI(t, path)
	old.a, next.a = a, a
	next.call("POST", "/v1/recover", `{"username":"Gregoire","recovery":"`+code+`"}`, 403)
	code3 := next.call("POST", "/v1/recover", `{"username":"Gregoire","recovery":"`+code2+`"}`, 200)["recovery"].(string)
	old.call("GET", "/v1/devices", "", 401)
	old.call("POST", "/v1/recover", `{"username":"Gregoire","recovery":"`+code2+`"}`, 403)
	next.call("DELETE", "/v1/account", "", 200)
	next.call("GET", "/v1/devices", "", 401)
	old.call("POST", "/v1/recover", `{"username":"Gregoire","recovery":"`+code3+`"}`, 403)
}

func TestRequestBoundaries(t *testing.T) {
	a := testAPI(t, filepath.Join(t.TempDir(), "game.db"))
	a.origins["https://game.example"] = true
	for _, test := range []struct {
		method, origin, body string
		status               int
	}{
		{"OPTIONS", "https://game.example", "", 204},
		{"GET", "https://game.example", "", 401},
		{"GET", "https://elsewhere.example", "", 403},
		{"POST", "https://game.example", strings.Repeat("x", 2049), 413},
	} {
		r := httptest.NewRequest(test.method, "/v1/devices", strings.NewReader(test.body))
		r.Header.Set("Origin", test.origin)
		w := httptest.NewRecorder()
		a.ServeHTTP(w, r)
		if w.Code != test.status || (w.Header().Get("Access-Control-Allow-Origin") == test.origin) != (test.status != 403) {
			t.Errorf("%s %s: %d %v", test.method, test.origin, w.Code, w.Header())
		}
	}
	now := time.Now()
	for i := range 13 {
		if a.allow("127.0.0.1:80", "POST /v1/approve", now) != (i < 12) {
			t.Fatal("incorrect pairing quota")
		}
	}
	if !a.allow("127.0.0.1:81", "POST /v1/approve", now.Add(time.Minute)) {
		t.Fatal("pairing quota did not reset")
	}
}
