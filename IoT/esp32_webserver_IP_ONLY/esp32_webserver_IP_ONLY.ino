/*
 * ESP32 - WebServer IoT Control v1
 * Pengganti Blynk — akses via IP di browser
 *
 * Pin Configuration:
 * - LED Merah (R) = GPIO 4
 * - LED Hijau (G) = GPIO 2
 * - LED Biru  (B) = GPIO 13
 * - Buzzer Pasif  = GPIO 5
 * - Relay 5V      = GPIO 27
 *
 * Cara pakai:
 * 1. Isi SSID & PASSWORD wifi kamu
 * 2. Upload ke ESP32
 * 3. Buka Serial Monitor → catat IP address yang muncul
 * 4. Buka browser → ketik IP tersebut
 */

#include <WiFi.h>
#include <WebServer.h>

// ================================================================
// KONFIGURASI WIFI — GANTI DI SINI
// ================================================================
char ssid[] = "NAMA_WIFI_KAMU";
char pass[] = "PASSWORD_WIFI_KAMU";

// ================================================================
// PIN CONFIG
// ================================================================
#define PIN_LED_R   4
#define PIN_LED_G   2
#define PIN_LED_B   13
#define PIN_BUZZER  5
#define PIN_RELAY   27

#define BUZZER_FREQ 2000

#define RELAY_ON   LOW    // aktif LOW = modul relay standar
#define RELAY_OFF  HIGH   // ganti ke HIGH/LOW jika relay kamu aktif HIGH

// ================================================================
// STATE
// ================================================================
bool stateR      = false;
bool stateG      = false;
bool stateB      = false;
bool stateBuzzer = false;
bool stateRelay  = false;

WebServer server(80);

// ================================================================
// FUNGSI BUZZER
// ================================================================
void buzzerON() {
  tone(PIN_BUZZER, BUZZER_FREQ);
}

void buzzerOFF() {
  noTone(PIN_BUZZER);
  digitalWrite(PIN_BUZZER, LOW);
}

void buzzerBeep(int freq, int durationMs) {
  tone(PIN_BUZZER, freq);
  delay(durationMs);
  noTone(PIN_BUZZER);
  digitalWrite(PIN_BUZZER, LOW);
}

// ================================================================
// FUNGSI LED & RELAY
// ================================================================
void updateLED() {
  digitalWrite(PIN_LED_R, stateR ? HIGH : LOW);
  digitalWrite(PIN_LED_G, stateG ? HIGH : LOW);
  digitalWrite(PIN_LED_B, stateB ? HIGH : LOW);
}

void relayON()  { digitalWrite(PIN_RELAY, RELAY_ON);  }
void relayOFF() { digitalWrite(PIN_RELAY, RELAY_OFF); }

