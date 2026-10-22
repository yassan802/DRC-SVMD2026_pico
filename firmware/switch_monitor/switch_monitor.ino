#include <Arduino.h>

constexpr unsigned long SERIAL_BAUD = 115200;
constexpr unsigned long DEBOUNCE_MS = 30;

struct SwitchInput {
  const char* name;
  uint8_t pin;
  bool rawPressed;
  bool stablePressed;
  unsigned long lastRawChangeMs;
};

// GPIO numbers, not the physical QFN pin numbers. A closed switch reads LOW.
SwitchInput switches[] = {
    {"SW0", 17, false, false, 0},
    {"SW1", 16, false, false, 0},
    {"SW2", 13, false, false, 0},
    {"SW3", 12, false, false, 0},
};
constexpr size_t SWITCH_COUNT = sizeof(switches) / sizeof(switches[0]);
bool serialWasConnected = false;

void printSwitchState(size_t index) {
  Serial.print(switches[index].name);
  Serial.print(": ");
  Serial.println(switches[index].stablePressed ? "PRESSED" : "RELEASED");
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  for (size_t i = 0; i < SWITCH_COUNT; ++i) {
    pinMode(switches[i].pin, INPUT_PULLUP);
    switches[i].rawPressed = digitalRead(switches[i].pin) == LOW;
    switches[i].stablePressed = switches[i].rawPressed;
    switches[i].lastRawChangeMs = millis();
  }
}

void loop() {
  const unsigned long now = millis();
  const bool serialConnected = static_cast<bool>(Serial);

  // Show the current inputs whenever the USB serial monitor is opened.
  if (serialConnected && !serialWasConnected) {
    Serial.println();
    Serial.println("SW0-SW3 input test (30 ms debounce)");
    Serial.println("PRESSED = switch closed; RELEASED = switch open");
    for (size_t i = 0; i < SWITCH_COUNT; ++i) {
      printSwitchState(i);
    }
  }
  serialWasConnected = serialConnected;

  for (size_t i = 0; i < SWITCH_COUNT; ++i) {
    SwitchInput& input = switches[i];
    const bool pressed = digitalRead(input.pin) == LOW;
    if (pressed != input.rawPressed) {
      input.rawPressed = pressed;
      input.lastRawChangeMs = now;
    }

    // Accept a change only after the raw input stays stable for DEBOUNCE_MS.
    if (input.rawPressed != input.stablePressed &&
        now - input.lastRawChangeMs >= DEBOUNCE_MS) {
      input.stablePressed = input.rawPressed;
      if (serialConnected) {
        printSwitchState(i);
      }
    }
  }

  delay(1);
}
