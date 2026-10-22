#include <Arduino_CAN.h>

#if !defined(ARDUINO_MINIMA) && !defined(ARDUINO_UNOWIFIR4)
#error "Select Arduino UNO R4 Minima or Arduino UNO R4 WiFi."
#endif

void printWriteResult(int result) {
  Serial.print(result == 1 ? "accepted" : "failed");
  Serial.print(" (rc=");
  Serial.print(result);
  Serial.println(')');
}

void printCanEvent() {
  int eventCode = 0;
  // Copy and clear the driver's IRQ-updated event before printing.
  noInterrupts();
  const bool pending = CAN.isError(eventCode);
  if (pending) CAN.clearError();
  interrupts();
  if (!pending) return;

  Serial.print("CAN EVENT code=0x");
  Serial.print(eventCode, HEX);
  Serial.print(' ');
  switch (eventCode) {
    case CAN_EVENT_ERR_WARNING: Serial.println("ERROR_WARNING"); break;
    case CAN_EVENT_ERR_PASSIVE: Serial.println("ERROR_PASSIVE"); break;
    case CAN_EVENT_ERR_BUS_OFF: Serial.println("BUS_OFF"); break;
    case CAN_EVENT_BUS_RECOVERY: Serial.println("BUS_RECOVERY"); break;
    case CAN_EVENT_ERR_CHANNEL: Serial.println("CHANNEL_ERROR"); break;
    case CAN_EVENT_MAILBOX_MESSAGE_LOST: Serial.println("MESSAGE_LOST"); break;
    case CAN_EVENT_ERR_BUS_LOCK: Serial.println("BUS_LOCK"); break;
    case CAN_EVENT_TX_ABORTED: Serial.println("TX_ABORTED"); break;
    case CAN_EVENT_ERR_GLOBAL: Serial.println("GLOBAL_ERROR"); break;
    case CAN_EVENT_TX_FIFO_EMPTY: Serial.println("TX_FIFO_EMPTY"); break;
    default: Serial.println("OTHER_EVENT"); break;
  }
}

void waitWithDiagnostics(unsigned long durationMs) {
  const unsigned long startedAt = millis();
  do {
    printCanEvent();
    delay(10);
  } while (millis() - startedAt < durationMs);
}

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    delay(10);
  }

  Serial.println("CAN Sender: 500 kbps");
  // ArduinoCore-renesas 1.6.0: Minima TX=D4/RX=D5, WiFi TX=D10/RX=D13.
  Serial.print("CAN TX=D");
  Serial.print(PIN_CAN0_TX);
  Serial.print(" RX=D");
  Serial.println(PIN_CAN0_RX);
  Serial.println("accepted means queued; verify reception on the RP2354A.");

  if (!CAN.begin(CanBitRate::BR_500k)) {
    Serial.println("Starting CAN failed!");
    while (true) {
      delay(1000);
    }
  }
}

void loop() {
  uint8_t hello[] = {'h', 'e', 'l', 'l', 'o'};
  CanMsg helloMessage(CanStandardId(0x12), sizeof(hello), hello);
  Serial.print("TX STD id=0x012 DLC=5 ASCII=hello: ");
  // accepted means the driver accepted the frame, not that the peer received it.
  printWriteResult(CAN.write(helloMessage));
  waitWithDiagnostics(1000);

  uint8_t world[] = {'w', 'o', 'r', 'l', 'd'};
  CanMsg worldMessage(CanExtendedId(0xABCDEF), sizeof(world), world);
  Serial.print("TX EXT id=0x00ABCDEF DLC=5 ASCII=world: ");
  printWriteResult(CAN.write(worldMessage));
  waitWithDiagnostics(1000);
}
