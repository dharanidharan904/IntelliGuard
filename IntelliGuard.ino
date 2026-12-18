// IntelliGuard: ESP32 gas leak detector that places a phone call via Twilio.
// Copy secrets.h.example to secrets.h and fill in your own details before uploading.

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "secrets.h"

#define GAS_PIN 34
#define LED_PIN 2                          // built-in LED on many ESP32 boards

unsigned long WARMUP_MS = 120000;          // sensor warm-up (use 5000 for a quick test only)
int RISE = 300;                            // call when gas rises this much above clean air
int baseline = 0;                          // clean-air reading, measured at start-up

int hits = 0;
unsigned long lastCall = 0;
bool called = false;

String urlEnc(const String& s) {
  String o;
  char b[4];
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.' || c == '~') o += c;
    else { snprintf(b, sizeof(b), "%%%02X", (uint8_t)c); o += b; }
  }
  return o;
}

void wifiConnect() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long t = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t < 15000) delay(500);
  Serial.println(WiFi.status() == WL_CONNECTED ? "Wi-Fi connected" : "Wi-Fi failed");
}

// Twilio trial accounts only allow Twilio's template message, so the phone rings with a fixed message.
// On an upgraded account you can send your own spoken text with the Twiml parameter instead.
bool makeCall(int gas) {
  Serial.printf("ALERT: gas level %d (baseline %d)\n", gas, baseline);
  String form = "To=" + urlEnc(TO_NUMBER) + "&From=" + urlEnc(FROM_NUMBER) +
                "&Url=" + urlEnc("https://webhooks.twilio.com/v1/Voice/Template/voice_speech_recognition");

  WiFiClientSecure client;
  client.setInsecure();                    // prototype only: server certificate is not checked
  HTTPClient http;
  http.setTimeout(15000);
  http.begin(client, String("https://api.twilio.com/2010-04-01/Accounts/") + ACCOUNT_SID + "/Calls.json");
  http.setAuthorization(API_KEY_SID, API_SECRET);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  int code = http.POST(form);
  Serial.printf("Twilio -> %d\n", code);
  if (code != 201) Serial.println(http.getString());
  http.end();
  return code == 201;
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  wifiConnect();
  Serial.println("Warming up gas sensor (keep it in clean air)...");
  delay(WARMUP_MS);

  long sum = 0;
  for (int i = 0; i < 20; i++) { sum += analogRead(GAS_PIN); delay(100); }
  baseline = sum / 20;
  Serial.printf("baseline=%d\nMonitoring started\n", baseline);
}

void loop() {
  int gas = analogRead(GAS_PIN);
  Serial.printf("gas=%d\n", gas);

  hits = (gas >= baseline + RISE) ? min(hits + 1, 3) : 0;
  bool alarm = hits >= 3;                  // 3 readings in a row
  digitalWrite(LED_PIN, alarm);

  if (alarm && (!called || millis() - lastCall > 300000)) {   // 5 minute gap between calls
    if (WiFi.status() != WL_CONNECTED) wifiConnect();
    if (makeCall(gas)) { called = true; lastCall = millis(); }
    else delay(30000);                     // wait before retrying
  }
  delay(1000);
}
