package main

import (
	"crypto/sha256"
	"path/filepath"
	"strings"
	"testing"

	"golang.org/x/crypto/bcrypt"
)

func TestRecoveryRequiresCurrentUsernameAndEightDigits(t *testing.T) {
	a := testAPI(t, filepath.Join(t.TempDir(), "game.db"))
	old, next := device(t, a), device(t, a)
	result := old.call("POST", "/v1/account", `{"username":"Gregoire"}`, 200)
	code := result["recovery"].(string)
	if result["username"] != "Gregoire" || len(code) != 8 || strings.Trim(code, "0123456789") != "" {
		t.Fatal("wrong recovery format")
	}
	account := old.call("GET", "/v1/devices", "", 200)["name"].(string)
	var stored []byte
	if err := a.db.QueryRow("SELECT recovery_hash FROM accounts").Scan(&stored); err != nil {
		t.Fatal(err)
	}
	if bcrypt.CompareHashAndPassword(stored, []byte(code)) != nil {
		t.Fatal("unexpected recovery storage")
	}
	next.call("POST", "/v1/recover", `{"recovery":"`+code+`"}`, 400)
	next.call("POST", "/v1/recover", `{"username":"Gregoire","recovery":"1234567a"}`, 400)
	next.call("POST", "/v1/recover", `{"username":"Gregoire","recovery":"1234567"}`, 400)
	old.call("PUT", "/v1/username", `{"username":"Nouveau"}`, 200)
	for _, name := range []string{"Gregoire", account} {
		next.call("POST", "/v1/recover", `{"username":"`+name+`","recovery":"`+code+`"}`, 403)
	}
	result = next.call("POST", "/v1/recover", `{"username":"nOuVeAu","recovery":"`+code+`"}`, 200)
	if result["username"] != "Nouveau" || result["recovery"] == code {
		t.Fatal("username or rotation mismatch")
	}
	old.call("POST", "/v1/recover", `{"username":"Nouveau","recovery":"`+code+`"}`, 403)
}

func TestRecoveryFailuresFollowAccountAcrossDevicesAndRestarts(t *testing.T) {
	path := filepath.Join(t.TempDir(), "game.db")
	a := testAPI(t, path)
	old, next := device(t, a), device(t, a)
	old.call("POST", "/v1/account", `{"username":"Pilote"}`, 200)
	hash, err := bcrypt.GenerateFromPassword([]byte("00123456"), bcrypt.DefaultCost)
	if err != nil {
		t.Fatal(err)
	}
	if _, err := a.db.Exec("UPDATE accounts SET recovery_hash=?", hash); err != nil {
		t.Fatal(err)
	}
	link := next.call("POST", "/v1/link", "{}", 200)["code"].(string)
	for _, name := range []string{"pilote", "PILOTE", "Pilote", "pIlOtE"} {
		device(t, a).call("POST", "/v1/recover", `{"username":"`+name+`","recovery":"00000000"}`, 403)
	}
	next.call("POST", "/v1/recover", `{"username":"Pilote","recovery":"12345678"}`, 403)
	old.call("PUT", "/v1/username", `{"username":"Avion"}`, 200)
	if err := a.db.Close(); err != nil {
		t.Fatal(err)
	}
	a = testAPI(t, path)
	old.a, next.a = a, a
	const correct = `{"username":"avion","recovery":"00123456"}`
	req := next.signed("POST", "/v1/recover", correct)
	req.RemoteAddr = "192.0.2.42:1234"
	if next.send(req, 429)["error"] != "recovery_limited" {
		t.Fatal("missing recovery lockout")
	}
	// Only this account's recovery is blocked. Its devices and other accounts still work.
	old.call("GET", "/v1/devices", "", 200)
	other := device(t, a).call("POST", "/v1/account", `{"username":"Autre"}`, 200)
	device(t, a).call("POST", "/v1/recover", `{"username":"Autre","recovery":"`+other["recovery"].(string)+`"}`, 200)
	var pending string
	if err := a.db.QueryRow("SELECT code FROM links WHERE key=?", next.key).Scan(&pending); err != nil || pending != link {
		t.Fatal("rejected recovery changed pending link", err)
	}
	if _, err := a.db.Exec("UPDATE recovery_failures SET expires=0"); err != nil {
		t.Fatal(err)
	}
	next.call("POST", "/v1/recover", correct, 200)
	old.call("GET", "/v1/devices", "", 401)
	var count int
	if err := a.db.QueryRow("SELECT (SELECT COUNT(*) FROM recovery_failures)+(SELECT COUNT(*) FROM links)").Scan(&count); err != nil || count != 0 {
		t.Fatal("retained failures or links", err)
	}
}

func TestLegacyRecoveryWithoutUsernameRotatesIntoEightDigits(t *testing.T) {
	a := testAPI(t, filepath.Join(t.TempDir(), "game.db"))
	const legacy = "0123456789abcdef0123456789abcdef"
	hash := sha256.Sum256([]byte(legacy))
	if _, err := a.db.Exec("INSERT INTO accounts VALUES('abcd0123',?)", hash[:]); err != nil {
		t.Fatal(err)
	}
	first, second := device(t, a), device(t, a)
	previous := `{"recovery":"` + strings.ToUpper(legacy) + `"}`
	result := first.call("POST", "/v1/recover", previous, 200)
	code := result["recovery"].(string)
	if result["username"] != "abcd0123" || len(code) != 8 {
		t.Fatal("missing fallback identifier or new recovery code")
	}
	second.call("POST", "/v1/recover", previous, 403)
	second.call("POST", "/v1/recover", `{"username":"ABCD0123","recovery":"`+code+`"}`, 200)
	first.call("GET", "/v1/devices", "", 401)
}
