#pragma once

// =============================================================================
// 05_WiFiLogic.h — WiFi-reset button timing + saved-network order
// =============================================================================
// No Arduino calls in here, so it is also tested on a PC:
// tests/wifi_reset_test.cpp
// =============================================================================

#include <stdint.h>

#define WIFI_RESET_HOLD_MS     10000UL   // hold the "0" button this long: WiFi setup hotspot
#define FACTORY_RESET_HOLD_MS  30000UL   // ...this long: factory reset
#define FACTORY_RESET_MAX_MS   60000UL   // held longer (stuck button): cancelled
#define WIFI_RESET_RELEASE_MS     50UL   // released this long = really released (contact bounce)

// Feed update() with the button level every few ms.  It returns an action ONCE,
// when the button is let go: PORTAL after WIFI_RESET_HOLD_MS, FACTORY after
// FACTORY_RESET_HOLD_MS.  Never while it is still down: restarting with GPIO 0
// low can start the USB bootloader.  Held FACTORY_RESET_MAX_MS or longer it is
// CANCELLED, so a stuck button that comes free later erases nothing.
struct ResetButton {
	enum State  { IDLE, HOLDING, ARMED_WIFI, ARMED_FACTORY, CANCELLED };
	enum Action { NONE, PORTAL, FACTORY };

	Action update(bool pressed, uint32_t now){
		if (pressed){
			releasing = false;
			if (st == IDLE){ st = HOLDING; pressedAt = now; }
			// Levels only go up: a very long hold (millis() rollover) never drops back.
			else if (st == CANCELLED) {}
			else if (now - pressedAt >= FACTORY_RESET_MAX_MS) st = CANCELLED;
			else if (now - pressedAt >= FACTORY_RESET_HOLD_MS) st = ARMED_FACTORY;
			else if (st == HOLDING && now - pressedAt >= WIFI_RESET_HOLD_MS) st = ARMED_WIFI;
			return NONE;
		}
		if (st == IDLE) return NONE;
		if (!releasing){ releasing = true; releasedAt = now; }
		if (now - releasedAt < WIFI_RESET_RELEASE_MS) return NONE;
		Action fire = (st == ARMED_FACTORY) ? FACTORY : (st == ARMED_WIFI) ? PORTAL : NONE;
		st = IDLE;
		releasing = false;
		return fire;
	}

	State state() const { return st; }

private:
	State    st         = IDLE;
	bool     releasing  = false;
	uint32_t pressedAt  = 0;
	uint32_t releasedAt = 0;
};

// Index of the saved network to try next, -1 when all have been tried.
// A preferred network (chosen after a button reset) comes first, seen or not;
// then the strongest in range; then the unseen ones (rssi INT_MIN) in list order.
inline int nextNetToTry(const int* rssi, const bool* pref, const bool* tried, int n){
	int best = -1;
	for (int i = 0; i < n; i++){
		if (tried[i]) continue;
		if (best < 0 || (pref[i] && !pref[best]) || (pref[i] == pref[best] && rssi[i] > rssi[best])) best = i;
	}
	return best;
}
