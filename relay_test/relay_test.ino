/*
 * relay_test.ino
 * Simple wiring test: FireBeetle ESP32 (DFR0478) + Gravity 10A Relay (DFR0473)
 *
 * Wiring (Gravity cable: black = GND, red = VCC, green = signal):
 *   Relay -  -> GND
 *   Relay +  -> 3V3
 *   Relay D  -> D7 (GPIO13)
 *
 * Upload, open Serial Monitor @115200 and you should hear a click every 2 s
 * and see the relay LED blink. Use only a safe low-voltage load for testing.
 */

const int RELAY_PIN = 13;   // FireBeetle D7 = GPIO13

void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);   // DFR0473: LOW = relay OFF
  Serial.println("Relay test started (ON 2 s / OFF 2 s)");
}

void loop() {
  Serial.println("Relay ON");
  digitalWrite(RELAY_PIN, HIGH);  // NO closes to COM, module LED on
  delay(2000);

  Serial.println("Relay OFF");
  digitalWrite(RELAY_PIN, LOW);
  delay(2000);
}
