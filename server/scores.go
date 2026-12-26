package main

import (
	"database/sql"
	"math"
)

type result struct {
	Score      int64
	Distance   int64
	DurationMS int64 `json:"duration_ms"`
	Multiplier int64
}

// Upper sum over the increasing FlightSettings::speed_at curve. Beyond
// five minutes it keeps rising logarithmically. The afterburner can triple it.
func maxDistance(seconds float64) float64 {
	var distance, previous float64
	for _, k := range [...]struct{ end, speed float64 }{{30, 250}, {60, 275}, {120, 350}, {180, 500}, {240, 660}, {300, 825}} {
		distance += (min(seconds, k.end) - previous) * k.speed
		if seconds <= k.end {
			return 3 * distance
		}
		previous = k.end
	}
	extra := seconds - previous
	return 3 * (distance + extra*(825+30*math.Log1p(extra/30)))
}

func (r result) plausible() bool {
	if r.DurationMS <= 0 || r.DurationMS > 24*60*60*1000 || r.Multiplier < 1 || r.Multiplier > 30 || r.Distance <= 0 || r.Score <= 0 {
		return false
	}
	// Allow one flight step for the last sample, slowdown and a held nose.
	seconds := float64(r.DurationMS) / 1000
	d := float64(r.Distance)
	if d > maxDistance(seconds+1.0/60)+1 || d < (seconds-1)*100 {
		return false
	}
	// Score::fly_to: 0.1 point per metre, mission base and at most
	// double points. Both displayed metres and points are rounded.
	base := float64(r.Multiplier) / 10
	score := float64(r.Score)
	return score+0.5 >= (d-0.5)*base && score-0.5 <= (d+0.5)*base*2
}

func submitScore(tx *sql.Tx, name string, body []byte) (object, error) {
	var flight result
	if !decode(body, &flight) {
		return nil, invalid
	}
	if !flight.plausible() {
		return nil, problem{422, "implausible_score"}
	}
	_, err := tx.Exec(`INSERT INTO scores VALUES(?,?) ON CONFLICT(account)
        DO UPDATE SET score=excluded.score WHERE excluded.score>scores.score`, name, flight.Score)
	return object{}, err
}

type entry struct {
	Rank     int64  `json:"rank"`
	Name     string `json:"name"`
	Username string `json:"username,omitempty"`
	Score    int64  `json:"score"`
}

func leaderboard(tx *sql.Tx, name string) (object, error) {
	board := object{}
	if name != "" {
		// The stable account id, not the editable username, breaks ties.
		me := entry{Name: name}
		err := tx.QueryRow(`SELECT coalesce(u.username,''), coalesce(mine.score,0),
            CASE WHEN mine.score IS NULL THEN 0 ELSE 1 + (SELECT COUNT(*) FROM scores s WHERE
            s.score>mine.score OR (s.score=mine.score AND s.account<mine.account))
            END FROM accounts a LEFT JOIN scores mine ON mine.account=a.name
            LEFT JOIN usernames u ON u.account=a.name WHERE a.name=?`, name).Scan(&me.Username, &me.Score, &me.Rank)
		if err != nil {
			return nil, err
		}
		board["me"] = me
	}
	rows, err := tx.Query(`SELECT s.account,coalesce(u.username,''),s.score
        FROM scores s LEFT JOIN usernames u ON u.account=s.account
        ORDER BY s.score DESC,s.account LIMIT 10`)
	if err != nil {
		return nil, err
	}
	defer rows.Close()
	top := make([]entry, 0, 10)
	for rows.Next() {
		item := entry{Rank: int64(len(top) + 1)}
		if err := rows.Scan(&item.Name, &item.Username, &item.Score); err != nil {
			return nil, err
		}
		top = append(top, item)
	}
	board["top"] = top
	return board, rows.Err()
}
