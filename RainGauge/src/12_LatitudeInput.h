#pragma once

// =============================================================================
// 12_LatitudeInput.h — paste a Google Maps location into SETTINGS "Latitude"
// =============================================================================
// "-26.088180932194962, 28.218592677871083" becomes -26.09: only the latitude
// is used, to 2 decimals.  The box is made a text box (a number box refuses the
// comma).  Anything unreadable or outside -60..60 puts the old value back.
// SETHELP_BASE = ID_SETTINGS and 11 = SET_LATITUDE.
// Host test:  node tests/latitude_test.js
// =============================================================================

static const char latitudeInputScript[] PROGMEM = R"=====(<script>
(function(){
var box=document.getElementById(String(SETHELP_BASE+11));
if(!box)return;
box.type='text';
var good=box.value;
function parse(s){
	s=String(s).replace(/−/g,'-').replace(/[()]/g,'').trim();
	if(/^-?\d+,\d+$/.test(s))s=s.replace(',','.');
	var m=s.match(/^(-?\d+(?:\.\d+)?)(?:(?:\s*[,;]\s*|\s+)-?\d+(?:\.\d+)?)?$/);
	if(!m||Math.abs(Number(m[1]))>60)return null;
	return Number(m[1]).toFixed(2);
}
box.addEventListener('paste',function(e){
	var v=parse((e.clipboardData||window.clipboardData).getData('text'));
	if(v===null)return;
	e.preventDefault();
	box.value=good=v;
});
box.addEventListener('focus',function(){good=box.value;});
box.addEventListener('change',function(){
	var v=parse(box.value);
	if(v===null){box.value=good;alert('Latitude not understood.\nPaste the location from Google Maps, or type a number from -60 to 60.');return;}
	box.value=good=v;
});
})();
</script>)=====";
