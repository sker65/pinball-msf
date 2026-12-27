// Mini-Testfirmware: WLAN + OTA, und alle LEDs an GPIO10 (117 Pixel inkl.
// Vorschalt-LED) blinken jede Sekunde rot / aus. Kein FastLED, kein I2C,
// keine Weboberfläche. Ausgabe über rmtWrite des Arduino-Cores.
// Zurück zur Hauptfirmware: in esp32c3/ wieder `pio run -e ota -t upload`.

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include "secrets.h"

static const int PIN_LED_DATA = 10;
static const int PIN_SHAKER = 4, PIN_SHAKER_GND = 3;  // Motor sicher aus
static const char* HOSTNAME = "msf-lights";
static const int NUM_PIXELS = 117;  // Vorschalt-LED + 116

static rmt_data_t sym[NUM_PIXELS * 24];

static rmt_data_t* putByte(rmt_data_t* p, uint8_t v) {
  for (int b = 7; b >= 0; b--, p++) {
    bool one = v & (1 << b);
    p->level0 = 1;
    p->duration0 = one ? 8 : 4;  // 10 MHz: 1 = 800/400 ns, 0 = 400/800 ns
    p->level1 = 0;
    p->duration1 = one ? 4 : 8;
  }
  return p;
}

// Pixel 0 (Vorschalt-LED, WS2812B) in GRB, alle anderen in RGB wie die
// Lichterkette. Die flachen Strips (GRB) zeigen daher grün statt rot.
static void showAll(bool on) {
  uint8_t v = on ? 51 : 0;  // 20 % Helligkeit
  rmt_data_t* p = sym;
  for (int i = 0; i < NUM_PIXELS; i++) {
    if (i == 0) { p = putByte(p, 0); p = putByte(p, v); }
    else { p = putByte(p, v); p = putByte(p, 0); }
    p = putByte(p, 0);
  }
  rmtWrite(PIN_LED_DATA, sym, NUM_PIXELS * 24, RMT_WAIT_FOR_EVER);
}

void setup() {
  pinMode(PIN_SHAKER, OUTPUT);
  digitalWrite(PIN_SHAKER, LOW);
  pinMode(PIN_SHAKER_GND, OUTPUT);
  digitalWrite(PIN_SHAKER_GND, LOW);

  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);  // C3 SuperMini: volle Leistung ist instabil

  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  rmtInit(PIN_LED_DATA, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_2, 10000000);
  showAll(false);
  ArduinoOTA.onStart([] { showAll(false); });
  ArduinoOTA.begin();
}

void loop() {
  static uint32_t last = 0;
  static bool on = false, announced = false;
  uint32_t now = millis();

  if (!announced && WiFi.status() == WL_CONNECTED) {
    announced = true;
    Serial.printf("MINI-Firmware: %s IP %s, alle LEDs an GPIO%d blinken rot\n", WiFi.SSID().c_str(),
                  WiFi.localIP().toString().c_str(), PIN_LED_DATA);
  }

  if (now - last >= 1000) {
    last = now;
    on = !on;
    showAll(on);
  }

  ArduinoOTA.handle();
  delay(5);
}
