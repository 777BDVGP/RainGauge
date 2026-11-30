// =============================================================================
// 23_SensorApi.cpp — GET /api/sensors: live readings for Home Assistant
// =============================================================================
// {"temp_outside":21.3,"temp_inside":24.0,"rain_today":2.40,"rain_month":31.00,
//  "irrigate":true,"sim":false,"version":"1.11.0"}
// Always °C and mm, whatever the display unit.  null = unknown: no sensor, rain
// totals not read yet, "No Irrigation", and every reading in simulation mode
// (made-up data must not reach Home Assistant's history).
// Runs in async_tcp — reads only.  See HOME_ASSISTANT.md.
// SETTINGS "Home Assistant" switch off: both addresses here answer 404.
// =============================================================================

#include <Arduino.h>
#include "all_includes.h"

// true = switched off on SETTINGS; the 404 has been sent.
static bool haOff(AsyncWebServerRequest *request){
	if (Params->EnableHA) return false;
	request->send(404, "text/plain", "Home Assistant integration is disabled");
	return true;
}

static void putNum(JsonDocument& doc, const char* key, float v, int decimals, bool ok){
	if (ok && !isnan(v)) doc[key] = serialized(String(v, decimals));
	else                 doc[key] = serialized("null");
}

void handleApiSensors(AsyncWebServerRequest *request){
	if (haOff(request)) return;
	bool real = !SimActive;
	bool rain = real && RainTotalsReady();

	StaticJsonDocument<384> doc;
	putNum(doc, "temp_outside", TempExternal, 1, real);
	putNum(doc, "temp_inside",  TempInternal, 1, real);
	putNum(doc, "rain_today",   RainTodayMm(), 2, rain);
	putNum(doc, "rain_month",   RainMonthMm(), 2, rain);
	// Needs the rain totals too: before them the answer would ignore today's rain.
	if (rain && !IrrigationOff()) doc["irrigate"] = IrrigationDecision().irrigate;
	else                          doc["irrigate"] = serialized("null");
	doc["sim"]     = SimActive;
	doc["version"] = FW_VERSION;

	String json;
	serializeJson(doc, json);
	request->send(200, "application/json", json);
}

// =============================================================================
// GET /api/weather — outside temperature and rain, the values HOME shows
// =============================================================================
// {"temp_c":29.8,"temp_min_c":18.2,"temp_max_c":31.4,"rain_today_mm":0.00,
//  "rain_month_mm":50.00,"rain_last_tip":"2026-11-29 17:42","tips_since_boot":0,
//  "bucket_open":true,"uptime_s":123456,"time":"2026-11-30 11:01"}
// Same null rules as /api/sensors; bucket_open, uptime_s and time stay real in
// simulation mode.  Runs in async_tcp — reads only, no flash access.
// =============================================================================

// "YYYY-MM-DD HH:MM" local time; null when t is 0.
static void putTime(JsonDocument& doc, const char* key, time_t t){
	if (!t){ doc[key] = serialized("null"); return; }
	tm local;
	localtime_r(&t, &local);
	char buf[20];
	strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &local);
	doc[key] = buf;                          // char[] -> copied into the document
}

void handleApiWeather(AsyncWebServerRequest *request){
	if (haOff(request)) return;
	bool real = !SimActive;
	bool rain = real && RainTotalsReady();
	time_t now = RainTimeValid() ? time(nullptr) : 0;

	// Min / max are today's only once a reading has been taken today: just after
	// midnight or a restart they can still hold an earlier day.
	bool today = false;
	if (real && now){
		tm local;
		localtime_r(&now, &local);
		char date[12];
		strftime(date, sizeof(date), "%Y-%m-%d", &local);
		today = TH.dayKey == date;
	}

	StaticJsonDocument<512> doc;
	putNum(doc, "temp_c",        TempExternal,  1, real);
	putNum(doc, "temp_min_c",    TH.out.lo,     1, today);
	putNum(doc, "temp_max_c",    TH.out.hi,     1, today);
	putNum(doc, "rain_today_mm", RainTodayMm(), 2, rain);
	putNum(doc, "rain_month_mm", RainMonthMm(), 2, rain);
	putTime(doc, "rain_last_tip", real ? (time_t)RainLastTipAt : 0);
	if (real) doc["tips_since_boot"] = RainTipsSinceBoot;
	else      doc["tips_since_boot"] = serialized("null");
	doc["bucket_open"] = !InPort[IIDX_IR_PICKUP].Input;   // HIGH = beam broken
	doc["uptime_s"]    = (uint32_t)(esp_timer_get_time() / 1000000LL);   // no 49-day millis() wrap
	putTime(doc, "time", now);

	String json;
	serializeJson(doc, json);
	request->send(200, "application/json", json);
}
