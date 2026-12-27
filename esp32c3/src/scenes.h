#pragma once
#include <FastLED.h>

// Zeichnet die Szene vollständig in l (alle LEDs).
// t = ms seit Start der Szene, now = millis()
void renderScene(uint8_t scene, CRGB* l, uint32_t t, uint32_t now);

const char* sceneName(uint8_t scene);
