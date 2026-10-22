#include <Arduino.h>
#include <ACAN2040.h>
#include <hardware/clocks.h>
#include <hardware/gpio.h>
#include <hardware/pwm.h>
#include <hardware/sync.h>
#include <stdlib.h>
#include <string.h>

#include "board_config.h"

#if !defined(ARDUINO_ARCH_RP2040) || !PICO_RP2350
#error "Select Generic RP2350 in the Earle Philhower Arduino-Pico core."
#endif

struct CanEvent {
  uint32_t type;
  can2040_msg message;
};

// Keep Arduino's automatic prototypes from preceding this custom type.
bool popCanEvent(CanEvent &event);

constexpr uint8_t CAN_EVENT_CAPACITY = 16;
CanEvent canEvents[CAN_EVENT_CAPACITY];
volatile uint8_t canEventHead = 0;
volatile uint8_t canEventTail = 0;
volatile uint32_t canEventDrops = 0;

// Called from a PIO interrupt. No USB printing or CAN transmission here.
void onCanEvent(can2040 *, uint32_t notification, can2040_msg *message) {
  const uint8_t head = canEventHead;
  const uint8_t next = (head + 1) % CAN_EVENT_CAPACITY;
  if (next == canEventTail) {
    ++canEventDrops;
    return;
  }
  canEvents[head].type = notification;
  canEvents[head].message = message ? *message : can2040_msg{};
  __dmb();
  canEventHead = next;
}

ACAN2040 canBus(CAN_PIO, CAN_TX_PIN, CAN_RX_PIN, CAN_BITRATE, F_CPU, onCanEvent);
uint32_t helloReceived = 0;
uint32_t txQueued = 0;
uint32_t txConfirmed = 0;
uint32_t canErrorEvents = 0;

bool popCanEvent(CanEvent &event) {
  const uint32_t interruptState = save_and_disable_interrupts();
  const bool available = canEventTail != canEventHead;
  if (available) {
    event = canEvents[canEventTail];
    canEventTail = (canEventTail + 1) % CAN_EVENT_CAPACITY;
  }
  restore_interrupts(interruptState);
  return available;
}

uint16_t servoPulse[SERVO_COUNT] = {};
bool limitRaw[LIMIT_COUNT] = {};
bool limitPressed[LIMIT_COUNT] = {};
uint32_t limitChangedAt[LIMIT_COUNT] = {};
int8_t ledMode = -1;  // -1 heartbeat, 0 off, 1 on
bool consoleConnected = false;

bool sequenceActive = false;
bool sequenceAllChannels = false;
uint8_t sequenceChannel = 0;
uint8_t sequenceStep = 0;
uint32_t sequenceStartedAt = 0;

void stopServo(uint8_t channel) {
  // The optocoupler output has the same polarity as the MCU GPIO.
  // Switch to SIO to force LOW immediately, even in the middle of a PWM period.
  gpio_put(SERVO_PINS[channel], 0);
  gpio_set_function(SERVO_PINS[channel], GPIO_FUNC_SIO);
  gpio_set_dir(SERVO_PINS[channel], GPIO_OUT);
  pwm_set_gpio_level(SERVO_PINS[channel], 0);
  servoPulse[channel] = 0;
}

void stopAllServos() {
  for (uint8_t channel = 0; channel < SERVO_COUNT; ++channel) stopServo(channel);
}

void setServo(uint8_t channel, uint16_t pulseUs) {
  pwm_set_gpio_level(SERVO_PINS[channel], pulseUs);
  gpio_set_function(SERVO_PINS[channel], GPIO_FUNC_PWM);
  servoPulse[channel] = pulseUs;
}

