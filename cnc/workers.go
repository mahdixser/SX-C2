package main

import (
	"fmt"
	"time"
)

// Title runs in background — pushes live terminal title to every active session every second.
// Format: SX C2 | Bots: 1247 | Slots: 1/50 | Attacks: 3/100 | Expires: 29d 11h
func Title() {
	for {
		// Global ongoing attacks (for Slots counter)
		slots, err := OngoingAttacks(time.Now())
		if err != nil {
			slots = make([]AttackLog, 0)
		}

		for id, session := range Sessions {
			// Per-user daily attacks (for Attacks counter)
			today := time.Date(
				time.Now().Year(), time.Now().Month(), time.Now().Day(),
				0, 0, 0, 0, time.Now().Location(),
			)
			userAttacks, err := UserOngoingAttacks(session.User.Username, today)
			if err != nil {
				userAttacks = make([]AttackLog, 0)
			}

			// Expiry countdown
			expiry := time.Until(time.Unix(session.User.Expiry, 0))
			days := int(expiry.Hours() / 24)
			hours := int(expiry.Hours()) % 24
			if hours < 0 {
				hours = 0
			}
			if days < 0 {
				days = 0
			}

			var title string
			if !Attacks {
				// Attacks globally disabled by admin
				title = fmt.Sprintf(
					"\033]0;SX C2 | Bots: %d | Slots: %d/%d | Attacks: %d/%d | Expires: %dd %dh | [LOCKED]\007",
					len(Clients),
					len(slots), Options.Templates.Attacks.MaximumOngoing,
					len(userAttacks), session.User.MaxDaily,
					days, hours,
				)
			} else {
				title = fmt.Sprintf(
					"\033]0;SX C2 | Bots: %d | Slots: %d/%d | Attacks: %d/%d | Expires: %dd %dh\007",
					len(Clients),
					len(slots), Options.Templates.Attacks.MaximumOngoing,
					len(userAttacks), session.User.MaxDaily,
					days, hours,
				)
			}

			if _, err := session.Conn.Write([]byte(title)); err != nil {
				delete(Sessions, id)
			}
		}

		time.Sleep(1 * time.Second)
	}
}
