// Host test for src/21_Temp24hLogic.h:
//   g++ -std=c++17 -Wall -Wextra -Isrc tests/temp24h_test.cpp -o temp24h_test
#include <cstdio>
#include "21_Temp24hLogic.h"

static int fails = 0;
#define CHECK(x) do{ if(!(x)){ printf("FAIL line %d: %s\n", __LINE__, #x); fails++; } }while(0)

int main(){
	const uint32_t T = 1000000UL * T24_STEP_S;          // exactly on a half hour
	Temp24h h;
	CHECK(h.slot == 0); CHECK(std::isnan(h.at(47)));
	CHECK(!h.add(T, NAN)); CHECK(h.slot == 0);          // no sensor: nothing stored
	CHECK(h.add(T, 21.34f)); CHECK(h.at(47) == 21.3f);
	CHECK(!h.add(T + 600, 30.0f)); CHECK(h.at(47) == 21.3f);   // first reading of the half hour kept
	CHECK(h.add(T + 1800, -5.26f)); CHECK(h.at(47) == -5.3f); CHECK(h.at(46) == 21.3f);
	CHECK(h.add(T + 4 * 1800, 10.0f));                  // two half hours without a reading
	CHECK(std::isnan(h.at(46))); CHECK(std::isnan(h.at(45))); CHECK(h.at(44) == -5.3f); CHECK(h.at(43) == 21.3f);
	CHECK(!h.add(T + 2 * 1800, 99.0f)); CHECK(h.at(47) == 10.0f);   // clock a little back: ignored

	Temp24h a = h; a.advance((T + 10 * 1800) / T24_STEP_S);   // view "now": old points move left
	CHECK(std::isnan(a.at(47))); CHECK(a.at(41) == 10.0f); CHECK(h.at(47) == 10.0f);

	CHECK(h.add(T + 100 * 1800, 12.0f));                // more than a day later: only the new point
	CHECK(h.at(47) == 12.0f); for (int i = 0; i < 47; i++) CHECK(std::isnan(h.at(i)));
	CHECK(h.add(T, 15.0f)); CHECK(h.at(47) == 15.0f); CHECK(h.slot == 1000000UL);   // clock far back: restart

	Temp24h full;
	for (int i = 0; i < 60; i++) full.add(T + i * 1800, (float)i);
	CHECK(full.at(0) == 12.0f); CHECK(full.at(47) == 59.0f);
	CHECK(std::isnan(full.at(-1))); CHECK(std::isnan(full.at(48)));
	CHECK(sizeof(Temp24h) == 100);                      // the file is this struct

	// demo day for Simulation Mode: 48 readings, coldest 03:00, warmest 15:00
	Temp24h d; d.add(T - 7200, 99.0f);                  // old content is replaced
	d.demo(T + 600, 15 * 60 + 10, 12.0f, 28.0f);        // "now" is 15:10
	CHECK(d.slot == 1000000UL);
	for (int i = 0; i < 48; i++) CHECK(d.at(i) >= 12.0f && d.at(i) <= 28.0f);
	CHECK(d.at(47) == 28.0f);                           // the 15:00 point
	CHECK(d.at(23) == 12.0f);                           // 24 half hours earlier: 03:00
	CHECK(!d.add(T + 700, 50.0f)); CHECK(d.at(47) == 28.0f);   // a live reading does not overwrite it

	if (fails){ printf("%d failed\n", fails); return 1; }
	printf("all tests passed\n"); return 0;
}
