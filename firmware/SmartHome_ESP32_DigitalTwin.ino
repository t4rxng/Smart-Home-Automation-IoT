/*
 * =================================================================
 * PROJECT: Affordable Smart Home Automation & Energy-Saving System
 * TEAM:    CSE Section B2 (GNIOT) | Mentor: Mrs. Vivekta Singh
 * HARDWARE: ESP32, HLK-LD2410C 24GHz mmWave Radar, CW-020 Relay, LED
 * =================================================================
 */

#include <WiFi.h>
#include <WebServer.h>

#define RADAR_OUT_PIN 27     // HLK-LD2410C 'OUT' pin
#define RELAY_PIN     26     // CW-020 Relay 'IN' & Green LED (+)
#define TOUCH_PIN     4      // Touch override jumper wire
#define TOUCH_THRESH  30     // Capacitive touch threshold

const char* AP_SSID = "SmartHome_ESP32";
const char* AP_PASS = "12345678";

WebServer server(80);

int systemMode = 0;          // 0 = AUTO, 1 = FORCE ON, 2 = FORCE OFF
bool touchOverrideActive = false;
bool radarDetected = false;
bool roomOccupied = false;

unsigned long lastTouchTime = 0;
unsigned long lastLoopTime  = 0;
unsigned long lastSecTick   = 0;
unsigned long vacantSeconds = 0;
unsigned int  triggerCount  = 0;
bool prevOccupiedState      = false;

