#include "shaker.h"
#include <driver/gpio.h>
#include <Arduino.h>
#include <Preferences.h>
#include "config.h"

Shaker shaker;
static Preferences prefs;

// Muster: an, aus, an, aus ... (ms). Nummer = Wert für Reg 0x0B.
struct Pattern {
  const char* name;
  uint8_t n;
  uint16_t steps[9];
};
static const Pattern PATTERNS[] = {
    {"", 0, {}},
    {"TAP", 1, {150}},                                        // 1 kurzes Tippen
    {"SHORT", 1, {300}},                                      // 2 kurzer Rüttler
    {"DOUBLE", 3, {200, 150, 200}},                           // 3 doppelt
    {"LONG", 1, {800}},                                       // 4 lang
    {"RUMBLE", 7, {150, 100, 150, 100, 150, 100, 150}},       // 5 Grollen
    {"HEARTBEAT", 7, {120, 150, 120, 500, 120, 150, 120}},    // 6 Herzschlag
    {"QUAKE", 1, {2000}},                                     // 7 Beben
};
static const uint8_t PATTERN_COUNT = sizeof(PATTERNS) / sizeof(PATTERNS[0]);

void Shaker::begin() {
  // sofort aus, bevor irgendetwas anderes passiert
  pinMode(PIN_SHAKER, OUTPUT);
  digitalWrite(PIN_SHAKER, LOW);
  pinMode(PIN_SHAKER_GND, OUTPUT);
  digitalWrite(PIN_SHAKER_GND, LOW);
  gpio_set_drive_capability((gpio_num_t)PIN_SHAKER_GND, GPIO_DRIVE_CAP_3);
  ledcAttach(PIN_SHAKER, SHAKER_PWM_FREQ, 8);
  setDuty(0);
  prefs.begin("shaker", false);
  defStrength = prefs.getUChar("str", defStrength);
  kickMs10 = prefs.getUChar("kick", kickMs10);
  kickStr = prefs.getUChar("kstr", kickStr);
}

void Shaker::save() {
  prefs.putUChar("str", defStrength);
  prefs.putUChar("kick", kickMs10);
  prefs.putUChar("kstr", kickStr);
}

void Shaker::setDuty(uint8_t d) {
  if (d == curDuty) return;
  curDuty = d;
  ledcWrite(PIN_SHAKER, d);
}

void Shaker::stop() {
  active = false;
  setDuty(0);
}

void Shaker::start(const uint16_t* s, uint8_t n, uint8_t strength, uint32_t now) {
  if (n == 0 || strength == 0) {
    stop();
    return;
  }
  nSteps = n > MAX_STEPS ? MAX_STEPS : n;
  for (uint8_t k = 0; k < nSteps; k++) steps[k] = (k % 2 == 0 && s[k] > SHAKER_MAX_MS) ? SHAKER_MAX_MS : s[k];
  step = 0;
  stepStart = now;
  runStrength = strength;
  active = true;
  update(now);
}

void Shaker::apply(const Cmd& c, uint32_t now) {
  uint8_t lo = c.val & 0xFF, hi = c.val >> 8;
  uint8_t strength = (c.len >= 3 && hi) ? hi : defStrength;
  switch (c.reg) {
    case Reg::SHAKE: {  // lo = Dauer in 100 ms, 0 = sofort aus
      if (lo == 0) {
        stop();
        return;
      }
      uint16_t ms = lo * 100;
      start(&ms, 1, strength, now);
      break;
    }
    case Reg::SHAKE_PATTERN:
      if (lo == 0 || lo >= PATTERN_COUNT) {
        stop();
        return;
      }
      start(PATTERNS[lo].steps, PATTERNS[lo].n, strength, now);
      break;
    case Reg::SHAKER_STRENGTH:
      defStrength = lo;
      save();
      break;
    case Reg::SHAKER_KICK:  // lo = Anlaufstoß in 10 ms, hi = dessen Stärke
      kickMs10 = lo;
      if (c.len >= 3) kickStr = hi;
      save();
      break;
  }
}

void Shaker::update(uint32_t now) {
  if (!active) return;
  while (step < nSteps && now - stepStart >= steps[step]) {
    stepStart += steps[step];
    step++;
  }
  if (step >= nSteps) {
    stop();
    return;
  }
  if (step % 2) {  // Pause
    setDuty(0);
    return;
  }
  uint32_t t = now - stepStart;
  bool kick = kickMs10 && t < kickMs10 * 10u;
  setDuty(kick ? max(kickStr, runStrength) : runStrength);
}
