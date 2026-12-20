#include "effects.h"
#include "gfx.h"
#include "protocol.h"

// Jeder Effekt zeichnet nur auf seine Segmente, über die fertige Szene.
// t = ms seit Start (0..dur), seed = Zufallswert pro Auslösung.

// Blitzmuster: hell, kurz dunkel, hell, abklingend mit Flackern
static uint8_t lightningLevel(uint32_t t, uint32_t dur) {
  uint32_t a = dur * 12 / 100, b = dur * 22 / 100, c = dur * 40 / 100;
  if (t < a) return 255;
  if (t < b) return 40;
  if (t < c) return 255;
  uint8_t fade = 255 - (t - c) * 255 / (dur - c);
  return scale8(fade, random8(120, 255));
}

static void fxLightning(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  blendMask(l, MASK_ALL, C_FLASH, lightningLevel(t, dur));
}

static void fxLightningTop(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  blendMask(l, MASK_TOP | MASK_CREA, C_FLASH, lightningLevel(t, dur));
}

static void fxSpark(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  uint8_t env = envelope(t, dur, 0, dur / 3);
  for (int k = -6; k <= 6; k++) {
    int i = TOP_FIRST + TOP_LEDS / 2 + k;
    uint8_t a = random8() < 100 ? 255 : random8(80);
    nblend(l[i], C_FLASH, scale8(a, env));
  }
  blendMask(l, MASK_CREA, random8() < 128 ? CRGB::White : CRGB(0, 80, 255), env);
}

static void fxShock(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  uint8_t env = envelope(t, dur, 0, dur * 3 / 10);
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_PLAYFIELD | MASK_RINGS)) continue;
    uint8_t a = random8() > 120 ? 255 : 60;
    nblend(l[i], CRGB(60, 100, 255), scale8(a, env));
  }
}

static void fxExplosion(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  int r = t * 400 / dur;  // Wellenfront
  uint8_t env = envelope(t, dur, 0, dur / 3);
  for (int i = 0; i < NUM_LEDS; i++) {
    int d = inMask(i, MASK_RINGS) ? 200 : (abs(ledX[i] - 128) + abs(ledY[i] - 128)) / 2;
    if (d > r) continue;
    uint8_t heat = qsub8(255, (r - d) * 2);
    nblend(l[i], HeatColor(heat), env);
  }
}

static void fxShockwave(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  int r = t * 350 / dur;
  for (int i = 0; i < NUM_LEDS; i++) {
    int d = inMask(i, MASK_RINGS) ? 140 : (abs(ledX[i] - 128) + abs(ledY[i] - 225)) / 2;
    int a = 255 - abs(d - r) * 8;
    if (a > 0) nblend(l[i], CRGB(180, 240, 255), a);
  }
}

static void fxJackpot(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  bool on = (t / 50) % 2 == 0;
  fillMask(l, MASK_ALL & ~MASK_RINGS, on ? C_GOLD : CRGB(30, 15, 0));
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_RINGS)) continue;
    CRGB c = C_GOLD;
    c.nscale8(qadd8(40, ringComet(ledPos[i], t * 256 / 15, 10)));
    l[i] = c;
  }
}

static void fxSuperJackpot(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  bool on = (t / 40) % 2 == 0;
  for (int i = 0; i < NUM_LEDS; i++) l[i] = on ? CRGB(CHSV(ledY[i] + t / 4 + i * 3, 255, 255)) : CRGB::Black;
}

static void fxRoar(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  uint8_t env = envelope(t, dur, 80, dur / 3);
  blendMask(l, MASK_CREA, CRGB(255, 0, 0), env);
  int band = t * 20 / dur;  // von der Mitte nach außen
  for (int k = 0; k < TOP_LEDS; k++) {
    int d = abs(k - TOP_LEDS / 2);
    int a = 255 - abs(d - band) * 60;
    if (a > 0) nblend(l[TOP_FIRST + k], CRGB(255, 0, 0), scale8(a, env));
  }
  blendMask(l, MASK_PLAYFIELD, CRGB(80, 0, 0), scale8(tri8(prog8(t, dur)), 200));
}

