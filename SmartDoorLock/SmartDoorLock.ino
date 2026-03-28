/*
 * ESP32 RFID door lock
 * Opens a servo latch for known cards and shows recent scans on a web page.
 *
 * Card numbers can be copied with cheap hardware. Treat this as a convenience
 * lock for a cupboard or a workshop, not as the only lock on a front door.
 */
#include <WiFi.h>
#include <WebServer.h>
#include <SPI.h>
#include <ArduinoJson.h>
#include <ESP32Servo.h>
#include <MFRC522.h>
#include <time.h>
#include "page.h"
#if __has_include("secrets.h")
#include "secrets.h"  // your Wi-Fi details, kept out of Git
#else
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#endif

const char *TIMEZONE = "IST-5:30";  // POSIX format, India

// The reader uses SCK 18, MISO 19 and MOSI 23, so nothing else may share those pins.
constexpr uint8_t RFID_SS = 21, RFID_RST = 22;
constexpr uint8_t SERVO_PIN = 13, BUZZER_PIN = 27;

constexpr int LOCKED_ANGLE = 0, UNLOCKED_ANGLE = 90;
constexpr uint32_t UNLOCK_MS = 5000;
constexpr uint8_t MAX_WRONG = 5;  // wrong cards in a row before scanning pauses
constexpr uint32_t LOCKOUT_MS = 60000;

struct Card {
  const char *uid;
  const char *name;
};
// Scan a card with the web page open: refused cards show their number. Copy it here.
const Card CARDS[] = {
  {"921A56CD", "Example card 1"},
  {"ABCDEF12", "Example card 2"},
};

struct Scan {
  char when[20];
  char who[32];
  bool granted;
};
constexpr uint8_t LOG_SIZE = 10;
Scan scans[LOG_SIZE];
uint8_t scanCount = 0;

MFRC522 reader(RFID_SS, RFID_RST);
Servo latch;
WebServer server(80);
bool unlocked = false, readerFound = false, lockedOut = false;
uint32_t unlockedAt = 0, lockedOutAt = 0;
uint8_t wrongInARow = 0;

void record(const char *who, bool granted) {
  memmove(scans + 1, scans, sizeof(Scan) * (LOG_SIZE - 1));
  if (scanCount < LOG_SIZE) scanCount++;
  struct tm now;
  if (getLocalTime(&now, 0)) strftime(scans[0].when, sizeof(scans[0].when), "%d %b, %H:%M:%S", &now);
  else snprintf(scans[0].when, sizeof(scans[0].when), "%lu s after start", (unsigned long)(millis() / 1000));
  strlcpy(scans[0].who, who, sizeof(scans[0].who));
  scans[0].granted = granted;
  Serial.printf("%s: %s\n", granted ? "Opened for" : "Refused", who);
}

void setLatch(bool open) {
  latch.write(open ? UNLOCKED_ANGLE : LOCKED_ANGLE);
  unlocked = open;
  if (open) unlockedAt = millis();
}

void handleCard() {
  char uid[21] = "";
  for (uint8_t i = 0; i < reader.uid.size && i < 10; i++) sprintf(uid + i * 2, "%02X", reader.uid.uidByte[i]);
  reader.PICC_HaltA();
  reader.PCD_StopCrypto1();

  for (const Card &card : CARDS) {
    if (strcmp(uid, card.uid) != 0) continue;
    wrongInARow = 0;
    record(card.name, true);
    setLatch(true);
    tone(BUZZER_PIN, 1000, 120);
    tone(BUZZER_PIN, 1500, 120);
    return;
  }
  record(uid, false);
  tone(BUZZER_PIN, 400, 500);
  if (++wrongInARow >= MAX_WRONG) {
    lockedOut = true;
    lockedOutAt = millis();
    wrongInARow = 0;
  }
}

void checkReader() {
  const byte version = reader.PCD_ReadRegister(MFRC522::VersionReg);
  readerFound = version != 0x00 && version != 0xFF;
  if (!readerFound) reader.PCD_Init();
}

void sendState() {
  JsonDocument doc;
  doc["unlocked"] = unlocked;
  doc["reader"] = readerFound;
  doc["lockedOut"] = lockedOut ? (LOCKOUT_MS - (millis() - lockedOutAt)) / 1000 + 1 : 0;
  JsonArray log = doc["log"].to<JsonArray>();
  for (uint8_t i = 0; i < scanCount; i++) {
    JsonObject entry = log.add<JsonObject>();
    entry["when"] = scans[i].when;
    entry["who"] = scans[i].who;
    entry["granted"] = scans[i].granted;
  }
  String body;
  serializeJson(doc, body);
  server.send(200, "application/json", body);
}

// Everything else keeps working without Wi-Fi. This only prints the address when it connects.
void reportWifi() {
  static bool wasUp = false;
  const bool up = WiFi.status() == WL_CONNECTED;
  if (up && !wasUp) Serial.printf("Open http://%s\n", WiFi.localIP().toString().c_str());
  wasUp = up;
}

void setup() {
  Serial.begin(115200);
  latch.attach(SERVO_PIN);
  setLatch(false);
  pinMode(BUZZER_PIN, OUTPUT);
  SPI.begin();
  reader.PCD_Init();

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  configTzTime(TIMEZONE, "pool.ntp.org", "time.google.com");
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", PAGE); });
  server.on("/api/state", HTTP_GET, sendState);
  server.begin();
}

void loop() {
  static uint32_t lastCheck = -5000;
  server.handleClient();
  reportWifi();
  if (millis() - lastCheck >= 5000) {
    lastCheck = millis();
    checkReader();
  }
  if (unlocked && millis() - unlockedAt >= UNLOCK_MS) setLatch(false);
  if (lockedOut && millis() - lockedOutAt >= LOCKOUT_MS) lockedOut = false;
  if (!lockedOut && !unlocked && reader.PICC_IsNewCardPresent() && reader.PICC_ReadCardSerial()) handleCard();
  delay(10);
}
