// ESP8266 Blink + Plotter: toggles active-low LED_BUILTIN every 1s and streams wave/led every 100ms.
#include <math.h>

unsigned long lastToggleMs = 0;
bool ledOn = false;
float phase = 0.0f;

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);  // active-low: HIGH = LED off on NodeMCU
  Serial.begin(115200);
  delay(100);
}

void loop() {
  unsigned long now = millis();
  if (now - lastToggleMs >= 1000UL) {
    lastToggleMs = now;
    ledOn = !ledOn;
    digitalWrite(LED_BUILTIN, ledOn ? LOW : HIGH);
  }
  Serial.print("wave:");
  Serial.print(sin(phase), 3);
  Serial.print(" led:");
  Serial.println(ledOn ? 1 : 0);
  phase += 0.2f;
  delay(100);
}