static void fxHeartbeat(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  uint8_t hb = heartbeat(t, 650);
  blendMask(l, MASK_CREA | MASK_RINGS, CRGB(255, 0, 0), hb);
}

static void fxAlive(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  if (t < 400) {
    blendMask(l, MASK_ALL, C_FLASH, lightningLevel(t, 400));
  } else if (t < 1400) {
    fillMask(l, MASK_CREA, CRGB(150, 255, 150));
    for (int k = 0; k < TOP_LEDS; k++) {
      int d = abs(k - TOP_LEDS / 2);
      uint8_t a = qsub8(255, d * 25);
      nblend(l[TOP_FIRST + k], C_CREA_GREEN, scale8(a, 255 - (t - 400) / 4));
    }
  } else {
    uint8_t hb = heartbeat(t - 1400, 550);
    blendMask(l, MASK_RINGS, CRGB(255, 0, 0), hb);
    fillMask(l, MASK_CREA, CRGB(0, qadd8(80, hb), 10));
  }
}

static void whoosh(CRGB* l, uint32_t t, uint32_t dur, bool leftToRight) {
  int head = t * (TOP_LEDS + 8) / dur;
  for (int k = 0; k < TOP_LEDS; k++) {
    int kk = leftToRight ? k : TOP_LEDS - 1 - k;
    int d = head - kk;
    if (d >= 0 && d < 8) nblend(l[TOP_FIRST + k], CRGB(160, 230, 255), 255 - d * 32);
  }
}
static void fxWhooshLR(CRGB* l, uint32_t t, uint32_t dur, uint8_t) { whoosh(l, t, dur, true); }
static void fxWhooshRL(CRGB* l, uint32_t t, uint32_t dur, uint8_t) { whoosh(l, t, dur, false); }

static void wipeY(CRGB* l, int front, const CRGB& c) {
  for (int i = 0; i < NUM_LEDS; i++) {
    if (inMask(i, MASK_CREA)) continue;
    int a = 255 - abs(ledY[i] - front) * 6;
    if (a > 0) nblend(l[i], c, a);
  }
}
static void fxRise(CRGB* l, uint32_t t, uint32_t dur, uint8_t) { wipeY(l, -20 + t * 300 / dur, CRGB(120, 200, 255)); }
static void fxFall(CRGB* l, uint32_t t, uint32_t dur, uint8_t) { wipeY(l, 280 - t * 300 / dur, CRGB(120, 200, 255)); }

static void fxSpinner(CRGB* l, uint32_t t, uint32_t dur, uint8_t seed) {
  uint8_t a = 255 - prog8(t, dur);
  for (int n = 0; n < 3; n++) nblend(l[TOP_FIRST + (seed + n * 11) % TOP_LEDS], CRGB::White, a);
}

static void fxShot(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  for (int k = 13; k <= 16; k++) l[TOP_FIRST + k] = CRGB::White;
}

static void fxChord(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  blendMask(l, MASK_RINGS, CRGB::White, envelope(t, dur, 30, dur - 30));
}

static void wipeX(CRGB* l, uint32_t t, uint32_t dur, const CRGB& c, int width, bool trail) {
  int front = -width + t * (300 + width) / dur;
  for (int i = 0; i < NUM_LEDS; i++) {
    int d = front - ledX[i];
    if (d < 0 || d > width) continue;
    uint8_t a = trail ? 255 - d * 255 / width : 255 - abs(d - width / 2) * 510 / width;
    nblend(l[i], c, a);
  }
}
static void fxWin(CRGB* l, uint32_t t, uint32_t dur, uint8_t) { wipeX(l, t, dur, C_GOLD, 60, false); }
static void fxModeStart(CRGB* l, uint32_t t, uint32_t dur, uint8_t) { wipeX(l, t, dur, CRGB::White, 80, true); }

static void fxLit(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  uint32_t pos = t * RING_LEDS * 256 / dur;
  for (int i = 0; i < NUM_LEDS; i++)
    if (inMask(i, MASK_RINGS)) nblend(l[i], CRGB::White, ringComet(ledPos[i], pos, 6));
}

static void fxBallSave(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  blendMask(l, MASK_GI_LO | MASK_SLINGS | MASK_RINGS, CRGB(120, 255, 120), tri8(prog8(t, dur)));
}

