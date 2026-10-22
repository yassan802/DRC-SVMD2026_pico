#include <Arduino.h>
#include <ACAN2040.h>
#include <hardware/sync.h>
#include <string.h>

#if !defined(ARDUINO_ARCH_RP2040) || !PICO_RP2350
#error "Select Generic RP2350 in the Earle Philhower Arduino-Pico core."
#endif

constexpr uint8_t CAN_TX_PIN = 20;
constexpr uint8_t CAN_RX_PIN = 19;
constexpr uint8_t CAN_PIO = 0;
constexpr uint32_t CAN_BITRATE = 500000;
constexpr uint32_t HELLO_STANDARD_ID = 0x12;
constexpr uint32_t WORLD_EXTENDED_ID = 0xABCDEF;
constexpr uint8_t RX_QUEUE_SIZE = 32;
constexpr unsigned long STATUS_INTERVAL_MS = 5000;

can2040_msg rxQueue[RX_QUEUE_SIZE];
volatile uint8_t rxHead = 0;
volatile uint8_t rxTail = 0;
volatile uint32_t queueDrops = 0;
volatile uint32_t driverOverflowEvents = 0;

// Keep the short interrupt callback in RAM. Printing happens in loop().
void onCanEvent(can2040*, uint32_t, can2040_msg*)
    __attribute__((section(".time_critical.can_receive_callback")));

void onCanEvent(can2040*, uint32_t notification, can2040_msg* message) {
  if (notification & CAN2040_NOTIFY_ERROR) {
    ++driverOverflowEvents;
    return;
  }
  if (!(notification & CAN2040_NOTIFY_RX) || message == nullptr) {
    return;
  }

  const uint8_t head = rxHead;
  const uint8_t next = (head + 1) % RX_QUEUE_SIZE;
  if (next == rxTail) {
    ++queueDrops;
    return;
  }
  rxQueue[head] = *message;
  __dmb();
  rxHead = next;
}

// TX stays enabled so valid received frames are acknowledged on the CAN bus.
// This sketch never queues an application data frame or a hello reply.
ACAN2040 canBus(CAN_PIO, CAN_TX_PIN, CAN_RX_PIN, CAN_BITRATE, F_CPU, onCanEvent);
uint32_t receivedCount = 0;
uint32_t helloCount = 0;
uint32_t worldCount = 0;
unsigned long lastReceivedAt = 0;
unsigned long lastStatusAt = 0;
bool serialWasConnected = false;

bool popReceived(can2040_msg& message) {
  const uint32_t interruptState = save_and_disable_interrupts();
  const bool available = rxTail != rxHead;
  if (available) {
    message = rxQueue[rxTail];
    rxTail = (rxTail + 1) % RX_QUEUE_SIZE;
  }
  restore_interrupts(interruptState);
  return available;
}

bool isExpectedHello(const can2040_msg& message) {
  // Exact ID comparison also rejects extended and remote frames.
  return message.id == HELLO_STANDARD_ID && message.dlc == 5 &&
         memcmp(message.data, "hello", 5) == 0;
}

bool isExpectedWorld(const can2040_msg& message) {
  // Require the extended-ID flag, and reject remote frames.
  return message.id == (CAN2040_ID_EFF | WORLD_EXTENDED_ID) &&
         message.dlc == 5 && memcmp(message.data, "world", 5) == 0;
}

void printReceived(const can2040_msg& message) {
  const bool extended = (message.id & CAN2040_ID_EFF) != 0;
  const bool remote = (message.id & CAN2040_ID_RTR) != 0;
  Serial.printf("RX #%lu id=0x%0*lX %s%s dlc=%lu data=",
                (unsigned long)receivedCount,
                extended ? 8 : 3,
                (unsigned long)(message.id & 0x1FFFFFFFu),
                extended ? "EXT" : "STD", remote ? " RTR" : "",
                (unsigned long)message.dlc);
  if (remote) {
    Serial.println("<remote frame>");
    return;
  }

  for (uint32_t i = 0; i < message.dlc && i < 8; ++i) {
    if (i != 0) Serial.print(' ');
    Serial.printf("%02X", (unsigned int)message.data[i]);
  }
  Serial.print(" ascii=\"");
  for (uint32_t i = 0; i < message.dlc && i < 8; ++i) {
    const uint8_t byte = message.data[i];
    Serial.write(byte >= 32 && byte <= 126 ? byte : '.');
  }
  Serial.println('"');
}

void printStatus() {
  can2040_stats stats{};
  const uint32_t interruptState = save_and_disable_interrupts();
  canBus.get_statistics(&stats);
  const uint32_t dropped = queueDrops;
  const uint32_t overflows = driverOverflowEvents;
  restore_interrupts(interruptState);

  Serial.printf("STATUS rx=%lu hello_ok=%lu world_ok=%lu parse_errors=%lu "
                "driver_overflows=%lu queue_drops=%lu\n",
                (unsigned long)stats.rx_total, (unsigned long)helloCount,
                (unsigned long)worldCount,
                (unsigned long)stats.parse_error, (unsigned long)overflows,
                (unsigned long)dropped);
}

void setup() {
  Serial.begin(115200);
  canBus.begin();
  lastReceivedAt = millis();
  lastStatusAt = lastReceivedAt;
}

void loop() {
  const bool serialConnected = static_cast<bool>(Serial);
  if (serialConnected && !serialWasConnected) {
    Serial.println();
    Serial.println("CAN receive test: 500 kbps, RX=GPIO19 TX=GPIO20, PIO0.");
    Serial.println("Expect STD ID 0x012, DLC=5, ASCII hello.");
    Serial.println("Expect EXT ID 0x00ABCDEF, DLC=5, ASCII world.");
    Serial.println("CAN ACK enabled; application RX only.");
    printStatus();
    lastStatusAt = millis();
  }
  serialWasConnected = serialConnected;

  can2040_msg message{};
  for (uint8_t budget = 0; budget < 16 && popReceived(message); ++budget) {
    ++receivedCount;
    lastReceivedAt = millis();
    const bool expectedHello = isExpectedHello(message);
    const bool expectedWorld = isExpectedWorld(message);
    if (expectedHello) ++helloCount;
    if (expectedWorld) ++worldCount;
    if (serialConnected) {
      printReceived(message);
      if (expectedHello) {
        Serial.printf("STD hello OK (count=%lu)\n", (unsigned long)helloCount);
      }
      if (expectedWorld) {
        Serial.printf("EXT world OK (count=%lu)\n", (unsigned long)worldCount);
      }
    }
  }

  const unsigned long now = millis();
  if (serialConnected && now - lastStatusAt >= STATUS_INTERVAL_MS) {
    lastStatusAt = now;
    printStatus();
    if (now - lastReceivedAt >= STATUS_INTERVAL_MS) {
      Serial.println("No CAN frame received for 5 s. Check sender and wiring.");
    }
  }
  delay(1);
}