void setupServoPwm() {
  // PWM consumes no PIO state machines. Some pins share a slice but use
  // different PWM channels; all six use the same 50 Hz period.
  bool initialized[NUM_PWM_SLICES] = {};
  for (uint8_t channel = 0; channel < SERVO_COUNT; ++channel) {
    // 330 ohms supplies about 5 mA to each optocoupler LED while GPIO is LOW.
    gpio_set_drive_strength(SERVO_PINS[channel], GPIO_DRIVE_STRENGTH_8MA);
  }
  stopAllServos();
  for (uint8_t channel = 0; channel < SERVO_COUNT; ++channel) {
    const uint slice = pwm_gpio_to_slice_num(SERVO_PINS[channel]);
    if (initialized[slice]) continue;
    pwm_config config = pwm_get_default_config();
    pwm_config_set_clkdiv(&config, clock_get_hz(clk_sys) / 1000000.0f);
    pwm_config_set_wrap(&config, SERVO_PERIOD_US - 1);
    pwm_init(slice, &config, true);
    initialized[slice] = true;
  }
}

void cancelSequence() {
  if (sequenceActive) stopServo(sequenceChannel);
  sequenceActive = false;
}

void startSequence(uint8_t channel, bool allChannels) {
  cancelSequence();
  stopAllServos();
  sequenceActive = true;
  sequenceAllChannels = allChannels;
  sequenceChannel = channel;
  sequenceStep = 0;
  sequenceStartedAt = millis();
  setServo(channel, TEST_PULSES_US[0]);
  Serial.printf("TEST SV%u: %u us\n", channel, TEST_PULSES_US[0]);
}

void serviceSequence(uint32_t now) {
  if (!sequenceActive || uint32_t(now - sequenceStartedAt) < TEST_STEP_MS) return;
  sequenceStartedAt = now;
  ++sequenceStep;
  if (sequenceStep == TEST_STEP_COUNT) {
    stopServo(sequenceChannel);
    if (!sequenceAllChannels || ++sequenceChannel == SERVO_COUNT) {
      sequenceActive = false;
      Serial.println("TEST complete; PWM stopped (check motion visually).");
      return;
    }
    sequenceStep = 0;
  }
  setServo(sequenceChannel, TEST_PULSES_US[sequenceStep]);
  Serial.printf("TEST SV%u: %u us\n", sequenceChannel, TEST_PULSES_US[sequenceStep]);
}

void serviceLimits(uint32_t now) {
  for (uint8_t index = 0; index < LIMIT_COUNT; ++index) {
    const bool pressed = digitalRead(LIMIT_PINS[index]) == LOW;
    if (pressed != limitRaw[index]) {
      limitRaw[index] = pressed;
      limitChangedAt[index] = now;
    }
    if (limitPressed[index] != limitRaw[index] &&
        uint32_t(now - limitChangedAt[index]) >= LIMIT_DEBOUNCE_MS) {
      limitPressed[index] = limitRaw[index];
      Serial.printf("SW%u=%s (GPIO%u=%u)\n", index,
                    limitPressed[index] ? "PRESSED" : "OPEN", LIMIT_PINS[index],
                    limitPressed[index] ? 0 : 1);
    }
  }
  // Requested behavior: display only; switches do not affect servo PWM.
}

void printCanMessage(const char *label, const can2040_msg &message) {
  if (!Serial) return;
  Serial.printf("CAN %s id=0x%03lX %s%s dlc=%lu data=", label,
                (unsigned long)(message.id & 0x1FFFFFFFu),
                message.id & CAN2040_ID_EFF ? "EXT" : "STD",
                message.id & CAN2040_ID_RTR ? " RTR" : "", (unsigned long)message.dlc);
  if (!(message.id & CAN2040_ID_RTR)) {
    for (uint32_t index = 0; index < message.dlc && index < 8; ++index) {
      Serial.printf("%02X ", message.data[index]);
    }
  }
  Serial.println();
}

bool sendCanPayload(const char *payload) {
  can2040_msg message{};
  message.id = BOARD_CAN_ID;
  message.dlc = 5;
  memcpy(message.data, payload, 5);
  if (!canBus.ok_to_send() || !canBus.send_message(&message)) {
    Serial.println("CAN TX queue full; check bus, peer and termination.");
    return false;
  }
  ++txQueued;
  printCanMessage("QUEUED", message);  // This is not yet wire-level confirmation.
  return true;
}

