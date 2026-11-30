// Host test for src/04_Theme.h:   node tests/theme_test.js
const fs = require('fs'), vm = require('vm'), assert = require('assert');
const read = f => fs.readFileSync(__dirname + '/../src/' + f, 'utf8');
const js = read('04_Theme.h').match(/R"=====\(([\s\S]*?)\)====="/)[1];

function load(stored, osDark, broken) {
	const el = tag => ({ tag, children: [], className: '', style: {}, attrs: {}, textContent: '', value: '',
		appendChild(c) { this.children.push(c); }, setAttribute(k, v) { this.attrs[k] = v; } });
	const head = el('head'), body = el('body'), store = {}, ready = [], osCb = [];
	body.firstChild = null;
	body.insertBefore = c => body.children.unshift(c);
	if (stored !== undefined) store.rgTheme = stored;
	const media = { matches: !!osDark, addEventListener: (e, f) => osCb.push(f) };
	const window = { matchMedia: () => media };
	const ctx = { window,
		document: { head, body, createElement: el, addEventListener: (e, f) => ready.push(f) },
		localStorage: {
			getItem: k => { if (broken) throw new Error('blocked'); return k in store ? store[k] : null; },
			setItem: (k, v) => { if (broken) throw new Error('blocked'); store[k] = v; } } };
	vm.runInNewContext(js, ctx);
	ready.forEach(f => f());
	const style = head.children.find(c => c.tag === 'style');
	const box = body.children[0], select = box.children[0];
	return { t: window.rgTheme, style, box, select, store,
		os(d) { media.matches = d; osCb.forEach(f => f()); },
		pick(n) { select.value = n; select.onchange(); } };
}

const want = ['Light', 'Dark', 'Midnight', 'Forest', 'Ember', 'Green', 'Amber', 'Rose', 'Purple', 'High Contrast', 'Auto'];
const dark = ['Dark', 'Midnight', 'Forest', 'Ember'];
let p = load();
assert.deepStrictEqual(Array.from(p.t.names), want);
assert.strictEqual(p.style.textContent, '', 'Light must leave the pages as they are');
assert.strictEqual(p.box.className, 'noupd');
assert.strictEqual(p.select.children.length, 11);
assert.strictEqual(p.select.value, 'Light');

const looks = want.slice(0, 10), css = looks.map(n => p.t.css(n));
assert.strictEqual(new Set(css).size, 10, 'ten different looks');
looks.forEach((n, i) => assert.strictEqual(css[i].includes('invert('), dark.includes(n), n));
css.forEach(c => assert(!/.warn|btn-rd|btn-or|undefined/.test(c.split(":not(.warn)").join("")), 'warning colours untouched'));

p.pick('Forest');
assert.strictEqual(p.store.rgTheme, 'Forest');
assert.strictEqual(p.style.textContent, p.t.css('Forest'));
assert.strictEqual(load('Rose').select.value, 'Rose');
assert.strictEqual(load('Rose').style.textContent, p.t.css('Rose'));
for (const bad of ['nonsense', 'toString', '']) assert.strictEqual(load(bad).select.value, 'Light', bad);

const blocked = load(undefined, false, true);
assert.strictEqual(blocked.select.value, 'Light');
blocked.pick('Dark');
assert.strictEqual(blocked.style.textContent, p.t.css('Dark'));

const auto = load('Auto', true);
assert.strictEqual(auto.style.textContent, p.t.css('Dark'));
auto.os(false); assert.strictEqual(auto.style.textContent, '');
auto.os(true);  assert.strictEqual(auto.style.textContent, p.t.css('Dark'));
const fixed = load('Green', false);
fixed.os(true); assert.strictEqual(fixed.style.textContent, p.t.css('Green'));

// readable text on every tinted theme (WCAG contrast)
const lum = h => { if (h.length === 4) h = '#' + [...h.slice(1)].map(c => c + c).join('');
	const [r, g, b] = [1, 3, 5].map(i => { const v = parseInt(h.substr(i, 2), 16) / 255; return v <= .03928 ? v / 12.92 : Math.pow((v + .055) / 1.055, 2.4); });
	return .2126 * r + .7152 * g + .0722 * b; };
const ratio = (a, b) => { const [x, y] = [lum(a), lum(b)].sort((m, n) => n - m); return (x + .05) / (y + .05); };
for (const [n, [bg, menu, acc, deep]] of Object.entries(p.t.colours)) {
	assert(ratio('#fff', acc) >= 4.5, n + ' white on accent');
	assert(ratio('#fff', deep) >= 4.5, n + ' white on hover');
	assert(ratio(deep, menu) >= 4.5, n + ' menu text');
	assert(ratio('#475569', bg) >= 4.5, n + ' grey text on page');
}

// wiring
const web = read('04_WebPages.h');
assert(/<\/style>\s*<script src='\/theme\.js\?v=\)=====" WEBV_THEME R"=====\('><\/script>\s*<\/head>/.test(web), 'loaded after the page CSS');
assert(/querySelectorAll\("select"\)\) \{\s*if \(select\.closest\("\.noupd"\)\) continue;/.test(web), 'UPDATE skips the picker');
assert(web.includes('/wss.js?v=" WEBV_WSS'));   // ?v= = hash of the script (tools/gzip_web.py)
assert(read('05_ThisSystem.cpp').includes('"/theme.js"'));
assert(Buffer.byteLength(js) <= 3500, 'script size ' + Buffer.byteLength(js));
console.log('all tests passed, script ' + Buffer.byteLength(js) + ' bytes');
