// ESP32-S3 Wi-Fi ArduinoOTA: flash once over USB, then upload wirelessly over 2.4 GHz LAN.
#include <WiFi.h>
#include <ArduinoOTA.h>

const char* WIFI_SSID = "YOUR_2.4G_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

unsigned long lastBeatMs = 0;
unsigned long beatCount = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 2000) {}

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  unsigned long startMs = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startMs < 15000UL) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Connected! IP: ");
    Serial.println(WiFi.localIP());
    ArduinoOTA.setHostname("serialflow-esp32s3");
    ArduinoOTA.onStart([]() { Serial.println("OTA update starting..."); });
    ArduinoOTA.onEnd([]() { Serial.println("\nOTA update complete."); });
    ArduinoOTA.onError([](ota_error_t err) {
      Serial.printf("OTA Error[%u]\n", err);
    });
    ArduinoOTA.begin();
    Serial.println("ArduinoOTA ready on serialflow-esp32s3.local");
  } else {
    Serial.println("Wi-Fi connect timeout. Check 2.4 GHz SSID/password.");
  }
}

void loop() {
  ArduinoOTA.handle();
  unsigned long now = millis();
  if (now - lastBeatMs >= 3000UL) {
    lastBeatMs = now;
    Serial.print("OTA heartbeat #");
    Serial.print(beatCount++);
    Serial.print(" | IP=");
    Serial.println(WiFi.localIP());
  }
}
