#include "i2c_link.h"
#include <Arduino.h>
#include <Wire.h>
#include "commands.h"
#include "config.h"

static volatile uint16_t status = 0;
static volatile uint32_t messages = 0, bad = 0;

// läuft im I2C-Task des Arduino-Cores, nicht im Interrupt
static void onReceive(int n) {
  uint8_t b[4];
  int k = 0;
  while (Wire.available()) {
    int v = Wire.read();
    if (k < 4) b[k++] = v;
  }
  messages = messages + 1;
  if (k == 1) return;  // nur Registerzeiger, es folgt ein Lesezugriff
  if (k < 1 || k > 3) {
    bad = bad + 1;
    return;
  }
  Cmd c;
  c.reg = b[0];
  c.val = (k >= 2 ? b[1] : 0) | (k >= 3 ? b[2] << 8 : 0);
  c.len = k;
  c.src = SRC_I2C;
  cmdSubmit(c);
}

// readI2C(0x60, 0) von TILT!Audio: 2 Bytes, Low = Szene, High = Version
static void onRequest() {
  uint16_t s = status;
  Wire.write((uint8_t)(s & 0xFF));
  Wire.write((uint8_t)(s >> 8));
}

bool i2cBegin() {
  Wire.onReceive(onReceive);
  Wire.onRequest(onRequest);
  return Wire.begin((uint8_t)I2C_ADDRESS, PIN_SDA, PIN_SCL, 0);
}

void i2cSetStatus(uint16_t s) { status = s; }
uint32_t i2cMessages() { return messages; }
uint32_t i2cBadMessages() { return bad; }