// ================================================================
// HTML PAGE — UI CONTROL
// ================================================================
String buildPage() {
  String html = R"rawhtml(<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>ESP32 Control</title>
<style>
  @import url('https://fonts.googleapis.com/css2?family=Share+Tech+Mono&family=Rajdhani:wght@400;600;700&display=swap');

  *, *::before, *::after { box-sizing: border-box; margin: 0; padding: 0; }

  :root {
    --bg:       #0a0e17;
    --panel:    #111827;
    --border:   #1e2d45;
    --accent:   #00d4ff;
    --accent2:  #ff4d6d;
    --text:     #c9d6e3;
    --muted:    #4a5568;
    --on:       #00ff99;
    --off:      #2d3748;
    --r:        #ff4d4d;
    --g:        #4dff88;
    --b:        #4d9fff;
  }

  body {
    background: var(--bg);
    color: var(--text);
    font-family: 'Rajdhani', sans-serif;
    min-height: 100vh;
    display: flex;
    flex-direction: column;
    align-items: center;
    padding: 24px 16px 40px;
  }

  /* scanline overlay */
  body::before {
    content: '';
    position: fixed;
    inset: 0;
    background: repeating-linear-gradient(
      0deg,
      transparent,
      transparent 2px,
      rgba(0,0,0,0.07) 2px,
      rgba(0,0,0,0.07) 4px
    );
    pointer-events: none;
    z-index: 999;
  }

  header {
    text-align: center;
    margin-bottom: 32px;
  }

  header h1 {
    font-size: 2rem;
    font-weight: 700;
    letter-spacing: 4px;
    text-transform: uppercase;
    color: var(--accent);
    text-shadow: 0 0 20px rgba(0,212,255,0.5);
  }

  header p {
    font-family: 'Share Tech Mono', monospace;
    font-size: 0.75rem;
    color: var(--muted);
    margin-top: 4px;
    letter-spacing: 2px;
  }

  .grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(150px, 1fr));
    gap: 16px;
    width: 100%;
    max-width: 640px;
  }

  .card {
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 12px;
    padding: 20px 16px;
    display: flex;
    flex-direction: column;
    align-items: center;
    gap: 14px;
    transition: border-color 0.3s, box-shadow 0.3s;
  }

  .card.active {
    border-color: var(--accent);
    box-shadow: 0 0 18px rgba(0,212,255,0.15);
  }

  .card-label {
    font-size: 0.7rem;
    letter-spacing: 3px;
    text-transform: uppercase;
    color: var(--muted);
    font-family: 'Share Tech Mono', monospace;
  }

  /* LED dot indicator */
  .led-dot {
    width: 36px;
    height: 36px;
    border-radius: 50%;
    border: 2px solid var(--border);
    transition: background 0.3s, box-shadow 0.3s;
  }
  .led-dot.r  { background: var(--off); }
  .led-dot.g  { background: var(--off); }
  .led-dot.b  { background: var(--off); }
  .led-dot.r.lit  { background: var(--r); box-shadow: 0 0 16px var(--r); border-color: var(--r); }
  .led-dot.g.lit  { background: var(--g); box-shadow: 0 0 16px var(--g); border-color: var(--g); }
  .led-dot.b.lit  { background: var(--b); box-shadow: 0 0 16px var(--b); border-color: var(--b); }

  /* icon area for buzzer/relay */
  .icon {
    font-size: 2rem;
    line-height: 1;
    filter: grayscale(1) opacity(0.4);
    transition: filter 0.3s;
  }
  .active .icon { filter: grayscale(0) opacity(1); }

  /* Toggle switch */
  .toggle {
    position: relative;
    width: 56px;
    height: 28px;
    cursor: pointer;
  }
  .toggle input { display: none; }
  .slider {
    position: absolute;
    inset: 0;
    background: var(--off);
    border-radius: 28px;
    transition: background 0.3s;
    border: 1px solid var(--border);
  }
  .slider::before {
    content: '';
    position: absolute;
    width: 20px;
    height: 20px;
    border-radius: 50%;
    background: var(--muted);
    top: 3px;
    left: 4px;
    transition: transform 0.3s, background 0.3s;
  }
  .toggle input:checked + .slider { background: rgba(0,212,255,0.15); border-color: var(--accent); }
  .toggle input:checked + .slider::before { transform: translateX(28px); background: var(--accent); box-shadow: 0 0 10px var(--accent); }

  /* test button */
  .btn-test {
    background: transparent;
    border: 1px solid var(--accent2);
    color: var(--accent2);
    font-family: 'Share Tech Mono', monospace;
    font-size: 0.7rem;
    letter-spacing: 2px;
    padding: 6px 14px;
    border-radius: 6px;
    cursor: pointer;
    text-transform: uppercase;
    transition: background 0.2s, box-shadow 0.2s;
    width: 100%;
    text-align: center;
    text-decoration: none;
    display: block;
  }
  .btn-test:hover { background: rgba(255,77,109,0.12); box-shadow: 0 0 12px rgba(255,77,109,0.3); }
  .btn-test:active { background: rgba(255,77,109,0.25); }

  .status-bar {
    margin-top: 28px;
    font-family: 'Share Tech Mono', monospace;
    font-size: 0.7rem;
    color: var(--muted);
    letter-spacing: 1px;
    text-align: center;
  }
  .status-bar span { color: var(--on); }
