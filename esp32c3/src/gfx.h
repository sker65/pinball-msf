#pragma once
#include <FastLED.h>
#include "segments.h"

// Farben aus dem Spielfeld
const CRGB C_WARM(255, 214, 170);   // Warmweiß wie die alten GI-Lampen
const CRGB C_FLASH(200, 220, 255);  // Blitz, weiß-blau
const CRGB C_GOLD(255, 160, 0);
const CRGB C_CREA_GREEN(0, 255, 30);
const CRGB C_ICE(170, 225, 255);
const CRGB C_BLOOD(180, 0, 0);

inline void fillMask(CRGB* l, SegMask m, const CRGB& c) {
  for (int i = 0; i < NUM_LEDS; i++)
    if (inMask(i, m)) l[i] = c;
}

// Mischt c mit Anteil amt (0..255) in alle LEDs der Maske
inline void blendMask(CRGB* l, SegMask m, const CRGB& c, uint8_t amt) {
  if (!amt) return;
  for (int i = 0; i < NUM_LEDS; i++)
    if (inMask(i, m)) nblend(l[i], c, amt);
}

inline void scaleMask(CRGB* l, SegMask m, uint8_t scale) {
  for (int i = 0; i < NUM_LEDS; i++)
    if (inMask(i, m)) l[i].nscale8(scale);
}

// Dreieck: 0 -> 255 -> 0 über p = 0..255
inline uint8_t tri8(uint8_t p) { return p < 128 ? p * 2 : (255 - p) * 2; }

// Fortschritt t/dur als 0..255
inline uint8_t prog8(uint32_t t, uint32_t dur) { return dur ? (t >= dur ? 255 : (uint8_t)(t * 255 / dur)) : 255; }

// Hüllkurve: Einblenden über att ms, Ausblenden über rel ms vor dur
inline uint8_t envelope(uint32_t t, uint32_t dur, uint32_t att, uint32_t rel) {
  if (t >= dur) return 0;
  if (att && t < att) return t * 255 / att;
  if (rel && t + rel > dur) return (dur - t) * 255 / rel;
  return 255;
}

// Herzschlag: Doppelpuls pro Periode, 0..255
inline uint8_t heartbeat(uint32_t t, uint32_t period) {
  uint32_t ph = t % period;
  uint32_t a = period * 13 / 100, b = period * 22 / 100, c = period * 35 / 100;
  if (ph < a) return 255 - ph * 255 / a;                // erster Schlag, klingt ab
  if (ph >= b && ph < c) return 180 - (ph - b) * 180 / (c - b);  // zweiter, schwächer
  return 0;
}

// Komet auf einem Ring: Kopf bei pos (0..RING_LEDS*256), Schweif in LEDs
inline uint8_t ringComet(uint8_t ringPos, uint32_t pos256, uint8_t tail) {
  int head = (pos256 >> 8) % RING_LEDS;
  int d = (head - ringPos + RING_LEDS) % RING_LEDS;
  if (d > tail) return 0;
  return 255 - d * 255 / (tail + 1);
}

// Zufall, der pro (a, b) stabil bleibt
inline uint8_t hash8(uint16_t a, uint16_t b) {
  uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u + (a << 6) + (a >> 2));
  h ^= h >> 15;
  h *= 2246822519u;
  h ^= h >> 13;
  return (uint8_t)h;
}

// Wellen über das Spielfeld
enum WaveDir : uint8_t { WAVE_DOWN, WAVE_UP, WAVE_RL, WAVE_LR };

// Koordinate einer LED in Laufrichtung der Welle (0 = Startseite)
inline uint8_t waveCoord(int i, uint8_t dir) {
  switch (dir) {
    case WAVE_DOWN: return 255 - ledY[i];
    case WAVE_UP: return ledY[i];
    case WAVE_RL: return 255 - ledX[i];
    default: return ledX[i];
  }
}

// Weiches Band (0..255) um die Front; front läuft von -width bis 255+width
inline uint8_t waveBand(int i, uint8_t dir, int front, int width) {
  int d = (int)waveCoord(i, dir) - front;
  if (d <= -width || d >= width) return 0;
  return cubicwave8(128 + d * 128 / width);
}

// Sprachartiges Flackern 0..255 (für CREATURE_TALK, VOICE_GLOW)
inline uint8_t speechLevel(uint32_t t) {
  uint8_t n = inoise8(t * 3, 1234);
  uint8_t slow = inoise8(t / 2, 777);
  return qadd8(scale8(n, 180), scale8(slow, 100));
}
