#include <Arduino.h>
#include <hardware/clocks.h>
#include <hardware/gpio.h>
#include <hardware/pwm.h>
#include <hardware/sync.h>

#if !defined(ARDUINO_ARCH_RP2040) || !PICO_RP2350
#error "Select Generic RP2350 in the Earle Philhower Arduino-Pico core."
#endif

// SV0..SV5: GPIO numbers, not physical package pin numbers.
constexpr uint8_t SERVO_PINS[] = {11, 10, 9, 3, 2, 1};
constexpr uint8_t ANGLE_SEQUENCE[] = {0, 45, 90, 135, 180};
constexpr size_t SERVO_COUNT = sizeof(SERVO_PINS) / sizeof(SERVO_PINS[0]);
constexpr size_t STEP_COUNT = sizeof(ANGLE_SEQUENCE) / sizeof(ANGLE_SEQUENCE[0]);

// Akizuki SG90: 0.5 ms to 2.4 ms, with 1.45 ms at the middle position.
constexpr uint16_t SERVO_MIN_US = 500;
constexpr uint16_t SERVO_MAX_US = 2400;
constexpr uint16_t SERVO_PERIOD_US = 20000;  // 50 Hz
constexpr unsigned long STEP_HOLD_MS = 500;
constexpr uint16_t PWM_UPDATE_GUARD_US = 100;

// This board sinks LED current: 3.3V -> 330 ohms -> TLP2348 LED -> GPIO.
// GPIO LOW -> LED ON -> servo signal LOW. GPIO HIGH -> LED OFF -> signal HIGH.
// The LED drive inversion and TLP2348 inversion cancel: use normal GPIO PWM.
constexpr bool INVERT_GPIO_PWM = false;

static_assert(SERVO_COUNT == 6, "Check the board pin mapping");
static_assert(SERVO_MIN_US > 0 && SERVO_MIN_US < SERVO_MAX_US,
              "Check the servo pulse range");
static_assert(SERVO_MAX_US < SERVO_PERIOD_US, "Pulse must fit within the period");
static_assert(PWM_UPDATE_GUARD_US * 2 < SERVO_PERIOD_US,
              "Leave time to update all PWM slices before wrap");

uint32_t servoSliceMask = 0;
uint referenceSlice = 0;
size_t stepIndex = 0;
uint16_t currentPulseUs = SERVO_MIN_US;
unsigned long stepStartedAt = 0;
bool serialWasConnected = false;

void setupServoPwm() {
  for (size_t i = 0; i < SERVO_COUNT; ++i) {
    const uint pin = SERVO_PINS[i];
    gpio_init(pin);
    gpio_put(pin, INVERT_GPIO_PWM ? 1 : 0);
    gpio_set_dir(pin, GPIO_OUT);
    gpio_set_drive_strength(pin, GPIO_DRIVE_STRENGTH_8MA);
    servoSliceMask |= 1u << pwm_gpio_to_slice_num(pin);
  }
  referenceSlice = pwm_gpio_to_slice_num(SERVO_PINS[0]);

  pwm_config config = pwm_get_default_config();
  pwm_config_set_clkdiv(&config, clock_get_hz(clk_sys) / 1000000.0f);
  pwm_config_set_wrap(&config, SERVO_PERIOD_US - 1);
  pwm_config_set_output_polarity(&config, INVERT_GPIO_PWM, INVERT_GPIO_PWM);

  for (uint slice = 0; slice < NUM_PWM_SLICES; ++slice) {
    if (servoSliceMask & (1u << slice)) {
      pwm_init(slice, &config, false);
      pwm_set_counter(slice, 0);
      pwm_set_both_levels(slice, 0, 0);
    }
  }
  for (size_t i = 0; i < SERVO_COUNT; ++i) {
    gpio_set_function(SERVO_PINS[i], GPIO_FUNC_PWM);
  }

  // Start all used counters together; preserve any unrelated PWM slices.
  pwm_set_mask_enabled(pwm_hw->en | servoSliceMask);
}

void setAllServosAngle(uint8_t angle) {
  const uint16_t pulseUs = SERVO_MIN_US +
      uint32_t(angle) * (SERVO_MAX_US - SERVO_MIN_US) / 180u;

  // Compare registers are double-buffered. Avoid a wrap during this batch so
  // all six outputs adopt the new width at the same next 20 ms boundary.
  for (;;) {
    const uint32_t interruptState = save_and_disable_interrupts();
    const uint16_t counter = pwm_get_counter(referenceSlice);
    if (counter >= PWM_UPDATE_GUARD_US &&
        counter < SERVO_PERIOD_US - PWM_UPDATE_GUARD_US) {
      for (uint slice = 0; slice < NUM_PWM_SLICES; ++slice) {
        if (servoSliceMask & (1u << slice)) {
          pwm_set_both_levels(slice, pulseUs, pulseUs);
        }
      }
      restore_interrupts(interruptState);
      currentPulseUs = pulseUs;
      return;
    }
    restore_interrupts(interruptState);
    delayMicroseconds(50);
  }
}

void printTarget() {
  Serial.print("SV0-SV5: ");
  Serial.print(ANGLE_SEQUENCE[stepIndex]);
  Serial.print(" deg, ");
  Serial.print(currentPulseUs);
  Serial.println(" us");
}

void setup() {
  Serial.begin(115200);
  setupServoPwm();
  setAllServosAngle(ANGLE_SEQUENCE[stepIndex]);
  stepStartedAt = millis();
}

void loop() {
  const bool serialConnected = static_cast<bool>(Serial);
  if (serialConnected && !serialWasConnected) {
    Serial.println();
    Serial.println("SV0-SV5 simultaneous servo test (50 Hz)");
    Serial.println("0 -> 45 -> 90 -> 135 -> 180 -> repeat");
    printTarget();
  }
  serialWasConnected = serialConnected;

  const unsigned long now = millis();
  if (now - stepStartedAt >= STEP_HOLD_MS) {
    stepIndex = (stepIndex + 1) % STEP_COUNT;
    setAllServosAngle(ANGLE_SEQUENCE[stepIndex]);
    stepStartedAt = millis();
    if (serialConnected) {
      printTarget();
    }
  }
  delay(1);
}
