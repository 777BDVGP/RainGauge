#pragma once

// =============================================================================
// 03_FilesHelp.h — the "?" help behind each file name on FILES
// =============================================================================
// fileHelp(name) gives the HTML put after the name in the file list: a "?"
// button and a hidden explanation.  A tap shows / hides it.  Keys are the file
// names without "/".  /WiFiConfig.json is never listed, so it has no text.
// Host test:  node tests/fileshelp_test.js
// =============================================================================

static const char filesHelpScript[] PROGMEM = R"=====(<script>
var FILEHELP={
'AllParams.json':'Your SETTINGS and the calibration.\nDelete: after a restart the settings can return to the factory values. Download a copy before changing anything.',
'About.json':'Notes which firmware build is installed.\nDelete: harmless, it is made again after a restart.',
'FormatComplete.txt':'Marks that the file system is ready.\nWARNING: if you delete it, ALL files (settings, calibration, history) are erased at the next restart.',
'GeneralLog.txt':'The General Log: restarts, changes and faults with date and time. Only the newest lines are kept.\nDelete: clears the log.',
'NTFY.json':'Your NTFY phone message settings.\nDelete: the message settings are lost after a restart.',
'RainfallLog.txt':'All measured rain, used for REPORTS and totals.\nDownload it for a backup.\nDelete: the rain history is lost.',
'WaterBalance.txt':'One line per finished day: temperatures, evaporation, rain, irrigation and soil water used. Shown on REPORTS.\nDelete: this history is lost.',
'WaterBalance.json':'How dry the soil is now, and the figures collected today.\nDelete: the water balance starts again.',
'TempHistory.txt':'Lowest and highest temperature of each day, for REPORTS.\nDelete: this history is lost.',
'TempHistory.json':'Today lowest and highest temperature, and the all-time records.\nDelete: the records start again.',
'Temp24h.bin':'Temperatures of the last 24 hours, for the graph. Not readable text.\nDelete: the graph starts empty.',
'Simulation.json':'Settings of the SIMULATION page.\nDelete: they return to the standard values after a restart.',
'SimRainfallLog.txt':'Made-up rain from Simulation Mode. Not real data.\nSafe to delete when simulation is off.',
'SimWaterBalance.txt':'Made-up daily water balance from Simulation Mode.\nSafe to delete when simulation is off.',
'SimWaterBalance.json':'Soil water state used in Simulation Mode.\nSafe to delete when simulation is off.',
'SimTempHistory.txt':'Made-up daily temperatures from Simulation Mode.\nSafe to delete when simulation is off.',
'SimTempHistory.json':'Temperature records of Simulation Mode.\nSafe to delete when simulation is off.',
'SimTemp24h.bin':'24 hour temperature graph of Simulation Mode.\nSafe to delete when simulation is off.',
'VersionHistory.txt':'Every firmware version and what changed in it.\nDelete: harmless, it is written again after the next update.',
'WiFiRemoved.txt':'Built-in WiFi networks you deleted on SETTINGS, so they are not added again.\nDelete: those networks come back after a restart.',
'WiFiDefault.json':'Old file with the last used WiFi network, from earlier firmware.',
'temp.txt':'A working file used while a log is shortened.\nSafe to delete.'
};
function fileHelp(n){
	var t=Object.prototype.hasOwnProperty.call(FILEHELP,n)?FILEHELP[n]:'Not a file made by the gauge, for example one you uploaded.';
	return '<button type="button" title="Help" onclick="var d=this.nextSibling;d.style.display=d.style.display===\'none\'?\'block\':\'none\'" '
		+'style="margin-left:6px;width:18px;height:18px;padding:0;border:1px solid currentColor;border-radius:50%;background:none;color:inherit;font-size:11px;line-height:1;cursor:pointer">?</button>'
		+'<div style="display:none;font-family:sans-serif;font-size:11px;opacity:.8;padding:3px 0;white-space:pre-line;word-break:normal">'+t+'</div>';
}
</script>)=====";
