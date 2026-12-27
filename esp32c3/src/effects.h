#pragma once
#include <FastLED.h>

struct FxDef {
  uint8_t id;
  const char* name;
  uint16_t durMs;  // Standarddauer; bei HOLD die Länge einer Wiederholung
  bool continuous; // bei HOLD läuft t durch statt in Schleife
  void (*fn)(CRGB* l, uint32_t t, uint32_t dur, uint8_t seed);
};

// nullptr, wenn es die ID nicht gibt
const FxDef* findFx(uint8_t id);
const FxDef* fxTable(size_t& count);
