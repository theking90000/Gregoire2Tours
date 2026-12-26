package main

import (
	"encoding/json"
	"os"
	"path/filepath"
	"strings"
	"testing"
)

func linkedPair(t *testing.T, a *api) (client, client) {
	first, second := device(t, a), device(t, a)
	first.call("POST", "/v1/account", "{}", 200)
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
	second.call("POST", "/v1/account", "{}", 200)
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
	other.call("POST", "/v1/account", "{}", 200)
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