</style>
</head>
<body>

<header>
  <h1>ESP32 CTRL</h1>
  <p>SYSTEM ONLINE &mdash; WEBSERVER v1</p>
</header>

<div class="grid">

  <!-- LED MERAH -->
  <div class="card )rawhtml";
  html += stateR ? "active" : "";
  html += R"rawhtml(" id="cR">
    <span class="card-label">LED Merah</span>
    <div class="led-dot r )rawhtml";
  html += stateR ? "lit" : "";
  html += R"rawhtml(" id="dotR"></div>
    <label class="toggle">
      <input type="checkbox" id="chkR" onchange="toggle('R', this.checked)" )rawhtml";
  html += stateR ? "checked" : "";
  html += R"rawhtml(>
      <span class="slider"></span>
    </label>
  </div>

  <!-- LED HIJAU -->
  <div class="card )rawhtml";
  html += stateG ? "active" : "";
  html += R"rawhtml(" id="cG">
    <span class="card-label">LED Hijau</span>
    <div class="led-dot g )rawhtml";
  html += stateG ? "lit" : "";
  html += R"rawhtml(" id="dotG"></div>
    <label class="toggle">
      <input type="checkbox" id="chkG" onchange="toggle('G', this.checked)" )rawhtml";
  html += stateG ? "checked" : "";
  html += R"rawhtml(>
      <span class="slider"></span>
    </label>
  </div>

  <!-- LED BIRU -->
  <div class="card )rawhtml";
  html += stateB ? "active" : "";
  html += R"rawhtml(" id="cB">
    <span class="card-label">LED Biru</span>
    <div class="led-dot b )rawhtml";
  html += stateB ? "lit" : "";
  html += R"rawhtml(" id="dotB"></div>
    <label class="toggle">
      <input type="checkbox" id="chkB" onchange="toggle('B', this.checked)" )rawhtml";
  html += stateB ? "checked" : "";
  html += R"rawhtml(>
      <span class="slider"></span>
    </label>
  </div>

  <!-- BUZZER -->
  <div class="card )rawhtml";
  html += stateBuzzer ? "active" : "";
  html += R"rawhtml(" id="cBuz">
    <span class="card-label">Buzzer</span>
    <span class="icon">🔔</span>
    <label class="toggle">
      <input type="checkbox" id="chkBuz" onchange="toggle('BUZ', this.checked)" )rawhtml";
  html += stateBuzzer ? "checked" : "";
  html += R"rawhtml(>
      <span class="slider"></span>
    </label>
    <a href="/testbuz" class="btn-test">TEST</a>
  </div>

  <!-- RELAY -->
  <div class="card )rawhtml";
  html += stateRelay ? "active" : "";
  html += R"rawhtml(" id="cRel">
    <span class="card-label">Relay</span>
    <span class="icon">⚡</span>
    <label class="toggle">
      <input type="checkbox" id="chkRel" onchange="toggle('REL', this.checked)" )rawhtml";
  html += stateRelay ? "checked" : "";
  html += R"rawhtml(>
      <span class="slider"></span>
    </label>
  </div>

</div>

<div class="status-bar">
  STATUS &mdash;
  R:<span>)rawhtml";
  html += stateR ? "ON" : "OFF";
  html += R"rawhtml(</span>
  G:<span>)rawhtml";
  html += stateG ? "ON" : "OFF";
  html += R"rawhtml(</span>
  B:<span>)rawhtml";
  html += stateB ? "ON" : "OFF";
  html += R"rawhtml(</span>
  BUZ:<span>)rawhtml";
  html += stateBuzzer ? "ON" : "OFF";
  html += R"rawhtml(</span>
  REL:<span>)rawhtml";
  html += stateRelay ? "ON" : "OFF";
  html += R"rawhtml(</span>
</div>

