#pragma once
#include <FastLED.h>
#include "segments.h"

// Die Kette ist gemischt: GI-Lichterkette und flache Strips (Scoops, Top-Bar)
// erwarten die Farbkanäle in unterschiedlicher Reihenfolge. Gerechnet wird
// überall in RGB; erst kurz vor der Ausgabe werden die Kanäle pro Segment
// umsortiert und die Farbkorrektur angewendet.

enum ColorOrderId : uint8_t { CO_RGB, CO_RBG, CO_GRB, CO_GBR, CO_BRG, CO_BGR, CO_COUNT };

void colorfixBegin();  // lädt gespeicherte Reihenfolgen (NVS)
uint8_t colorOrder(uint8_t seg);
// setzt und speichert; false bei ungültigen Werten
bool setColorOrder(uint8_t seg, uint8_t order);
const char* colorOrderName(uint8_t order);

// Vorschalt-LED (Dioden-Trick): 0 oder 1, wird gespeichert
uint8_t leadPixels();
void setLeadPixels(uint8_t n);

// in (RGB, logisch, NUM_LEDS) -> out (Bytes in Leitungsreihenfolge, WIRE_LEDS)
void colorfixApply(const CRGB* in, CRGB* out);
