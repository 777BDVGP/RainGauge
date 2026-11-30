// =============================================================================
// 10_Reports.cpp — Reports Page
// =============================================================================
// Rainfall summaries built from /RainfallLog.txt (newest first), as on the
// old firmware's "Rain History" (per month) and "Rain Detail" (per hour)
// pages, plus a per-day table.  The General Log is on the FILES page.
// =============================================================================

#include <Arduino.h>
#include "all_includes.h"

// =============================================================================
// Rainfall summaries
// =============================================================================
// One forward pass over the log.  Records are "YYYYMMDDHH" + mm; the file is
// chronological, so consecutive records with the same key prefix are summed
// into one bucket and the last N buckets are kept in a ring.

#define RPT_MONTHS   36    // months shown
#define RPT_DAYS     62    // days with rain, THIS and the PREVIOUS calendar month only (max 62)
#define RPT_HOURS    48    // hours with rain, TODAY and YESTERDAY only (max 48)

struct RptBucket { char key[11]; float mm; };

struct RptRing {
	RptBucket* b;
	int        size;
	int        count = 0;     // buckets ever started
	RptRing(RptBucket* buf, int n) : b(buf), size(n) {}
	// Add mm under key (first keyLen chars); new key -> new bucket.
	void add(const String& rec, int keyLen, float mm){
		RptBucket* cur = count ? &b[(count - 1) % size] : nullptr;
		if (!cur || strncmp(cur->key, rec.c_str(), keyLen) != 0){
			cur = &b[count % size];
			memcpy(cur->key, rec.c_str(), keyLen);
			cur->key[keyLen] = '\0';
			cur->mm = 0;
			count++;
		}
		cur->mm += mm;
	}
	int shown() const { return count < size ? count : size; }
	const RptBucket& newest(int k) const { return b[(count - 1 - k) % size]; }   // k = 0 is newest
};

static const char* MONTH_NAME[] = {"January","February","March","April","May","June",
                                   "July","August","September","October","November","December"};

static void tableStart(const char* id, const char* title, const char* col1){
	appendHtmlStr("<div style='padding:10px 8px 0'><b style='font-size:13px;color:#0f172a'>");
	appendHtmlStr(title);
	appendHtmlStr("</b></div><table id='");   // id: read by 10_Graphs.h
	appendHtmlStr(id);
	appendHtmlStr("' class='compact'><tr class='hd'><th>");
	appendHtmlStr(col1);
	appendHtmlStr("</th><th style='white-space:nowrap'>Rainfall</th></tr>");
}

static void tableRow(const char* label, float mm){
	char buf[160];
	snprintf(buf, sizeof(buf), "<tr><td>%s</td><td>%.1f mm</td></tr>", label, mm);
	appendHtmlStr(buf);
}

static void tableEnd(int rows, const char* empty = "(no rain logged)"){
	if (rows == 0){
		appendHtmlStr("<tr><td colspan='2' style='text-align:center'>");
		appendHtmlStr(empty);
		appendHtmlStr("</td></tr>");
	}
	appendHtmlStr("</table>");
}

