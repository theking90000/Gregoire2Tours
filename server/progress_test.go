package main

import (
	"encoding/json"
	"net/http"
	"net/http/httptest"
	"os"
	"path/filepath"
	"reflect"
	"strings"
	"testing"
)

func linkedPair(t *testing.T, a *api) (client, client) {
	first, second := device(t, a), device(t, a)
	first.call("POST", "/v1/account", `{"username":"Alice"}`, 200)
	code := second.call("POST", "/v1/link", "{}", 200)["code"].(string)
	first.call("POST", "/v1/approve", `{"code":"`+code+`"}`, 200)
	return first, second
}

func TestProfileCompareAndSwap(t *testing.T) {
	a := testAPI(t, filepath.Join(t.TempDir(), "game.db"))
	first, second := linkedPair(t, a)
	if first.call("GET", "/v1/profile", "", 200)["profile"] != nil {
		t.Fatal("unexpected existing profile")
	}
	data, err := os.ReadFile("../tests/data/save/profile.v1.json")
	if err != nil {
		t.Fatal(err)
	}
	put := func(revision int, doc string) string {
		b, err := json.Marshal(object{"revision": revision, "profile": doc})
		if err != nil {
			t.Fatal(err)
		}
		return string(b)
	}
	first.call("PUT", "/v1/profile", put(1, string(data)), 409)
	first.call("PUT", "/v1/profile", put(0, string(data)), 200)
	second.call("PUT", "/v1/profile", put(0, string(data)), 409)
	second.call("PUT", "/v1/profile", put(1, `{"document":"settings","version":1}`), 400)
	full := string(data) + strings.Repeat(" ", (256<<10)-len(data))
	second.call("PUT", "/v1/profile", put(1, full+" "), 413)
	remote := second.call("GET", "/v1/profile", "", 200)
	if remote["profile"] != string(data) || remote["revision"] != float64(1) {
		t.Fatal("document altered")
	}
	second.call("PUT", "/v1/profile", put(1, full), 200)
	first.call("PUT", "/v1/profile", put(1, string(data)), 409)
	first.call("POST", "/v1/revoke", `{"key":"`+second.key+`"}`, 200)
	second.call("GET", "/v1/profile", "", 401)
	second.call("POST", "/v1/account", `{"username":"Bob"}`, 200)
	if second.call("GET", "/v1/profile", "", 200)["profile"] != nil {
		t.Fatal("profile leaked")
	}
	first.call("DELETE", "/v1/account", "", 200)
	var count int
	if err = a.db.QueryRow("SELECT COUNT(*) FROM profiles").Scan(&count); err != nil || count != 0 {
		t.Fatal("retained profile", err)
	}
}

func TestRankingUsesBestPerAccount(t *testing.T) {
	a := testAPI(t, filepath.Join(t.TempDir(), "game.db"))
	first, second := linkedPair(t, a)
	other := device(t, a)
	other.call("POST", "/v1/account", `{"username":"Charlie"}`, 200)
	board := other.call("GET", "/v1/leaderboard", "", 200)
	if board["me"].(map[string]any)["rank"] != float64(0) || len(board["top"].([]any)) != 0 {
		t.Fatal(board)
	}
	first.call("POST", "/v1/score", `{"score":123,"distance":1230,"duration_ms":6000,"multiplier":1}`, 200)
	second.call("POST", "/v1/score", `{"score":101,"distance":1010,"duration_ms":5000,"multiplier":1}`, 200)
	other.call("POST", "/v1/score", `{"score":100,"distance":1000,"duration_ms":5000,"multiplier":1}`, 200)
	other.call("POST", "/v1/score", `{"score":100000,"distance":1000,"duration_ms":5000,"multiplier":1}`, 422)
	other.call("POST", "/v1/score", `{"score":100000,"distance":1000000,"duration_ms":5000,"multiplier":1}`, 422)
	other.call("POST", "/v1/score", `{"score":3100,"distance":1000,"duration_ms":5000,"multiplier":31}`, 422)
	board = other.call("GET", "/v1/leaderboard", "", 200)
	top := board["top"].([]any)
	if len(top) != 2 || top[0].(map[string]any)["score"] != float64(123) || board["me"].(map[string]any)["rank"] != float64(2) {
		t.Fatal(board)
	}
	other.call("POST", "/v1/score", `{"score":123,"distance":1230,"duration_ms":6000,"multiplier":1}`, 200)
	board = other.call("GET", "/v1/leaderboard", "", 200)
	top = board["top"].([]any)
	me := board["me"].(map[string]any)
	if me["score"] != float64(123) ||
		top[0].(map[string]any)["name"].(string) >= top[1].(map[string]any)["name"].(string) ||
		top[int(me["rank"].(float64))-1].(map[string]any)["name"] != me["name"] {
		t.Fatal("inconsistent tie break", board)
	}
	first.call("DELETE", "/v1/account", "", 200)
	if len(other.call("GET", "/v1/leaderboard", "", 200)["top"].([]any)) != 1 {
		t.Fatal("score retained after account deletion")
	}
}

