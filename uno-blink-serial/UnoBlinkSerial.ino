// Arduino Uno Blink + Serial: blinks LED_BUILTIN every second and logs state at 9600 baud.
unsigned long tickCount = 0;
bool ledOn = false;

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(9600);
  Serial.println("Uno Blink + Serial ready!");
}

void loop() {
  ledOn = !ledOn;
  digitalWrite(LED_BUILTIN, ledOn ? HIGH : LOW);
  Serial.print("Tick #");
  Serial.print(tickCount++);
  Serial.print(" - ");
  Serial.println(ledOn ? "LED ON" : "LED OFF");
  delay(1000);
}
