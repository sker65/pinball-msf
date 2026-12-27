#pragma once
#include <FastLED.h>

// LED-Ausgabe über die RMT-Funktionen des ESP32-Arduino-Cores (rmtWrite),
// dieselben, die rgbLedWrite benutzt. FastLED 3.10.10 gab auf dem C3 kein
// verwertbares Signal aus; FastLED bleibt nur für Farben und Mathematik.
// Timing wie rgbLedWrite: 10 MHz, 1 = 800/400 ns, 0 = 400/800 ns (WS2811/WS2812).
bool ledOutBegin();
// sendet n Pixel in der Byte-Reihenfolge von out (r, g, b), skaliert mit FastLED.getBrightness()
void ledOutShow(const CRGB* out, int n);