void serviceCan() {
  CanEvent event;
  for (uint8_t budget = 0; budget < CAN_EVENT_CAPACITY && popCanEvent(event); ++budget) {
    if (event.type == CAN2040_NOTIFY_RX) {
      printCanMessage("RX", event.message);
      if (event.message.id == ESP32_CAN_ID && event.message.dlc == 5 &&
          memcmp(event.message.data, "hello", 5) == 0) {
        ++helloReceived;
        sendCanPayload("hello");  // Application reply; CAN hardware ACK is separate.
      }
    } else if (event.type == CAN2040_NOTIFY_TX) {
      ++txConfirmed;
      printCanMessage("TX CONFIRMED", event.message);
    } else if (event.type == CAN2040_NOTIFY_ERROR) {
      ++canErrorEvents;
      Serial.println("CAN ERROR notification; use status for counters.");
    }
  }
}

void printStatus() {
  Serial.printf("RP2354A sysclk=%lu Hz, CAN=%lu bit/s TX=GP%u RX=GP%u\n",
                (unsigned long)clock_get_hz(clk_sys), (unsigned long)CAN_BITRATE,
                CAN_TX_PIN, CAN_RX_PIN);
  for (uint8_t channel = 0; channel < SERVO_COUNT; ++channel) {
    Serial.printf("SV%u GP%u: %u us%s\n", channel, SERVO_PINS[channel],
                  servoPulse[channel], servoPulse[channel] ? "" : " (OFF / LOW)");
  }
  for (uint8_t index = 0; index < LIMIT_COUNT; ++index) {
    Serial.printf("SW%u GP%u: %s\n", index, LIMIT_PINS[index],
                  limitPressed[index] ? "PRESSED" : "OPEN");
  }
  can2040_stats stats{};
  const uint32_t interruptState = save_and_disable_interrupts();
  canBus.get_statistics(&stats);
  const uint32_t drops = canEventDrops;
  restore_interrupts(interruptState);
  Serial.printf("CAN rx=%lu hello=%lu queued=%lu confirmed=%lu attempts=%lu parse_errors=%lu notifications=%lu dropped=%lu\n",
                (unsigned long)stats.rx_total, (unsigned long)helloReceived,
                (unsigned long)txQueued, (unsigned long)txConfirmed,
                (unsigned long)stats.tx_attempt, (unsigned long)stats.parse_error,
                (unsigned long)canErrorEvents, (unsigned long)drops);
}

void printHelp() {
  Serial.println("\nRP2354A 6-channel board test; no automatic servo motion.");
  Serial.println("Commands (newline required):");
  Serial.println("  help / status");
  Serial.println("  led auto|on|off");
  Serial.printf("  servo <0..5> <%u..%u us>\n", SERVO_MIN_US, SERVO_MAX_US);
  Serial.printf("  center <0..5|all>   (%u us)\n", SERVO_CENTER_US);
  Serial.println("  sweep <0..5>        (one four-step sequence)");
  Serial.println("  test                (SV0..SV5 sequentially)");
  Serial.println("  stop [0..5|all]     (PWM stops; servo power remains on)");
  Serial.println("  can                 (send STD 0x321, data pico!)");
  Serial.println("SW0..SW3: display only. CAN hello does not move servos.");
}

bool parseNumber(const char *text, long minimum, long maximum, long &number) {
  if (!text || !*text) return false;
  char *end = nullptr;
  number = strtol(text, &end, 10);
  return end != text && *end == '\0' && number >= minimum && number <= maximum;
}

