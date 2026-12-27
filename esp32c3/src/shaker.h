#pragma once
#include <stdint.h>
#include "protocol.h"

// Shaker-Motor (12 V, Unwucht) über einen PWM-Motortreiber.
// Meist kurze Rüttler mit konstanter, nicht voller Stärke. Optional ein kurzer
// Anlaufstoß, damit der Motor auch bei knapper Stärke sicher anläuft.
class Shaker {
 public:
  void begin();
  static bool handles(uint8_t reg) { return reg >= Reg::SHAKE && reg <= Reg::SHAKER_KICK; }
  void apply(const Cmd& c, uint32_t now);
  void update(uint32_t now);
  void stop();

  bool running() const { return active; }
  uint8_t duty() const { return curDuty; }
  uint8_t strength() const { return defStrength; }
  uint16_t kickMs() const { return kickMs10 * 10; }
  uint8_t kickStrength() const { return kickStr; }

 private:
  void start(const uint16_t* steps, uint8_t n, uint8_t strength, uint32_t now);
  void setDuty(uint8_t d);
  void save();

  static const uint8_t MAX_STEPS = 16;
  uint16_t steps[MAX_STEPS];  // an, aus, an, aus ... in ms
  uint8_t nSteps = 0, step = 0;
  uint32_t stepStart = 0;
  uint8_t runStrength = 0;
  bool active = false;
  uint8_t curDuty = 0;

  // gespeicherte Einstellungen
  uint8_t defStrength = 140;
  uint8_t kickMs10 = 8;     // Anlaufstoß in 10 ms, 0 = aus
  uint8_t kickStr = 255;
};

extern Shaker shaker;
