#include <Arduino.h>
#include "driver/twai.h"
#include <string.h>

// Same pins, bitrate, ID and payload as the supplied ESP32 sketch.
constexpr gpio_num_t CAN_TX_PIN = GPIO_NUM_16;
constexpr gpio_num_t CAN_RX_PIN = GPIO_NUM_4;
constexpr uint32_t SEND_INTERVAL_MS = 1000;
bool canStarted = false;
uint32_t queuedCount = 0;
uint32_t txSuccessCount = 0;
uint32_t replyCount = 0;
uint32_t lastSendAt = 0;
uint32_t lastStatusAt = 0;

void setup() {
  Serial.begin(115200);
  twai_general_config_t general = TWAI_GENERAL_CONFIG_DEFAULT(CAN_TX_PIN, CAN_RX_PIN, TWAI_MODE_NORMAL);
  general.alerts_enabled = TWAI_ALERT_TX_SUCCESS | TWAI_ALERT_TX_FAILED |
                          TWAI_ALERT_BUS_ERROR | TWAI_ALERT_BUS_OFF |
                          TWAI_ALERT_BUS_RECOVERED;
  twai_timing_config_t timing = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  esp_err_t result = twai_driver_install(&general, &timing, &filter);
  if (result != ESP_OK) {
    Serial.printf("TWAI install failed: %s\n", esp_err_to_name(result));
    return;
  }
  result = twai_start();
  if (result != ESP_OK) {
    Serial.printf("TWAI start failed: %s\n", esp_err_to_name(result));
    return;
  }
  canStarted = true;
  lastSendAt = millis();
  Serial.println("TWAI started: 500 kbps, TX=GPIO16 RX=GPIO4, STD 0x123 hello.");
}

void loop() {
  if (!canStarted) {
    delay(10);
    return;
  }
  uint32_t alerts = 0;
  if (twai_read_alerts(&alerts, 0) == ESP_OK) {
    if (alerts & TWAI_ALERT_TX_SUCCESS) {
      ++txSuccessCount;
      Serial.println("CAN TX SUCCESS (bus ACK received)");
    }
    if (alerts & TWAI_ALERT_TX_FAILED) Serial.println("CAN TX FAILED");
    if (alerts & TWAI_ALERT_BUS_ERROR) Serial.println("CAN BUS ERROR");
    if (alerts & TWAI_ALERT_BUS_OFF) {
      Serial.println("CAN BUS OFF; automatic recovery requested.");
      const esp_err_t result = twai_initiate_recovery();
      if (result != ESP_OK) Serial.printf("Recovery failed: %s\n", esp_err_to_name(result));
    }
    if (alerts & TWAI_ALERT_BUS_RECOVERED) {
      const esp_err_t result = twai_start();
      Serial.printf("CAN recovered; restart: %s\n", esp_err_to_name(result));
    }
  }

  twai_message_t received{};
  for (uint8_t budget = 0; budget < 16 && twai_receive(&received, 0) == ESP_OK; ++budget) {
    Serial.printf("CAN RX id=0x%03lX %s%s dlc=%u data=",
                  (unsigned long)received.identifier, received.extd ? "EXT" : "STD",
                  received.rtr ? " RTR" : "", received.data_length_code);
    if (!received.rtr) {
      for (uint8_t index = 0; index < received.data_length_code && index < 8; ++index) {
        Serial.printf("%02X ", received.data[index]);
      }
    }
    Serial.println();
    if (!received.extd && !received.rtr && received.identifier == 0x321 &&
        received.data_length_code == 5 && memcmp(received.data, "hello", 5) == 0) {
      ++replyCount;
      Serial.println("RP2354A hello reply verified.");
    }
  }

  const uint32_t now = millis();
  twai_status_info_t status{};
  const esp_err_t statusResult = twai_get_status_info(&status);
  if (uint32_t(now - lastSendAt) >= SEND_INTERVAL_MS) {
    lastSendAt = now;
    if (statusResult == ESP_OK && status.state == TWAI_STATE_RUNNING && status.msgs_to_tx == 0) {
      twai_message_t message{};
      message.identifier = 0x123;
      message.data_length_code = 5;
      memcpy(message.data, "hello", 5);
      const esp_err_t result = twai_transmit(&message, 0);
      if (result == ESP_OK) {
        ++queuedCount;
        Serial.println("CAN TX QUEUED (waiting for bus confirmation)");
      } else {
        Serial.printf("CAN enqueue failed: %s\n", esp_err_to_name(result));
      }
    }
  }
  if (uint32_t(now - lastStatusAt) >= 5000 && statusResult == ESP_OK) {
    lastStatusAt = now;
    // Alerts are coalesced flags; txSuccessCount counts observed notifications.
    Serial.printf("queued=%lu tx_success_alerts=%lu replies=%lu state=%d TEC=%lu REC=%lu bus_errors=%lu tx_failed=%lu\n",
                  (unsigned long)queuedCount, (unsigned long)txSuccessCount,
                  (unsigned long)replyCount, int(status.state),
                  (unsigned long)status.tx_error_counter, (unsigned long)status.rx_error_counter,
                  (unsigned long)status.bus_error_count, (unsigned long)status.tx_failed_count);
  }
  delay(1);
}
