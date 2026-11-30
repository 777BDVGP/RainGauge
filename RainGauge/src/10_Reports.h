#pragma once

// =============================================================================
// 10_Reports.h — SaveGenReport (logs to Serial + appends to /GeneralLog.txt)
// =============================================================================
// Usage: SaveGenReport("message string");
//        SaveGenReport F("PROGMEM string");  — constructor-style with F() macro
// The file append is skipped when the "Log General Events" switch on
// SETTINGS is off (Serial output still happens).
// =============================================================================

struct SaveGenReport {
	SaveGenReport(String msg) {
		DEBUG_PRINTLN("[LOG] " + msg);
		if (Params && !Params->LogGeneralEvents) return;
		File lf = SPIFFS.open(StrGeneralLog, "a");
		if (!lf) return;
		lf.println(DateTime + " - " + msg);
		lf.close();
	}
};
