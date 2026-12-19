// Serial Hello: prints an uptime counter every second over USB serial.
#ifdef USE_TINYUSB
#include <Adafruit_TinyUSB.h>
#endif

unsigned long count = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000) {}
  Serial.println("SerialFlow IDE ready!");
}

void loop() {
  Serial.print("Tick #");
  Serial.println(count++);
  delay(1000);
}
