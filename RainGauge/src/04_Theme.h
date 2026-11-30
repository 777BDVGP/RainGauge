#pragma once

// =============================================================================
// 04_Theme.h — dark mode and colour themes for the web pages
// =============================================================================
// One browser script, served at /theme.js (handleThemeJs) and loaded in the
// head of every page.  It adds the theme drop-down (top right) and overrides the
// page colours; each phone / PC remembers its own choice (localStorage).  The
// gauge stores nothing.
//
// To change or add a theme edit T:  name:[colours, dark]
//   colours = [page, menu, accent, accent dark]   ([] = today's colours)
//   dark    = 1: the whole page is inverted, so give LIGHT colours here too
// Then bump /theme.js?v= in 04_WebPages.h and run:  node tests/theme_test.js
// NOTE: pure JavaScript, no <script> wrapper.
// =============================================================================

inline const char themeScript[] PROGMEM = R"=====(
(function () {
	var T = {
		'Light':         [[]],
		'Dark':          [[], 1],
		'Midnight':      [['#dbe4fb', '#c3d0f7', '#3730a3', '#312e81'], 1],
		'Forest':        [['#d6f0dc', '#b7e4c3', '#166534', '#14532d'], 1],
		'Ember':         [['#fbe8cd', '#f8d6a6', '#9a3412', '#7c2d12'], 1],
		'Green':         [['#f0fdf4', '#bbf7d0', '#15803d', '#14532d']],
		'Amber':         [['#fffbeb', '#fde68a', '#92400e', '#78350f']],
		'Rose':          [['#fff1f2', '#fecdd3', '#be123c', '#881337']],
		'Purple':        [['#faf5ff', '#e9d5ff', '#7e22ce', '#581c87']],
		'High Contrast': [['#ffffff', '#ffffff', '#000000', '#222222']]
	};
	var names = Object.keys(T).concat('Auto');
	var os = window.matchMedia ? window.matchMedia('(prefers-color-scheme: dark)') : null;
	var style = document.createElement('style');
	document.head.appendChild(style);

	function css(name) {
		var c = T[name][0], bg = c[0], menu = c[1], a = c[2], d = c[3], s = '';
		if (bg) {
			s = 'html,body{background:' + bg + '}' +
				"h2,[style*='color:#0284c7']{color:" + a + '!important}' +
				"[style*='background:#0284c7']{background:" + a + '!important;color:#fff!important}' +
				'.nav{border-color:' + a + '}' +
				'.nav a{background:' + menu + ';color:' + d + ';border-color:' + a + '}' +
				'.nav a:hover:not(.act):not(.warn){background:' + menu + ';text-decoration:underline}' +
				'.nav a.act,input[type=button],input[type=submit],.btn-bl{background:' + a + ';color:#fff}' +
				'input[type=button]:hover,input[type=submit]:hover,.btn-bl:hover{background:' + d + '}' +
				'input{accent-color:' + a + '!important}';
			if (name === 'High Contrast') s += 'body,h4,label,.hd td,.hd th{color:#000}td,th{border-color:#000}';
		}
		if (T[name][1]) s += 'html{filter:invert(.92) hue-rotate(180deg);min-height:100%' + (bg ? '' : ';background:#f8fafc') + '}';
		return s;
	}

	var chosen = 'Light';
	try {
		var saved = localStorage.getItem('rgTheme');
		if (names.indexOf(saved) >= 0) chosen = saved;
	} catch (e) {}                        // storage blocked: Light

	function apply() {
		style.textContent = css(chosen === 'Auto' ? (os && os.matches ? 'Dark' : 'Light') : chosen);
	}
	apply();                              // in <head>: before the page is drawn
	if (os && os.addEventListener) os.addEventListener('change', apply);

	document.addEventListener('DOMContentLoaded', function () {
		var box = document.createElement('div'), sel = document.createElement('select');
		box.className = 'noupd';          // not part of UPDATE
		box.setAttribute('style', 'text-align:right');
		sel.setAttribute('aria-label', 'Theme');
		sel.setAttribute('style', 'width:auto;font-size:11px');
		names.forEach(function (n) {
			var o = document.createElement('option');
			o.value = n;
			o.textContent = 'Theme: ' + n;
			sel.appendChild(o);
		});
		sel.value = chosen;
		sel.onchange = function () {
			chosen = sel.value;
			try { localStorage.setItem('rgTheme', chosen); } catch (e) {}
			apply();
		};
		box.appendChild(sel);
		document.body.insertBefore(box, document.body.firstChild);
	});

	var colours = {};
	for (var n in T) if (T[n][0][0]) colours[n] = T[n][0];
	window.rgTheme = { names: names, css: css, colours: colours };
})();
)=====";
