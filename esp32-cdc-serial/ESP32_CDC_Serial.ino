// ESP32 USB-CDC Serial: verify native USB-JTAG output with USB CDC On Boot enabled.
unsigned long tickCount = 0;

void setup() {
  Serial.begin(115200);
  // Bounded wait so standalone power without a USB host never hangs setup().
  while (!Serial && millis() < 2000) {}
  Serial.println();
  Serial.println("=== SerialFlow IDE: ESP32 USB-CDC Ready ===");
  Serial.print("Chip: ");
  Serial.print(ESP.getChipModel());
  Serial.print(" @ ");
  Serial.print(ESP.getCpuFreqMHz());
  Serial.println(" MHz");
  Serial.print("Free heap: ");
  Serial.print(ESP.getFreeHeap());
  Serial.println(" bytes");
}

void loop() {
  Serial.print("Tick #");
  Serial.print(tickCount++);
  Serial.print(" | uptime=");
  Serial.print(millis() / 1000UL);
  Serial.print("s | heap=");
  Serial.println(ESP.getFreeHeap());
  delay(1000);
}
