// Host test for src/10_Graphs.h:   node tests/graphs_test.js
const fs = require('fs'), vm = require('vm'), assert = require('assert');
const read = f => fs.readFileSync(__dirname + '/../src/' + f, 'utf8');
const js = read('10_Graphs.h').match(/R"=====\(([\s\S]*?)\)====="/)[1];

const table = rows => ({ rows: rows.map(r => ({ cells: r.map(t => ({ textContent: t })) })) });
function run(els) {
	const ids = ['g_rm', 'g_rd', 'g_to', 'g_t24', 'g_wb'], box = {};
	ids.forEach(i => box[i] = { innerHTML: '' });
	vm.runInNewContext(js, { document: { getElementById: id => box[id] || els[id] || null } });
	last = box;
	return ['g_t24', 'g_to', 'g_rd', 'g_rm'].map(i => box[i].innerHTML).join('');
}
const t24 = a => ({ getAttribute: k => (k in a ? a[k] : null) });
const count = (s, re) => (s.match(re) || []).length;
const cards = h => h.split('<b ').slice(1);
let last;

const vals = Array(48).fill('');
vals[40] = '18.0'; vals[41] = '19.5'; vals[47] = '21.3';
const full = run({
	t24: t24({ 'data-now': '20260310', 'data-m': '630', 'data-u': 'C', 'data-v': vals.join(',') }),
	to: table([['Date', 'Min', 'Max'], ['9 Mar', '12.0', '28.0'], ['8 Mar', '-', '-'], ['7 Mar', '10.5', '25.0']]),
	rd: table([['Date', 'Rainfall'], ['10 March 2026', '2.5 mm'], ['1 March 2026', '4.0 mm'], ['28 February 2026', '9.0 mm']]),
	rm: table([['Month', 'Rainfall'], ['March 2026', '6.5 mm'], ['February 2026', '9.0 mm'], ['April 2025', '30.0 mm'], ['March 2025', '777.0 mm']]),
});
let c = cards(full);
assert.strictEqual(c.length, 5);
// each graph sits in the place under its own table
assert(/per Month/.test(last.g_rm.innerHTML) && cards(last.g_rm.innerHTML).length === 1);
assert(/per Day/.test(last.g_rd.innerHTML) && cards(last.g_rd.innerHTML).length === 2);
assert(/Temperature per Day/.test(last.g_to.innerHTML) && cards(last.g_to.innerHTML).length === 1);
assert(/last 24 hours/.test(last.g_t24.innerHTML) && cards(last.g_t24.innerHTML).length === 1);
// 24 hours: a line for the joined points, a dot for the single one
assert(/last 24 hours/.test(c[0])); assert(/now 21\.3/.test(c[0]));
assert.strictEqual(count(c[0], /<polyline/g), 1);
assert.strictEqual(count(c[0], /<circle/g), 1);
assert(c[0].includes('>10h<'), 'first label from data-m=630');
// per day: highest red, lowest themed, the missing day breaks the lines
assert(/Temperature per Day \(&deg;C\)/.test(c[1]));
assert.strictEqual(count(c[1], /<circle/g), 4);
assert(c[1].includes('#dc2626'));
assert(c[1].indexOf('>7<') >= 0, 'oldest day first');
// rain per day: this month then last month, with the right number of days
assert(/March/.test(c[2])); assert(/total 6\.5/.test(c[2])); assert.strictEqual(count(c[2], /<rect/g), 2);
assert(c[2].includes('>31<'));
assert(/February/.test(c[3])); assert(/total 9\.0/.test(c[3])); assert.strictEqual(count(c[3], /<rect/g), 1);
assert(c[3].includes('>26<') && !c[3].includes('>31<'));
// 12 months ending now: April 2025 in, March 2025 out
assert(/per Month/.test(c[4])); assert.strictEqual(count(c[4], /<rect/g), 3);
assert(!c[4].includes('777'));
assert(c[4].indexOf('>Apr<') < c[4].indexOf('>Mar<'));
assert(!/NaN|undefined|Infinity/.test(full));
assert(full.includes("style='color:#0284c7'"), 'themes recolour the graphs');

// January: last month is December of the year before
const jan = run({ t24: t24({ 'data-now': '20260105', 'data-m': '0', 'data-u': 'F', 'data-v': Array(48).fill('').join(',') }),
	to: table([['Date', 'Min', 'Max'], ['(no finished days yet)']]),
	rd: table([['Date', 'Rainfall'], ['31 December 2025', '1.0 mm']]), rm: table([['Month', 'Rainfall']]) });
c = cards(jan);
assert(/&deg;F/.test(c[0])); assert(/no readings yet/.test(c[0])); assert(/no finished days yet/.test(c[1]));
assert(/January/.test(c[2])); assert(/December/.test(c[3])); assert.strictEqual(count(c[3], /<rect/g), 1);
assert(!/NaN|undefined|Infinity/.test(jan));

