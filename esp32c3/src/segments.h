#pragma once
#include <FastLED.h>
#include "config.h"

// Segmente in der Reihenfolge der Kette (Nummern = SEGCOLOR-Nummern).
enum SegId : uint8_t {
  SEG_SPK_R,     // 0–23   Ring rechter Lautsprecher
  SEG_SPK_L,     // 24–47  Ring linker Lautsprecher
  SEG_TOP,       // 48–77  Top-Bar, links -> rechts
  SEG_CREA,      // 78–79  Frankenstein-Figur
  SEG_GI_UP,     // 80–91  GI oben
  SEG_SCOOP_UP,  // 92–93  oberes Scoop
  SEG_GI_L,      // 94–98  GI links
  SEG_SCOOP_LO,  // 99–100 unteres Scoop
  SEG_GI_LO1,    // 101–102 GI unten
  SEG_SLING_L,   // 103–104 linke Schleuder
  SEG_GI_LO2,    // 105–106 GI unten
  SEG_SLING_R,   // 107–108 rechte Schleuder
  SEG_GI_R,      // 109–115 GI rechts
  SEG_COUNT
};

struct Segment {
  const char* name;
  uint8_t first;
  uint8_t count;
  // geschätzte Lage auf dem Spielfeld (0..255) für erste und letzte LED,
  // dazwischen linear. x: links -> rechts, y: unten (Flipper) -> oben (Backbox)
  uint8_t x0, y0, x1, y1;
};

extern const Segment SEGMENTS[SEG_COUNT];

typedef uint16_t SegMask;
#define SEGBIT(s) ((SegMask)1 << (s))

constexpr SegMask MASK_RINGS = SEGBIT(SEG_SPK_R) | SEGBIT(SEG_SPK_L);
constexpr SegMask MASK_TOP = SEGBIT(SEG_TOP);
constexpr SegMask MASK_CREA = SEGBIT(SEG_CREA);
constexpr SegMask MASK_SLINGS = SEGBIT(SEG_SLING_L) | SEGBIT(SEG_SLING_R);
constexpr SegMask MASK_GI_LO = SEGBIT(SEG_GI_LO1) | SEGBIT(SEG_GI_LO2);
// alles auf dem Spielfeld außer der Figur
constexpr SegMask MASK_PLAYFIELD = SEGBIT(SEG_GI_UP) | SEGBIT(SEG_SCOOP_UP) | SEGBIT(SEG_GI_L) |
                                   SEGBIT(SEG_SCOOP_LO) | MASK_GI_LO | MASK_SLINGS | SEGBIT(SEG_GI_R);
constexpr SegMask MASK_ALL = (SegMask)((1u << SEG_COUNT) - 1);

// pro LED vorberechnet
extern uint8_t ledSeg[NUM_LEDS];
extern uint8_t ledX[NUM_LEDS];
extern uint8_t ledY[NUM_LEDS];
// Position im Segment (0..count-1); bei den Ringen im Uhrzeigersinn
extern uint8_t ledPos[NUM_LEDS];

void initSegments();

inline bool inMask(int i, SegMask m) { return m & SEGBIT(ledSeg[i]); }

#define RING_LEDS 24
#define TOP_LEDS 30
#define TOP_FIRST 48
#define CREA_FIRST 78
