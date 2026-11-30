// Host test for src/12_LatitudeInput.h:   node tests/latitude_test.js
const fs = require('fs'), vm = require('vm'), assert = require('assert');
const read = f => fs.readFileSync(__dirname + '/../src/' + f, 'utf8');
const js = read('12_LatitudeInput.h').match(/<script>([\s\S]*?)<\/script>/)[1];

function setup() {
	const on = {}, told = [];
	const box = { type: 'number', value: '-26.09', addEventListener: (n, f) => on[n] = f };
	vm.runInNewContext(js, { SETHELP_BASE: 100, window: {}, alert: m => told.push(m),
		document: { getElementById: i => i === '111' ? box : null } });
	return { box, on, told };
}
const paste = text => {
	const s = setup(); let stopped = false;
	s.on.paste({ clipboardData: { getData: () => text }, preventDefault: () => stopped = true });
	return { ...s, stopped };
};
const typed = text => { const s = setup(); s.on.focus(); s.box.value = text; s.on.change(); return s; };

assert.strictEqual(setup().box.type, 'text');
for (const [text, want] of [
	['-26.088180932194962, 28.218592677871083', '-26.09'],
	['  (-26.088180932194962, 28.218592677871083) ', '-26.09'],
	['51.5072,-0.1276', '51.51'],
	['-33.92 18.42', '-33.92'],
	['−26.5', '-26.50'],
	['-26,09', '-26.09'],
	['40', '40.00'],
]) {
	const p = paste(text);
	assert.strictEqual(p.box.value, want, 'paste ' + text); assert(p.stopped);
	const t = typed(text);
	assert.strictEqual(t.box.value, want, 'typed ' + text); assert.strictEqual(t.told.length, 0);
}
for (const text of ['', 'abc', '75.1, 20.0', '-61', "26 05'17.5\"S"]) {
	const t = typed(text);
	assert.strictEqual(t.box.value, '-26.09', 'kept for ' + text); assert.strictEqual(t.told.length, 1);
	assert(!paste(text).stopped, 'normal paste for ' + text);
}
// Row hidden (other irrigation method): nothing to do, no error.
vm.runInNewContext(js, { SETHELP_BASE: 100, document: { getElementById: () => null } });
// Wired in: row number matches, script follows the help script on SETTINGS.
assert(/#define\s+SET_LATITUDE\s+11\b/.test(read('12_Settings.h')));
const set = read('12_Settings.cpp');
// Both are joined into /sethelp.js (tools/gzip_web.py), help first: it makes the labels the box sits next to.
const gz = fs.readFileSync(__dirname + '/../tools/gzip_web.py', 'utf8');
assert(gz.indexOf('"latitudeInputScript"') > gz.indexOf('"settingsHelpScript"'));
assert(set.includes("/sethelp.js?v=\" WEBV_SETHELP"));
console.log('all tests passed, script ' + js.length + ' bytes');
