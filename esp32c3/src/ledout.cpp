#include "ledout.h"
#include <Arduino.h>
#include "config.h"

static rmt_data_t sym[WIRE_LEDS * 24];
static bool ready = false;

bool ledOutBegin() {
  ready = rmtInit(PIN_LED_DATA, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_2, 10000000);
  return ready;
}

static inline rmt_data_t* putByte(rmt_data_t* p, uint8_t v) {
  for (int b = 7; b >= 0; b--, p++) {
    bool one = v & (1 << b);
    p->level0 = 1;
    p->duration0 = one ? 8 : 4;
    p->level1 = 0;
    p->duration1 = one ? 4 : 8;
  }
  return p;
}

void ledOutShow(const CRGB* out, int n) {
  if (!ready) return;
  if (n > WIRE_LEDS) n = WIRE_LEDS;
  uint8_t br = FastLED.getBrightness();
  rmt_data_t* p = sym;
  for (int i = 0; i < n; i++) {
    p = putByte(p, scale8(out[i].r, br));
    p = putByte(p, scale8(out[i].g, br));
    p = putByte(p, scale8(out[i].b, br));
  }
  // blockiert ca. 3,5 ms; die Pause bis zum nächsten Frame ist der Reset
  rmtWrite(PIN_LED_DATA, sym, n * 24, RMT_WAIT_FOR_EVER);
}
