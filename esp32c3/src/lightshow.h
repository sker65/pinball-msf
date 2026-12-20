#pragma once
#include <FastLED.h>
#include "config.h"
#include "protocol.h"
#include "segments.h"

class LightShow {
 public:
  void begin(uint32_t now);
  void apply(const Cmd& c, uint32_t now);
  void render(uint32_t now, CRGB* out);

  uint8_t scene() const { return cur; }
  uint8_t brightness() const { return bright; }
  uint8_t bpm() const { return beatBpm; }
  bool blackedOut() const { return blackout; }
  uint8_t testColor() const { return testCol; }
  uint16_t statusWord() const { return cur | (FW_VERSION << 8); }

  // OTA-Anforderung per I2C (Reg 0x0F): -1 = keine, sonst Wert
  int16_t takeOtaRequest() {
    int16_t r = otaRequest;
    otaRequest = -1;
    return r;
  }

  struct FxSlot {
    uint8_t id;
    uint8_t seed;
    uint32_t start;
    uint32_t dur;
    bool used;
  };
  struct HoldSlot {
    uint8_t count;
    uint8_t seed;
    uint32_t start;
    uint32_t last;
  };
  const FxSlot* fxSlots() const { return fx; }
  const HoldSlot* holdSlots() const { return holds; }

 private:
  void startFx(uint8_t id, uint32_t dur, uint32_t now);
  void ambient(uint32_t now);

  uint8_t cur = SC_ATTRACT, prev = SC_OFF;
  uint32_t sceneStart = 0, prevStart = 0, fadeStart = 0;
  bool fading = false;
  bool blackout = false;
  uint8_t bright = DEFAULT_BRIGHTNESS;
  uint8_t beatBpm = 0;
  uint32_t beatBase = 0;
  uint32_t nextAmbient = 0;
  int16_t otaRequest = -1;
  uint8_t testCol = 0;  // Reg 0x09, überdeckt alles

  FxSlot fx[MAX_FX] = {};
  HoldSlot holds[FX_ID_LIMIT] = {};

  bool segOverride[SEG_COUNT] = {};
  CRGB segColor[SEG_COUNT];

  CRGB tmp[NUM_LEDS];
};
