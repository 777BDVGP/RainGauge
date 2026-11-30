#pragma once

// =============================================================================
// 10_Graphs.h — graphs and sub-tabs of the REPORTS page
// =============================================================================
// One browser script, served at /graphs.js (handleGraphsJs) and loaded at the
// end of each REPORTS page (RAIN, TEMPERATURE, WATER BALANCE).  It draws SVG into #g_rm, #g_rd, #g_to, #g_t24 from what the page
// already holds: the tables #to (outside temperature per day), #rd and #rm
// (rain per day / month) and the hidden #t24 (last 24 hours).  The gauge does
// no drawing.  After changing it, bump graphsScriptTag's ?v= below and run
// node tests/graphs_test.js
// NOTE: pure JavaScript, no <script> wrapper.
// =============================================================================

#define graphsScriptTag "<script src='/graphs.js?v=" WEBV_GRAPHS "'></script>"   // ?v= = hash (tools/gzip_web.py)

inline const char graphsScript[] PROGMEM = R"=====(
(function () {
	var MON = 'January February March April May June July August September October November December'.split(' ');
	var W = 360, H = 170, L = 30, R = 6, T = 10, B = 22, GREY = "fill='#64748b'";

	function put(id, html) {                  // the place under a table
		var e = document.getElementById(id);
		if (e) e.innerHTML = html;
	}

	function rows(id) {                       // table rows as arrays of text
		var t = document.getElementById(id), out = [];
		if (t) for (var i = 0; i < t.rows.length; i++)
			out.push([].map.call(t.rows[i].cells, function (c) { return c.textContent; }));
		return out;
	}
	function two(n) { return (n < 10 ? '0' : '') + n; }
	function f(n) { return n.toFixed(1); }

	// value axis: at most 5 steps between round numbers around lo..hi
	function scale(lo, hi) {
		var s = [0.5, 1, 2, 5, 10, 20, 50, 100, 200, 500, 1000], i = 0, a, b;
		do {
			a = Math.floor(lo / s[i]) * s[i];
			b = Math.ceil(hi / s[i]) * s[i];
			if (b <= a) b = a + s[i];
		} while ((b - a) / s[i] > 5 && ++i < s.length - 1);
		var o = { a: a, b: b, grid: '' };
		o.y = function (v) { return T + (H - T - B) * (b - v) / (b - a); };
		for (var v = a; v <= b + 1e-6; v += s[i])
			o.grid += "<line x1='" + L + "' x2='" + (W - R) + "' y1='" + f(o.y(v)) + "' y2='" + f(o.y(v)) +
				"' stroke='#e2e8f0'/>" + text(L - 4, o.y(v) + 3, +v.toFixed(1), 'end');
		return o;
	}
	function text(x, y, t, anchor) {
		return "<text " + GREY + " x='" + f(x) + "' y='" + f(y) + "' text-anchor='" + (anchor || 'middle') + "'>" + t + "</text>";
	}
	function card(title, body, note) {
		return "<div style='padding:10px 8px 0'><b style='font-size:13px;color:#0f172a'>" + title + "</b>" +
			"<span style='font-size:11px;color:#475569;float:right'>" + (note || '') + "</span></div>" +
			(body ? "<div style='color:#0284c7'><svg viewBox='0 0 " + W + " " + H + "' width='100%' style='display:block;font-size:9px'>" +
				body + "</svg></div>" : '');
	}
	function none(title, why) { return card(title, '', why); }

	function bars(values, labels, every) {
		var s = scale(0, Math.max.apply(null, values) || 5), w = (W - L - R) / values.length, o = s.grid;
		values.forEach(function (v, i) {
			var x = L + i * w;
			if (v > 0) o += "<rect fill='currentColor' x='" + f(x + w * 0.15) + "' y='" + f(s.y(v)) + "' width='" + f(w * 0.7) +
				"' height='" + f(H - B - s.y(v)) + "'><title>" + labels[i] + ': ' + f(v) + " mm</title></rect>";
			if (i % every === 0) o += text(x + w / 2, H - 8, labels[i]);
		});
		return o;
	}

	// series: [values, colour, dashed]; NaN = a gap.  A lone reading is drawn as a dot.
	function lines(series, labels, every, floor) {
		var all = floor === undefined ? [] : [floor];
		series.forEach(function (q) { q[0].forEach(function (v) { if (!isNaN(v)) all.push(v); }); });
		var s = scale(Math.min.apply(null, all), Math.max.apply(null, all)), o = s.grid, n = labels.length;
		function x(i) { return L + 4 + (n > 1 ? i * (W - L - R - 8) / (n - 1) : 0); }
		series.forEach(function (q) {
			var run = [];
			q[0].concat(NaN).forEach(function (v, i) {
				if (!isNaN(v)) { run.push(f(x(i)) + ',' + f(s.y(v))); return; }
				if (run.length > 1) o += "<polyline fill='none' stroke='" + q[1] + "' stroke-width='2'" + (q[2] ? " stroke-dasharray='5 4'" : '') + " points='" + run.join(' ') + "'/>";
				else if (run.length) { var p = run[0].split(','); o += "<circle r='2' fill='" + q[1] + "' cx='" + p[0] + "' cy='" + p[1] + "'/>"; }
				run = [];
			});
		});
		for (var i = 0; i < n; i += every) o += text(x(i), H - 8, labels[i]);
		return o;
	}
	// rain and irrigation bars side by side, evaporation as a line
	function inOut(rainMm, irr, et, labels) {
		var s = scale(0, Math.max.apply(null, rainMm.concat(irr, et)) || 5);
		var w = (W - L - R) / labels.length, o = s.grid, line = [];
		labels.forEach(function (lab, i) {
			var x = L + i * w;
			[[rainMm[i], 'currentColor', 'Rain', 0.1], [irr[i], '#15803d', 'Irrigation', 0.5]].forEach(function (b) {
				if (b[0] > 0) o += "<rect fill='" + b[1] + "' x='" + f(x + w * b[3]) + "' y='" + f(s.y(b[0])) + "' width='" +
					f(w * 0.4) + "' height='" + f(H - B - s.y(b[0])) + "'><title>" + lab + ' ' + b[2] + ': ' + f(b[0]) + " mm</title></rect>";
			});
			if (!isNaN(et[i])) line.push(f(x + w / 2) + ',' + f(s.y(et[i])));
			if (i % 2 === 0) o += text(x + w / 2, H - 8, lab);
		});
		return o + "<polyline fill='none' stroke='#d97706' stroke-width='2' points='" + line.join(' ') + "'/>";
	}
	function key(colour, name) { return " <span style='color:" + colour + "'>&#9632;</span> " + name; }
	function any(a) { return a.some(function (v) { return !isNaN(v); }); }

	var t = document.getElementById('t24');
	function attr(k) { return t && t.getAttribute(k); }
	var now = attr('data-now'), deg = ' (&deg;' + (attr('data-u') || 'C') + ')';

	// ── last 24 hours
	if (now) {
		var v = attr('data-v').split(',').map(parseFloat), m = +attr('data-m');
		var hours = v.map(function (_, i) { return two(Math.floor((m + 30 * i) % 1440 / 60)) + 'h'; });
		var last = v.filter(function (n) { return !isNaN(n); }).pop();
		var title = 'Outside Temperature &mdash; last 24 hours' + deg;
		put('g_t24', any(v) ? card(title, lines([[v, 'currentColor']], hours, 8), 'now ' + f(last)) : none(title, 'no readings yet'));
	}

	// ── per day, oldest first (the table is newest first)
	if (document.getElementById('to')) {
		var d = rows('to').filter(function (r) { return /^\d{1,2} [A-Z][a-z]{2}$/.test(r[0]); }).reverse();
		var lo = d.map(function (r) { return parseFloat(r[1]); }), hi = d.map(function (r) { return parseFloat(r[2]); });
		var name = 'Outside Temperature per Day' + deg;
		put('g_to', any(lo) || any(hi)
			? card(name, lines([[hi, '#dc2626'], [lo, 'currentColor']], d.map(function (r) { return parseInt(r[0], 10); }), 5),
				"<span style='color:#dc2626'>&#9632;</span> Highest <span style='color:#0284c7'>&#9632;</span> Lowest")
			: none(name, 'no finished days yet'));
	}

	// ── water balance, oldest first: date, temps, ET0, rain, irrigation, "used / holds"
	var wt = document.getElementById('wb');
	if (wt) {
		var w = rows('wb').filter(function (r) { return /^\d{1,2} [A-Z][a-z]{2}$/.test(r[0]); }).reverse();
		var col = function (i) { return w.map(function (r) { return parseFloat(r[i]); }); };
		var day = w.map(function (r) { return parseInt(r[0], 10); }), trig = parseFloat(wt.getAttribute('data-raw'));
		put('g_wb', !w.length ? none('Water Balance graphs', 'no finished days yet')
			: card('Water In and Out per Day (mm)', inOut(col(3), col(4), col(2), day),
				key('#0284c7', 'Rain') + key('#15803d', 'Irrigation') + key('#d97706', 'Evaporation')) +
			card('Soil Water Used (mm) &mdash; higher is drier',
				lines([[col(5), 'currentColor'], [day.map(function () { return trig; }), '#dc2626', 1]], day, 2, 0),
				isNaN(trig) ? '' : "<span style='color:#dc2626'>- - -</span> irrigate at " + f(trig)));
	}

	// rain tables as { 'year-month-day' or 'year-month' : mm }
	var rain = {}, newest = null;
	rows('rd').concat(rows('rm')).forEach(function (r) {
		var p = /^(?:(\d+) )?([A-Z][a-z]+) (\d{4})$/.exec(r[0]);
		if (!p) return;
		var ym = p[3] * 12 + MON.indexOf(p[2]);
		rain[p[1] ? ym + '-' + +p[1] : ym] = parseFloat(r[1]) || 0;
		if (!p[1] && (newest === null || ym > newest)) newest = ym;
	});
	var cur = now ? now.slice(0, 4) * 12 + (now.slice(4, 6) - 1) : newest;

	// ── rain per day: this month, then last month
	var perDay = '';
	if (now) [cur, cur - 1].forEach(function (ym) {
		var days = new Date(Math.floor(ym / 12), ym % 12 + 1, 0).getDate(), val = [], lab = [], sum = 0;
		for (var i = 1; i <= days; i++) { var mm = rain[ym + '-' + i] || 0; val.push(mm); lab.push(i); sum += mm; }
		perDay += card('Rainfall per Day &mdash; ' + MON[ym % 12] + ' (mm)', bars(val, lab, 5), 'total ' + f(sum));
	});

	put('g_rd', perDay);

	// ── rain per month: 12 ending with this one
	if (cur !== null) {
		var val = [], lab = [];
		for (var ym = cur - 11; ym <= cur; ym++) { val.push(rain[ym] || 0); lab.push(MON[ym % 12].slice(0, 3)); }
		put('g_rm', card('Rainfall per Month (mm)', bars(val, lab, 1)));
	}
})();
)=====";
