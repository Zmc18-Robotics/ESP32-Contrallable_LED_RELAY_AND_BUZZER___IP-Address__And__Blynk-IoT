/*
 * ESP32 - Blynk IoT Control v11
 *
 * Pin Configuration:
 * - LED Merah (R) = GPIO 4
 * - LED Hijau (G) = GPIO 2
 * - LED Biru  (B) = GPIO 13
 * - Buzzer Pasif  = GPIO 5
 * - Relay 5V      = GPIO 14  ← KABEL DI GPIO 14, bukan 12!
 *
 * Blynk Virtual Pins:
 * - V0 = Switch LED Merah
 * - V1 = Switch LED Hijau
 * - V2 = Switch LED Biru
 * - V3 = Switch Buzzer (toggle ON/OFF)
 * - V4 = Button TEST BUZZER (tahan = bunyi, lepas = mati)
 * - V5 = Switch Relay     ← DI BLYNK HARUS V5, BUKAN V14!
 *
 * PENTING - Blynk Dashboard:
 * Pastikan widget relay di-assign ke V5 (Virtual Pin 5).
 * V14 adalah nomor virtual pin, bukan nomor GPIO!
 *
 * FIX LOG:
 * - v7 : tone() → LEDC (tone() tidak reliable di ESP32)
 * - v8 : ledcSetup()/ledcAttachPin() → ledcAttach() (ESP32 core v3.x)
 * - v9 : Relay GPIO 12 → GPIO 14 (GPIO 12 = strapping pin, konflik boot)
 * - v10: Tulis ulang bersih, struktur mengikuti kode asal
 */

#define BLYNK_TEMPLATE_ID     "TMPL_XXXXXXX"
#define BLYNK_TEMPLATE_NAME   "RGB Buzzer ESP32"
#define BLYNK_AUTH_TOKEN      "XXXXXXXXXXXXXXXXXXXX"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

char ssid[] = "NAMA_WIFI_KAMU";
char pass[] = "PASSWORD_WIFI_KAMU";

// ---- PIN CONFIG ----
#define PIN_LED_R   4
#define PIN_LED_G   2
#define PIN_LED_B   13
#define PIN_BUZZER  5
#define PIN_RELAY   14   // GPIO 14 — aman untuk boot

#define BUZZER_FREQ  2000   // Hz

// ---- RELAY (aktif LOW = modul relay standar) ----
// Jika relay kamu aktif HIGH, tukar RELAY_ON=HIGH dan RELAY_OFF=LOW
#define RELAY_ON   LOW
#define RELAY_OFF  HIGH

// ---- STATE ----
bool stateR      = false;
bool stateG      = false;
bool stateB      = false;
bool stateBuzzer = false;
bool stateRelay  = false;

// ================================================================
// FUNGSI BUZZER
// ================================================================
void buzzerON() {
  Serial.println(">>> buzzerON()");
  tone(PIN_BUZZER, BUZZER_FREQ);
}

void buzzerOFF() {
  Serial.println(">>> buzzerOFF()");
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
// FUNGSI LED
// ================================================================
void updateLED() {
  digitalWrite(PIN_LED_R, stateR ? HIGH : LOW);
  digitalWrite(PIN_LED_G, stateG ? HIGH : LOW);
  digitalWrite(PIN_LED_B, stateB ? HIGH : LOW);
}

// ================================================================
// FUNGSI RELAY
// ================================================================
void relayON() {
  Serial.println(">>> relayON()");
  digitalWrite(PIN_RELAY, RELAY_ON);
}

void relayOFF() {
  Serial.println(">>> relayOFF()");
  digitalWrite(PIN_RELAY, RELAY_OFF);
}

// ================================================================
// BLYNK VIRTUAL PINS
// ================================================================

BLYNK_WRITE(V0) {
  stateR = param.asInt();
  Serial.printf("[V0] LED Merah: %d\n", stateR);
  updateLED();
}

BLYNK_WRITE(V1) {
  stateG = param.asInt();
  Serial.printf("[V1] LED Hijau: %d\n", stateG);
  updateLED();
}

BLYNK_WRITE(V2) {
  stateB = param.asInt();
  Serial.printf("[V2] LED Biru: %d\n", stateB);
  updateLED();
}

BLYNK_WRITE(V3) {
  int val = param.asInt();
  Serial.printf("[V3] Buzzer switch: %d\n", val);
  stateBuzzer = val;
  stateBuzzer ? buzzerON() : buzzerOFF();
}

// V4 = Button PUSH — tahan untuk test buzzer langsung
BLYNK_WRITE(V4) {
  int val = param.asInt();
  Serial.printf("[V4] Test button: %d\n", val);
  if (val == 1) {
    Serial.println(">>> TEST: tone() ON");
    tone(PIN_BUZZER, BUZZER_FREQ);
  } else {
    Serial.println(">>> TEST: tone() OFF");
    noTone(PIN_BUZZER);
    digitalWrite(PIN_BUZZER, LOW);
  }
}

// V5 = Switch Relay — PASTIKAN DI BLYNK PAKAI V5 !
BLYNK_WRITE(V5) {
  int val = param.asInt();
  Serial.printf("[V5] Relay switch: %d\n", val);
  stateRelay = val;
  stateRelay ? relayON() : relayOFF();
}

BLYNK_CONNECTED() {
  Serial.println("=== Terhubung ke Blynk Server ===");
  Blynk.syncAll();
}

// ================================================================
// SETUP
// ================================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== ESP32 START v11 ===");

  // Init pin
  pinMode(PIN_LED_R,  OUTPUT);
  pinMode(PIN_LED_G,  OUTPUT);
  pinMode(PIN_LED_B,  OUTPUT);
  pinMode(PIN_RELAY,  OUTPUT);

  // State awal semua OFF
  digitalWrite(PIN_LED_R,  LOW);
  digitalWrite(PIN_LED_G,  LOW);
  digitalWrite(PIN_LED_B,  LOW);
  digitalWrite(PIN_RELAY,  RELAY_OFF);

  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // Test buzzer boot
  Serial.println("Test buzzer boot...");
  buzzerBeep(1000, 150);
  delay(80);
  buzzerBeep(2000, 150);
  Serial.println("Test buzzer selesai");

  // Test relay boot (klik singkat)
  Serial.println("Test relay boot...");
  relayON();
  delay(300);
  relayOFF();
  Serial.println("Test relay selesai");

  Serial.println("Menghubungkan ke Blynk...");
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
}

// ================================================================
// LOOP
// ================================================================
void loop() {
  Blynk.run();
}