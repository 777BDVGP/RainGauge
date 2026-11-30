// =============================================================================
// 24_VersionHistory.cpp — /VersionHistory.txt on the FILES page (1.12.2)
// =============================================================================
// The history of every firmware version and what it brought, newest first.
// The text lives in the firmware (below); SetupVersionHistory() writes it to
// SPIFFS at start when the file is missing or was written by another version,
// so after every update FILES -> VersionHistory.txt shows the current list.
// Deleting the file on FILES is harmless: it is written again at the next start.
//
// MAINTAIN: with every FW_VERSION bump, add a new block at the TOP of
// VERSION_HISTORY (version, date, one line per change, plain words).
// =============================================================================

#include <Arduino.h>
#include "all_includes.h"

static const char* VH_FILE = "/VersionHistory.txt";

static const char VERSION_HISTORY[] PROGMEM = R"TXT(
1.13.0  (30 Nov 2026)  - new features from a contributor
- REPORTS: graphs under the tables - rain per day and per month, outside
  temperature for the last 24 hours and per day, water in / out and soil
  water used.
- Theme drop-down on every page: Light, Dark, Auto and 8 colour themes.
  Each phone or PC remembers its own choice.
- Home Assistant: /api/sensors and /api/weather give temperatures and rain
  as JSON (home network, or logged in). Off until you switch it on, on
  SETTINGS.
- SETTINGS: "?" help beside every setting; Simulation, Home Assistant and
  Log General Events are on / off switches that work at once.
- FILES: "?" behind each file says what it is and what deleting it does.
- Latitude accepts a location pasted from Google Maps.
- Green NORMAL / red SIMULATION MODE bar on every page.
- Button 0 on the S2 Mini: let go after 10 s = WiFi setup hotspot,
  after 30-60 s = factory reset (everything erased), 60 s+ = cancelled.
- ABOUT: GO BACK button returns to the version installed before this one.

1.12.3  (29 Nov 2026)
- Weak WiFi signal (below -75 dBm for 3 minutes): the gauge looks for a
  stronger access point of the same network and moves to it.
- A restart that lands on a weak access point now does a full scan for the
  strongest one (before, a restart always went back to the same one).

1.12.2  (29 Nov 2026)
- WATER BALANCE and TEMPERATURE tables show the date as "28 Nov" instead of
  "11-28", and the month as "Nov 2026" instead of "2026-11".
- A built-in WiFi network deleted on SETTINGS -> WiFi Networks stays deleted.
  Before, it came back at every restart and after every firmware update.
  ADD NETWORK with the same name brings it back.
- New file VersionHistory.txt on the FILES page (this list); a note on ABOUT
  under CHECK FOR UPDATE.

1.12.1  (28 Nov 2026)
- ABOUT tidied up: NETWORK, MEMORY, TASKS and PC UPLOAD as blue headings,
  PROJECT as a two-column table, the mDNS name is a link.
- UPLOAD & INSTALL (.bin file) removed: firmware only from GitHub or a PC.
- REBOOT button removed from ABOUT (still on SETTINGS).
- REMOTE ACCESS block names the visitor's address clearly.
- NTFY page gets an "NTFY SETTINGS" heading.

1.12.0  (28 Nov 2026)
- Remote access: visitors from outside the home network see only HOME and
  REPORTS. With a password (set on SETTINGS from the home network) they can
  log in for one day. 5 wrong passwords = 15 minutes locked.
- Faster restart: rejoins the last WiFi access point directly (0.2 s); a
  full scan only after a power cut or when that fails.
- Quicker recovery: gateway check every 15 s, restart after 1 minute
  without an answer; restart when pages are refused for low memory for 30 s.

1.11.0  (28 Nov 2026)
- New menu HOME | REPORTS | OTHER.
- REPORTS split into RAIN, TEMPERATURE and WATER BALANCE pages.
- OTHER holds SETTINGS, FILES, NTFY and ABOUT.
- WATER BALANCE is hidden with the "No Irrigation" method.

1.10.7  (28 Nov 2026)
- NTFY page: the IR SENSOR TEST table wraps properly on a phone.

