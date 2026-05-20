#include <Arduino.h>

// K-Line Physical Pins (Example for ESP32)
#define K_LINE_RX 16
#define K_LINE_TX 17

// J2534 or Serial Comm with PC
#define PC_SERIAL Serial

void setup() {
  // Initialize PC communication (Virtual COM port)
  PC_SERIAL.begin(115200);

  // Initialize K-Line serial communication (10400 Baud for Honda)
  Serial2.begin(10400, SERIAL_8N1, K_LINE_RX, K_LINE_TX);

  PC_SERIAL.println("DIY Honda HIM Firmware - Ready");
}

void kline_fast_init() {
  PC_SERIAL.println("Starting Fast Init...");

  // Temporarily detach Serial2 to bit-bang the initialization sequence
  pinMode(K_LINE_TX, OUTPUT);
  digitalWrite(K_LINE_TX, HIGH);
  delay(5);

  // 1. Break / Pull Low for 70ms
  digitalWrite(K_LINE_TX, LOW);
  delay(70);

  // 2. Sleep / Pull High for 130ms
  digitalWrite(K_LINE_TX, HIGH);
  delay(130);

  // 3. Send 0xFE (KWP2000 fast init all nodes for Honda)
  // Reattach hardware serial to send the byte properly at 10400 baud
  Serial2.begin(10400, SERIAL_8N1, K_LINE_RX, K_LINE_TX);
  Serial2.write(0xFE);

  // Wait for ECU response (e.g. 0x72 or similar ACK)
  unsigned long timeout = millis() + 500;
  bool success = false;

  while(millis() < timeout) {
    if(Serial2.available()) {
      byte resp = Serial2.read();
      PC_SERIAL.print("ECU Init Response: 0x");
      PC_SERIAL.println(resp, HEX);
      success = true;
    }
  }

  if(!success) {
    PC_SERIAL.println("Init Failed - No Response.");
  }
}

void loop() {
  // Simple command parser from PC software
  if (PC_SERIAL.available()) {
    char cmd = PC_SERIAL.read();

    if (cmd == 'I') {
      // Trigger Initialization from PC
      kline_fast_init();
    }
    else if (cmd == 'P') {
      // Pass-thru mode
      while(PC_SERIAL.available()) {
        Serial2.write(PC_SERIAL.read());
      }
    }
  }

  // Return data from ECU back to PC
  if (Serial2.available()) {
    PC_SERIAL.write(Serial2.read());
  }
}