const char HTML_PART1[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Smart Home mmWave Digital Twin</title>
<style>
:root{--bg:#070b14;--panel:#0f172a;--p2:#131c31;--bd:#1e293b;--tx:#f8fafc;--mt:#94a3b8;--gn:#10b981;--bl:#38bdf8;--rd:#f43f5e}
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;background:radial-gradient(circle at top,#0f1b33 0%,var(--bg) 60%);color:var(--tx);padding:16px;min-height:100vh;display:flex;justify-content:center}
.wrap{width:100%;max-width:780px}
.top{display:flex;justify-content:space-between;align-items:center;gap:10px;margin-bottom:14px;flex-wrap:wrap}
.brand h1{font-size:19px;font-weight:700;background:linear-gradient(90deg,#f8fafc,#38bdf8);-webkit-background-clip:text;-webkit-text-fill-color:transparent}
.brand p{font-size:12px;color:var(--mt);margin-top:2px}
.row{display:flex;align-items:center;gap:8px}
.pill{font-size:11px;font-weight:600;padding:5px 11px;border-radius:999px;background:rgba(16,185,129,.12);color:var(--gn);border:1px solid rgba(16,185,129,.35);display:inline-flex;align-items:center;gap:6px}
.pill.off{background:rgba(244,63,94,.12);color:var(--rd);border-color:rgba(244,63,94,.35)}
.dot{width:7px;height:7px;border-radius:50%;background:currentColor;animation:bl 1.3s infinite}
@keyframes bl{0%,100%{opacity:1}50%{opacity:.3}}
.hero{display:grid;grid-template-columns:1.15fr .85fr;gap:12px;margin-bottom:12px}
.bot{display:grid;grid-template-columns:1fr 1fr;gap:12px}
@media(max-width:660px){.hero,.bot{grid-template-columns:1fr}}
.card{background:rgba(15,23,42,.9);border:1px solid var(--bd);border-radius:16px;padding:14px}
.ch{display:flex;justify-content:space-between;align-items:center;margin-bottom:10px}
.ct{font-size:11px;font-weight:700;text-transform:uppercase;letter-spacing:.7px;color:var(--mt)}
.tag{font-size:11px;padding:2px 8px;border-radius:6px;background:var(--p2);color:var(--bl);border:1px solid var(--bd)}
.stage{background:#080d19;border:1px solid var(--bd);border-radius:12px;padding:8px}
svg#roomSvg{width:100%;height:auto;display:block}
.fan-spin{transform-origin:170px 108px;animation:sp .65s linear infinite}
.fan-stop{transform-origin:170px 108px}
@keyframes sp{from{transform:rotate(0deg)}to{transform:rotate(360deg)}}
.stack{display:flex;flex-direction:column;gap:10px}
.sbox{background:var(--p2);border:1px solid var(--bd);border-radius:12px;padding:11px 12px;display:flex;justify-content:space-between;align-items:center}
.lbl{font-size:11px;color:var(--mt);text-transform:uppercase;letter-spacing:.5px}
.big{font-size:17px;font-weight:700;margin-top:2px}
.hint{font-size:11px;color:var(--mt);margin-top:2px}
.st{font-size:11px;font-weight:700;padding:5px 10px;border-radius:8px;background:rgba(148,163,184,.12);color:var(--mt)}
.sg{background:rgba(16,185,129,.16);color:var(--gn)}
.sr{background:rgba(244,63,94,.16);color:var(--rd)}
.sb{background:rgba(56,189,248,.16);color:var(--bl)}
.cg{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
button.ctrl{background:var(--p2);color:var(--tx);border:1px solid var(--bd);padding:10px 6px;border-radius:10px;font-size:13px;font-weight:600;cursor:pointer}
button.ctrl.oa{background:rgba(56,189,248,.16);border-color:var(--bl);color:var(--bl)}
button.ctrl.oh{background:rgba(16,185,129,.16);border-color:var(--gn);color:var(--gn)}
button.ctrl.ol{background:rgba(244,63,94,.16);border-color:var(--rd);color:var(--rd)}
canvas{width:100%;height:135px;background:#080d19;border:1px solid var(--bd);border-radius:10px;display:block}
.feed{height:135px;overflow-y:auto;background:#080d19;border:1px solid var(--bd);border-radius:10px;padding:8px 10px;font-family:ui-monospace,Menlo,Consolas,monospace;font-size:11.5px;line-height:1.55}
.li{display:flex;gap:7px;padding:2px 0;border-bottom:1px solid rgba(255,255,255,.04)}
.ts{color:#64748b;flex-shrink:0}
.mbtn{background:var(--p2);border:1px solid var(--bd);color:var(--mt);font-size:11px;padding:4px 8px;border-radius:6px;cursor:pointer}
.ft{text-align:center;font-size:11px;color:#64748b;margin-top:12px}
</style>
</head>
)rawliteral";

const char HTML_PART2[] PROGMEM = R"rawliteral(
<body>
<div class="wrap">
  <div class="top">
    <div class="brand">
      <h1>24GHz mmWave Smart Room Digital Twin</h1>
      <p>Autonomous Occupancy Power Control &bull; GNIOT CSE (v3.0)</p>
    </div>
    <div class="row">
      <button class="mbtn" id="pBtn" onclick="togProf()">Load: Hostel (80W)</button>
      <div id="cPill" class="pill"><span class="dot"></span><span id="cTxt">SYNCING</span></div>
    </div>
  </div>
  <div class="hero">
    <div class="card">
      <div class="ch"><span class="ct">Live Room Simulation</span><span id="bTag" class="tag">Scanning...</span></div>
      <div class="stage">
        <svg id="roomSvg" viewBox="0 0 340 215">
          <rect x="10" y="10" width="320" height="195" rx="10" fill="#0b1222" stroke="#1e293b" stroke-width="2"/>
          <polygon id="lGlow" points="272,46 215,185 325,185" fill="rgba(245,158,11,0)"/>
          <rect x="24" y="14" width="44" height="14" rx="3" fill="#1d4ed8" stroke="#60a5fa"/>
          <text x="46" y="24" font-size="7.5" fill="#fff" text-anchor="middle" font-weight="bold">24GHz</text>
          <path id="a1" d="M 32 34 Q 58 55 82 32" fill="none" stroke="#38bdf8" stroke-width="1.8" opacity=".6"/>
          <path id="a2" d="M 24 52 Q 68 86 106 46" fill="none" stroke="#38bdf8" stroke-width="1.8" opacity=".45"/>
          <path id="a3" d="M 18 72 Q 78 118 132 62" fill="none" stroke="#38bdf8" stroke-width="1.8" opacity=".3"/>
          <circle cx="170" cy="108" r="34" fill="none" stroke="#1e293b" stroke-dasharray="3 3"/>
          <g id="fanG" class="fan-stop">
            <rect x="167" y="74" width="6" height="68" rx="3" fill="#475569"/>
            <rect x="136" y="105" width="68" height="6" rx="3" fill="#475569"/>
            <circle cx="170" cy="108" r="7" fill="#94a3b8"/>
          </g>
          <text x="170" y="153" font-size="8.5" fill="#64748b" text-anchor="middle">CEILING FAN</text>
          <line x1="272" y1="10" x2="272" y2="34" stroke="#64748b" stroke-width="2.5"/>
          <path d="M 258 46 L 264 34 L 280 34 L 286 46 Z" fill="#475569"/>
          <circle id="bulbC" cx="272" cy="48" r="6" fill="#334155"/>
          <text x="272" y="64" font-size="8.5" fill="#64748b" text-anchor="middle">ROOM LIGHT</text>
          <rect x="26" y="158" width="94" height="32" rx="4" fill="#1e293b" stroke="#334155"/>
          <rect x="44" y="164" width="34" height="18" rx="2" fill="#0f172a" stroke="#38bdf8"/>
          <g id="pIcon" opacity=".18">
            <circle cx="73" cy="136" r="10" fill="#10b981"/>
            <path d="M 55 157 C 55 147, 91 147, 91 157" fill="#10b981"/>
          </g>
          <text x="73" y="199" font-size="8.5" fill="#64748b" text-anchor="middle">STUDY DESK ZONE</text>
        </svg>
      </div>
    </div>
    <div class="stack">
      <div class="sbox">
        <div><div class="lbl">Presence Sensor (GPIO 27)</div><div id="rTxt" class="big">Connecting...</div><div class="hint">HLK-LD2410C FMCW</div></div>
        <span id="rBdg" class="st">WAIT</span>
      </div>
      <div class="sbox">
        <div><div class="lbl">Relay &amp; Green LED (GPIO 26)</div><div id="lTxt" class="big">--</div><div id="tSub" class="hint">Relay cycles: 0</div></div>
        <span id="lBdg" class="st">OFF</span>
      </div>
      <div class="sbox">
        <div><div class="lbl">Conserved Energy &amp; Cost</div><div id="eTxt" class="big" style="color:var(--gn)">0.00 Wh</div><div id="cSub" class="hint">Saved: &#8377;0.000 | CO2: 0.0g</div></div>
        <span id="vBdg" class="st sb">0s</span>
      </div>
      <div class="card" style="padding:11px">
        <div class="ch" style="margin-bottom:8px"><span class="ct">Control Mode</span><span id="mTag" class="tag">AUTO</span></div>
        <div class="cg">
          <button id="bA" class="ctrl" onclick="sendCmd('/auto')">Auto</button>
          <button id="bO" class="ctrl" onclick="sendCmd('/on')">Force ON</button>
          <button id="bF" class="ctrl" onclick="sendCmd('/off')">Force OFF</button>
        </div>
      </div>
    </div>
  </div>
  <div class="bot">
    <div class="card">
      <div class="ch"><span class="ct">Occupancy Pulse (30s)</span><span id="uTag" class="tag">0s</span></div>
      <canvas id="pCan" width="340" height="135"></canvas>
    </div>
    <div class="card">
      <div class="ch"><span class="ct">Live Event Stream</span><button class="mbtn" onclick="clrLog()">Clear</button></div>
      <div id="feed" class="feed"></div>
    </div>
  </div>
  <div class="ft">Team: Tarang Sharma, Kashish Gupta, Pushpendra Singh, Richa Kumari, Vaibhav Kr. Singh, Aradhya Gupta</div>
</div>
)rawliteral";

const char HTML_PART3[] PROGMEM = R"rawliteral(
<script>
var waveBuf = [];
for (var k = 0; k < 60; k++) waveBuf.push(0);
var lastSt = { r: null, o: null, m: null };
var watts = 80;
var busy = false;

function togProf() {
  watts = (watts === 80) ? 150 : 80;
  document.getElementById("pBtn").textContent = (watts === 80) ? "Load: Hostel (80W)" : "Load: Home (150W)";
  logMsg("Load profile set to " + watts + "W", "sb");
}

function logMsg(msg, cls) {
  var f = document.getElementById("feed");
  var d = document.createElement("div");
  d.className = "li";
  var now = new Date().toTimeString().slice(0, 8);
  d.innerHTML = '<span class="ts">[' + now + ']</span><span class="' + (cls || '') + '" style="background:none;padding:0">' + msg + '</span>';
  f.insertBefore(d, f.firstChild);
  if (f.children.length > 35) f.removeChild(f.lastChild);
}

function clrLog() {
  document.getElementById("feed").innerHTML = "";
  logMsg("Event stream cleared", "");
}

function drawWave() {
  var c = document.getElementById("pCan");
  var g = c.getContext("2d");
  var w = c.width, h = c.height;
  g.clearRect(0, 0, w, h);
  g.strokeStyle = "#162033";
  g.lineWidth = 1;
  for (var y = 25; y < h; y += 30) {
    g.beginPath(); g.moveTo(0, y); g.lineTo(w, y); g.stroke();
  }
  g.fillStyle = "#64748b";
  g.font = "10px sans-serif";
  g.fillText("OCCUPIED (ON)", 8, 18);
  g.fillText("VACANT (OFF)", 8, h - 8);
  g.strokeStyle = "#10b981";
  g.lineWidth = 2.4;
  g.beginPath();
  var step = w / (waveBuf.length - 1);
  for (var i = 0; i < waveBuf.length; i++) {
    var x = i * step;
    var yy = waveBuf[i] ? 28 : h - 22;
    if (i === 0) g.moveTo(x, yy);
    else {
      var py = waveBuf[i - 1] ? 28 : h - 22;
      g.lineTo(x, py);
      g.lineTo(x, yy);
    }
  }
  g.stroke();
}

function updateUI(d) {
  document.getElementById("cPill").className = "pill";
  document.getElementById("cTxt").textContent = "LIVE";

  document.getElementById("rTxt").textContent = d.radar ? "Human Detected" : "Room Empty";
  var rb = document.getElementById("rBdg");
  rb.textContent = d.radar ? "HIGH" : "LOW";
  rb.className = "st " + (d.radar ? "sg" : "");

  document.getElementById("lTxt").textContent = d.occupied ? "Appliances ON" : "Idle Cutoff";
  document.getElementById("tSub").textContent = "Relay cycles: " + d.triggers;
  var lb = document.getElementById("lBdg");
  lb.textContent = d.occupied ? "ACTIVE" : "CUTOFF";
  lb.className = "st " + (d.occupied ? "sg" : "sr");

  var wh = (d.savedSec / 3600) * watts;
  var inr = (wh / 1000) * 7.0;
  var co2 = (wh / 1000) * 820;
  document.getElementById("eTxt").textContent = wh.toFixed(2) + " Wh";
  document.getElementById("cSub").textContent = "Saved: \u20B9" + inr.toFixed(3) + " | CO2: " + co2.toFixed(1) + "g";
  document.getElementById("vBdg").textContent = d.savedSec + "s";

  var mStr = (d.mode === "TOUCH") ? "TOUCH OVERRIDE" : d.mode.replace("_", " ");
  document.getElementById("mTag").textContent = mStr;
  document.getElementById("bA").className = "ctrl " + ((d.mode === "AUTO" || d.mode === "TOUCH") ? "oa" : "");
  document.getElementById("bO").className = "ctrl " + (d.mode === "FORCE_ON" ? "oh" : "");
  document.getElementById("bF").className = "ctrl " + (d.mode === "FORCE_OFF" ? "ol" : "");
  document.getElementById("uTag").textContent = "Up: " + d.uptime + "s";

  document.getElementById("pIcon").setAttribute("opacity", d.radar ? "1" : "0.15");
  var bt = document.getElementById("bTag");
  bt.textContent = d.radar ? "Breathing / Presence Lock" : "Zone Clear (Scanning)";
  bt.style.color = d.radar ? "#10b981" : "#38bdf8";

  var wc = d.radar ? "#10b981" : "#38bdf8";
  document.getElementById("a1").setAttribute("stroke", wc);
  document.getElementById("a2").setAttribute("stroke", wc);
  document.getElementById("a3").setAttribute("stroke", wc);

  document.getElementById("fanG").setAttribute("class", d.occupied ? "fan-spin" : "fan-stop");
  document.getElementById("bulbC").setAttribute("fill", d.occupied ? "#fbbf24" : "#334155");
  document.getElementById("lGlow").setAttribute("fill", d.occupied ? "rgba(245,158,11,.18)" : "rgba(245,158,11,0)");

  waveBuf.push(d.occupied ? 1 : 0);
  waveBuf.shift();
  drawWave();

  if (lastSt.r === null) logMsg("Live stream active (192.168.4.1)", "sb");
  if (lastSt.m !== null && lastSt.m !== d.mode) logMsg("Mode -> " + mStr, "sb");
  if (lastSt.r !== null && lastSt.r !== d.radar) logMsg(d.radar ? "24GHz Radar: Human detected" : "24GHz Radar: Room empty", d.radar ? "sg" : "");
  if (lastSt.o !== null && lastSt.o !== d.occupied) logMsg(d.occupied ? "Relay & LED -> ON" : "Idle Cutoff -> Power OFF", d.occupied ? "sg" : "sr");

  lastSt = { r: d.radar, o: d.occupied, m: d.mode };
}

function sendCmd(u) {
  var x = new XMLHttpRequest();
  x.open("GET", u + "?t=" + Date.now(), true);
  x.onload = function() {
    if (x.status === 200) updateUI(JSON.parse(x.responseText));
  };
  x.send();
}

function poll() {
  if (busy) return;
  busy = true;
  var x = new XMLHttpRequest();
  x.open("GET", "/status?t=" + Date.now(), true);
  x.timeout = 1500;
  x.onload = function() {
    busy = false;
    if (x.status === 200) updateUI(JSON.parse(x.responseText));
  };
  x.onerror = x.ontimeout = function() {
    busy = false;
    document.getElementById("cPill").className = "pill off";
    document.getElementById("cTxt").textContent = "OFFLINE";
  };
  x.send();
}

drawWave();
poll();
setInterval(poll, 500);
</script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
  server.sendHeader("Pragma", "no-cache");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");
  server.sendContent_P(HTML_PART1);
  server.sendContent_P(HTML_PART2);
  server.sendContent_P(HTML_PART3);
}

void sendJsonStatus() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
  String modeStr = "AUTO";
  if (systemMode == 1) modeStr = "FORCE_ON";
  else if (systemMode == 2) modeStr = "FORCE_OFF";
  else if (touchOverrideActive) modeStr = "TOUCH";

  String json = "{";
  json += "\"radar\":" + String(radarDetected ? "true" : "false") + ",";
  json += "\"occupied\":" + String(roomOccupied ? "true" : "false") + ",";
  json += "\"mode\":\"" + modeStr + "\",";
  json += "\"uptime\":" + String(millis() / 1000) + ",";
  json += "\"savedSec\":" + String(vacantSeconds) + ",";
  json += "\"triggers\":" + String(triggerCount);
  json += "}";
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);

  pinMode(RADAR_OUT_PIN, INPUT_PULLDOWN);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);

  server.on("/", handleRoot);
  server.on("/status", sendJsonStatus);
  server.on("/on", []()   { systemMode = 1; sendJsonStatus(); });
  server.on("/off", []()  { systemMode = 2; sendJsonStatus(); });
  server.on("/auto", []() { systemMode = 0; touchOverrideActive = false; sendJsonStatus(); });
  server.begin();

  Serial.println("Digital Twin v3.0 Online -> http://192.168.4.1");
}

void loop() {
  server.handleClient();

  if (millis() - lastSecTick >= 1000) {
    lastSecTick = millis();
    if (!roomOccupied) vacantSeconds++;
  }

  if (millis() - lastLoopTime < 100) return;
  lastLoopTime = millis();

  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == '1') systemMode = 1;
    else if (cmd == '0') systemMode = 2;
    else if (cmd == 'a' || cmd == 'A') { systemMode = 0; touchOverrideActive = false; }
  }

  int touchVal = touchRead(TOUCH_PIN);
  if (touchVal < TOUCH_THRESH && touchVal > 0 && (millis() - lastTouchTime > 1000)) {
    touchOverrideActive = !touchOverrideActive;
    lastTouchTime = millis();
  }

  radarDetected = (digitalRead(RADAR_OUT_PIN) == HIGH);

  if (systemMode == 1) roomOccupied = true;
  else if (systemMode == 2) roomOccupied = false;
  else roomOccupied = (radarDetected || touchOverrideActive);

  if (roomOccupied != prevOccupiedState) {
    triggerCount++;
    prevOccupiedState = roomOccupied;
  }

  digitalWrite(RELAY_PIN, roomOccupied ? HIGH : LOW);
}
