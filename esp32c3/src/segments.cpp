#include "segments.h"

// Lage der Segmente auf dem Spielfeld (x: links -> rechts, y: unten -> oben).
// Das GI (80–115) läuft als U: ab 80 links hinunter, über die Schleudern und
// die Unterkante, rechts wieder hinauf bis 115. Die Werte sind geschätzt –
// nach dem Einbau mit der Szene TEST prüfen und hier anpassen.
// Die Ringe liegen in der Backbox (y = 255), die Top-Bar knapp darunter.
const Segment SEGMENTS[SEG_COUNT] = {
    {"SPK_R", 0, 24, 200, 255, 200, 255},
    {"SPK_L", 24, 24, 55, 255, 55, 255},
    {"TOP", 48, 30, 0, 245, 255, 245},
    {"CREA", 78, 2, 120, 225, 136, 225},
    {"GI_UP", 80, 12, 25, 230, 30, 160},     // linke Seite oben, abwärts
    {"SCOOP_UP", 92, 2, 35, 150, 38, 142},
    {"GI_L", 94, 5, 30, 135, 35, 85},        // linke Seite unten, abwärts
    {"SCOOP_LO", 99, 2, 42, 75, 46, 68},
    {"GI_LO1", 101, 2, 52, 58, 60, 50},
    {"SLING_L", 103, 2, 75, 45, 88, 35},
    {"GI_LO2", 105, 2, 115, 18, 140, 18},    // Unterkante, Mitte
    {"SLING_R", 107, 2, 168, 35, 181, 45},
    {"GI_R", 109, 7, 215, 60, 228, 230},     // rechte Seite, aufwärts
};

// 1 = linker Ring läuft andersherum als rechter (Einbaulage)
#define RING_L_REVERSE 1

uint8_t ledSeg[NUM_LEDS];
uint8_t ledX[NUM_LEDS];
uint8_t ledY[NUM_LEDS];
uint8_t ledPos[NUM_LEDS];

void initSegments() {
  for (uint8_t s = 0; s < SEG_COUNT; s++) {
    const Segment& g = SEGMENTS[s];
    for (uint8_t k = 0; k < g.count; k++) {
      int i = g.first + k;
      if (i >= NUM_LEDS) continue;
      int den = g.count > 1 ? g.count - 1 : 1;
      ledSeg[i] = s;
      ledX[i] = g.x0 + ((int)g.x1 - g.x0) * k / den;
      ledY[i] = g.y0 + ((int)g.y1 - g.y0) * k / den;
      ledPos[i] = k;
      if (s == SEG_SPK_L && RING_L_REVERSE) ledPos[i] = (RING_LEDS - k) % RING_LEDS;
    }
  }
}