static void fxDrain(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  blendMask(l, MASK_ALL, C_BLOOD, tri8(prog8(t, dur)));
}

static void fxExtraBall(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  uint32_t fillEnd = dur * 2 / 3;
  if (t < fillEnd) {
    int n = t * (RING_LEDS + 1) / fillEnd;
    for (int i = 0; i < NUM_LEDS; i++)
      if (inMask(i, MASK_RINGS)) l[i] = ledPos[i] < n ? CRGB(0, 255, 40) : CRGB::Black;
    int m = t * (TOP_LEDS + 1) / fillEnd;
    for (int k = 0; k < m && k < TOP_LEDS; k++) nblend(l[TOP_FIRST + k], CRGB(0, 255, 40), 200);
  } else {
    uint8_t a = 255 - (t - fillEnd) * 255 / (dur - fillEnd);
    blendMask(l, MASK_RINGS | MASK_TOP, CRGB::White, a);
  }
}

static void fxReplay(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  bool phase = (t / 62) % 2;
  uint8_t env = envelope(t, dur, 0, 500);
  blendMask(l, MASK_RINGS | MASK_TOP, phase ? CRGB::White : C_GOLD, env);
}

static void fxMatch(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  bool right = (t / 250) % 2;
  uint8_t env = envelope(t, dur, 0, 300);
  blendMask(l, SEGBIT(SEG_SPK_R), right ? CRGB::White : CRGB::Black, env);
  blendMask(l, SEGBIT(SEG_SPK_L), right ? CRGB::Black : CRGB::White, env);
}

static void fxMbStart(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  static const uint16_t at[3] = {0, 500, 1000};
  static const uint8_t lvl[3] = {110, 180, 255};
  for (int n = 0; n < 3; n++) {
    if (t >= at[n] && t < at[n] + 160u) blendMask(l, MASK_ALL, C_FLASH, scale8(lightningLevel(t - at[n], 160), lvl[n]));
  }
  if (t >= 1200) blendMask(l, MASK_ALL, CRGB::White, 255 - (t - 1200) * 255 / (dur - 1200));
}

static void fxTilt(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  bool on = (t % 500) < 250;
  fillMask(l, MASK_ALL, on ? CRGB(255, 0, 0) : CRGB::Black);
}

static void fxRain(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_PLAYFIELD | MASK_TOP)) continue;
    uint8_t v = sin8(ledY[i] * 3 + t / 3 + hash8(i, 7));
    if (v > 225) nblend(l[i], CRGB(30, 90, 255), (v - 225) * 8);
  }
}

static void fxStream(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  uint8_t env = envelope(t, dur, 200, 400);
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_PLAYFIELD)) continue;
    uint8_t v = sin8(i * 20 - t / 3);
    nblend(l[i], CRGB(0, 60, 255), scale8(v, env));
  }
}

static void fxChopper(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  bool on = (t % 83) < 40;
  if (on) fillMask(l, MASK_TOP, CRGB::White);
  for (int i = 0; i < NUM_LEDS; i++)
    if (inMask(i, MASK_RINGS)) nblend(l[i], CRGB::White, ringComet(ledPos[i], t * 256 / 12, 4));
}

static void fxDoor(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  int n = t * (TOP_LEDS / 2 + 1) / dur;
  for (int k = 0; k < TOP_LEDS; k++) {
    int fromEdge = min(k, TOP_LEDS - 1 - k);
    if (fromEdge < n) l[TOP_FIRST + k] = CRGB::Black;
    else if (fromEdge == n) l[TOP_FIRST + k] = CRGB::White;
  }
}

static void fxEject(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  uint8_t a = 255 - prog8(t, dur);
  blendMask(l, SEGBIT(SEG_SCOOP_UP), CRGB::White, a);
  blendMask(l, SEGBIT(SEG_GI_UP), CRGB::White, a / 2);
}

