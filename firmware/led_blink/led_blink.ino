#include <Arduino.h>

constexpr uint8_t LED_PIN = 0;  // D3 is connected to GPIO0; HIGH turns it on.
constexpr unsigned long BLINK_INTERVAL_MS = 500;

void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
}

void loop() {
  digitalWrite(LED_PIN, HIGH);
  delay(BLINK_INTERVAL_MS);

  digitalWrite(LED_PIN, LOW);
  delay(BLINK_INTERVAL_MS);
}