1.10.6  (27 Nov 2026)
- Clearer HOME irrigation help (controller watering time, 50% of the tank).

1.10.5  (27 Nov 2026)
- HOME: "Show help (how the irrigation answer works)" tick box with a worked
  example, using the numbers from SETTINGS (Water Balance only).

1.10.4  (25 Nov 2026)
- Choice of Celsius or Fahrenheit for display.
- NTFY alerts for high and low outside temperature.
- NTFY help box for setting up the phone app.

1.10.3  (24 Nov 2026)
- SETTINGS -> WiFi Networks: "Networks in range" drop-down + SCAN AGAIN.
- All built-in networks saved in the list, so they survive a GitHub update.

1.10.2  (24 Nov 2026)
- HOME: Rain Today / This Month in whole mm.
- CALIBRATION: bucket position, CALIBRATING banner with run time and
  auto-stop countdown, progress bar; leaving the page stops a calibration.
- SETTINGS: "Show PC Upload (OTA) on ABOUT" (default off).
- REPORTS: per hour = today + yesterday, per day = this + last month.

1.10.1  (23 Nov 2026)
- WiFi joins the strongest access point of a network with several access
  points (mesh); every join is written in the General Log.

1.10.0  (22 Nov 2026)
- SETTINGS: Time Zone (26 zones with daylight-saving rules).

1.9.1 / 1.9.2  (21 Nov 2026)
- A fixed-IP network without a gateway learns it from the router at the
  first join.
- WiFi Networks list layout fixed.

1.9.0  (21 Nov 2026)
- SETTINGS -> WiFi Networks: list of up to 8 networks with DELETE and
  ADD NETWORK; the strongest one in range is tried first.
- WIFI SETUP button on ABOUT removed (the hotspot still opens by itself).

1.8.0 - 1.8.2  (21 Nov 2026)
- WiFi setup hotspot "RainGauge-Setup" with a phone setup page.
- ABOUT FIRMWARE UPDATE: CHECK FOR UPDATE / INSTALL FROM GITHUB.
- Public version on GitHub.
- CALIBRATION and NTFY page text overlap fixed.

1.2.0 - 1.7.2  (21 Nov 2026)
- SETTINGS: Irrigation Controller Name; Irrigation Answer Method with
  Water Balance, Simple Rule or No Irrigation (plain rain meter).
- SETTINGS: "Show Memory & Tasks on ABOUT", "Show Inside Temperature".
- REPORTS: dates written out ("21 November 2026"); RESET TEMPERATURE RECORDS.
- SIMULATION: buttons greyed out while simulation is off.
- NTFY: Alert Level, IR SENSOR TEST block, setup instructions.

1.1.0  (21 Nov 2026)
- SETTINGS: START FRESH (clears rain, water balance, temperature history and
  the General Log; keeps settings and calibration).

1.0.0  (20 Nov 2026)
- Firmware version, IP and MAC on ABOUT.
- HOME: live bucket position (BROKEN / OPEN).

Before 1.0.0  (1 Oct 2026)
- Tipping-bucket rain gauge with IR beam pickup, outside and inside
  temperature, rain reports, daily soil water balance, irrigation answer
  for an irrigation controller (/api/irrigate), IR self-test with NTFY alert,
  web pages over WiFi, PC upload (OTA).
)TXT";

// Called once from setup() after the file system is up.
void SetupVersionHistory(){
	String head = "RAIN GAUGE - VERSION HISTORY   (installed: " FW_VERSION ")";
	size_t want = head.length() + 1 + strlen_P(VERSION_HISTORY);
	File fr = SPIFFS.open(VH_FILE, "r");
	if (fr){
		size_t have = fr.size();
		String first = fr.readStringUntil('\n');
		fr.close();
		first.trim();
		if (first == head && have == want) return; // already this exact list
	}
	File fw = SPIFFS.open(VH_FILE, "w");
	if (!fw) return;
	fw.print(head);
	fw.print("\n");
	fw.print(FPSTR(VERSION_HISTORY));
	fw.close();
}
