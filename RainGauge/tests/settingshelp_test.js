// Host test for src/12_SettingsHelp.h:   node tests/settingshelp_test.js
const fs = require('fs'), vm = require('vm'), assert = require('assert');
const read = f => fs.readFileSync(__dirname + '/../src/' + f, 'utf8');
const js = read('12_SettingsHelp.h').match(/<script>([\s\S]*?)<\/script>/)[1];
const header = read('12_Settings.h');

const rows = [...header.matchAll(/#define\s+(SET_[A-Z0-9_]+)\s+(\d+)/g)];
assert(rows.length >= 26, 'setting rows found');
const base = +read('04_WebPages.h').concat(read('all_includes.h'), read('01_Main.h'), header)
	.match(/#define\s+ID_SETTINGS\s+(\d+)/)?.[1] || 100;

// A page with every labelled row: the reboot checkbox shares the time's label.
const el = tag => ({ tag, children: [], style: {}, textContent: '', type: '', title: '', parentNode: null,
	appendChild(c) { c.parentNode = this; this.children.push(c); return c; }, setAttribute() {} });
const ids = {};
const add = id => { const cell = el('td'), label = el('label'); cell.appendChild(label); ids[id] = label; };
for (const [, name, n] of rows) if (name !== 'SET_REBOOT_EN1' && name !== 'SET_LOG_GENERAL') add('L' + (base + +n));
add('Lsim');
add('Lha');
add('Llog');
const ctx = { SETHELP_BASE: base, document: { getElementById: i => ids[i] || null, createElement: el } };
vm.runInNewContext(js, ctx);

for (const id in ids) {
	const cell = ids[id].parentNode;
	const btn = cell.children.find(c => c.tag === 'button'), box = cell.children.find(c => c.tag === 'div');
	assert(btn && box, 'no help for ' + id);
	assert.strictEqual(btn.type, 'button');
	assert.strictEqual(btn.textContent, '?');
	assert(box.textContent.length > 10 && box.textContent.length <= (id === 'Lha' ? 1000 : [11, 12, 13, 14, 15, 16, 17].some(r => id === 'L' + (base + r)) ? 600 : 160), 'help not short: ' + id);
	assert.strictEqual(box.style.display, 'none');
	btn.onclick(); assert.strictEqual(box.style.display, 'block');
	btn.onclick(); assert.strictEqual(box.style.display, 'none');
}
// Hidden rows (irrigation method) must not break the script.
vm.runInNewContext(js, { SETHELP_BASE: base, document: { getElementById: () => null, createElement: el } });
console.log('all tests passed, script ' + js.length + ' bytes');
