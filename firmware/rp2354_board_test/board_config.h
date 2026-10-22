#pragma once

#include <stdint.h>

// GPIO numbers, not the physical QFN pin numbers.
constexpr uint8_t SERVO_PINS[] = {11, 10, 9, 3, 2, 1};  // SV0..SV5
constexpr uint8_t LIMIT_PINS[] = {17, 16, 13, 12};       // SW0..SW3
constexpr uint8_t LED_PIN = 0;
constexpr uint8_t CAN_TX_PIN = 20;
constexpr uint8_t CAN_RX_PIN = 19;
constexpr uint8_t CAN_PIO = 0;
constexpr uint32_t CAN_BITRATE = 500000;
constexpr uint32_t ESP32_CAN_ID = 0x123;
constexpr uint32_t BOARD_CAN_ID = 0x321;

// A deliberately limited initial test range; these are pulse widths, not angles.
constexpr uint16_t SERVO_PERIOD_US = 20000;  // 50 Hz
constexpr uint16_t SERVO_MIN_US = 1000;
constexpr uint16_t SERVO_CENTER_US = 1450;   // Akizuki SG90 datasheet neutral
constexpr uint16_t SERVO_MAX_US = 2000;
constexpr uint16_t TEST_PULSES_US[] = {1450, 1200, 1700, 1450};
constexpr uint32_t TEST_STEP_MS = 700;
constexpr uint32_t LIMIT_DEBOUNCE_MS = 20;

constexpr uint8_t SERVO_COUNT = sizeof(SERVO_PINS) / sizeof(SERVO_PINS[0]);
constexpr uint8_t LIMIT_COUNT = sizeof(LIMIT_PINS) / sizeof(LIMIT_PINS[0]);
constexpr uint8_t TEST_STEP_COUNT = sizeof(TEST_PULSES_US) / sizeof(TEST_PULSES_US[0]);

static_assert(SERVO_MIN_US <= SERVO_CENTER_US && SERVO_CENTER_US <= SERVO_MAX_US,
              "Neutral must be inside the permitted pulse range");
static_assert(SERVO_MAX_US < SERVO_PERIOD_US, "Pulse must be shorter than the period");
static_assert(SERVO_COUNT == 6 && LIMIT_COUNT == 4, "Check the board pin mapping");
