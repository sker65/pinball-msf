#pragma once
#include <stdint.h>
#include "lightshow.h"

// WLAN (Station, sonst eigener Access Point), mDNS, ArduinoOTA, Weboberfläche
// present() rechnet leds in die Ausgabe um und zeigt sie an
void netBegin(LightShow* show, CRGB* leds, void (*present)());
void netLoop(uint32_t now);
// WLAN für ms Millisekunden einschalten (0 = sofort aus); ohne Wirkung bei WIFI_ALWAYS_ON
void netRequestWindow(uint32_t ms, uint32_t now);
bool netActive();
