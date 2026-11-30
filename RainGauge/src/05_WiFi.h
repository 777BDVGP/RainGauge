#pragma once

// =============================================================================
// 05_WiFi.h — WiFi join (saved config / known networks) + setup hotspot
// =============================================================================
// SetupWiFi() (called once from setup()):
//
//   1. Nothing saved and no built-in networks (public firmware, new gauge)
//      -> setup hotspot "RainGauge-Setup" (open, http://192.168.4.1/, no
//      time limit).  A phone shows the setup page by itself (captive DNS).
//   2. /WiFiConfig.json holds a LIST of networks (max 8, newest first):
//      scan, try the saved ones in range (strongest first), then the rest.
//   3. Private firmware only: scan for the KNOWN_NETS from wifi_secrets.h,
//      join the strongest on its fixed IP and ADD it to /WiFiConfig.json.
//   4. Steps 2-3 are tried WIFI_ROUNDS times; if nothing joins, the setup
//      hotspot opens for 5 minutes (maybe the WiFi password changed), then
//      the gauge reboots and tries again.
//
// BUTTON: hold the S2 Mini "0" button (GPIO 0) while the gauge runs (LED solid)
// and let go at the level wanted:
//   LED blinks slowly (10 s)   -> restart into the setup hotspot for 5 minutes.
//     Saved networks are kept; the network entered there is tried FIRST from
//     then on.  Cancel / timeout = normal start.
//   LED flickers fast (30 s)   -> FACTORY RESET: the file system is formatted at
//     the next start (settings, calibration, NTFY, WiFi, logs, history).
//   LED off (60 s)             -> cancelled: letting go does nothing.
// (The button is only read in loop(), not while the gauge is still joining.)
//
// The setup hotspot ADDS the network it is given (same SSID = replaced).
// SETTINGS "WiFi Networks" lists the saved networks (never the passwords),
// with DELETE and ADD.  Besides the button, the hotspot only opens when no
// saved network can be reached.
//
// The setup hotspot always ends in a reboot (save, cancel or timeout).  It
// uses DNSServer (which has its own small UDP task) — only while setting up,
// never in normal operation.
// =============================================================================

// Filled in by SetupWiFi() — shown on the ABOUT page.
	inline String WiFiSource = "";   // "saved" or "known network"