// negative and flat temperatures stay inside the frame
const cold = run({ t24: t24({ 'data-now': '20260105', 'data-m': '0', 'data-u': 'C', 'data-v': Array(48).fill('-7.0').join(',') }) });
for (const m of cold.matchAll(/points='([^']*)'/g))
	for (const p of m[1].split(' ')) { const y = +p.split(',')[1]; assert(y >= 0 && y <= 170, 'y ' + y); }
assert(!/NaN|Infinity/.test(cold));

// no clock: no 24 h or day graphs, months end at the newest logged one
const noclock = run({ t24: t24({}), rm: table([['Month', 'Rainfall'], ['June 2025', '5.0 mm']]) });
c = cards(noclock);
assert.strictEqual(c.length, 1); assert(c[0].includes('>Jun<')); assert.strictEqual(count(c[0], /<rect/g), 1);
assert.strictEqual(run({}), '');

// water balance: in / out per day, and soil water used against the trigger
const wbTable = (rows, raw) => Object.assign(table([['Date', 'Min/Max C', 'ET0', 'Rain', 'Irr', 'Soil']].concat(rows)),
	{ getAttribute: k => (k === 'data-raw' ? raw : null) });
run({ wb: wbTable([['9 Mar', '12.0 / 27.0', '5.50', '0.0', '6.5', '16.7 / 45.0'],
	['8 Mar', 'avg', '5.40', '9.6', '0.0', '20.1 / 45.0'],
	['7 Mar', '12.0 / 27.0', '5.30', '0.0', '0.0', '24.0 / 45.0']], '22.5') });
c = cards(last.g_wb.innerHTML);
assert.strictEqual(c.length, 2);
assert(/Water In and Out/.test(c[0])); assert.strictEqual(count(c[0], /<rect/g), 2);
assert.strictEqual(count(c[0], /<polyline/g), 1);                 // evaporation
assert(c[0].includes('#15803d') && c[0].includes('Irrigation: 6.5 mm') && c[0].includes('Rain: 9.6 mm'));
assert(c[0].indexOf('>7<') >= 0, 'oldest day first');
assert(/Soil Water Used/.test(c[1])); assert.strictEqual(count(c[1], /<polyline/g), 2);
assert(c[1].includes("stroke-dasharray") && c[1].includes('irrigate at 22.5'));
assert(!/NaN|undefined|Infinity/.test(last.g_wb.innerHTML));
for (const m of last.g_wb.innerHTML.matchAll(/points='([^']*)'/g))
	for (const q of m[1].split(' ')) { const y = +q.split(',')[1]; assert(y >= 0 && y <= 170, 'y ' + y); }
run({ wb: wbTable([['(no finished days yet)']], '22.5') });
assert(/no finished days yet/.test(last.g_wb.innerHTML)); assert(!/<svg/.test(last.g_wb.innerHTML));
run({}); assert.strictEqual(last.g_wb.innerHTML, '');
const wbc = read('20_WaterBalance.cpp');
assert(wbc.includes("id='wb'") && wbc.includes('data-raw') && wbc.includes("id='g_wb'"));

// wiring
const rep = read('10_Reports.cpp'), th = read('21_TempHistory.cpp');
assert(read('10_Graphs.h').includes("/graphs.js?v="));
// page order: table, then its graph.  RAIN / TEMPERATURE / WATER BALANCE are
// separate pages (menu second row), each loading /graphs.js after its tables.
const body = rep.slice(rep.indexOf('static void appendRainfallTables'));
const order = (src, keys) => keys.reduce((from, k) => { const i = src.indexOf(k, from); assert(i >= 0, 'order: ' + k); return i + 1; }, 0);
order(body, ['tableStart("rm"', "id='g_rm'", 'tableStart("rd"', "id='g_rd'", 'tableStart("rh"']);
order(rep.slice(rep.indexOf('void handleRainReport')), ['appendRainfallTables();', 'appendTemp24Data();', 'graphsScriptTag']);
order(rep.slice(rep.indexOf('void handleTempReport')), ['appendTempHistoryTables();', 'appendTemp24Data();', 'graphsScriptTag']);
order(rep.slice(rep.indexOf('void handleWaterBalReport')), ['appendWaterBalanceTable();', 'graphsScriptTag']);
order(th.slice(th.indexOf('void appendTempHistoryTables')), ["<table id='to'", 'cell(row', 'appendHtmlStr("</table>")', "id='g_to'", "id='g_t24'"]);
assert(read('05_ThisSystem.cpp').includes('"/graphs.js"'));
assert(read('12_Settings.cpp').includes('SIM_TEMP_24H_FILE'));
assert(read('18_Simulation.cpp').includes('SIM_TEMP_24H_FILE'));
assert(Buffer.byteLength(js) <= 9216, 'script size ' + Buffer.byteLength(js));
console.log('all tests passed, script ' + Buffer.byteLength(js) + ' bytes');
