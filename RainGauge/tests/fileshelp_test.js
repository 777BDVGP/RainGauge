// Host test for src/03_FilesHelp.h:   node tests/fileshelp_test.js
const fs = require('fs'), vm = require('vm'), assert = require('assert');
const dir = __dirname + '/../src/';
const read = f => fs.readFileSync(dir + f, 'utf8');
const js = read('03_FilesHelp.h').match(/<script>([\s\S]*?)<\/script>/)[1];
const ctx = {};
vm.runInNewContext(js, ctx);

// Every data file named in the source has its own text (WiFi file is hidden;
// version.json lives on GitHub).
const names = new Set(['temp.txt']);
for (const f of fs.readdirSync(dir))
	if (f !== '03_FilesHelp.h')
		for (const [, n] of read(f).matchAll(/"\/([A-Za-z0-9_]+\.(?:txt|json|bin))"/g)) names.add(n);
names.delete('WiFiConfig.json');
names.delete('Access.json');   // never listed on FILES (IsProtectedFile)
assert(names.size >= 18, 'files found: ' + names.size);
for (const n of names) assert(ctx.FILEHELP[n], 'no help for ' + n);
for (const n in ctx.FILEHELP) assert(names.has(n), 'help for unknown file ' + n);

const html = ctx.fileHelp('NTFY.json');
assert(html.includes('>?</button>') && html.includes('display:none') && html.includes('NTFY'));
for (const n of ['mine.csv', 'constructor']) assert(ctx.fileHelp(n).includes('Not a file made by the gauge'));
// The button shows and hides the text.
const onclick = html.match(/onclick="([^"]*)"/)[1], d = { style: { display: 'none' } };
const click = () => vm.runInNewContext('(function(){' + onclick + '}).call(btn)', { btn: { nextSibling: d } });
click(); assert.strictEqual(d.style.display, 'block');
click(); assert.strictEqual(d.style.display, 'none');
// Wired into the FILES page, before the list is loaded.
const page = read('03_Files.cpp');
assert(page.includes('f.name+fileHelp(f.name)+'));
assert(page.indexOf('appendHtmlStr(filesHelpScript)') < page.indexOf('appendHtmlStr(R"JS(<script>'));
console.log('all tests passed, script ' + js.length + ' bytes');
