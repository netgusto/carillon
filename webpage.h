#pragma once
// The control page, served at http://carillon.local/ by web.ino. Plain HTML, CSS and
// JavaScript with no outside files, so it also works on the board's own setup network.

const char PAGE_HTML[] = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="light dark">
<title>Carillon</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 100 100'%3E%3Ctext y='.9em' font-size='90'%3E%F0%9F%94%94%3C/text%3E%3C/svg%3E">
<style>
:root{--bg:#f6f3ec;--card:#fffdf9;--ink:#22201c;--mute:#77716a;--line:#e5dfd3;--acc:#8a5a12;--soft:#f1e6d0;--track:#ebe4d6;--ok:#2f7d4f;--bad:#b0452f}
@media(prefers-color-scheme:dark){:root{--bg:#131417;--card:#1c1e22;--ink:#ecebe7;--mute:#9b9890;--line:#2d3036;--acc:#e3b45c;--soft:#3a3122;--track:#2b2e34;--ok:#5cc28a;--bad:#e3826b}}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;-webkit-tap-highlight-color:transparent}
main{max-width:560px;margin:0 auto;padding:20px 16px 36px}
header{display:flex;align-items:baseline;justify-content:space-between;margin:0 2px 16px}
h1{font-size:21px;margin:0;font-weight:650;letter-spacing:.01em}
#dot{font-size:13px;color:var(--mute);display:flex;align-items:center;gap:6px}
#dot:before{content:"";width:8px;height:8px;border-radius:50%;background:var(--ok)}
#dot.off:before{background:var(--bad)}
.card{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:16px;margin-bottom:14px}
.label{display:flex;justify-content:space-between;align-items:center;font-size:12px;font-weight:600;text-transform:uppercase;letter-spacing:.08em;color:var(--mute);margin-bottom:4px}
.badge{font-size:11px;letter-spacing:.06em;padding:2px 8px;border-radius:99px;background:var(--soft);color:var(--acc)}
#title{font-size:23px;font-weight:650;line-height:1.25;margin:4px 0 14px;min-height:1.25em}
.bar{height:6px;background:var(--track);border-radius:3px;overflow:hidden}
.bar i{display:block;height:100%;width:0;background:var(--acc);border-radius:3px}
.times{display:flex;justify-content:space-between;font-size:13px;color:var(--mute);margin-top:6px;font-variant-numeric:tabular-nums}
.row{display:flex;gap:10px;margin-top:14px}
button,select,input{font:inherit;color:inherit}
button{cursor:pointer}
.btn{flex:1;padding:11px 8px;border-radius:11px;border:1px solid var(--line);background:transparent;font-weight:600}
.btn.main{background:var(--acc);border-color:var(--acc);color:var(--card)}
.btn:disabled{opacity:.35;cursor:default}
#then{font-size:14px;color:var(--mute);margin:-4px 4px 14px;min-height:1.2em}
.set{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:11px 0;border-top:1px solid var(--line)}
.set:first-child{border-top:0;padding-top:0}.set:last-child{padding-bottom:0}
.set span{font-weight:550}
.set.wrap{flex-wrap:wrap}
.boost{display:grid;grid-template-columns:repeat(36,1fr);width:100%;border:1px solid var(--line);border-radius:10px;overflow:hidden}
.boost button{grid-column:span 4;border:0;background:transparent;padding:8px 0;font-size:13px;font-variant-numeric:tabular-nums}
.boost button+button{border-left:1px solid var(--line)}
.boost .neg{grid-column:span 9}
.boost .neg~button:not(.neg){border-top:1px solid var(--line)}
.boost .zero{border-left:0}
.boost button.on{background:var(--acc);color:var(--card);font-weight:600}
.seg{display:flex;border:1px solid var(--line);border-radius:10px;overflow:hidden;flex-shrink:0}
.seg button{border:0;background:transparent;padding:7px 13px;font-size:14px}
.seg button+button{border-left:1px solid var(--line)}
.seg button.on{background:var(--acc);color:var(--card);font-weight:600}
select,input{font-size:15px;padding:8px 10px;border-radius:10px;border:1px solid var(--line);background:var(--card)}
.sub{font-size:13px;color:var(--mute);font-weight:400;display:block}
ol{list-style:none;margin:0;padding:0}
li button{display:flex;width:100%;align-items:center;gap:10px;padding:11px 2px;border:0;border-top:1px solid var(--line);background:transparent;text-align:left}
li:first-child button{border-top:0;padding-top:2px}
li .n{flex:1}
li .d{font-size:13px;color:var(--mute);font-variant-numeric:tabular-nums}
li .t{font-size:11px;font-weight:600;letter-spacing:.04em;padding:2px 8px;border-radius:99px}
li .t:empty{display:none}
li.on .n{color:var(--acc);font-weight:650}
li.on .t{background:var(--acc);color:var(--card)}
li.nx .t{background:var(--soft);color:var(--acc)}
li.done .n{color:var(--mute)}
li.done .t{color:var(--mute);padding:0}
#setup p{margin:4px 0 12px;font-size:14px;color:var(--mute)}
#setup .f{display:flex;flex-direction:column;gap:10px}
#joinmsg{min-height:1.2em}
.bells{display:grid;grid-template-columns:repeat(7,1fr);gap:6px;margin:10px 0 2px}
.bells button{padding:9px 0 6px;border-radius:10px;border:1px solid var(--line);background:transparent;line-height:1.15;font-weight:600;font-size:14px;transition:background .15s,color .15s}
.bells button small{display:block;font-size:10px;font-weight:500;color:var(--mute)}
.bells button.sharp{background:var(--track)}
.bells button.hit{background:var(--acc);border-color:var(--acc);color:var(--card)}
.bells button.hit small{color:var(--card)}
.bells button:disabled{opacity:.35}
.hint{font-size:13px;color:var(--mute);margin:10px 2px 0}
.trim{display:flex;align-items:center;justify-content:space-between;gap:10px;margin:10px 0 2px;font-size:14px}
.trim b{font-weight:600}
.trim span{white-space:nowrap}
.trim .seg button{min-width:46px;font-variant-numeric:tabular-nums}
.trim .seg button:disabled{opacity:.35}
.bells button.sel{border-color:var(--acc);box-shadow:inset 0 0 0 1px var(--acc)}
.seg.small button{padding:4px 9px;font-size:12px;letter-spacing:0;text-transform:none}
footer{font-size:12px;color:var(--mute);text-align:center;line-height:1.8;margin-top:18px}
</style>
</head>
<body>
<main>
<header><h1>Carillon</h1><span id="dot">Connecting</span></header>

<section class="card" id="setup" hidden>
  <div class="label">WiFi setup</div>
  <p>The carillon is not on a WiFi network. Choose the one it should join.</p>
  <div class="f">
    <select id="ssid"><option value="">Looking for networks…</option></select>
    <input id="other" placeholder="Network name" hidden autocapitalize="off" autocorrect="off">
    <input id="pass" type="password" placeholder="Password" autocomplete="current-password">
    <button class="btn main" id="join">Join</button>
    <p id="joinmsg"></p>
  </div>
</section>

<section class="card">
  <div class="label"><span id="label">&nbsp;</span><span class="badge" id="lvl"></span></div>
  <div id="title"></div>
  <div class="bar"><i id="bar"></i></div>
  <div class="times"><span id="t1">&nbsp;</span><span id="t2"></span></div>
  <div class="row">
    <button class="btn" id="stop">Stop</button>
    <button class="btn main" id="go">Play now</button>
  </div>
</section>
<div id="then"></div>

<section class="card">
  <div class="set"><span>Auto play</span><div class="seg" id="auto"><button data-v="1">On</button><button data-v="0">Off</button></div></div>
  <div class="set"><span>Every</span><select id="interval"></select></div>
  <div class="set"><span>Volume<small class="sub">from the next tune</small></span><div class="seg" id="level"><button data-v="0">Light</button><button data-v="1">Soft</button><button data-v="2">Loud</button></div></div>
  <div class="set wrap"><span>Light strength<small class="sub">ms added to or taken off every light strike, from the next one</small></span><div class="boost" id="boost"><button class="neg" data-v="-2000">−2</button><button class="neg" data-v="-1500">−1.5</button><button class="neg" data-v="-1000">−1</button><button class="neg" data-v="-500">−0.5</button><button class="zero" data-v="0">0</button><button data-v="100">+0.1</button><button data-v="200">+0.2</button><button data-v="300">+0.3</button><button data-v="400">+0.4</button><button data-v="500">+0.5</button><button data-v="1000">+1</button><button data-v="1500">+1.5</button><button data-v="2000">+2</button></div></div>
</section>

<section class="card">
  <div class="label"><span>Bell test</span><div class="seg small" id="tlevel"><button data-v="0">Light</button><button data-v="1">Soft</button><button data-v="2">Loud</button></div></div>
  <div class="bells" id="bells"></div>
  <div class="trim" id="trim" hidden><span id="trimtxt"></span><div class="seg small"><button id="trimdn">−0.1</button><button id="trimzero">0</button><button id="trimup">+0.1</button></div></div>
  <div class="row"><button class="btn" id="scale">Play chromatic scale</button></div>
  <p class="hint">Tap a bell to strike it once. Then −0.1 and +0.1 shorten or lengthen that bell's strike at this level by a tenth of a millisecond and strike it again; the middle button shows the change and puts it back to 0. The changes are kept on the carillon. The scale goes up and down, half a second per bell, and lights each bell as it is struck: a lit bell you do not hear is the one to check.</p>
</section>

<section class="card">
  <div class="label"><span>Playlist</span><span id="round"></span></div>
  <ol id="list"></ol>
</section>

<footer><div id="f1"></div><div id="f2"></div><div id="f3"></div></footer>
</main>
<script>
const $ = id => document.getElementById(id);
const LEVELS = ['Light', 'Soft', 'Loud'];
const levelName = (lv, boost) => LEVELS[lv] + (lv === 0 && boost ? (boost > 0 ? ' +' : ' −') + Math.abs(boost) / 1000 + ' ms' : '');
const INTERVALS = [1, 2, 3, 5, 10, 15, 20, 30, 45, 60];
const BELLS = ['C4', 'C#4', 'D4', 'D#4', 'E4', 'F4', 'F#4', 'G4', 'G#4', 'A4', 'A#4', 'B4', 'C5'];
const SCALE = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0];
let T = [], D = [], S = null, at = 0, scanShown = false, scaleTune = -1, scaleStep = 500, testLevel = null, P = null, trimMax = 30, sel = -1;
const title = i => i === scaleTune ? 'Chromatic scale' : T[i];

const mmss = ms => { const s = Math.max(0, Math.round(ms / 1000)); return Math.floor(s / 60) + ':' + String(s % 60).padStart(2, '0'); };
const clock = ms => new Date(Date.now() + ms).toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' });
const since = s => s < 3600 ? Math.floor(s / 60) + ' min' : Math.floor(s / 3600) + ' h ' + String(Math.floor(s / 60) % 60).padStart(2, '0');

function req(path, opt) {
  return fetch(path, Object.assign({ cache: 'no-store' }, opt)).then(r => { if (!r.ok) throw r.status; return r.json(); });
}
function cmd(path) { req(path, { method: 'POST' }).catch(() => {}).then(() => setTimeout(poll, 120)); }

function poll() {
  req('/api/state').then(s => { S = s; at = performance.now(); online(true); render(); }).catch(() => online(false));
}
function online(on) { $('dot').className = on ? '' : 'off'; $('dot').textContent = on ? 'Online' : 'Offline'; }

function hit(b, ms) {
  const el = $('bells').children[b];
  el.classList.add('hit');
  clearTimeout(el.t);
  el.t = setTimeout(() => el.classList.remove('hit'), ms);
}
function showTestLevel() { for (const b of $('tlevel').children) b.className = b.dataset.v == testLevel ? 'on' : ''; showTrim(); }
const signed = t => (t > 0 ? '+' : t < 0 ? '−' : '') + Math.abs(t) / 10;
function strike(i) { hit(i, 350); return req('/api/test/bell?bell=' + i + '&level=' + testLevel, { method: 'POST' }).catch(() => {}); }
// The bell being tuned and the trims of every bell at the test level
function showTrim() {
  if (!S || !P || testLevel === null) return;
  const trims = S.trim[testLevel], playing = S.tune >= 0;
  [...$('bells').children].forEach((b, i) => {
    b.classList.toggle('sel', i === sel);
    b.lastChild.textContent = (i + 1) + (trims[i] ? ' ' + signed(trims[i]) : '');
  });
  $('trim').hidden = sel < 0;
  if (sel < 0) return;
  const t = trims[sel];
  const own = P[testLevel][sel] + 100 * t, ls = testLevel === 0 ? S.lightBoost : 0;  // microseconds
  $('trimtxt').innerHTML = '<b>' + BELLS[sel] + '</b> ' + LEVELS[testLevel].toLowerCase() + ': ' + (own / 1000).toFixed(1) +
    (ls ? (ls > 0 ? ' + ' : ' − ') + Math.abs(ls) / 1000 + ' = ' + ((own + ls) / 1000).toFixed(1) : '') + ' ms';
  $('trimzero').textContent = t ? signed(t) : '0';
  $('trimdn').disabled = playing || t <= -trimMax;
  $('trimup').disabled = playing || t >= trimMax;
  $('trimzero').disabled = playing || !t;
}
function setTrim(t) {
  if (sel < 0 || !S) return;
  t = Math.max(-trimMax, Math.min(trimMax, t));
  const b = sel;
  S.trim[testLevel][b] = t;
  showTrim();
  req('/api/trim?bell=' + b + '&level=' + testLevel + '&v=' + t, { method: 'POST' }).then(() => strike(b)).catch(() => {}).then(() => setTimeout(poll, 120));
}
function build() {
  BELLS.forEach((name, i) => {
    const b = document.createElement('button');
    b.innerHTML = name + '<small>' + (i + 1) + '</small>';
    if (name.includes('#')) b.className = 'sharp';
    b.onclick = () => { sel = i; showTrim(); strike(i); };
    $('bells').appendChild(b);
  });
  INTERVALS.forEach(m => { const o = document.createElement('option'); o.value = m * 60; o.textContent = m + ' min'; $('interval').appendChild(o); });
  T.forEach((t, i) => {
    const li = document.createElement('li');
    li.innerHTML = '<button><span class="n"></span><span class="t"></span><span class="d"></span></button>';
    li.querySelector('.n').textContent = t;
    li.querySelector('.d').textContent = mmss(D[i]);
    li.firstChild.onclick = () => cmd('/api/play?tune=' + i);
    $('list').appendChild(li);
  });
}

// Every second, with the latest state
function render() {
  if (!S || !T.length) return;
  const s = S, playing = s.tune >= 0;
  $('label').textContent = playing ? 'Now playing' : s.auto ? 'Next tune' : 'Auto play is off';
  $('lvl').textContent = levelName(s.level, s.lightBoost);
  $('title').textContent = playing ? title(s.tune) : T[s.next];
  if (testLevel === null) { testLevel = s.level; showTestLevel(); }
  for (const b of $('bells').children) b.disabled = playing;
  showTrim();
  $('scale').textContent = s.tune === scaleTune ? 'Stop the scale' : 'Play chromatic scale';
  $('stop').disabled = !playing;
  $('go').textContent = playing ? 'Next tune' : 'Play now';
  for (const b of $('auto').children) b.className = (b.dataset.v == 1) == s.auto ? 'on' : '';
  for (const b of $('level').children) b.className = b.dataset.v == s.level ? 'on' : '';
  for (const b of $('boost').children) b.classList.toggle('on', b.dataset.v == s.lightBoost);
  if (document.activeElement !== $('interval')) $('interval').value = s.interval;

  const played = new Set(s.deck.slice(0, s.pos));
  $('round').textContent = s.pos + ' of ' + T.length + ' played this round';
  [...$('list').children].forEach((li, i) => {
    const on = i === s.tune, nx = i === s.next, done = !on && played.has(i);
    li.className = on ? 'on' : nx ? 'nx' : done ? 'done' : '';
    li.querySelector('.t').textContent = on ? 'playing' : nx ? 'next' : done ? '✓' : '';
  });

  const w = s.wifi;
  $('f1').textContent = w.online ? 'WiFi ' + w.ssid + ' · ' + w.rssi + ' dBm · ' + w.ip
    : w.setup ? 'Setup network “' + w.setupName + '” · 192.168.4.1' : 'WiFi offline';
  $('f2').textContent = 'Up ' + since(s.uptime) + ' · ' + s.played + ' played since start-up' +
    (s.last.tune >= 0 ? ' · last timed within ' + (Math.max(s.last.gapUs, s.last.lateUs) / 1000).toFixed(2) + ' ms' : '');
  $('f3').textContent = 'Firmware built ' + s.build;
  setupCard(w);
  tick();
}

// Several times a second: the moving parts
function tick() {
  if (!S) return;
  const s = S, dt = performance.now() - at, playing = s.tune >= 0;
  const nextIn = Math.max(0, s.nextIn - dt);
  if (playing) {
    const el = Math.min(s.duration, s.elapsed + dt);
    $('bar').style.width = (s.duration ? 100 * el / s.duration : 0) + '%';
    $('t1').textContent = mmss(el);
    $('t2').textContent = mmss(s.duration);
    $('then').textContent = s.auto ? 'Then ' + T[s.next] + ' at ' + clock(nextIn) : '';
    if (s.tune === scaleTune) {
      const step = Math.floor(el / scaleStep);
      if (step < SCALE.length && step !== tick.step) { tick.step = step; hit(SCALE[step], scaleStep * 0.8); }
    }
  } else if (s.auto) {
    $('bar').style.width = Math.min(100, 100 * (1 - nextIn / (s.interval * 1000))) + '%';
    $('t1').textContent = nextIn < 1000 ? 'starting…' : 'in ' + mmss(nextIn);
    $('t2').textContent = 'at ' + clock(nextIn);
    $('then').textContent = '';
  } else {
    $('bar').style.width = '0';
    $('t1').textContent = 'Pick a tune below, or play the next one';
    $('t2').textContent = '';
    $('then').textContent = '';
  }
}

// WiFi setup, shown only on the board's own setup network
function setupCard(w) {
  $('setup').hidden = !w.setup;
  if (!w.setup) return;
  if (!scanShown) { scanShown = true; scan(); }
  const msg = {
    trying: 'Joining ' + w.joinSsid + '…',
    ok: 'Joined ' + w.joinSsid + '. On that network, open http://carillon.local/' + (w.ip ? ' or http://' + w.ip + '/' : '') + '. This setup network closes in 3 minutes.',
    failed: 'Could not join ' + w.joinSsid + '. Check the password and try again.',
    idle: ''
  }[w.join];
  $('joinmsg').textContent = msg;
  $('join').disabled = w.join === 'trying';
}
function scan() {
  req('/api/scan').then(r => {
    const sel = $('ssid'), keep = sel.value;
    sel.innerHTML = '';
    r.networks.sort((a, b) => b.rssi - a.rssi).forEach(n => {
      const o = document.createElement('option');
      o.value = n.ssid; o.textContent = n.ssid + (n.open ? ' (open)' : '');
      sel.appendChild(o);
    });
    const other = document.createElement('option');
    other.value = '\u0000other'; other.textContent = 'Other network…';
    sel.appendChild(other);
    if (keep) sel.value = keep;
    if (r.scanning || !r.networks.length) setTimeout(scan, 3000);
    $('other').hidden = sel.value !== '\u0000other';
  }).catch(() => setTimeout(scan, 3000));
}
$('ssid').onchange = () => { $('other').hidden = $('ssid').value !== '\u0000other'; };
$('join').onclick = () => {
  const ssid = $('ssid').value === '\u0000other' ? $('other').value.trim() : $('ssid').value;
  if (!ssid) return;
  const body = new URLSearchParams({ ssid: ssid, pass: $('pass').value });
  req('/api/join', { method: 'POST', body: body }).then(() => { $('pass').value = ''; poll(); }).catch(() => { $('joinmsg').textContent = 'The carillon did not take it. Try again.'; });
};

$('stop').onclick = () => cmd('/api/stop');
$('tlevel').onclick = e => { if (e.target.dataset.v) { testLevel = +e.target.dataset.v; showTestLevel(); } };
$('trimdn').onclick = () => setTrim(S.trim[testLevel][sel] - 1);
$('trimup').onclick = () => setTrim(S.trim[testLevel][sel] + 1);
$('trimzero').onclick = () => setTrim(0);
$('scale').onclick = () => { tick.step = -1; cmd(S && S.tune === scaleTune ? '/api/stop' : '/api/test/scale?level=' + testLevel); };
$('go').onclick = () => cmd('/api/next');  // idle: play the next tune now; playing: skip to it
$('auto').onclick = e => { if (e.target.dataset.v) cmd('/api/settings?auto=' + e.target.dataset.v); };
$('level').onclick = e => { if (e.target.dataset.v) cmd('/api/settings?level=' + e.target.dataset.v); };
$('boost').onclick = e => { if (e.target.dataset.v) cmd('/api/settings?lightBoost=' + e.target.dataset.v); };
$('interval').onchange = e => cmd('/api/settings?interval=' + e.target.value);

function load() { req('/api/tunes').then(r => { T = r.titles; D = r.durations; scaleTune = r.scaleTune; scaleStep = r.scaleStepMs; P = r.pulses; trimMax = r.trimMax; build(); poll(); }).catch(() => { online(false); setTimeout(load, 2000); }); }
load();
setInterval(() => { if (!document.hidden) poll(); }, 1000);
setInterval(tick, 250);
document.addEventListener('visibilitychange', () => { if (!document.hidden) poll(); });
</script>
</body>
</html>
)HTML";
