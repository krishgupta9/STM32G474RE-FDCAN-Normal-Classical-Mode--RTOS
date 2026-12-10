#include <SPI.h>
#include <mcp_can.h>

#define CAN_CS_PIN 10   // Change if your MCP2515 CS pin is wired elsewhere
MCP_CAN CAN0(CAN_CS_PIN);

unsigned long lastTxTime = 0;
const unsigned long txInterval = 1000; // Transmit every 1000 ms
byte txCounter = 0;

void setup() {
  Serial.begin(115200);

  // Check the silver crystal on your MCP2515 board:
  // Use MCP_8MHZ if it says "8.000", or MCP_16MHZ if it says "16.000"
  while (CAN0.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ) != CAN_OK) {
    Serial.println("MCP2515 Init Failed... Retrying");
    delay(500);
  }

  CAN0.setMode(MCP_NORMAL);  // Normal mode so MCP2515 ACKs the STM32
  Serial.println("CAN Transceiver Ready (500 kbps)");
}

void loop() {
  /* 1. RECEIVE: Check for incoming CAN frames from STM32 */
  if (CAN0.checkReceive() == CAN_MSGAVAIL) {
    long unsigned int rxId;
    unsigned char len = 0;
    unsigned char rxBuf[8];

    CAN0.readMsgBuf(&rxId, &len, rxBuf);

    Serial.print("RX | ID: 0x");
    Serial.print(rxId, HEX);
    Serial.print(" | DLC: ");
    Serial.print(len);
    Serial.print(" | Data: ");

    for (byte i = 0; i < len; i++) {
      if (rxBuf[i] < 0x10) Serial.print("0");
      Serial.print(rxBuf[i], HEX);
      Serial.print(" ");
    }
    Serial.println();
  }

  /* 2. TRANSMIT: Send a frame to STM32 every 1 second */
  if (millis() - lastTxTime >= txInterval) {
    lastTxTime = millis();

    byte txBuf[8] = { txCounter++, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70 };

    // Parameters: (ID, 0 = Standard 11-bit frame, DLC = 8, data buffer)
    byte sndStat = CAN0.sendMsgBuf(0x22, 0, 8, txBuf);

    if (sndStat == CAN_OK) {
      Serial.print("TX | ID: 0x22 | Sent counter: ");
      Serial.println(txBuf[0], HEX);
    } else {
      Serial.println("TX | Error Sending Message...");
    }
  }
}