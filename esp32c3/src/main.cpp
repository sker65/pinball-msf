// Lichtsteuerung Mary Shelley's Frankenstein auf ESP32-C3 SuperMini.
// Befehle kommen per I2C von TILT!Audio (sendI2C/sendI2CW an 0x60),
// über die Weboberfläche oder über die serielle Konsole (USB).
// Protokoll und Sound-Zuordnung: ../docs/LIGHTSHOW.md

#include <Arduino.h>
#include <FastLED.h>
#include <WiFi.h>
#include "colorfix.h"
#include "commands.h"
#include "config.h"
#include "i2c_link.h"
#include "ledout.h"
#include "lightshow.h"
#include "net.h"
#include "pintest.h"
#include "scenes.h"
#include "shaker.h"

static CRGB leds[NUM_LEDS];  // gerechnet wird in RGB
static CRGB wire[WIRE_LEDS];  // Ausgabe: Kanäle pro Segment umsortiert, ggf. mit Vorschalt-LED

// leds -> wire -> LED-Kette
static void present() {
  if (pinTestActive()) return;  // Pin gehört gerade dem Pintest
  colorfixApply(leds, wire);
  ledOutShow(wire, WIRE_LEDS);
}
static LightShow show;
static uint32_t lastFrame = 0, statusLedOff = 0;

static void printHelp() {
  Serial.println("Befehle: <reg> <wert> [high]   z.B. '1 2' = Szene NORMAL, '2 0x07' = FX JACKPOT");
  Serial.println("         ?  = Status");
}

static void printStatus() {
  Serial.printf("Szene 0x%02X %s, Helligkeit %u, I2C %lu Nachrichten (%lu fehlerhaft), WLAN %s, RSSI %d dBm\n", show.scene(),
                sceneName(show.scene()), show.brightness(), (unsigned long)i2cMessages(),
                (unsigned long)i2cBadMessages(), netActive() ? "an" : "aus", (int)WiFi.RSSI());
}

static void serialLoop() {
  static char line[48];
  static int n = 0;
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\r') continue;
    if (ch != '\n' && n < (int)sizeof(line) - 1) {
      line[n++] = ch;
      continue;
    }
    line[n] = 0;
    n = 0;
    if (line[0] == '?') {
      printStatus();
    } else if (line[0]) {
      Cmd c;
      if (cmdParse(line, SRC_SERIAL, c)) cmdSubmit(c);
      else printHelp();
    }
  }
}

void setup() {
  shaker.begin();  // zuerst: Motor sicher aus
  Serial.begin(115200);
  pinMode(PIN_STATUS_LED, OUTPUT);
  digitalWrite(PIN_STATUS_LED, HIGH);

  initSegments();
  colorfixBegin();
  // Reihenfolge und Farbkorrektur macht colorfixApply() pro Segment
  if (!ledOutBegin()) Serial.println("LED-Ausgabe (RMT) konnte nicht gestartet werden");
  ledOutShow(wire, WIRE_LEDS);  // alles aus

  cmdBegin();
  show.begin(millis());
  if (!i2cBegin()) Serial.println("I2C-Slave konnte nicht gestartet werden");
  netBegin(&show, leds, present);

  Serial.printf("MSF Lights FW %d, I2C 0x%02X (SDA %d, SCL %d), LEDs an GPIO %d\n", FW_VERSION, I2C_ADDRESS,
                PIN_SDA, PIN_SCL, PIN_LED_DATA);
  printHelp();
}

void loop() {
  uint32_t now = millis();

  Cmd c;
  while (cmdReceive(c)) {
    cmdLog(c, now);
    if (c.reg == Reg::PINTEST) pinTestSet(c.val & 0xFF, now);
    else if (Shaker::handles(c.reg)) shaker.apply(c, now);
    else show.apply(c, now);
    digitalWrite(PIN_STATUS_LED, LOW);  // kurz aufblitzen bei jedem Befehl
    statusLedOff = now + 30;
    if (c.src != SRC_I2C) Serial.printf("cmd reg 0x%02X val 0x%04X\n", c.reg, c.val);
  }
  if (statusLedOff && now >= statusLedOff) {
    digitalWrite(PIN_STATUS_LED, HIGH);
    statusLedOff = 0;
  }

  int16_t ota = show.takeOtaRequest();
  if (ota >= 0) netRequestWindow(ota ? WIFI_OTA_MS : 0, now);

  shaker.update(now);
  pinTestUpdate(now);
  i2cSetStatus(show.statusWord());

  if (now - lastFrame >= FRAME_MS) {
    lastFrame = now;
    show.render(now, leds);
    present();
  }

  netLoop(now);
  serialLoop();
}