<script>
function toggle(pin, val) {
  fetch('/toggle?pin=' + pin + '&val=' + (val ? '1' : '0'))
    .then(r => r.text())
    .then(() => {
      // Update visual tanpa reload penuh
      if (pin === 'R') {
        document.getElementById('dotR').className = 'led-dot r' + (val ? ' lit' : '');
        document.getElementById('cR').className = 'card' + (val ? ' active' : '');
      } else if (pin === 'G') {
        document.getElementById('dotG').className = 'led-dot g' + (val ? ' lit' : '');
        document.getElementById('cG').className = 'card' + (val ? ' active' : '');
      } else if (pin === 'B') {
        document.getElementById('dotB').className = 'led-dot b' + (val ? ' lit' : '');
        document.getElementById('cB').className = 'card' + (val ? ' active' : '');
      } else if (pin === 'BUZ') {
        document.getElementById('cBuz').className = 'card' + (val ? ' active' : '');
      } else if (pin === 'REL') {
        document.getElementById('cRel').className = 'card' + (val ? ' active' : '');
      }
    });
}
</script>

</body>
</html>)rawhtml";
  return html;
}

// ================================================================
// HANDLER ROUTES
// ================================================================
void handleRoot() {
  server.send(200, "text/html", buildPage());
}

void handleToggle() {
  if (!server.hasArg("pin") || !server.hasArg("val")) {
    server.send(400, "text/plain", "Missing args");
    return;
  }

  String pin = server.arg("pin");
  int    val = server.arg("val").toInt();

  Serial.printf("[TOGGLE] pin=%s val=%d\n", pin.c_str(), val);

  if (pin == "R") {
    stateR = val;
    updateLED();
  } else if (pin == "G") {
    stateG = val;
    updateLED();
  } else if (pin == "B") {
    stateB = val;
    updateLED();
  } else if (pin == "BUZ") {
    stateBuzzer = val;
    stateBuzzer ? buzzerON() : buzzerOFF();
  } else if (pin == "REL") {
    stateRelay = val;
    stateRelay ? relayON() : relayOFF();
  }

  server.send(200, "text/plain", "OK");
}

void handleTestBuz() {
  Serial.println("[TEST BUZ] beep 3x");
  for (int i = 0; i < 3; i++) {
    buzzerBeep(2500, 120);
    delay(80);
  }
  server.sendHeader("Location", "/");
  server.send(302, "text/plain", "");
}

void handleNotFound() {
  server.send(404, "text/plain", "404 Not Found");
}

// ================================================================
// SETUP
// ================================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== ESP32 WebServer v1 ===");

  // Init pin
  pinMode(PIN_LED_R,  OUTPUT);
  pinMode(PIN_LED_G,  OUTPUT);
  pinMode(PIN_LED_B,  OUTPUT);
  pinMode(PIN_RELAY,  OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  // State awal semua OFF
  digitalWrite(PIN_LED_R,  LOW);
  digitalWrite(PIN_LED_G,  LOW);
  digitalWrite(PIN_LED_B,  LOW);
  digitalWrite(PIN_RELAY,  RELAY_OFF);
  digitalWrite(PIN_BUZZER, LOW);

  // Test buzzer boot
  Serial.println("Test buzzer boot...");
  buzzerBeep(1000, 150);
  delay(80);
  buzzerBeep(2000, 150);

  // Test relay boot (klik singkat)
  Serial.println("Test relay boot...");
  relayON();
  delay(300);
  relayOFF();

  // Connect WiFi
  Serial.printf("Menghubungkan ke WiFi: %s\n", ssid);
  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("WiFi terhubung! IP Address: ");
  Serial.println(WiFi.localIP());
  Serial.println("Buka browser dan masukkan IP di atas.");

  // Register routes
  server.on("/",        handleRoot);
  server.on("/toggle",  handleToggle);
  server.on("/testbuz", handleTestBuz);
  server.onNotFound(handleNotFound);

  server.begin();
  Serial.println("WebServer berjalan di port 80.");
}

// ================================================================
// LOOP
// ================================================================
void loop() {
  server.handleClient();
}