static void fxStoneHit(CRGB* l, uint32_t t, uint32_t dur, uint8_t seed) {
  static const uint8_t segs[] = {SEG_GI_UP, SEG_GI_L, SEG_GI_R, SEG_GI_LO1, SEG_GI_LO2, SEG_SCOOP_LO, SEG_SCOOP_UP};
  uint8_t s = segs[seed % sizeof(segs)];
  blendMask(l, SEGBIT(s), CRGB(255, 100, 0), 255 - prog8(t, dur));
}

static void fxInlane(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  blendMask(l, MASK_SLINGS | MASK_GI_LO, CRGB::White, 255 - prog8(t, dur));
}

static void fxFrost(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  uint8_t env = envelope(t, dur, 200, 500);
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t n = inoise8(i * 50, t / 2);
    nblend(l[i], C_ICE, scale8(qadd8(120, n / 2), env));
  }
}

static void fxMystery(CRGB* l, uint32_t t, uint32_t dur, uint8_t seed) {
  uint8_t env = envelope(t, dur, 0, 400);
  for (int i = 0; i < NUM_LEDS; i++) nblend(l[i], CRGB(CHSV(hash8(i + seed, t / 100), 255, 255)), env);
}

static void fxSega(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  blendMask(l, MASK_RINGS, CRGB(0, 80, 255), envelope(t, dur, 150, 400));
}

// Farbwelle: weiches Band in einer Farbe (aus seed), läuft einmal durch
static void colorWave(CRGB* l, uint32_t t, uint32_t dur, uint8_t seed, uint8_t dir) {
  const int width = 80;
  int front = -width + (int)(t * (255 + 2 * width) / dur);
  CRGB c = CHSV(seed, 230, 255);
  for (int i = 0; i < NUM_LEDS; i++) nblend(l[i], c, scale8(waveBand(i, dir, front, width), 220));
}
static void fxWaveDown(CRGB* l, uint32_t t, uint32_t dur, uint8_t seed) { colorWave(l, t, dur, seed, WAVE_DOWN); }
static void fxWaveUp(CRGB* l, uint32_t t, uint32_t dur, uint8_t seed) { colorWave(l, t, dur, seed, WAVE_UP); }
static void fxWaveRL(CRGB* l, uint32_t t, uint32_t dur, uint8_t seed) { colorWave(l, t, dur, seed, WAVE_RL); }
static void fxWaveLR(CRGB* l, uint32_t t, uint32_t dur, uint8_t seed) { colorWave(l, t, dur, seed, WAVE_LR); }

// Hell/Dunkel-Welle: ein dunkles Band zieht über die Szene, Richtung aus seed
static void fxDimWave(CRGB* l, uint32_t t, uint32_t dur, uint8_t seed) {
  const int width = 90;
  int front = -width + (int)(t * (255 + 2 * width) / dur);
  uint8_t dir = seed % 4;
  for (int i = 0; i < NUM_LEDS; i++) {
    if (inMask(i, MASK_CREA)) continue;
    l[i].nscale8(255 - scale8(waveBand(i, dir, front, width), 190));
  }
}

static void fxCreatureTalk(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  uint8_t v = speechLevel(t);
  fillMask(l, MASK_CREA, CRGB(0, qadd8(40, v), v / 8));
  for (int k = -3; k <= 3; k++) nblend(l[TOP_FIRST + TOP_LEDS / 2 + k], C_CREA_GREEN, scale8(v, 255 - abs(k) * 60));
}

static void fxVoiceGlow(CRGB* l, uint32_t t, uint32_t dur, uint8_t) {
  blendMask(l, MASK_RINGS, CRGB(255, 190, 120), qadd8(60, speechLevel(t)));
}

static void fxSpkR(CRGB* l, uint32_t, uint32_t, uint8_t) { fillMask(l, SEGBIT(SEG_SPK_R), CRGB::White); }
static void fxSpkL(CRGB* l, uint32_t, uint32_t, uint8_t) { fillMask(l, SEGBIT(SEG_SPK_L), CRGB::White); }
static void fxSpkBoth(CRGB* l, uint32_t, uint32_t, uint8_t) { fillMask(l, MASK_RINGS, CRGB::White); }