static void appendRainfallTables(){
	static RptBucket monthBuf[RPT_MONTHS], dayBuf[RPT_DAYS], hourBuf[RPT_HOURS];
	RptRing months(monthBuf, RPT_MONTHS), days(dayBuf, RPT_DAYS), hours(hourBuf, RPT_HOURS);
	float total = 0;

	// Per-hour table: only today and yesterday (local time).  Older hours stay
	// in the file and in the day / month tables.  No clock -> no hour rows.
	// Per-day table: only this calendar month and the previous one.
	char todayKey[9] = "", yestKey[9] = "", monKey[7] = "", prevMonKey[7] = "";
	if (RainTimeValid()){
		time_t now = time(nullptr);
		tm t = *localtime(&now);
		strftime(todayKey, sizeof(todayKey), "%Y%m%d", &t);
		strftime(monKey,   sizeof(monKey),   "%Y%m",   &t);
		tm pm = t;  pm.tm_mday = 1;  pm.tm_hour = 12;  pm.tm_mon -= 1;  pm.tm_isdst = -1;
		mktime(&pm);                                           // January -> December last year
		strftime(prevMonKey, sizeof(prevMonKey), "%Y%m", &pm);
		t.tm_mday -= 1;  t.tm_hour = 12;  t.tm_isdst = -1;   // noon: safe across DST changes
		mktime(&t);
		strftime(yestKey, sizeof(yestKey), "%Y%m%d", &t);
	}

	File lf = SPIFFS.open(RainLogFile(), "r");
	if (lf){
		while (lf.available()){
			String s = lf.readStringUntil('\n');
			if (s.length() < 11) continue;
			float mm = s.substring(10).toFloat();
			months.add(s, 6,  mm);
			if (monKey[0] && (s.startsWith(monKey) || s.startsWith(prevMonKey))) days.add(s, 8, mm);
			if (todayKey[0] && (s.startsWith(todayKey) || s.startsWith(yestKey))) hours.add(s, 10, mm);
			total += mm;
		}
		lf.close();
	}

	char label[48];

	tableStart("rm", "Rainfall per Month", "Month");
	for (int k = 0; k < months.shown(); k++){
		const RptBucket& m = months.newest(k);
		int mon = atoi(String(m.key).substring(4, 6).c_str());
		snprintf(label, sizeof(label), "%s %.4s", (mon >= 1 && mon <= 12) ? MONTH_NAME[mon - 1] : "?", m.key);   // "November 2026"
		tableRow(label, m.mm);
	}
	tableEnd(months.shown());
	appendHtmlStr("<div id='g_rm'></div>");   // graph (10_Graphs.h)

	tableStart("rd", "Rainfall per Day (this and last month)", "Date");
	for (int k = 0; k < days.shown(); k++){
		const RptBucket& d = days.newest(k);
		int mon = atoi(String(d.key).substring(4, 6).c_str());
		snprintf(label, sizeof(label), "%d %s %.4s", atoi(String(d.key).substring(6, 8).c_str()),
		         (mon >= 1 && mon <= 12) ? MONTH_NAME[mon - 1] : "?", d.key);                           // "20 November 2026"
		tableRow(label, d.mm);
	}
	tableEnd(days.shown(), monKey[0] ? "(no rain this or last month)" : "(clock not set)");
	appendHtmlStr("<div id='g_rd'></div>");

	tableStart("rh", "Rainfall per Hour (today and yesterday)", "Date - Hour");
	for (int k = 0; k < hours.shown(); k++){
		const RptBucket& h = hours.newest(k);
		int mon = atoi(String(h.key).substring(4, 6).c_str());
		snprintf(label, sizeof(label), "%d %.3s %.4s - %.2sh00", atoi(String(h.key).substring(6, 8).c_str()),
		         (mon >= 1 && mon <= 12) ? MONTH_NAME[mon - 1] : "?", h.key, h.key + 8);              // "20 Nov 2026 - 14h00"
		tableRow(label, h.mm);
	}
	tableEnd(hours.shown(), todayKey[0] ? "(no rain today or yesterday)" : "(clock not set)");

	snprintf(label, sizeof(label), "%.1f mm", total);
	appendHtmlStr("<p style='color:#475569;font-size:11px;padding:4px 8px'>Total in ");
	appendHtmlStr(RainLogFile() + 1);   // file name without the leading '/'
	appendHtmlStr(": ");
	appendHtmlStr(label);
	appendHtmlStr(" &mdash; months older than the last 36 are in the file (FILES page).</p>");
}

// -----------------------------------------------------------------------------
// Report pages - one per main tab (one REPORTS page until 1.11.0)
//   /rain          RAIN         rainfall per month / day / hour
//   /temperature   TEMPERATURE  temperature records + history (21_TempHistory.cpp)
//   /waterbalance  WATER BALANCE   last 14 days (20_WaterBalance.cpp)
//   /reports       old link -> /rain  (REPORTS tab opens /rain)
// -----------------------------------------------------------------------------
static bool reportStart(AsyncWebServerRequest *request, int mess, int page){
	if (!beginHtmlStream(request)) return false;
	resetHtmlBuf();
	appendHtmlStr(webHeadPage);
	append_FileAction(mess);
	appendMainPageSel(page);
	appendHtmlStr(webScriptTag);
	return true;
}

void handleRainReport(AsyncWebServerRequest *request){
	if (!reportStart(request, FA_MESS_RAIN, PS_RAIN)) return;
	appendRainfallTables();
	appendTemp24Data();          // hidden: today's date for the rain graphs (21_TempHistory.cpp)
	appendHtmlStr(graphsScriptTag);
	appendHtmlStr(webHTMLEnd);
	sendHtmlPage(request);
}

void handleTempReport(AsyncWebServerRequest *request){
	if (!reportStart(request, FA_MESS_TEMP, PS_TEMP)) return;
	appendTempHistoryTables();   // 21_TempHistory.cpp
	appendTemp24Data();          // hidden: last 24 hours for the graph
	appendHtmlStr(graphsScriptTag);
	appendHtmlStr(webHTMLEnd);
	sendHtmlPage(request);
}

void handleWaterBalReport(AsyncWebServerRequest *request){
	if (IrrigationOff()) { request->redirect("/rain"); return; }   // tab hidden for "No Irrigation"
	if (!reportStart(request, FA_MESS_WB, PS_WATERBAL)) return;
	appendWaterBalanceTable();   // 20_WaterBalance.cpp
	appendHtmlStr(graphsScriptTag);
	appendHtmlStr(webHTMLEnd);
	sendHtmlPage(request);
}

void handleReports(AsyncWebServerRequest *request){
	request->redirect("/rain");   // old bookmarks
}