void processCommand(char *line) {
  char *arguments[4] = {};
  uint8_t count = 0;
  char *save = nullptr;
  for (char *token = strtok_r(line, " \t", &save); token; token = strtok_r(nullptr, " \t", &save)) {
    if (count == 4) break;
    arguments[count++] = token;
  }
  if (!count) return;
  long channel = 0, pulse = 0;
  if (count == 1 && (!strcmp(arguments[0], "help") || !strcmp(arguments[0], "?"))) {
    printHelp();
  } else if (count == 1 && !strcmp(arguments[0], "status")) {
    printStatus();
  } else if (count == 1 && !strcmp(arguments[0], "can")) {
    sendCanPayload("pico!");
  } else if (count == 1 && !strcmp(arguments[0], "test")) {
    startSequence(0, true);
  } else if (count == 2 && !strcmp(arguments[0], "sweep") &&
             parseNumber(arguments[1], 0, SERVO_COUNT - 1, channel)) {
    startSequence(channel, false);
  } else if (count == 3 && !strcmp(arguments[0], "servo") &&
             parseNumber(arguments[1], 0, SERVO_COUNT - 1, channel) &&
             parseNumber(arguments[2], SERVO_MIN_US, SERVO_MAX_US, pulse)) {
    cancelSequence();
    setServo(channel, pulse);
    Serial.printf("SV%ld: %ld us\n", channel, pulse);
  } else if (count == 2 && !strcmp(arguments[0], "center") &&
             (!strcmp(arguments[1], "all") || parseNumber(arguments[1], 0, SERVO_COUNT - 1, channel))) {
    cancelSequence();
    if (!strcmp(arguments[1], "all")) {
      for (uint8_t index = 0; index < SERVO_COUNT; ++index) setServo(index, SERVO_CENTER_US);
    } else {
      setServo(channel, SERVO_CENTER_US);
    }
    Serial.println("Center pulse enabled.");
  } else if (!strcmp(arguments[0], "stop") &&
             (count == 1 || (count == 2 && (!strcmp(arguments[1], "all") ||
              parseNumber(arguments[1], 0, SERVO_COUNT - 1, channel))))) {
    cancelSequence();
    if (count == 1 || !strcmp(arguments[1], "all")) stopAllServos();
    else stopServo(channel);
    Serial.println("PWM stopped; servo power remains on.");
  } else if (count == 2 && !strcmp(arguments[0], "led") &&
             (!strcmp(arguments[1], "auto") || !strcmp(arguments[1], "on") || !strcmp(arguments[1], "off"))) {
    ledMode = !strcmp(arguments[1], "auto") ? -1 : !strcmp(arguments[1], "on") ? 1 : 0;
    Serial.println("LED mode changed.");
  } else {
    Serial.println("Invalid command / out of range. Type help.");
  }
}

void serviceConsole() {
  static char line[80];
  static uint8_t length = 0;
  static bool overflow = false;
  // Bound input processing so a busy console cannot starve CAN and switches.
  for (uint8_t budget = 0; budget < 64 && Serial.available(); ++budget) {
    const char character = Serial.read();
    if (character == '\r' || character == '\n') {
      if (overflow) Serial.println("Command too long; discarded.");
      else if (length) {
        line[length] = '\0';
        processCommand(line);
      }
      length = 0;
      overflow = false;
    } else if (!overflow) {
      if (size_t(length) + 1 < sizeof(line)) line[length++] = character;
      else overflow = true;
    }
  }
}

void setup() {
  setupServoPwm();
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  for (uint8_t index = 0; index < LIMIT_COUNT; ++index) {
    pinMode(LIMIT_PINS[index], INPUT_PULLUP);
    limitRaw[index] = limitPressed[index] = digitalRead(LIMIT_PINS[index]) == LOW;
    limitChangedAt[index] = millis();
  }
  Serial.begin(115200);
  // Recessive HIGH before the PIO CAN driver takes ownership of TX.
  gpio_put(CAN_TX_PIN, 1);
  gpio_set_function(CAN_TX_PIN, GPIO_FUNC_SIO);
  gpio_set_dir(CAN_TX_PIN, GPIO_OUT);
  canBus.begin();
}

void loop() {
  const uint32_t now = millis();
  const bool connected = bool(Serial);
  if (connected && !consoleConnected) {
    printHelp();
    printStatus();
  }
  consoleConnected = connected;
  digitalWrite(LED_PIN, ledMode < 0 ? ((now / 500) & 1) : ledMode);
  serviceLimits(now);
  serviceCan();
  serviceConsole();
  serviceSequence(now);
  delay(1);
}
