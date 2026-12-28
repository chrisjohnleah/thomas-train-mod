#pragma once

#if defined(ARDUINO)
#include <pgmspace.h>
#else
#ifndef PROGMEM
#define PROGMEM
#endif
#endif

static const char WEB_UI_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Thomas Train Control</title>
<style>
  :root {
    --bg: #0f172a;
    --card: #1e293b;
    --border: #334155;
    --text: #f8fafc;
    --muted: #94a3b8;
    --blue: #0284c7;
    --blue-hi: #38bdf8;
    --green: #16a34a;
    --amber: #d97706;
    --red: #dc2626;
  }
  * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
  body {
    margin: 0;
    padding: 14px;
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
    background: var(--bg);
    color: var(--text);
    line-height: 1.4;
  }
  .wrap { max-width: 520px; margin: 0 auto; display: flex; flex-direction: column; gap: 12px; }
  .header {
    display: flex; align-items: center; justify-content: space-between;
    background: var(--card); border: 1px solid var(--border); border-radius: 14px; padding: 12px 14px;
  }
  .title { font-size: 1.1rem; font-weight: 700; display: flex; align-items: center; gap: 8px; }
  .badge {
    font-size: 0.78rem; font-weight: 700; padding: 4px 10px; border-radius: 999px;
    background: #334155; color: var(--text); text-transform: uppercase; letter-spacing: 0.04em;
  }
  .badge.go { background: var(--green); }
  .badge.warn { background: var(--amber); color: #111827; }
  .badge.stop { background: var(--red); }
  .card {
    background: var(--card); border: 1px solid var(--border); border-radius: 14px; padding: 14px;
    display: flex; flex-direction: column; gap: 10px;
  }
  .card h2 { margin: 0; font-size: 0.92rem; color: var(--muted); text-transform: uppercase; letter-spacing: 0.05em; }
  .batt-row { display: flex; justify-content: space-between; align-items: baseline; }
  .batt-val { font-size: 1.5rem; font-weight: 800; }
  .batt-v { font-size: 0.95rem; color: var(--muted); }
  .bar-bg { height: 12px; background: #0f172a; border-radius: 999px; overflow: hidden; border: 1px solid var(--border); }
  .bar-fill { height: 100%; width: 0%; background: var(--green); transition: width 0.25s ease; }
  .grid2 { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
  .grid3 { display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 8px; }
  button {
    border: 1px solid var(--border); border-radius: 12px; padding: 13px 10px;
    font-size: 0.98rem; font-weight: 700; cursor: pointer;
    background: #0f172a; color: var(--text); touch-action: manipulation;
  }
  button:active { transform: scale(0.98); }
  button:disabled { opacity: 0.45; cursor: not-allowed; }
  .btn-go { background: var(--green); border-color: #22c55e; font-size: 1.1rem; padding: 16px; }
  .btn-go.active { background: var(--amber); border-color: #f59e0b; color: #111827; }
  .btn-estop { background: var(--red); border-color: #ef4444; font-size: 1.1rem; padding: 16px; }
  .btn-estop.latched { background: #2563eb; border-color: #60a5fa; }
  .btn-seg.selected { background: var(--blue); border-color: var(--blue-hi); }
  .slider-row { display: flex; flex-direction: column; gap: 4px; }
  .slider-head { display: flex; justify-content: space-between; font-size: 0.9rem; font-weight: 600; }
  input[type=range] { width: 100%; height: 30px; accent-color: var(--blue-hi); }
  .alert {
    display: none; background: rgba(217, 119, 6, 0.18); border: 1px solid var(--amber);
    color: #fde68a; border-radius: 10px; padding: 8px 10px; font-size: 0.84rem; font-weight: 600;
  }
  .alert.show { display: block; }
  .alert.danger { background: rgba(220, 38, 38, 0.2); border-color: var(--red); color: #fecaca; }
  .note { font-size: 0.78rem; color: var(--muted); }
</style>
</head>
<body>
<div class="wrap">
  <div class="header">
    <div class="title"><span>&#128642;</span><span>Thomas 18V</span></div>
    <span id="statusBadge" class="badge">Connecting...</span>
  </div>

  <div id="interlockAlert" class="alert">Foot pedal is pressed &mdash; release pedal to reset neutral interlock before driving.</div>
  <div id="lowBattAlert" class="alert danger">Low DeWalt battery (&le;16.2V). Charge pack soon before 15.5V cutoff.</div>

  <div class="card">
    <h2>DeWalt 18V Battery</h2>
    <div class="batt-row">
      <div class="batt-val" id="battPct">--%</div>
      <div class="batt-v" id="battV">--.- V</div>
    </div>
    <div class="bar-bg"><div class="bar-fill" id="battBar"></div></div>
    <div class="note" id="dutyLine">Live motor output: 0% &bull; Audio: checking...</div>
  </div>

  <div class="card">
    <h2>Drive &amp; Safety</h2>
    <div class="grid2">
      <button id="btnGo" class="btn-go" onclick="sendCtrl({action:'toggle_go'})">Gentle Go</button>
      <button id="btnEstop" class="btn-estop" onclick="toggleEstop()">E-STOP</button>
    </div>
    <div class="grid3">
      <button id="modeGoStop" class="btn-seg" onclick="sendCtrl({mode:'go_stop_domes'})">Green/Red</button>
      <button id="modeTap" class="btn-seg" onclick="sendCtrl({mode:'tap_to_cruise'})">Tap Toggle</button>
      <button id="modePedal" class="btn-seg" onclick="sendCtrl({mode:'foot_pedal'})">Foot Pedal</button>
    </div>
    <div class="grid2">
      <button id="dirFwd" class="btn-seg" onclick="sendCtrl({direction:'forward'})">Forward</button>
      <button id="dirRev" class="btn-seg" onclick="sendCtrl({direction:'reverse'})">Reverse</button>
    </div>
    <div id="revLockNote" class="note" style="display:none;">Direction locked to Reverse by physical rocker switch (GPIO 19).</div>
  </div>

  <div class="card">
    <h2>Speed, Track Cap &amp; Ramps</h2>
    <div class="grid3">
      <button id="preCalm" class="btn-seg" onclick="sendCtrl({preset:'calm'})">Calm (5yo)</button>
      <button id="preTrack" class="btn-seg" onclick="sendCtrl({preset:'track'})">Track</button>
      <button id="preSibling" class="btn-seg" onclick="sendCtrl({preset:'sibling'})">Sibling (40kg)</button>
    </div>
    <div class="slider-row">
      <div class="slider-head"><span>Target Speed</span><span id="lblTarget">45%</span></div>
      <input id="rngTarget" type="range" min="15" max="75" value="45"
             oninput="onSliderInput('lblTarget', this.value + '%'); checkWarn();"
             onchange="sendCtrl({targetSpeedPct: +this.value})">
    </div>
    <div class="slider-row">
      <div class="slider-head"><span>Circular Track Speed Cap (Hard Max 75%)</span><span id="lblCap">55%</span></div>
      <input id="rngCap" type="range" min="20" max="75" value="55"
             oninput="onSliderInput('lblCap', this.value + '%'); checkWarn();"
             onchange="sendCtrl({speedCapPct: +this.value})">
    </div>
    <div id="speedWarn" class="alert">Above 65% duty increases stock 6V motor heat and circular-track derailment risk.</div>
    <div class="slider-row">
      <div class="slider-head"><span>Soft-Start Ramp</span><span id="lblStart">1000 ms</span></div>
      <input id="rngStart" type="range" min="250" max="4000" step="50" value="1000"
             oninput="onSliderInput('lblStart', this.value + ' ms')"
             onchange="sendCtrl({softStartMs: +this.value})">
    </div>
  </div>

  <div class="card">
    <h2>Sensory Volume &amp; Soundboard</h2>
    <div class="slider-row">
      <div class="slider-head"><span>Volume</span><span id="lblVol">14</span></div>
      <input id="rngVol" type="range" min="0" max="30" value="14"
             oninput="onSliderInput('lblVol', this.value)"
             onchange="sendCtrl({volume: +this.value})">
    </div>
    <div class="slider-row">
      <div class="slider-head"><span>Hard Sensory Max Cap</span><span id="lblMaxVol">18</span></div>
      <input id="rngMaxVol" type="range" min="0" max="30" value="18"
             oninput="onSliderInput('lblMaxVol', this.value)"
             onchange="sendCtrl({sensoryMaxVolume: +this.value})">
    </div>
    <div class="grid3">
      <button onclick="sendCtrl({track:1})">&#127925; Thomas</button>
      <button onclick="sendCtrl({track:2})">&#128227; Whistle</button>
      <button onclick="sendCtrl({track:3})">&#128642; Chuff</button>
      <button onclick="sendCtrl({track:4})">&#128276; Bell</button>
      <button onclick="sendCtrl({track:5})">&#11088; Cheer</button>
      <button onclick="sendCtrl({action:'stop_audio'})">&#9209; Quiet</button>
    </div>
  </div>
</div>

<script>
let state = {};
let interactingUntil = 0;

document.querySelectorAll('input[type=range]').forEach(el => {
  const hold = () => { interactingUntil = Date.now() + 900; };
  el.addEventListener('pointerdown', hold);
  el.addEventListener('touchstart', hold, {passive: true});
  el.addEventListener('input', hold);
});

function onSliderInput(id, text) {
  document.getElementById(id).textContent = text;
}

function checkWarn() {
  const t = +document.getElementById('rngTarget').value;
  const c = +document.getElementById('rngCap').value;
  document.getElementById('speedWarn').classList.toggle('show', t > 65 || c > 65);
}

async function sendCtrl(payload) {
  try {
    const r = await fetch('/api/control', {
      method: 'POST',
      headers: {'Content-Type': 'application/json'},
      body: JSON.stringify(payload)
    });
    if (r.ok) {
      render(await r.json());
    }
  } catch (e) {}
}

function toggleEstop() {
  sendCtrl({action: state.eStop ? 'clear_estop' : 'estop'});
}

function render(s) {
  state = s;
  const badge = document.getElementById('statusBadge');
  if (s.eStop) {
    badge.textContent = 'E-STOP';
    badge.className = 'badge stop';
  } else if (s.pedalInterlocked) {
    badge.textContent = 'Pedal Locked';
    badge.className = 'badge warn';
  } else if (s.driving) {
    badge.textContent = 'Driving ' + s.currentDutyPct + '%';
    badge.className = 'badge go';
  } else {
    badge.textContent = 'Ready';
    badge.className = 'badge';
  }

  document.getElementById('interlockAlert').classList.toggle('show', !!s.pedalInterlocked);
  document.getElementById('lowBattAlert').classList.toggle('show', !!s.lowBattery);

  const packConnected = s.batteryVoltage >= 3.0;
  document.getElementById('battPct').textContent = packConnected ? (s.batteryPct + '%') : 'USB Bench';
  document.getElementById('battV').textContent = packConnected ? (s.batteryVoltage.toFixed(2) + ' V') : '0.00 V';
  const bar = document.getElementById('battBar');
  bar.style.width = (packConnected ? s.batteryPct : 0) + '%';
  bar.style.background = s.lowBattery ? 'var(--red)' : (s.batteryPct < 30 ? 'var(--amber)' : 'var(--green)');

  document.getElementById('dutyLine').textContent =
    'Motor: ' + s.currentDutyPct + '% (' + s.direction + ') \u2022 Audio: ' +
    (s.audioReady ? 'SD ready' : 'UART active');

  const btnGo = document.getElementById('btnGo');
  btnGo.disabled = !!s.eStop;
  btnGo.textContent = s.driving ? 'Gentle Stop' : 'Gentle Go';
  btnGo.classList.toggle('active', !!s.driving);

  const btnEstop = document.getElementById('btnEstop');
  btnEstop.textContent = s.eStop ? 'Resume (Clear E-Stop)' : 'E-STOP';
  btnEstop.classList.toggle('latched', !!s.eStop);

  document.getElementById('modeGoStop').classList.toggle('selected', s.mode === 'go_stop_domes');
  document.getElementById('modeTap').classList.toggle('selected', s.mode === 'tap_to_cruise');
  document.getElementById('modePedal').classList.toggle('selected', s.mode === 'foot_pedal');

  document.getElementById('dirFwd').classList.toggle('selected', s.direction === 'forward');
  document.getElementById('dirRev').classList.toggle('selected', s.direction === 'reverse');
  document.getElementById('dirFwd').disabled = !!s.physicalReverseLocked;
  document.getElementById('dirRev').disabled = !!s.physicalReverseLocked;
  document.getElementById('revLockNote').style.display = s.physicalReverseLocked ? 'block' : 'none';

  document.getElementById('preCalm').classList.toggle('selected', s.speedCapPct === 45 && s.targetSpeedPct === 40);
  document.getElementById('preTrack').classList.toggle('selected', s.speedCapPct === 55 && s.targetSpeedPct === 50);
  document.getElementById('preSibling').classList.toggle('selected', s.speedCapPct === 70 && s.targetSpeedPct === 65);

  if (Date.now() > interactingUntil) {
    document.getElementById('rngTarget').value = s.targetSpeedPct;
    document.getElementById('lblTarget').textContent = s.targetSpeedPct + '%';
    document.getElementById('rngCap').value = s.speedCapPct;
    document.getElementById('lblCap').textContent = s.speedCapPct + '%';
    document.getElementById('rngStart').value = s.softStartMs;
    document.getElementById('lblStart').textContent = s.softStartMs + ' ms';
    document.getElementById('rngVol').max = s.sensoryMaxVolume;
    document.getElementById('rngVol').value = s.volume;
    document.getElementById('lblVol').textContent = s.volume + ' / ' + s.sensoryMaxVolume;
    document.getElementById('rngMaxVol').value = s.sensoryMaxVolume;
    document.getElementById('lblMaxVol').textContent = s.sensoryMaxVolume;
    checkWarn();
  }
}

async function poll() {
  try {
    const r = await fetch('/api/status');
    if (r.ok) {
      render(await r.json());
    }
  } catch (e) {}
}

poll();
setInterval(poll, 500);
</script>
</body>
</html>
)HTML";
