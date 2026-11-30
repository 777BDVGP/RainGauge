#pragma once

// =============================================================================
// 12_SettingsHelp.h — the "?" help next to each row on SETTINGS
// =============================================================================
// Key = the SET_ row number in 12_Settings.h ("sim" / "ha" / "log" = switches).
// A tap on "?" shows / hides the text (works on phones, unlike a hover tip).
// Keep each text short.  SETHELP_BASE = ID_SETTINGS, written by handleSettings.
// Host test:  node tests/settingshelp_test.js
// =============================================================================

static const char settingsHelpScript[] PROGMEM = R"=====(<script>
(function(){
var H={
0:'The title shown at the top of every page.',
log:'On: events (restarts, changes, faults) are written to the General Log.',
3:'Restarts the gauge every day at this time. Tick the box to switch it on.',
4:'Inside width of the funnel inlet. Sets how many mm of rain one tip is.',
5:'Water that tips the bucket once. CALIBRATION sets it; change it only if you know the value.',
6:'The sensor must be steady this long to count a tip. Raise it if one tip counts twice.',
7:'Amount of water you pour through the funnel during CALIBRATION.',
8:'No watering if at least this much rain fell in the period below.',
9:'How far back the rain above is added up.',
10:'How the gauge decides whether to water. No Irrigation hides the irrigation parts.',
11:'How far north or south of the equator your garden is. Used to work out evaporation.\n\nWhere to get it (Google Maps):\n- Computer: right-click your house, then click the numbers at the top to copy them.\n- Phone: press and hold on your house to drop a pin; the numbers show in the search box or pin details.\n\nPaste the whole location here, e.g. -26.088180932194962, 28.218592677871083\nIt changes to -26.09 (only the first number is used). Then press UPDATE.\n\nTyping it: South of the equator has a minus sign, North has none. Allowed: -60 to 60.',
12:'How thirsty your garden is compared with well-watered short grass in the same weather.\nA higher number means the soil dries faster, so watering is asked for sooner.\n\nPick the one closest to your garden:\n- Succulents, drought-hardy plants: 0.3\n- Flower and shrub beds: 0.6 (0.5 to 0.7)\n- Lawn: 0.8\n- Vegetables in full growth: 1.0\n\nMixed garden: use the thirstiest part you want to keep green.\nSoil often too dry: raise it by 0.05 or 0.1. Too wet: lower it.\nAllowed: 0.2 to 1.3. Then press UPDATE.',
13:'The type of soil in your garden. It sets how much water the soil can hold for the plants.\n\nWet a handful and squeeze it:\n- Sand: gritty, falls apart. Holds 80 mm of water per metre depth. Dries fast.\n- Loam: holds together, crumbles easily. 150 mm per metre. Choose this if unsure.\n- Clay: sticky, rolls into a long worm. 200 mm per metre. Dries slowly.\n\nThen press UPDATE.',
14:'How deep most of the roots grow, in millimetres. Deeper roots reach more water, so watering is needed less often.\n\nTypical values:\n- Lawn: 150 to 250\n- Flower beds: 300\n- Vegetables: 300 to 500\n- Shrubs: 500 or more\n\nTo check, dig a small hole and see where most roots stop.\nWater the soil holds = soil type x depth. Example: loam, 300 mm = 45 mm.\nAllowed: 50 to 1000. Then press UPDATE.',
15:'How dry the soil may get before the gauge says to water.\n\nExample: the soil holds 45 mm and this is 50. Watering is asked for once 22.5 mm has been used.\n\n- Lower (30 to 40): water more often, soil stays moister. For vegetables and new plants.\n- 50: a good start for most gardens.\n- Higher (60 to 70): water less often. For tough, established plants.\n\nAllowed: 10 to 90. Then press UPDATE.',
16:'Light rain only wets the surface and dries off before it reaches the roots. A day with less rain than this is not counted at all.\nA day with this much or more is counted in full.\n\nExample: set to 2. A day with 1.5 mm counts as 0. A day with 6 mm counts as 6.\n\nStart with 2. Raise it for thick mulch or dense plants.\nAllowed: 0 to 20. Then press UPDATE.',
17:'How much water one full watering puts on the garden, in mm. When the gauge says to water, it adds this amount back to the soil.\n\nCup test:\n1. Place a few straight-sided cups around the area.\n2. Run one normal watering.\n3. Measure the water depth in each cup in mm.\n4. Enter the average.\n\nAbout 10 minutes of spray heads gives 6 to 7 mm. Drip lines differ.\nTest again if you change the watering time.\nAllowed: 1 to 50. Then press UPDATE.',
18:'When your controller waters. The answer for today is fixed at this time.',
19:'How often the gauge checks the IR beam sensor for a fault. 0 = never.',
20:'The name of your irrigation controller, used on the pages.',
21:'Shows memory and task details on ABOUT, for fault finding.',
22:'Also shows the temperature from the inside sensor.',
23:'Your local time zone. Reports are kept in local time.',
24:'Shows how to upload firmware from a PC, on ABOUT.',
25:'Unit shown on the pages. Data is always stored in Celsius.',
ha:'Lets Home Assistant read this gauge over your home WiFi. No cloud or MQTT broker needed.\n\nHow it works: Home Assistant asks the gauge for its readings (every 60 seconds) and keeps the history itself.\nIt gets: outside and inside temperature, rain today, rain this month, and Irrigate Today (on / off).\n\nSet up:\n1. Switch this ON. The green bar shows HA enabled.\n2. Give the gauge a fixed IP address (in your router).\n3. Test in a browser: http://GAUGE-IP/api/sensors\n4. In Home Assistant, add a rest: sensor with that address to configuration.yaml.\n5. Check the configuration and restart Home Assistant.\nCopy-and-paste settings are in the guide HOME_ASSISTANT.md.\n\nOFF: /api/sensors and /api/weather stop answering. The irrigation controller link still works.\nIn Simulation Mode the readings are sent as unknown.',
sim:'Made-up rain and temperatures for testing. Real readings are not recorded while on.'
};
Object.keys(H).forEach(function(k){
	var label=document.getElementById('L'+(isNaN(k)?k:SETHELP_BASE+Number(k)));
	if(!label)return;
	var b=document.createElement('button'),d=document.createElement('div');
	b.type='button';b.textContent='?';b.title='Help';
	b.style.cssText='margin-left:6px;width:18px;height:18px;padding:0;border:1px solid currentColor;border-radius:50%;background:none;color:inherit;font-size:11px;line-height:1;cursor:pointer';
	d.textContent=H[k];
	d.style.cssText='font-size:11px;font-weight:normal;letter-spacing:normal;opacity:.8;padding:3px 0;white-space:pre-line';
	d.style.display='none';
	b.onclick=function(){d.style.display=d.style.display==='none'?'block':'none';};
	label.parentNode.appendChild(b);label.parentNode.appendChild(d);
});
})();
</script>)=====";
