#include "colorfix.h"
#include <Arduino.h>
#include <Preferences.h>

// Am Flipper getestet: Ringe, Top-Bar, Figur und Scoops sind GRB (WS2812B),
// die GI-Lichterkette ist RGB.
// Über Weboberfläche oder Reg 0x08 änderbar, wird im Flash gespeichert.
static const uint8_t DEFAULT_ORDER[SEG_COUNT] = {
    CO_GRB,  // SPK_R
    CO_GRB,  // SPK_L
    CO_GRB,  // TOP
    CO_GRB,  // CREA
    CO_RGB,  // GI_UP
    CO_GRB,  // SCOOP_UP
    CO_RGB,  // GI_L
    CO_GRB,  // SCOOP_LO
    CO_RGB,  // GI_LO1
    CO_RGB,  // SLING_L
    CO_RGB,  // GI_LO2
    CO_RGB,  // SLING_R
    CO_RGB,  // GI_R
};

// Farbkorrektur: Lichterkette wie bisher TypicalPixelString, Strips TypicalLEDStrip
static bool isStrip(uint8_t seg) { return seg == SEG_TOP || seg == SEG_SCOOP_UP || seg == SEG_SCOOP_LO; }

// für jede Reihenfolge: welcher logische Kanal (0=R,1=G,2=B) an Position 0..2 gesendet wird
static const uint8_t MAP[CO_COUNT][3] = {
    {0, 1, 2},  // RGB
    {0, 2, 1},  // RBG
    {1, 0, 2},  // GRB
    {1, 2, 0},  // GBR
    {2, 0, 1},  // BRG
    {2, 1, 0},  // BGR
};
static const char* NAMES[CO_COUNT] = {"RGB", "RBG", "GRB", "GBR", "BRG", "BGR"};

static uint8_t order[SEG_COUNT];
static uint8_t lead = 0;
static Preferences prefs;

void colorfixBegin() {
  prefs.begin("msf", false);
  size_t n = prefs.isKey("order") ? prefs.getBytes("order", order, sizeof(order)) : 0;
  if (n != sizeof(order)) memcpy(order, DEFAULT_ORDER, sizeof(order));
  for (auto& o : order)
    if (o >= CO_COUNT) o = CO_RGB;
  lead = prefs.getUChar("lead", 0) ? 1 : 0;
}

uint8_t leadPixels() { return lead; }

void setLeadPixels(uint8_t n) {
  n = n ? 1 : 0;
  if (n == lead) return;
  lead = n;
  prefs.putUChar("lead", lead);
}

uint8_t colorOrder(uint8_t seg) { return seg < SEG_COUNT ? order[seg] : CO_RGB; }

bool setColorOrder(uint8_t seg, uint8_t o) {
  if (seg >= SEG_COUNT || o >= CO_COUNT) return false;
  if (order[seg] == o) return true;
  order[seg] = o;
  prefs.putBytes("order", order, sizeof(order));
  return true;
}

const char* colorOrderName(uint8_t o) { return o < CO_COUNT ? NAMES[o] : "?"; }

void colorfixApply(const CRGB* in, CRGB* out) {
  const CRGB corrString(TypicalPixelString), corrStrip(TypicalLEDStrip);
  // Vorschalt-LED blinkt rot im Sekundentakt (Kontrolle, dass Daten ankommen).
  // Gesendet als GRB wie bei WS2812B; zeigt sie grün, ist sie RGB.
  if (lead) out[0] = (millis() / 500) % 2 ? CRGB::Black : CRGB(0, 255, 0);
  else out[NUM_LEDS] = CRGB::Black;  // Pixel ins Leere
  out += lead;
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t s = ledSeg[i];
    const CRGB& k = isStrip(s) ? corrStrip : corrString;
    uint8_t c[3] = {scale8_video(in[i].r, k.r), scale8_video(in[i].g, k.g), scale8_video(in[i].b, k.b)};
    const uint8_t* m = MAP[order[s]];
    out[i] = CRGB(c[m[0]], c[m[1]], c[m[2]]);
  }
}
