#include "pintest.h"
#include <Arduino.h>
#include "config.h"
#include "shaker.h"

static const uint32_t PINTEST_MAX_MS = 120000;

static bool active = false, level = false;
static uint32_t started = 0, lastToggle = 0;

void pinTestSet(bool on, uint32_t now) {
  if (on && !active) {
    active = true;
    started = lastToggle = now;
    level = true;
    pinMode(PIN_LED_DATA, OUTPUT);  // löst den Pin von der LED-Ausgabe (RMT)
    digitalWrite(PIN_LED_DATA, HIGH);
    Serial.println("Pintest an: GPIO10 wechselt jede Sekunde 3,3 V / 0 V");
  } else if (!on && active) {
    Serial.println("Pintest aus, Neustart");
    shaker.stop();
    delay(100);
    ESP.restart();
  }
}

bool pinTestActive() { return active; }
bool pinTestLevel() { return level; }

void pinTestUpdate(uint32_t now) {
  if (!active) return;
  if (now - started > PINTEST_MAX_MS) pinTestSet(false, now);
  if (now - lastToggle >= 1000) {
    lastToggle = now;
    level = !level;
    digitalWrite(PIN_LED_DATA, level ? HIGH : LOW);
  }
}
