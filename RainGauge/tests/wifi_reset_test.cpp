// Host test for src/05_WiFiLogic.h (no Arduino needed):
//   g++ -std=c++17 -Wall -Wextra -Isrc tests/wifi_reset_test.cpp -o wifi_reset_test && ./wifi_reset_test
#include <cstdio>
#include <climits>
#include "05_WiFiLogic.h"

static int failures = 0;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); failures++; } } while (0)

// Feed one level every 10 ms for [from, to); returns how often an action fired
// and leaves the last one in `last`.
static ResetButton::Action last = ResetButton::NONE;
static int run(ResetButton& b, bool pressed, uint32_t from, uint32_t to){
	int fired = 0;
	last = ResetButton::NONE;
	for (uint32_t t = from; t != to; t += 10){
		ResetButton::Action a = b.update(pressed, t);
		if (a != ResetButton::NONE){ fired++; last = a; }
	}
	return fired;
}

int main(){
	{ ResetButton b; CHECK(run(b, false, 0, 60000) == 0); CHECK(b.state() == ResetButton::IDLE); }

	// run(.., true, 0, X + 10) means the last "pressed" sample is at X ms.
	{ // released at 9,990 ms: nothing
		ResetButton b;
		CHECK(run(b, true, 0, 10000) == 0); CHECK(b.state() == ResetButton::HOLDING);
		CHECK(run(b, false, 10000, 11000) == 0); CHECK(b.state() == ResetButton::IDLE);
	}
	{ // 10 s: WiFi level, fires only after release, exactly once
		ResetButton b;
		CHECK(run(b, true, 0, 10020) == 0); CHECK(b.state() == ResetButton::ARMED_WIFI);
		CHECK(run(b, false, 10020, 11000) == 1); CHECK(last == ResetButton::PORTAL);
		CHECK(b.state() == ResetButton::IDLE);
	}
	{ // released at 29,990 ms: still the WiFi level
		ResetButton b;
		CHECK(run(b, true, 0, 30000) == 0); CHECK(b.state() == ResetButton::ARMED_WIFI);
		CHECK(run(b, false, 30000, 31000) == 1); CHECK(last == ResetButton::PORTAL);
	}
	{ // 30 s: factory level
		ResetButton b;
		CHECK(run(b, true, 0, 30020) == 0); CHECK(b.state() == ResetButton::ARMED_FACTORY);
		CHECK(run(b, false, 30020, 31000) == 1); CHECK(last == ResetButton::FACTORY);
		CHECK(b.state() == ResetButton::IDLE);
	}
	{ // released at 59,990 ms: still a factory reset
		ResetButton b;
		run(b, true, 0, 60000); CHECK(b.state() == ResetButton::ARMED_FACTORY);
		CHECK(run(b, false, 60000, 61000) == 1); CHECK(last == ResetButton::FACTORY);
	}
	{ // held past 60 s (stuck button): cancelled, and coming free erases nothing
		ResetButton b;
		CHECK(run(b, true, 0, 90000) == 0); CHECK(b.state() == ResetButton::CANCELLED);
		CHECK(run(b, false, 90000, 91000) == 0); CHECK(b.state() == ResetButton::IDLE);
		run(b, true, 100000, 110020); CHECK(b.state() == ResetButton::ARMED_WIFI);   // next press works
	}
	{ // contact bounce shorter than 50 ms does not restart the count
		ResetButton b;
		run(b, true, 0, 5000); CHECK(run(b, false, 5000, 5030) == 0); run(b, true, 5030, 10020);
		CHECK(b.state() == ResetButton::ARMED_WIFI);
	}
	{ // bounce while armed for factory reset: nothing fires, level kept
		ResetButton b;
		run(b, true, 0, 31000);
		CHECK(run(b, false, 31000, 31030) == 0); CHECK(run(b, true, 31030, 32000) == 0);
		CHECK(b.state() == ResetButton::ARMED_FACTORY);
	}
	{ // two short presses never add up
		ResetButton b;
		run(b, true, 0, 8000); run(b, false, 8000, 9000); run(b, true, 9000, 17000);
		CHECK(b.state() == ResetButton::HOLDING);
	}
	{ // millis() rollover during the hold
		ResetButton b;
		uint32_t start = UINT32_MAX - 9999;          // wraps 10 s into the hold
		run(b, true, start, start + 30000); CHECK(b.state() == ResetButton::ARMED_WIFI);
		run(b, true, start + 30000, start + 30020); CHECK(b.state() == ResetButton::ARMED_FACTORY);
	}

	// ── which saved network to try next
	{ // no preference: strongest first, unseen ones in list order
		int  rssi[4] = { INT_MIN, -70, -50, INT_MIN };
		bool pref[4] = { false, false, false, false };
		bool tried[4] = { false, false, false, false };
		int want[4] = { 2, 1, 0, 3 };
		for (int k = 0; k < 4; k++){ int i = nextNetToTry(rssi, pref, tried, 4); CHECK(i == want[k]); if (i >= 0) tried[i] = true; }
		CHECK(nextNetToTry(rssi, pref, tried, 4) == -1);
	}
	{ // preferred network first even when weaker or not seen (hidden), then strongest
		int  rssi[3] = { -40, INT_MIN, -60 };
		bool pref[3] = { false, true, false };
		bool tried[3] = { false, false, false };
		int want[3] = { 1, 0, 2 };
		for (int k = 0; k < 3; k++){ int i = nextNetToTry(rssi, pref, tried, 3); CHECK(i == want[k]); if (i >= 0) tried[i] = true; }
	}

	printf(failures ? "%d FAILURE(S)\n" : "all tests passed\n", failures);
	return failures ? 1 : 0;
}
