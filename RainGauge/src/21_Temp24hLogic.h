#pragma once

// =============================================================================
// 21_Temp24hLogic.h — outside temperature, last 24 hours (pure, host-tested)
// =============================================================================
// One reading per half hour, in tenths of °C.  v[47] belongs to half hour
// `slot` (epoch / 1800), v[46] to the one before, and so on.  The struct is
// saved to /Temp24h.bin as it is.  Test: tests/temp24h_test.cpp.
// =============================================================================

#include <stdint.h>
#include <math.h>

#define T24_POINTS  48
#define T24_STEP_S  1800UL
#define T24_NONE    INT16_MIN

struct Temp24h {
	uint32_t slot = 0;                   // newest half hour; 0 = empty
	int16_t  v[T24_POINTS];

	Temp24h(){ clear(); }
	void clear(){
		slot = 0;
		for (int i = 0; i < T24_POINTS; i++) v[i] = T24_NONE;
	}

	// Move the window forward to half hour s (the new places are empty).
	void advance(uint32_t s){
		if (slot == 0 || s <= slot) return;
		uint32_t n = s - slot;
		for (uint32_t i = 0; i < T24_POINTS; i++)
			v[i] = (n < T24_POINTS && i + n < T24_POINTS) ? v[i + n] : (int16_t)T24_NONE;
		slot = s;
	}

	// Keeps the first reading of each half hour.  true = something new (save it).
	bool add(uint32_t epoch, float c){
		if (isnan(c)) return false;
		uint32_t s = epoch / T24_STEP_S;
		if (s < slot){
			if (slot - s < T24_POINTS) return false;   // clock a little back: wait
			clear();                                   // clock far back: start again
		}
		if (slot == 0) slot = s;
		else advance(s);
		if (v[T24_POINTS - 1] != T24_NONE) return false;
		v[T24_POINTS - 1] = (int16_t)lroundf(c * 10.0f);
		return true;
	}

	// Simulation demo: a day ending now, coldest at 03:00, warmest at 15:00
	// (the curve of SimOutsideTemp).  minuteNow = local minutes since midnight.
	void demo(uint32_t epoch, int minuteNow, float lo, float hi){
		clear();
		slot = epoch / T24_STEP_S;
		int newest = minuteNow - minuteNow % 30;
		for (int i = 0; i < T24_POINTS; i++){
			float h = (newest - 30 * (T24_POINTS - 1 - i)) / 60.0f;
			float c = (hi + lo) / 2 + (hi - lo) / 2 * cosf(6.2831853f * (h - 15.0f) / 24.0f);
			v[i] = (int16_t)lroundf(c * 10.0f);
		}
	}

	float at(int i) const {               // °C, NAN = no reading
		if (i < 0 || i >= T24_POINTS || v[i] == T24_NONE) return NAN;
		return v[i] / 10.0f;
	}
};