static const FxDef FX[] = {
    {FX_LIGHTNING, "LIGHTNING", 500, false, fxLightning},
    {FX_LIGHTNING_TOP, "LIGHTNING_TOP", 300, false, fxLightningTop},
    {FX_SPARK, "SPARK", 600, false, fxSpark},
    {FX_SHOCK, "SHOCK", 800, false, fxShock},
    {FX_EXPLOSION, "EXPLOSION", 900, false, fxExplosion},
    {FX_SHOCKWAVE, "SHOCKWAVE", 1200, false, fxShockwave},
    {FX_JACKPOT, "JACKPOT", 1500, false, fxJackpot},
    {FX_SUPER_JACKPOT, "SUPER_JACKPOT", 3000, false, fxSuperJackpot},
    {FX_ROAR, "ROAR", 1000, false, fxRoar},
    {FX_HEARTBEAT, "HEARTBEAT", 2000, true, fxHeartbeat},
    {FX_ALIVE, "ALIVE", 2500, false, fxAlive},
    {FX_WHOOSH_LR, "WHOOSH_LR", 400, false, fxWhooshLR},
    {FX_WHOOSH_RL, "WHOOSH_RL", 400, false, fxWhooshRL},
    {FX_RISE, "RISE", 600, false, fxRise},
    {FX_FALL, "FALL", 600, false, fxFall},
    {FX_SPINNER, "SPINNER", 150, false, fxSpinner},
    {FX_SHOT, "SHOT", 80, false, fxShot},
    {FX_CHORD, "CHORD", 300, false, fxChord},
    {FX_WIN, "WIN", 1200, false, fxWin},
    {FX_MODE_START, "MODE_START", 1000, false, fxModeStart},
    {FX_LIT, "LIT", 600, false, fxLit},
    {FX_BALL_SAVE, "BALL_SAVE", 1000, false, fxBallSave},
    {FX_DRAIN, "DRAIN", 1500, false, fxDrain},
    {FX_EXTRA_BALL, "EXTRA_BALL", 3000, false, fxExtraBall},
    {FX_REPLAY, "REPLAY", 4000, false, fxReplay},
    {FX_MATCH, "MATCH", 4000, true, fxMatch},
    {FX_MB_START, "MB_START", 3000, false, fxMbStart},
    {FX_TILT, "TILT", 1500, false, fxTilt},
    {FX_RAIN, "RAIN", 3000, true, fxRain},
    {FX_STREAM, "STREAM", 2000, false, fxStream},
    {FX_CHOPPER, "CHOPPER", 1500, true, fxChopper},
    {FX_DOOR, "DOOR", 800, false, fxDoor},
    {FX_EJECT, "EJECT", 400, false, fxEject},
    {FX_STONE_HIT, "STONE_HIT", 250, false, fxStoneHit},
    {FX_INLANE, "INLANE", 200, false, fxInlane},
    {FX_FROST, "FROST", 1500, false, fxFrost},
    {FX_MYSTERY, "MYSTERY", 1500, false, fxMystery},
    {FX_SEGA, "SEGA", 1000, false, fxSega},
    {FX_WAVE_DOWN, "WAVE_DOWN", 1800, false, fxWaveDown},
    {FX_WAVE_UP, "WAVE_UP", 1800, false, fxWaveUp},
    {FX_WAVE_RL, "WAVE_RL", 1800, false, fxWaveRL},
    {FX_WAVE_LR, "WAVE_LR", 1800, false, fxWaveLR},
    {FX_DIM_WAVE, "DIM_WAVE", 2500, false, fxDimWave},
    {FX_CREATURE_TALK, "CREATURE_TALK", 1000, true, fxCreatureTalk},
    {FX_VOICE_GLOW, "VOICE_GLOW", 1000, true, fxVoiceGlow},
    {FX_SPK_R, "SPK_R", 1000, true, fxSpkR},
    {FX_SPK_L, "SPK_L", 1000, true, fxSpkL},
    {FX_SPK_BOTH, "SPK_BOTH", 1000, true, fxSpkBoth},
};

const FxDef* findFx(uint8_t id) {
  for (auto& f : FX)
    if (f.id == id) return &f;
  return nullptr;
}

const FxDef* fxTable(size_t& count) {
  count = sizeof(FX) / sizeof(FX[0]);
  return FX;
}
