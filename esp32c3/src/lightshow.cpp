#include "lightshow.h"
#include "colorfix.h"
#include "effects.h"
#include "gfx.h"
#include "scenes.h"

// Szenen, die von sich aus ab und zu einen Effekt auslösen
struct Ambient {
  uint8_t scene;
  uint8_t fx;
  uint16_t minMs, maxMs;
};
static const Ambient AMBIENT[] = {
    {SC_ATTRACT, FX_LIGHTNING, 15000, 25000},
    {SC_CREATURE_MB, FX_LIGHTNING_TOP, 4000, 8000},
    {SC_HIGH_VOLTAGE, FX_SPARK, 2000, 5000},
    {SC_LIVE, FX_LIGHTNING, 3000, 6000},
    // im Spiel ab und zu eine Hell/Dunkel-Welle in zufälliger Richtung
    {SC_NORMAL, FX_DIM_WAVE, 20000, 40000},
    {SC_NORMAL_ROCK, FX_DIM_WAVE, 20000, 40000},
    {SC_SHOOTER, FX_DIM_WAVE, 8000, 15000},
};

void LightShow::begin(uint32_t now) {
  cur = SC_ATTRACT;
  sceneStart = now;
  FastLED.setBrightness(bright);
}

void LightShow::startFx(uint8_t id, uint32_t dur, uint32_t now) {
  FxSlot* slot = nullptr;
  for (auto& s : fx)
    if (s.used && s.id == id) slot = &s;  // gleicher Effekt: neu starten
  if (!slot)
    for (auto& s : fx)
      if (!s.used) {
        slot = &s;
        break;
      }
  if (!slot) {  // alle belegt: ältesten ersetzen
    slot = &fx[0];
    for (auto& s : fx)
      if (s.start < slot->start) slot = &s;
  }
  *slot = {id, random8(), now, dur, true};
}

void LightShow::apply(const Cmd& c, uint32_t now) {
  uint8_t lo = c.val & 0xFF, hi = c.val >> 8;
  switch (c.reg) {
    case Reg::SCENE:
      if (lo >= SC_COUNT) return;
      blackout = false;
      testCol = 0;
      for (auto& o : segOverride) o = false;
      if (lo == cur) return;
      prev = cur;
      prevStart = sceneStart;
      cur = lo;
      sceneStart = fadeStart = now;
      fading = true;
      beatBpm = 0;
      nextAmbient = 0;
      break;

    case Reg::FX: {
      const FxDef* d = findFx(lo);
      if (!d) return;
      startFx(lo, (c.len >= 3 && hi) ? hi * 100u : d->durMs, now);
      break;
    }

    case Reg::HOLD:
      if (lo >= FX_ID_LIMIT || !findFx(lo)) return;
      if (holds[lo].count == 0) {
        holds[lo].start = now;
        holds[lo].seed = random8();
      }
      if (holds[lo].count < 10) holds[lo].count++;
      holds[lo].last = now;
      break;

    case Reg::RELEASE:
      if (lo == 0) {
        for (auto& h : holds) h.count = 0;
      } else if (lo < FX_ID_LIMIT && holds[lo].count) {
        holds[lo].count--;
      }
      break;

    case Reg::BRIGHTNESS:
      bright = lo;
      FastLED.setBrightness(bright);
      break;

    case Reg::SEGCOLOR:
      if (lo == 0xFF) {
        for (auto& o : segOverride) o = false;
      } else if ((lo & 0x7F) < SEG_COUNT) {
        uint8_t s = lo & 0x7F;
        segOverride[s] = true;
        segColor[s] = (lo & 0x80) ? CRGB::White : CRGB(CHSV(hi, 255, 255));
      }
      break;

    case Reg::BEAT:
      beatBpm = lo;
      beatBase = now;
      break;

    case Reg::COLORORDER:
      setColorOrder(lo, hi);
      break;

    case Reg::LEADPIXEL:
      setLeadPixels(lo);
      break;

    case Reg::TESTCOLOR:
      testCol = lo <= 4 ? lo : 0;
      break;

    case Reg::OTA:
      otaRequest = lo;
      break;

    default:
      break;
  }
}

void LightShow::ambient(uint32_t now) {
  for (auto& a : AMBIENT) {
    if (a.scene != cur) continue;
    if (nextAmbient == 0) {
      nextAmbient = now + random16(a.minMs, a.maxMs);
    } else if (now >= nextAmbient) {
      const FxDef* d = findFx(a.fx);
      if (d) startFx(a.fx, d->durMs, now);
      nextAmbient = now + random16(a.minMs, a.maxMs);
    }
  }
}

void LightShow::render(uint32_t now, CRGB* out) {
  // 1. Szene, beim Wechsel überblendet
  renderScene(cur, out, now - sceneStart, now);
  if (fading) {
    uint32_t ft = now - fadeStart;
    if (ft >= SCENE_FADE_MS) {
      fading = false;
    } else {
      renderScene(prev, tmp, now - prevStart, now);
      uint8_t amt = ft * 255 / SCENE_FADE_MS;
      for (int i = 0; i < NUM_LEDS; i++) out[i] = blend(tmp[i], out[i], amt);
    }
  }
  if (blackout) fill_solid(out, NUM_LEDS, CRGB::Black);

  // 2. Takt auf den Ringen
  if (beatBpm) scaleMask(out, MASK_RINGS, beatsin8(beatBpm, 40, 255, beatBase));

  ambient(now);

  // 3. HOLD-Effekte
  for (uint8_t id = 0; id < FX_ID_LIMIT; id++) {
    HoldSlot& h = holds[id];
    if (!h.count) continue;
    if (now - h.last > HOLD_TIMEOUT_MS) {
      h.count = 0;
      continue;
    }
    const FxDef* d = findFx(id);
    if (!d) continue;
    uint32_t t = now - h.start;
    if (!d->continuous) t %= d->durMs;
    d->fn(out, t, d->durMs, h.seed);
  }

  // 4. Einmal-Effekte, nach Startzeit sortiert (neuere liegen oben)
  bool done[MAX_FX] = {};
  for (int n = 0; n < MAX_FX; n++) {
    int pick = -1;
    for (int k = 0; k < MAX_FX; k++)
      if (fx[k].used && !done[k] && (pick < 0 || fx[k].start < fx[pick].start)) pick = k;
    if (pick < 0) break;
    done[pick] = true;
    FxSlot& s = fx[pick];
    uint32_t t = now - s.start;
    if (t >= s.dur) {
      s.used = false;
      if (s.id == FX_TILT) blackout = true;  // dunkel bis zur nächsten Szene
      continue;
    }
    const FxDef* d = findFx(s.id);
    if (d) d->fn(out, t, s.dur, s.seed);
  }

  // 5. Segmentfarben (Einrichtung)
  for (uint8_t s = 0; s < SEG_COUNT; s++)
    if (segOverride[s]) fill_solid(out + SEGMENTS[s].first, SEGMENTS[s].count, segColor[s]);

  // 6. Testfarbe für die Einrichtung der Farbreihenfolge
  static const CRGB TEST[5] = {CRGB::Black, CRGB(TEST_LEVEL, 0, 0), CRGB(0, TEST_LEVEL, 0), CRGB(0, 0, TEST_LEVEL),
                              CRGB(TEST_LEVEL, TEST_LEVEL, TEST_LEVEL)};
  if (testCol) fill_solid(out, NUM_LEDS, TEST[testCol]);
}