func TestPublicScoresAndIdentity(t *testing.T) {
	a := testAPI(t, filepath.Join(t.TempDir(), "game.db"))
	c := device(t, a)
	const path = "/v1/leaderboard"
	get := func() *http.Request { return httptest.NewRequest("GET", path, nil) }
	board := c.send(get(), 200)
	if len(board) != 1 || len(board["top"].([]any)) != 0 {
		t.Fatal(board)
	}
	for _, header := range []string{"X-Signature", "X-Key", "X-Challenge"} {
		req := get()
		req.Header.Set(header, "")
		c.send(req, 401)
	}
	c.call("GET", path, "", 401)
	c.call("PUT", "/v1/username", `{"username":"Pilote"}`, 401)
	c.call("POST", "/v1/account", `{"username":"Gregoire"}`, 200)
	c.call("POST", "/v1/score", `{"score":123,"distance":1230,"duration_ms":6000,"multiplier":1}`, 200)
	c.call("PUT", "/v1/username", `{"username":"Pilote"}`, 200)
	req := c.signed("GET", path, "")
	req.Header.Set("X-Signature", "invalid")
	c.send(req, 401)
	board = c.send(get(), 200)
	private := c.call("GET", path, "", 200)
	if len(board) != 1 || !reflect.DeepEqual(board["top"], private["top"]) ||
		private["me"].(map[string]any)["username"] != "Pilote" {
		t.Fatal(board, private)
	}
}

func TestUsernameUpgrade(t *testing.T) {
	path := filepath.Join(t.TempDir(), "game.db")
	a := testAPI(t, path)
	first, second := linkedPair(t, a)
	other := device(t, a)
	other.call("POST", "/v1/account", `{"username":"Charlie"}`, 200)
	const flight = `{"score":123,"distance":1230,"duration_ms":6000,"multiplier":1}`
	first.call("POST", "/v1/score", flight, 200)
	other.call("POST", "/v1/score", flight, 200)
	const profile = `{"document":"profile","version":1}`
	first.call("PUT", "/v1/profile", `{"revision":0,"profile":"{\"document\":\"profile\",\"version\":1}"}`, 200)
	before := first.call("GET", "/v1/leaderboard", "", 200)["me"].(map[string]any)
	// Reopen a populated database in the previous schema.
	if _, err := a.db.Exec("DROP TABLE usernames"); err != nil {
		t.Fatal(err)
	}
	reopen := func() {
		if err := a.db.Close(); err != nil {
			t.Fatal(err)
		}
		a = testAPI(t, path)
		first.a, second.a, other.a = a, a, a
	}
	reopen()
	if v := second.call("GET", "/v1/devices", "", 200); v["name"] != before["name"] || v["username"] != nil {
		t.Fatal("legacy account changed before choosing a username", v)
	}
	set := func(c client, value string, status int) {
		payload, err := json.Marshal(object{"username": value})
		if err != nil {
			t.Fatal(err)
		}
		res := c.call("PUT", "/v1/username", string(payload), status)
		if status == 200 && res["username"] != value {
			t.Fatal(res)
		}
	}
	for _, s := range []string{"", "xy", "école", "_ ab", "a\nb", "0123456789abcdefg"} {
		set(first, s, 400)
	}
	set(other, strings.ToUpper(before["name"].(string)), 409)
	set(first, "Le-Pilote_123456", 200)
	set(other, "le-pilote_123456", 409)
	set(second, "LE-PILOTE_123456", 200)
	set(first, "Ace", 200)
	set(other, "Le-Pilote_123456", 200)
	set(second, "le-Pilote_123456", 409)
	reopen()
	if v := second.call("GET", "/v1/devices", "", 200); v["name"] != before["name"] || v["username"] != "Ace" || len(v["devices"].([]any)) != 2 {
		t.Fatal(v)
	}
	if v := second.call("GET", "/v1/profile", "", 200); v["profile"] != profile || v["revision"] != float64(1) {
		t.Fatal(v)
	}
	board := first.call("GET", "/v1/leaderboard", "", 200)
	before["username"] = "Ace"
	if !reflect.DeepEqual(board["me"], before) || !reflect.DeepEqual(board["top"].([]any)[int(before["rank"].(float64))-1], before) {
		t.Fatal(board)
	}
	first.call("DELETE", "/v1/account", "", 200)
	set(other, "ACE", 200)
}
