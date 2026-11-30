// Host test for the simulation on / off switch in the mode bar:
//   node tests/simswitch_test.js
const fs = require('fs'), vm = require('vm'), assert = require('assert');
const read = f => fs.readFileSync(__dirname + '/../src/' + f, 'utf8').replace(/\r\n/g, '\n');
const web = read('04_WebPages.h'), pages = read('04_WebPages.cpp');
const js = web.match(/webSocketScript\[\][^=]*= R"=====\(([\s\S]*?)\)====="/)[1];

function flip(checked, answer, state) {
	const sent = [], asked = [], told = [];
	const ctx = { window: {}, confirm: m => (asked.push(m), answer), alert: m => told.push(m) };
	vm.runInNewContext(js, ctx);
	ctx.Socket = state === undefined ? undefined : { readyState: state, send: m => sent.push(m) };
	const box = { checked };
	ctx.SimSwitch(box);
	return { sent, asked, told, box };
}
let r = flip(true, true, 1);                       // on, confirmed
assert.deepStrictEqual(r.sent, ['{"150":"true"}']); assert.strictEqual(r.asked.length, 1);
assert(/NOT recorded/.test(r.asked[0]));
r = flip(true, false, 1);                          // on, cancelled
assert.deepStrictEqual(r.sent, []); assert.strictEqual(r.box.checked, false);
r = flip(false, false, 1);                         // off needs no question
assert.deepStrictEqual(r.sent, ['{"150":"false"}']); assert.strictEqual(r.asked.length, 0);
for (const state of [undefined, 0, 3]) {           // not connected: switch jumps back
	r = flip(false, true, state);
	assert.deepStrictEqual(r.sent, []); assert.strictEqual(r.box.checked, true); assert.strictEqual(r.told.length, 1);
}

// the bar: shows the mode; no switch; red one links to the switch
const bar = pages.slice(pages.indexOf('// Mode bar'), pages.indexOf('SetMess = 0;', pages.indexOf('// Mode bar')));
assert(/SIMULATION MODE/.test(bar) && /NORMAL/.test(bar));
assert(!/SimSwitch|<input/.test(bar), 'no switch in the bar');
assert(bar.includes("href='/settings#sim'") && /SWITCH OFF/.test(bar));
assert(bar.indexOf('SWITCH OFF') < bar.indexOf('NORMAL'), 'shortcut belongs to the simulation bar');
// the switch: on SETTINGS, above the table, kept out of the UPDATE button
const set = read('12_Settings.cpp');
const at = set.indexOf("id='sim'");
assert(at > 0 && at < set.indexOf('appendHtmlBuf(PageBuf', at - 600), 'switch before the settings table');
const block = set.slice(at, set.indexOf('appendHtmlBuf(PageBuf', at));
assert(/class='sw noupd'/.test(block) && /onchange='SimSwitch\(this\)'/.test(block));
assert(block.includes('SimActive ? " checked" : ""'));
assert(web.includes('.sw input:checked+i'));
assert(web.includes("/wss.js?v=\" WEBV_WSS"));   // ?v= = hash of the script (tools/gzip_web.py)
assert(read('18_Simulation.h').includes('#define ID_SIM             150'));
// Home Assistant switch: applies at once, no question, jumps back when offline
for (const on of [true, false]) {
	const sent = [], ctx = { window: {}, alert() {} };
	vm.runInNewContext(js, ctx);
	ctx.Socket = { readyState: 1, send: m => sent.push(m) };
	ctx.HaSwitch({ checked: on });
	assert.deepStrictEqual(sent, [on ? '{"HA":"on"}' : '{"HA":"off"}']);
	const told = [], off = { window: {}, alert: m => told.push(m) };
	vm.runInNewContext(js, off);
	const box = { checked: on };
	off.HaSwitch(box);
	assert.strictEqual(box.checked, !on); assert.strictEqual(told.length, 1);
}
const ha = set.indexOf("id='ha'");
assert(ha > at && ha < set.indexOf('appendHtmlBuf(PageBuf', at), 'HA switch under the simulation switch');
const haBlock = set.slice(ha, set.indexOf('appendHtmlBuf(PageBuf', ha));
assert(/class='sw noupd'/.test(haBlock) && /onchange='HaSwitch\(this\)'/.test(haBlock));
assert(haBlock.includes('Params->EnableHA ? " checked" : ""'));
assert(!set.includes('SET_HA_ENABLE'), 'no checkbox row left');
// Log General Events switch: same behaviour, no checkbox row left
for (const on of [true, false]) {
	const sent = [], ctx = { window: {}, alert() {} };
	vm.runInNewContext(js, ctx);
	ctx.Socket = { readyState: 1, send: m => sent.push(m) };
	ctx.LogSwitch({ checked: on });
	assert.deepStrictEqual(sent, [on ? '{"LOG":"on"}' : '{"LOG":"off"}']);
	const told = [], off = { window: {}, alert: m => told.push(m) };
	vm.runInNewContext(js, off);
	const box = { checked: on };
	off.LogSwitch(box);
	assert.strictEqual(box.checked, !on); assert.strictEqual(told.length, 1);
}
const lg = set.indexOf("id='log'");
assert(lg > ha && lg < set.indexOf('appendHtmlBuf(PageBuf', at), 'log switch under the HA switch');
const lgBlock = set.slice(lg, set.indexOf('appendHtmlBuf(PageBuf', lg));
assert(/class='sw noupd'/.test(lgBlock) && /onchange='LogSwitch\(this\)'/.test(lgBlock));
assert(lgBlock.includes('Params->LogGeneralEvents ? " checked" : ""'));
assert(read('12_Settings.h').includes('#define PAGE_VAR_SETTINGS_BASE  1 '), 'no checkbox row left');
assert(pages.includes('kv.key() == "LOG"'));
console.log('all tests passed');
