#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
static auto stringToVector (const juce::String& s)
{
    std::vector<std::byte> result (s.getNumBytesAsUTF8());
    std::memcpy (result.data(), s.toRawUTF8(), result.size());
    return result;
}

//==============================================================================
static juce::String getHtml()
{
    return juce::String (R"rawhtml(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>MODE THROW</title>
<style>
  @import url('https://fonts.googleapis.com/css2?family=Oswald:wght@300;400;700&family=Inter:wght@300;400;600&display=swap');

  * { margin: 0; padding: 0; box-sizing: border-box; user-select: none; -webkit-user-select: none; }

  body {
    font-family: 'Inter', -apple-system, sans-serif;
    background: #090909;
    width: 100vw;
    height: 100vh;
    overflow: hidden;
    position: relative;
  }

  body::before {
    content: '';
    position: absolute;
    inset: 0;
    background-image: url("data:image/svg+xml,%3Csvg viewBox='0 0 256 256' xmlns='http://www.w3.org/2000/svg'%3E%3Cfilter id='n'%3E%3CfeTurbulence type='fractalNoise' baseFrequency='0.9' numOctaves='4' stitchTiles='stitch'/%3E%3C/filter%3E%3Crect width='100%25' height='100%25' filter='url(%23n)' opacity='0.06'/%3E%3C/svg%3E");
    opacity: 0.5;
    pointer-events: none;
    z-index: 0;
  }

  body::after {
    content: '';
    position: absolute;
    top: -60px;
    left: 50%;
    transform: translateX(-50%);
    width: 500px;
    height: 120px;
    background: radial-gradient(ellipse, rgba(255,100,20,0.12) 0%, transparent 70%);
    pointer-events: none;
    z-index: 0;
  }

  .plugin {
    position: relative;
    z-index: 1;
    width: 100%;
    height: 100%;
    display: flex;
    flex-direction: column;
    padding: 14px 16px 10px;
  }

  /* ===== HEADER ===== */
  .hdr {
    display: flex;
    align-items: flex-end;
    justify-content: space-between;
    margin-bottom: 12px;
    flex-shrink: 0;
  }

  .brand-sub {
    font-family: 'Inter', sans-serif;
    font-weight: 300;
    font-size: 8px;
    letter-spacing: 4px;
    text-transform: uppercase;
    color: rgba(255,255,255,0.2);
    margin-bottom: 2px;
  }

  .brand-name {
    font-family: 'Oswald', 'Impact', sans-serif;
    font-weight: 700;
    font-size: 30px;
    text-transform: uppercase;
    letter-spacing: 5px;
    background: linear-gradient(180deg, #ffb347 0%, #ff8c2e 30%, #e85a0a 60%, #c0350a 100%);
    -webkit-background-clip: text;
    -webkit-text-fill-color: transparent;
    background-clip: text;
    filter: drop-shadow(0 0 20px rgba(255,100,20,0.35));
    line-height: 1;
  }

  .hdr-right {
    display: flex;
    gap: 6px;
    align-items: center;
  }

  .hdr-knob-wrap {
    display: flex;
    flex-direction: column;
    align-items: center;
    padding: 6px 10px 4px;
    background: rgba(255,255,255,0.02);
    border: 1px solid rgba(255,255,255,0.04);
    border-radius: 6px;
  }

  /* ===== DIVIDER ===== */
  .divider {
    height: 1px;
    background: linear-gradient(90deg, transparent 0%, rgba(255,120,20,0.2) 15%, rgba(255,120,20,0.4) 50%, rgba(255,120,20,0.2) 85%, transparent 100%);
    margin-bottom: 12px;
    flex-shrink: 0;
  }

  /* ===== MAIN BODY ===== */
  .body {
    flex: 1;
    display: flex;
    gap: 8px;
    min-height: 0;
  }

  .sec {
    border-radius: 8px;
    display: flex;
    flex-direction: column;
    overflow: hidden;
    position: relative;
  }

  .sec::before {
    content: '';
    position: absolute;
    top: 0;
    left: 20%;
    right: 20%;
    height: 1px;
    background: linear-gradient(90deg, transparent, rgba(255,120,20,0.25), transparent);
    z-index: 1;
  }

  .sec-inner {
    width: 100%;
    height: 100%;
    display: flex;
    flex-direction: column;
    align-items: center;
    padding: 10px 10px 8px;
    background: linear-gradient(180deg, rgba(255,255,255,0.03) 0%, rgba(255,255,255,0.012) 100%);
    border: 1px solid rgba(255,255,255,0.045);
    border-radius: 8px;
    transition: opacity 0.2s;
  }

  .sec.bypassed .sec-content { opacity: 0.25; pointer-events: none; }
  .sec.bypassed .sec-title { opacity: 0.4; }

  .sec-reverb { width: 128px; }
  .sec-mod { flex: 1; }
  .sec-filter { width: 180px; }
  .sec-ott { width: 116px; }

  /* ===== SECTION HEADER (title + power) ===== */
  .sec-hdr {
    display: flex;
    align-items: center;
    justify-content: center;
    gap: 6px;
    margin-bottom: 8px;
    flex-shrink: 0;
    width: 100%;
  }

  .sec-title {
    font-family: 'Oswald', sans-serif;
    font-weight: 300;
    font-size: 10px;
    letter-spacing: 3px;
    text-transform: uppercase;
    color: rgba(255,160,60,0.5);
    text-align: center;
  }

  /* ===== POWER BUTTON ===== */
  .pwr-btn {
    width: 16px;
    height: 16px;
    border-radius: 50%;
    border: 1px solid rgba(255,255,255,0.1);
    background: transparent;
    cursor: pointer;
    display: flex;
    align-items: center;
    justify-content: center;
    padding: 0;
    outline: none;
    transition: all 0.15s;
    flex-shrink: 0;
  }

  .pwr-btn:hover { border-color: rgba(255,120,20,0.4); }

  .pwr-btn.on {
    border-color: rgba(255,120,20,0.5);
    background: rgba(255,120,20,0.08);
  }

  .pwr-btn.on svg { stroke: #ff8c2e; filter: drop-shadow(0 0 3px rgba(255,120,20,0.5)); }
  .pwr-btn.off svg { stroke: rgba(255,255,255,0.2); }

  .sec-content {
    display: flex;
    flex-direction: column;
    align-items: center;
    gap: 4px;
    flex: 1;
    justify-content: center;
    width: 100%;
  }

  /* ===== MOD ENGINE LAYOUT ===== */
  .mod-layout {
    display: flex;
    align-items: flex-start;
    justify-content: center;
    gap: 20px;
    width: 100%;
  }

  .mod-character-wrap {
    display: flex;
    flex-direction: column;
    align-items: center;
  }

  .char-spectrum {
    display: flex;
    gap: 2px;
    margin-top: 2px;
    width: 60px;
  }

  .char-spectrum .cbar {
    flex: 1;
    height: 3px;
    border-radius: 1.5px;
  }

  .char-spectrum .cbar:nth-child(1) { background: linear-gradient(90deg, rgba(100,180,255,0.5), rgba(100,180,255,0.12)); }
  .char-spectrum .cbar:nth-child(2) { background: rgba(180,120,255,0.25); }
  .char-spectrum .cbar:nth-child(3) { background: linear-gradient(90deg, rgba(255,120,60,0.12), rgba(255,120,60,0.5)); }

  .char-labels {
    display: flex;
    justify-content: space-between;
    width: 66px;
    margin-top: 3px;
  }

  .char-labels span {
    font-family: 'Inter', sans-serif;
    font-weight: 600;
    font-size: 7px;
    letter-spacing: 0.5px;
  }

  .char-labels span:nth-child(1) { color: rgba(100,180,255,0.45); }
  .char-labels span:nth-child(2) { color: rgba(180,120,255,0.35); }
  .char-labels span:nth-child(3) { color: rgba(255,120,60,0.45); }

  .mod-right {
    display: flex;
    flex-direction: column;
    align-items: center;
    gap: 6px;
  }

  .mod-bars {
    display: flex;
    gap: 14px;
    align-items: flex-end;
  }

  /* ===== ARC KNOB STYLES ===== */
  .knob-wrap {
    display: flex;
    flex-direction: column;
    align-items: center;
    cursor: pointer;
  }

  .knob-wrap svg { display: block; }

  .knob-val {
    font-family: 'Oswald', sans-serif;
    font-weight: 400;
    font-size: 11px;
    color: #e8933a;
    text-align: center;
    margin-top: 3px;
    min-height: 14px;
    line-height: 14px;
  }

  .knob-label {
    font-family: 'Inter', sans-serif;
    font-weight: 400;
    font-size: 7px;
    letter-spacing: 1.5px;
    text-transform: uppercase;
    color: rgba(255,255,255,0.3);
    text-align: center;
    margin-top: 1px;
  }

  .knob-wrap.large .knob-val {
    font-size: 13px;
    font-weight: 700;
    color: #ff8c2e;
    text-shadow: 0 0 10px rgba(255,120,20,0.25);
    margin-top: 3px;
  }

  .knob-wrap.large .knob-label {
    font-size: 8px;
    letter-spacing: 2px;
    color: rgba(255,255,255,0.35);
    margin-top: 2px;
  }

  .knob-wrap.hdr-knob .knob-val {
    font-size: 10px;
    color: rgba(255,200,150,0.8);
    margin-top: 2px;
  }

  .knob-wrap.hdr-knob .knob-label {
    font-size: 7px;
    color: rgba(255,255,255,0.25);
  }

  /* ===== VERTICAL BAR SLIDER ===== */
  .bar-wrap {
    display: flex;
    flex-direction: column;
    align-items: center;
    cursor: pointer;
    gap: 0;
  }

  .bar-val {
    font-family: 'Oswald', sans-serif;
    font-weight: 400;
    font-size: 10px;
    color: #e8933a;
    text-align: center;
    min-height: 13px;
    line-height: 13px;
    margin-bottom: 3px;
  }

  .bar-track-outer {
    position: relative;
    width: 6px;
    border-radius: 3px;
    background: rgba(255,255,255,0.05);
    overflow: visible;
  }

  .bar-fill {
    position: absolute;
    bottom: 0;
    left: 0;
    width: 100%;
    border-radius: 3px;
    background: linear-gradient(0deg, #e8600a, #ffb347);
  }

  .bar-fill-bipolar {
    position: absolute;
    left: 0;
    width: 100%;
    border-radius: 3px;
    background: linear-gradient(0deg, #e8600a, #ffb347);
  }

  .bar-glow {
    position: absolute;
    left: -3px;
    width: 12px;
    border-radius: 6px;
    background: rgba(255,120,20,0.15);
    filter: blur(4px);
    pointer-events: none;
  }

  .bar-center-line {
    position: absolute;
    left: -1px;
    width: 8px;
    height: 1px;
    background: rgba(255,255,255,0.12);
    top: 50%;
  }

  .bar-label {
    font-family: 'Inter', sans-serif;
    font-weight: 400;
    font-size: 7px;
    letter-spacing: 1px;
    text-transform: uppercase;
    color: rgba(255,255,255,0.3);
    text-align: center;
    margin-top: 4px;
  }

  /* ===== FILTER SECTION ===== */
  .filter-top {
    display: flex;
    gap: 8px;
    justify-content: center;
  }

  .mode-toggle {
    display: flex;
    gap: 3px;
    margin: 4px 0;
  }

  .mode-btn {
    font-family: 'Oswald', sans-serif;
    font-weight: 400;
    font-size: 9px;
    letter-spacing: 2px;
    padding: 3px 9px;
    border: 1px solid rgba(255,255,255,0.06);
    border-radius: 4px;
    background: rgba(255,255,255,0.02);
    color: rgba(255,255,255,0.3);
    cursor: pointer;
    transition: all 0.15s;
    outline: none;
  }

  .mode-btn:hover {
    border-color: rgba(255,120,20,0.25);
    color: rgba(255,255,255,0.5);
  }

  .mode-btn.active {
    background: rgba(255,120,20,0.12);
    border-color: rgba(255,120,20,0.35);
    color: #ff8c2e;
    text-shadow: 0 0 8px rgba(255,120,20,0.25);
  }

  /* ===== FOOTER ===== */
  .ftr {
    margin-top: 8px;
    text-align: center;
    font-family: 'Inter', sans-serif;
    font-weight: 300;
    font-size: 8px;
    color: rgba(255,255,255,0.1);
    letter-spacing: 3px;
    text-transform: uppercase;
    flex-shrink: 0;
  }

  .ftr .arrow {
    color: rgba(255,120,20,0.2);
    margin: 0 3px;
    font-size: 7px;
  }
</style>
</head>
<body>

<div class="plugin">
  <header class="hdr">
    <div class="brand">
      <div class="brand-sub">performance enhancing sounds</div>
      <div class="brand-name">MODE THROW</div>
    </div>
    <div class="hdr-right">
      <div class="hdr-knob-wrap" id="k-dryWet"></div>
      <div class="hdr-knob-wrap" id="k-outputGain"></div>
    </div>
  </header>

  <div class="divider"></div>

  <div class="body">
    <!-- REVERB -->
    <div class="sec sec-reverb" id="sec-reverb">
      <div class="sec-inner">
        <div class="sec-hdr">
          <button class="pwr-btn on" id="pwr-reverb" onclick="toggleBypass('reverb')">
            <svg width="10" height="10" viewBox="0 0 10 10" fill="none"><line x1="5" y1="0.8" x2="5" y2="4" stroke-width="1.5" stroke-linecap="round"/><path d="M3 2.5A3 3 0 1 0 7 2.5" stroke-width="1.2" fill="none" stroke-linecap="round"/></svg>
          </button>
          <div class="sec-title">REVERB</div>
        </div>
        <div class="sec-content">
          <div id="k-reverbSize"></div>
          <div id="k-reverbDamping"></div>
        </div>
      </div>
    </div>

    <!-- MOD ENGINE -->
    <div class="sec sec-mod" id="sec-mod">
      <div class="sec-inner">
        <div class="sec-hdr">
          <button class="pwr-btn on" id="pwr-mod" onclick="toggleBypass('mod')">
            <svg width="10" height="10" viewBox="0 0 10 10" fill="none"><line x1="5" y1="0.8" x2="5" y2="4" stroke-width="1.5" stroke-linecap="round"/><path d="M3 2.5A3 3 0 1 0 7 2.5" stroke-width="1.2" fill="none" stroke-linecap="round"/></svg>
          </button>
          <div class="sec-title">MOD ENGINE</div>
        </div>
        <div class="sec-content">
          <div class="mod-layout">
            <div class="mod-character-wrap">
              <div id="k-modCharacter"></div>
              <div class="char-spectrum">
                <div class="cbar"></div>
                <div class="cbar"></div>
                <div class="cbar"></div>
              </div>
              <div class="char-labels">
                <span>CHR</span>
                <span>FLG</span>
                <span>PHS</span>
              </div>
            </div>
            <div class="mod-right">
              <div id="k-modRate"></div>
              <div class="mod-bars">
                <div id="b-modDepth"></div>
                <div id="b-modFeedback"></div>
                <div id="b-modWidth"></div>
              </div>
            </div>
          </div>
        </div>
      </div>
    </div>

    <!-- FILTER -->
    <div class="sec sec-filter" id="sec-filter">
      <div class="sec-inner">
        <div class="sec-hdr">
          <button class="pwr-btn on" id="pwr-filter" onclick="toggleBypass('filter')">
            <svg width="10" height="10" viewBox="0 0 10 10" fill="none"><line x1="5" y1="0.8" x2="5" y2="4" stroke-width="1.5" stroke-linecap="round"/><path d="M3 2.5A3 3 0 1 0 7 2.5" stroke-width="1.2" fill="none" stroke-linecap="round"/></svg>
          </button>
          <div class="sec-title">FILTER</div>
        </div>
        <div class="sec-content">
          <div class="filter-top">
            <div id="k-filterCutoff"></div>
            <div id="k-filterResonance"></div>
          </div>
          <div class="mode-toggle" id="filterModeToggle">
            <button class="mode-btn active" onclick="setFilterMode(0)">LP</button>
            <button class="mode-btn" onclick="setFilterMode(0.5)">BP</button>
            <button class="mode-btn" onclick="setFilterMode(1)">HP</button>
          </div>
          <div id="b-filterLfoAmount"></div>
        </div>
      </div>
    </div>

    <!-- OTT -->
    <div class="sec sec-ott" id="sec-ott">
      <div class="sec-inner">
        <div class="sec-hdr">
          <button class="pwr-btn on" id="pwr-ott" onclick="toggleBypass('ott')">
            <svg width="10" height="10" viewBox="0 0 10 10" fill="none"><line x1="5" y1="0.8" x2="5" y2="4" stroke-width="1.5" stroke-linecap="round"/><path d="M3 2.5A3 3 0 1 0 7 2.5" stroke-width="1.2" fill="none" stroke-linecap="round"/></svg>
          </button>
          <div class="sec-title">OTT</div>
        </div>
        <div class="sec-content">
          <div id="k-ottAmount"></div>
        </div>
      </div>
    </div>
  </div>

  <footer class="ftr">
    <span>REVERB</span> <span class="arrow">&#9656;</span>
    <span>MOD</span> <span class="arrow">&#9656;</span>
    <span>FILTER</span> <span class="arrow">&#9656;</span>
    <span>OTT</span> <span class="arrow">&#9656;</span>
    <span>OUT</span>
  </footer>
</div>

)rawhtml") + R"rawjs(
<script>
// ==================== NATIVE BRIDGE ====================
var __promiseId = 0, __promises = {}, ready = false, dragging = {};

function init() {
  if (!window.__JUCE__ || !window.__JUCE__.backend) { setTimeout(init, 50); return; }
  window.__JUCE__.backend.addEventListener("__juce__complete", function(data) {
    if (__promises[data.promiseId]) { __promises[data.promiseId](data.result); delete __promises[data.promiseId]; }
  });
  ready = true;
  createAllControls();
  syncFromBackend();
}

function callNative(name) {
  var args = Array.prototype.slice.call(arguments, 1);
  var id = __promiseId++;
  var p = new Promise(function(resolve) { __promises[id] = resolve; });
  window.__JUCE__.backend.emitEvent("__juce__invoke", { name: name, params: args, resultId: id });
  return p;
}

// ==================== PARAM METADATA ====================
var paramInfo = {
  reverbSize:      { label: "SIZE",      min: 0, max: 1, skew: 1, fmt: "pct" },
  reverbDamping:   { label: "DAMP",      min: 0, max: 1, skew: 1, fmt: "pct" },
  modCharacter:    { label: "CHARACTER", min: 0, max: 1, skew: 1, fmt: "pct" },
  modRate:         { label: "RATE",      min: 0.01, max: 20, skew: 0.3, fmt: "hz" },
  modDepth:        { label: "DEPTH",     min: 0, max: 1, skew: 1, fmt: "pct" },
  modFeedback:     { label: "FEEDBACK",  min: -1, max: 1, skew: 1, fmt: "pctSigned" },
  modWidth:        { label: "WIDTH",     min: 0, max: 1, skew: 1, fmt: "pct" },
  filterCutoff:    { label: "CUTOFF",    min: 20, max: 20000, skew: 0.25, fmt: "freq" },
  filterResonance: { label: "RESO",      min: 0, max: 1, skew: 1, fmt: "pct" },
  filterLfoAmount: { label: "LFO AMT",   min: 0, max: 1, skew: 1, fmt: "pct" },
  ottAmount:       { label: "AMOUNT",    min: 0, max: 1, skew: 1, fmt: "pct" },
  dryWet:          { label: "DRY/WET",   min: 0, max: 1, skew: 1, fmt: "pct" },
  outputGain:      { label: "OUTPUT",    min: -24, max: 12, skew: 1, fmt: "db" }
};

function denorm(id, norm) {
  var p = paramInfo[id];
  if (p.skew === 1) return p.min + (p.max - p.min) * norm;
  return p.min + (p.max - p.min) * Math.pow(norm, 1.0 / p.skew);
}

function formatVal(id, norm) {
  var p = paramInfo[id];
  var v = denorm(id, norm);
  switch (p.fmt) {
    case "pct": return Math.round(v * 100) + "%";
    case "pctSigned": return (v >= 0 ? "+" : "") + Math.round(v * 100) + "%";
    case "hz": return v < 1 ? v.toFixed(2) + " Hz" : v < 10 ? v.toFixed(1) + " Hz" : Math.round(v) + " Hz";
    case "freq":
      if (v >= 10000) return (v/1000).toFixed(1) + "k";
      if (v >= 1000) return (v/1000).toFixed(1) + "k";
      return Math.round(v) + " Hz";
    case "db": return (v >= 0 ? "+" : "") + v.toFixed(1) + " dB";
    default: return Math.round(norm * 100) + "%";
  }
}

// ==================== SVG ARC MATH ====================
var NS = "http://www.w3.org/2000/svg";

function polar(cx, cy, r, deg) {
  var rad = (deg - 90) * Math.PI / 180;
  return { x: cx + r * Math.cos(rad), y: cy + r * Math.sin(rad) };
}

function arcPath(cx, cy, r, startDeg, endDeg) {
  if (Math.abs(endDeg - startDeg) < 0.5) return "";
  var s = polar(cx, cy, r, startDeg);
  var e = polar(cx, cy, r, endDeg);
  var large = (endDeg - startDeg) > 180 ? 1 : 0;
  return "M " + s.x.toFixed(2) + " " + s.y.toFixed(2) +
         " A " + r + " " + r + " 0 " + large + " 1 " + e.x.toFixed(2) + " " + e.y.toFixed(2);
}

function angleToValue(angle) {
  if (angle >= 225) return Math.min(1, (angle - 225) / 270);
  if (angle <= 135) return Math.min(1, (angle + 135) / 270);
  return angle <= 180 ? 1.0 : 0.0;
}

function getAngle(e, el) {
  var r = el.getBoundingClientRect();
  var dx = e.clientX - (r.left + r.width / 2);
  var dy = e.clientY - (r.top + r.height / 2);
  var a = Math.atan2(dx, -dy) * 180 / Math.PI;
  if (a < 0) a += 360;
  return a;
}

// ==================== ARC KNOB ====================
var knobs = {};

function createKnob(parentId, paramId, size, cssClass) {
  var parent = document.getElementById(parentId);
  if (!parent) return;

  var wrap = document.createElement("div");
  wrap.className = "knob-wrap" + (cssClass ? " " + cssClass : "");

  var s = size;
  var r = s / 2 - 5;
  var cx = s / 2, cy = s / 2;
  var strokeW = size >= 64 ? 3 : 2.5;

  var svg = document.createElementNS(NS, "svg");
  svg.setAttribute("viewBox", "0 0 " + s + " " + s);
  svg.setAttribute("width", s);
  svg.setAttribute("height", s);

  var defs = document.createElementNS(NS, "defs");
  var grad = document.createElementNS(NS, "linearGradient");
  grad.id = "fg-" + paramId;
  grad.setAttribute("x1", "0%"); grad.setAttribute("y1", "0%");
  grad.setAttribute("x2", "100%"); grad.setAttribute("y2", "100%");
  var s1 = document.createElementNS(NS, "stop");
  s1.setAttribute("offset", "0%"); s1.setAttribute("stop-color", "#ffb347");
  var s2 = document.createElementNS(NS, "stop");
  s2.setAttribute("offset", "100%"); s2.setAttribute("stop-color", "#e8600a");
  grad.appendChild(s1); grad.appendChild(s2);
  defs.appendChild(grad);
  svg.appendChild(defs);

  var track = document.createElementNS(NS, "path");
  track.setAttribute("d", arcPath(cx, cy, r, 225, 225 + 270));
  track.setAttribute("stroke", "rgba(255,255,255,0.06)");
  track.setAttribute("stroke-width", strokeW);
  track.setAttribute("fill", "none");
  track.setAttribute("stroke-linecap", "round");
  svg.appendChild(track);

  var glowArc = document.createElementNS(NS, "path");
  glowArc.setAttribute("stroke", "rgba(255,120,20,0.2)");
  glowArc.setAttribute("stroke-width", strokeW + 4);
  glowArc.setAttribute("fill", "none");
  glowArc.setAttribute("stroke-linecap", "round");
  glowArc.style.filter = "blur(4px)";
  svg.appendChild(glowArc);

  var valueArc = document.createElementNS(NS, "path");
  valueArc.setAttribute("stroke", "url(#fg-" + paramId + ")");
  valueArc.setAttribute("stroke-width", strokeW);
  valueArc.setAttribute("fill", "none");
  valueArc.setAttribute("stroke-linecap", "round");
  svg.appendChild(valueArc);

  var dot = document.createElementNS(NS, "circle");
  dot.setAttribute("r", size >= 64 ? "3.5" : "2.5");
  dot.setAttribute("fill", "#fff");
  dot.style.filter = "drop-shadow(0 0 3px rgba(255,255,255,0.6))";
  svg.appendChild(dot);

  wrap.appendChild(svg);

  var valDiv = document.createElement("div");
  valDiv.className = "knob-val";
  wrap.appendChild(valDiv);

  var labelDiv = document.createElement("div");
  labelDiv.className = "knob-label";
  labelDiv.textContent = paramInfo[paramId].label;
  wrap.appendChild(labelDiv);

  parent.appendChild(wrap);

  var knob = { paramId: paramId, type: "arc", value: 0.5, svg: svg, valueArc: valueArc, glowArc: glowArc, dot: dot, valDiv: valDiv, cx: cx, cy: cy, r: r, size: s };
  knobs[paramId] = knob;
  updateArcVisual(knob);
  attachArcEvents(knob, svg);
}

function updateArcVisual(k) {
  var endDeg = 225 + k.value * 270;
  var path = arcPath(k.cx, k.cy, k.r, 225, endDeg);
  if (k.value > 0.005) {
    k.valueArc.setAttribute("d", path);
    k.glowArc.setAttribute("d", path);
    k.valueArc.style.display = "";
    k.glowArc.style.display = "";
  } else {
    k.valueArc.style.display = "none";
    k.glowArc.style.display = "none";
  }
  var pos = polar(k.cx, k.cy, k.r, endDeg);
  k.dot.setAttribute("cx", pos.x.toFixed(2));
  k.dot.setAttribute("cy", pos.y.toFixed(2));
  k.valDiv.textContent = formatVal(k.paramId, k.value);
}

function attachArcEvents(knob, el) {
  var isDragging = false;
  el.addEventListener("pointerdown", function(e) {
    e.preventDefault();
    isDragging = true;
    dragging[knob.paramId] = true;
    el.setPointerCapture(e.pointerId);
    callNative("paramDragStart", knob.paramId);
    var angle = getAngle(e, el);
    knob.value = Math.max(0, Math.min(1, angleToValue(angle)));
    updateArcVisual(knob);
    callNative("setParam", knob.paramId, knob.value);
  });
  el.addEventListener("pointermove", function(e) {
    if (!isDragging) return;
    var angle = getAngle(e, el);
    knob.value = Math.max(0, Math.min(1, angleToValue(angle)));
    updateArcVisual(knob);
    callNative("setParam", knob.paramId, knob.value);
  });
  var end = function() { if (!isDragging) return; isDragging = false; dragging[knob.paramId] = false; callNative("paramDragEnd", knob.paramId); };
  el.addEventListener("pointerup", end);
  el.addEventListener("pointercancel", end);
}

// ==================== VERTICAL BAR SLIDER ====================
function createBar(parentId, paramId, height, bipolar) {
  var parent = document.getElementById(parentId);
  if (!parent) return;

  var wrap = document.createElement("div");
  wrap.className = "bar-wrap";

  var valDiv = document.createElement("div");
  valDiv.className = "bar-val";
  wrap.appendChild(valDiv);

  var trackOuter = document.createElement("div");
  trackOuter.className = "bar-track-outer";
  trackOuter.style.height = height + "px";

  var glow = document.createElement("div");
  glow.className = "bar-glow";
  trackOuter.appendChild(glow);

  var fill;
  if (bipolar) {
    var centerLine = document.createElement("div");
    centerLine.className = "bar-center-line";
    trackOuter.appendChild(centerLine);
    fill = document.createElement("div");
    fill.className = "bar-fill-bipolar";
    trackOuter.appendChild(fill);
  } else {
    fill = document.createElement("div");
    fill.className = "bar-fill";
    trackOuter.appendChild(fill);
  }

  wrap.appendChild(trackOuter);

  var labelDiv = document.createElement("div");
  labelDiv.className = "bar-label";
  labelDiv.textContent = paramInfo[paramId].label;
  wrap.appendChild(labelDiv);

  parent.appendChild(wrap);

  var knob = { paramId: paramId, type: "bar", value: 0.5, bipolar: !!bipolar, valDiv: valDiv, fill: fill, glow: glow, trackOuter: trackOuter, height: height };
  knobs[paramId] = knob;
  updateBarVisual(knob);
  attachBarEvents(knob, trackOuter);
}

function updateBarVisual(k) {
  k.valDiv.textContent = formatVal(k.paramId, k.value);
  var h = k.height;
  if (k.bipolar) {
    var mid = h / 2;
    if (k.value >= 0.5) {
      var top = mid - (k.value - 0.5) * h;
      var bh = (k.value - 0.5) * h;
      k.fill.style.top = top + "px";
      k.fill.style.bottom = "auto";
      k.fill.style.height = bh + "px";
      k.glow.style.top = top + "px";
      k.glow.style.bottom = "auto";
      k.glow.style.height = bh + "px";
    } else {
      var bh2 = (0.5 - k.value) * h;
      k.fill.style.top = mid + "px";
      k.fill.style.bottom = "auto";
      k.fill.style.height = bh2 + "px";
      k.glow.style.top = mid + "px";
      k.glow.style.bottom = "auto";
      k.glow.style.height = bh2 + "px";
    }
  } else {
    var pct = k.value * 100;
    k.fill.style.height = pct + "%";
    k.glow.style.height = pct + "%";
    k.glow.style.bottom = "0";
  }
}

function attachBarEvents(knob, el) {
  var isDragging = false;
  function valFromY(e) {
    var r = el.getBoundingClientRect();
    var y = e.clientY - r.top;
    return Math.max(0, Math.min(1, 1 - y / r.height));
  }
  el.addEventListener("pointerdown", function(e) {
    e.preventDefault();
    isDragging = true;
    dragging[knob.paramId] = true;
    el.setPointerCapture(e.pointerId);
    callNative("paramDragStart", knob.paramId);
    knob.value = valFromY(e);
    updateBarVisual(knob);
    callNative("setParam", knob.paramId, knob.value);
  });
  el.addEventListener("pointermove", function(e) {
    if (!isDragging) return;
    knob.value = valFromY(e);
    updateBarVisual(knob);
    callNative("setParam", knob.paramId, knob.value);
  });
  var end = function() { if (!isDragging) return; isDragging = false; dragging[knob.paramId] = false; callNative("paramDragEnd", knob.paramId); };
  el.addEventListener("pointerup", end);
  el.addEventListener("pointercancel", end);
}

// ==================== POWER / BYPASS ====================
var bypassState = { reverb: false, mod: false, filter: false, ott: false };

function toggleBypass(section) {
  bypassState[section] = !bypassState[section];
  var paramName = section + "Bypass";
  var normVal = bypassState[section] ? 1 : 0;
  callNative("paramDragStart", paramName);
  callNative("setParam", paramName, normVal);
  callNative("paramDragEnd", paramName);
  updateBypassUI(section);
}

function updateBypassUI(section) {
  var btn = document.getElementById("pwr-" + section);
  var sec = document.getElementById("sec-" + section);
  if (bypassState[section]) {
    btn.className = "pwr-btn off";
    sec.classList.add("bypassed");
  } else {
    btn.className = "pwr-btn on";
    sec.classList.remove("bypassed");
  }
}

// ==================== FILTER MODE TOGGLE ====================
function setFilterMode(normVal) {
  callNative("paramDragStart", "filterMode");
  callNative("setParam", "filterMode", normVal);
  callNative("paramDragEnd", "filterMode");
  updateFilterModeUI(normVal);
}

function updateFilterModeUI(normVal) {
  var btns = document.querySelectorAll("#filterModeToggle .mode-btn");
  for (var i = 0; i < btns.length; i++) {
    var btnVal = parseFloat(btns[i].getAttribute("onclick").match(/[\d.]+/)[0]);
    btns[i].classList.toggle("active", Math.abs(btnVal - normVal) < 0.1);
  }
}

// ==================== CREATE ALL CONTROLS ====================
function createAllControls() {
  // Header
  createKnob("k-dryWet", "dryWet", 38, "hdr-knob");
  createKnob("k-outputGain", "outputGain", 38, "hdr-knob");

  // Reverb — arcs
  createKnob("k-reverbSize", "reverbSize", 50, "");
  createKnob("k-reverbDamping", "reverbDamping", 50, "");

  // Mod Engine — character arc (hero), rate arc, then bars for depth/fb/width
  createKnob("k-modCharacter", "modCharacter", 70, "large");
  createKnob("k-modRate", "modRate", 46, "");
  createBar("b-modDepth", "modDepth", 52, false);
  createBar("b-modFeedback", "modFeedback", 52, true);
  createBar("b-modWidth", "modWidth", 52, false);

  // Filter — arcs for cutoff/reso, bar for LFO amount
  createKnob("k-filterCutoff", "filterCutoff", 48, "");
  createKnob("k-filterResonance", "filterResonance", 48, "");
  createBar("b-filterLfoAmount", "filterLfoAmount", 46, false);

  // OTT — large arc
  createKnob("k-ottAmount", "ottAmount", 70, "large");
}

// ==================== SYNC ====================
function syncFromBackend() {
  if (!ready) return;
  callNative("getParams").then(function(params) {
    if (!params) return;
    var ids = Object.keys(paramInfo);
    for (var i = 0; i < ids.length; i++) {
      var id = ids[i];
      if (params[id] !== undefined && !dragging[id] && knobs[id]) {
        knobs[id].value = params[id];
        if (knobs[id].type === "arc") updateArcVisual(knobs[id]);
        else updateBarVisual(knobs[id]);
      }
    }
    if (params.filterMode !== undefined) updateFilterModeUI(params.filterMode);

    // Sync bypass states
    var sections = ["reverb", "mod", "filter", "ott"];
    for (var j = 0; j < sections.length; j++) {
      var s = sections[j];
      var bp = params[s + "Bypass"];
      if (bp !== undefined) {
        bypassState[s] = bp > 0.5;
        updateBypassUI(s);
      }
    }
  });
}

// ==================== INIT ====================
init();
</script>

</body>
</html>
)rawjs";
}

//==============================================================================
AudioPluginAudioProcessorEditor::AudioPluginAudioProcessorEditor (AudioPluginAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processorRef (p)
{
    addAndMakeVisible (webComponent);
    webComponent.goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

    setSize (860, 400);
    startTimerHz (5);
}

AudioPluginAudioProcessorEditor::~AudioPluginAudioProcessorEditor()
{
    stopTimer();
}

//==============================================================================
void AudioPluginAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0a0a0a));
}

void AudioPluginAudioProcessorEditor::resized()
{
    webComponent.setBounds (getLocalBounds());
}

void AudioPluginAudioProcessorEditor::timerCallback()
{
    juce::String js = "if(typeof syncFromBackend==='function')syncFromBackend();";
    webComponent.evaluateJavascript (js, nullptr);
}

//==============================================================================
std::optional<juce::WebBrowserComponent::Resource>
AudioPluginAudioProcessorEditor::getResource (const juce::String& url)
{
    if (url == "/" || url == "/index.html")
    {
        return juce::WebBrowserComponent::Resource {
            stringToVector (getHtml()),
            juce::String { "text/html" }
        };
    }

    return std::nullopt;
}
