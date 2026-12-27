#include "scenes.h"
#include "gfx.h"
#include "protocol.h"

// ---------------------------------------------------------------------------
// Bestand (aus NormalPlay.cpp / SpeakerFlash.cpp übernommen)
// ---------------------------------------------------------------------------

static const TProgmemRGBPalette16 normalPalette PROGMEM = {
    0xFFD690, 0xFFD690, 0xFFD690, 0x0000FF, 0xFFD6A0, 0xFFD6A0, 0xFF0000, 0xFF0000,
    0x0000FF, 0x0000FF, 0x0000FF, 0xFFD690, 0xFFD690, 0x0000FF, 0x0000FF, 0xFFD690,
};

// Edgar-Winter-Variante: Rot statt Blau
static const TProgmemRGBPalette16 rockPalette PROGMEM = {
    0xFFD690, 0xFFD690, 0xFFD690, 0xFF2000, 0xFFD6A0, 0xFFD6A0, 0xFF0000, 0xFF0000,
    0xFF4000, 0xFF2000, 0xFF2000, 0xFFD690, 0xFFD690, 0xFF2000, 0xFF2000, 0xFFD690,
};

static const TProgmemRGBPalette16 speakerPalette PROGMEM = {
    0x00FF00, 0x0000FF, 0xFFD690, 0xFF0000, 0xFFFF00, 0x00FF00, 0xFF0000, 0x000000,
    0x0000FF, 0x0000FF, 0x0000FF, 0xFFD690, 0xFFD690, 0x0000FF, 0x000000, 0xFFD690,
};

// NormalPlay: alle 66 ms ein Paletten-Schritt, auf Vielfachen von 16 rund 4 s halten
static uint8_t normalPaletteIndex(uint32_t t) {
  const uint32_t holdSteps = 62, group = holdSteps + 15;
  uint32_t step = t / 66;
  uint32_t g = (step / group) % 16, w = step % group;
  return g * 16 + (w < holdSteps ? 0 : w - holdSteps + 1);
}

static void giPalette(CRGB* l, uint32_t t, const TProgmemRGBPalette16& pal) {
  CRGBPalette16 p = pal;
  CRGB c = ColorFromPalette(p, normalPaletteIndex(t), 255, LINEARBLEND);
  fillMask(l, MASK_PLAYFIELD, c);
}

// SpeakerFlash: zufällige Farbe für 0–60 ms, dann 20 ms–3,6 s dunkel
static void speakerFlash(CRGB* l, uint32_t now, uint16_t offDiv) {
  static bool on = false;
  static uint32_t next = 0;
  static CRGB col = CRGB::Black;
  if (now >= next) {
    on = !on;
    int r = random8(180);
    next = now + (on ? 20 * (r % 4) : 20 * (r + 1) / offDiv);
    CRGBPalette16 p = speakerPalette;
    col = on ? ColorFromPalette(p, (r % 7) * 16, 255, NOBLEND) : CRGB::Black;
  }
  fillMask(l, MASK_RINGS, col);
}

// Kreatur: zufällig kurz grün aufblitzen (alle 300 ms mit 10 %), sonst schwach
static void creatureRandomFlash(CRGB* l, uint32_t now) {
  static uint32_t nextCheck = 0, flashUntil = 0;
  if (now >= nextCheck) {
    nextCheck = now + 300;
    if (random8(10) == 0) flashUntil = now + 50;
  }
  fillMask(l, MASK_CREA, now < flashUntil ? C_CREA_GREEN : CRGB(0, 25, 3));
}

// Top-Bar: Warmweiß mit wanderndem Glanz
static void topGloss(CRGB* l, uint32_t t, const CRGB& gloss) {
  int pos = (t / 40) % (TOP_LEDS + 20) - 10;
  for (int k = 0; k < TOP_LEDS; k++) {
    CRGB c = C_WARM;
    c.nscale8(150);
    int d = abs(k - pos);
    if (d < 6) nblend(c, gloss, 255 - d * 42);
    l[TOP_FIRST + k] = c;
  }
}

// ---------------------------------------------------------------------------
// Szenen
// ---------------------------------------------------------------------------

// Attract-Programm 0: Labor bei Nacht
static void attractLab(CRGB* l, uint32_t t, uint32_t now) {
  // GI: dunkelblau/violett, atmend
  uint8_t breath = beatsin8(6, 40, 130);
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_PLAYFIELD)) continue;
    uint8_t hue = 165 + scale8(sin8(now / 40 + ledX[i] + ledY[i]), 35);
    l[i] = CHSV(hue, 255, breath);
  }
  // Top-Bar: dunkelblau mit zufälligen Blitzen
  static uint32_t nextBolt = 0, boltAt = 0;
  static int boltPos = 0;
  if (now >= nextBolt) {
    boltAt = now;
    boltPos = random8(TOP_LEDS);
    nextBolt = now + random16(1500, 4000);
  }
  uint32_t age = now - boltAt;
  uint8_t bolt = 0;
  if (age < 60 || (age > 110 && age < 170)) bolt = 255;
  else if (age < 400) bolt = 80 - age / 5;
  for (int k = 0; k < TOP_LEDS; k++) {
    CRGB c = CHSV(160, 255, 30);
    int d = abs(k - boltPos);
    if (bolt && d < 4) nblend(c, C_FLASH, scale8(bolt, 255 - d * 60));
    l[TOP_FIRST + k] = c;
  }
  // Ringe: langsamer Komet, Lila/Grün im Wechsel
  uint32_t pos = t * 256 / 80;
  CRGB ringCol = ((t / 8000) & 1) ? CRGB(0, 200, 40) : CRGB(120, 0, 200);
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_RINGS)) continue;
    CRGB c = ringCol;
    c.nscale8(ringComet(ledPos[i], pos, 8));
    l[i] = c;
  }
  // Kreatur glimmt grün
  fillMask(l, MASK_CREA, CRGB(0, beatsin8(10, 20, 160), 0));
}

// Farben aus dem Labor: Tiefblau, Violett, Giftgrün, Cyan
static const TProgmemRGBPalette16 labPalette PROGMEM = {
    0x000040, 0x0010A0, 0x3000C0, 0x7000D0, 0x5000A0, 0x0040A0, 0x00A0A0, 0x00D060,
    0x00FF20, 0x00C040, 0x008080, 0x0040C0, 0x2000C0, 0x5000B0, 0x2000A0, 0x000060,
};

// Farbverlauf, der in Richtung dir durch alles läuft. Die Ringe drehen mit.
static void colorFlow(CRGB* l, uint32_t t, uint8_t dir, const CRGBPalette16& pal, uint8_t speedDiv) {
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t idx = (uint8_t)(t / speedDiv) - waveCoord(i, dir);
    if (inMask(i, MASK_RINGS)) idx += ledPos[i] * 10;
    l[i] = ColorFromPalette(pal, idx, 255, LINEARBLEND);
  }
}

// Attract-Programm 1: Laborfarben fließen von oben nach unten
static void attractFlowDown(CRGB* l, uint32_t t, uint32_t now) {
  CRGBPalette16 p = labPalette;
  colorFlow(l, t, WAVE_DOWN, p, 12);
}

// Attract-Programm 2: helle Warmweiß-Wellen von rechts nach links
static void attractWarmWaves(CRGB* l, uint32_t t, uint32_t now) {
  CRGB base = C_WARM;
  base.nscale8(30);
  fill_solid(l, NUM_LEDS, base);
  // zwei Wellen im Abstand von 200
  int front = (t / 5) % 400 - 70;
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t a = qadd8(waveBand(i, WAVE_RL, front, 70), waveBand(i, WAVE_RL, front - 200, 70));
    nblend(l[i], C_WARM, a);
  }
}

// Attract-Programm 3: Regenbogen steigt von unten nach oben
static void attractRainbowUp(CRGB* l, uint32_t t, uint32_t now) {
  CRGBPalette16 p = RainbowColors_p;
  colorFlow(l, t, WAVE_UP, p, 10);
}

// Attract-Programm 4: Glut läuft von links nach rechts
static void attractLavaLR(CRGB* l, uint32_t t, uint32_t now) {
  CRGBPalette16 p = LavaColors_p;
  colorFlow(l, t, WAVE_LR, p, 14);
}

typedef void (*SceneFn)(CRGB*, uint32_t, uint32_t);
static const SceneFn ATTRACT_PROGRAMS[] = {attractLab, attractFlowDown, attractWarmWaves, attractRainbowUp,
                                           attractLavaLR};
#define ATTRACT_PROGRAM_MS 20000
#define ATTRACT_BLEND_MS 2500

// Attract wechselt alle 20 s das Programm, mit weicher Überblendung
static void sceneAttract(CRGB* l, uint32_t t, uint32_t now) {
  static CRGB next[NUM_LEDS];
  const int n = sizeof(ATTRACT_PROGRAMS) / sizeof(ATTRACT_PROGRAMS[0]);
  int prog = (t / ATTRACT_PROGRAM_MS) % n;
  uint32_t inProg = t % ATTRACT_PROGRAM_MS;
  ATTRACT_PROGRAMS[prog](l, t, now);
  if (inProg > ATTRACT_PROGRAM_MS - ATTRACT_BLEND_MS) {
    ATTRACT_PROGRAMS[(prog + 1) % n](next, t, now);
    uint8_t amt = (inProg - (ATTRACT_PROGRAM_MS - ATTRACT_BLEND_MS)) * 255 / ATTRACT_BLEND_MS;
    for (int i = 0; i < NUM_LEDS; i++) l[i] = blend(l[i], next[i], amt);
  }
}

static void sceneNormal(CRGB* l, uint32_t t, uint32_t now) {
  giPalette(l, t, normalPalette);
  speakerFlash(l, now, 1);
  creatureRandomFlash(l, now);
  topGloss(l, t, CRGB(0, 40, 255));
}

static void sceneNormalRock(CRGB* l, uint32_t t, uint32_t now) {
  giPalette(l, t, rockPalette);
  // Ringe: kräftiger Puls (ca. 95 BPM) plus schnellere Zufallsblitze
  speakerFlash(l, now, 3);
  uint8_t pulse = beatsin8(95, 30, 255);
  for (int i = 0; i < NUM_LEDS; i++)
    if (inMask(i, MASK_RINGS) && !l[i]) l[i] = CRGB(pulse, pulse / 6, 0);
  creatureRandomFlash(l, now);
  topGloss(l, t, CRGB(255, 20, 0));
}

static void sceneShooter(CRGB* l, uint32_t t, uint32_t now) {
  CRGB gi = C_WARM;
  gi.nscale8(153);
  fillMask(l, MASK_PLAYFIELD, gi);
  // Top-Bar lädt sich von außen zur Mitte in 3 s auf, pulsiert dann
  int n = min<uint32_t>(TOP_LEDS / 2, t * (TOP_LEDS / 2) / 3000);
  uint8_t pulse = (n >= TOP_LEDS / 2) ? beatsin8(70, 120, 255) : 255;
  for (int k = 0; k < TOP_LEDS; k++) {
    int fromEdge = min(k, TOP_LEDS - 1 - k);
    CRGB c = CRGB::Black;
    if (fromEdge < n) {
      c = blend(CRGB(255, 60, 0), CRGB(255, 220, 40), fromEdge * 255 / (TOP_LEDS / 2));
      c.nscale8(pulse);
    }
    l[TOP_FIRST + k] = c;
  }
  // Kreatur wird langsam heller
  uint8_t v = t < 3000 ? t * 255 / 3000 : beatsin8(70, 120, 255);
  fillMask(l, MASK_CREA, CRGB(0, v, v / 10));
  // Ringe: langsamer warmweißer Komet
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_RINGS)) continue;
    CRGB c = C_WARM;
    c.nscale8(ringComet(ledPos[i], t * 256 / 60, 6));
    l[i] = c;
  }
}

// Strom an im Labor: Segmente gehen nacheinander von unten nach oben an
static void sceneIntro(CRGB* l, uint32_t t, uint32_t now) {
  static const uint8_t order[] = {SEG_SLING_L, SEG_SLING_R, SEG_GI_LO1, SEG_GI_LO2, SEG_GI_L,
                                  SEG_GI_R,    SEG_SCOOP_LO, SEG_GI_UP, SEG_SCOOP_UP, SEG_TOP,
                                  SEG_SPK_L,   SEG_SPK_R,   SEG_CREA};
  fill_solid(l, NUM_LEDS, CRGB::Black);
  for (uint8_t k = 0; k < sizeof(order); k++) {
    uint32_t on = 500 + k * 300;
    if (t < on) break;
    uint32_t age = t - on;
    uint8_t s = order[k];
    bool lit = age >= 250 || hash8(now / 40, k) > 110;  // Röhrenflackern
    CRGB c = (s == SEG_CREA) ? C_CREA_GREEN : C_WARM;
    if (!lit) c = CRGB::Black;
    for (int i = SEGMENTS[s].first; i < SEGMENTS[s].first + SEGMENTS[s].count; i++) l[i] = c;
  }
  // danach sanftes Atmen
  uint32_t done = 500 + sizeof(order) * 300 + 250;
  if (t > done) scaleMask(l, MASK_ALL & ~MASK_CREA, beatsin8(12, 190, 255));
}

static void sceneEndOfBall(CRGB* l, uint32_t t, uint32_t now) {
  CRGB gi = C_WARM;
  gi.nscale8(77);
  fillMask(l, MASK_PLAYFIELD, gi);
  fillMask(l, MASK_RINGS, CRGB::Black);
  int pos = (t / 50) % TOP_LEDS;
  for (int k = 0; k < TOP_LEDS; k++) {
    int d = (pos - k + TOP_LEDS) % TOP_LEDS;
    CRGB c = C_GOLD;
    c.nscale8(d < 6 ? 255 - d * 42 : 0);
    l[TOP_FIRST + k] = c;
  }
  fillMask(l, MASK_CREA, CRGB(0, 40, 4));
}

static void sceneGameOver(CRGB* l, uint32_t t, uint32_t now) {
  // 0–7,5 s: Warmweiß -> Dunkelrot, 7,5–15 s: -> schwarz, Figur bleibt bis 18 s
  CRGB c;
  if (t < 7500) c = blend(C_WARM, CRGB(90, 0, 0), t * 255 / 7500);
  else if (t < 15000) c = blend(CRGB(90, 0, 0), CRGB::Black, (t - 7500) * 255 / 7500);
  else c = CRGB::Black;
  fill_solid(l, NUM_LEDS, c);
  uint8_t g = t < 15000 ? 160 : (t < 18000 ? 160 - (t - 15000) * 160 / 3000 : 0);
  fillMask(l, MASK_CREA, CRGB(0, g, g / 10));
}

static void sceneGenevaMB(CRGB* l, uint32_t t, uint32_t now) {
  CRGBPalette16 stripes(C_GOLD, C_GOLD, CRGB::Black, CRGB(0, 0, 120), C_GOLD, C_GOLD, CRGB::Black,
                        CRGB(0, 0, 120), C_GOLD, C_GOLD, CRGB::Black, CRGB(0, 0, 120), C_GOLD, C_GOLD,
                        CRGB::Black, CRGB(0, 0, 120));
  for (int i = 0; i < NUM_LEDS; i++)
    if (inMask(i, MASK_PLAYFIELD)) l[i] = ColorFromPalette(stripes, t / 20 + i * 3, 255, NOBLEND);
  // Top-Bar: Lauflicht jede 3. LED gold auf Blau
  int q = (t / 60) % 3;
  for (int k = 0; k < TOP_LEDS; k++) l[TOP_FIRST + k] = (k % 3 == q) ? C_GOLD : CRGB(0, 0, 60);
  // Ringe gegenläufig
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_RINGS)) continue;
    uint32_t pos = ledSeg[i] == SEG_SPK_R ? t * 256 / 30 : (100000 - t / 30) * 256;
    CRGB c = C_GOLD;
    c.nscale8(ringComet(ledPos[i], pos, 7));
    l[i] = c;
  }
  fillMask(l, MASK_CREA, CRGB(0, 0, 150));
}

static void sceneCreatureMB(CRGB* l, uint32_t t, uint32_t now) {
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_PLAYFIELD | MASK_TOP)) continue;
    bool green = sin8(ledX[i] + ledY[i] / 2 + t / 4) > 128;
    l[i] = green ? CRGB(0, 255, 20) : CRGB(130, 0, 255);
  }
  uint8_t v = beatsin8(120, 80, 255);
  fillMask(l, MASK_CREA, CRGB(0, v, v / 10));
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_RINGS)) continue;
    uint32_t pos = ledSeg[i] == SEG_SPK_R ? t * 256 / 25 : (100000 - t / 25) * 256;
    CRGB c = CRGB(0, 255, 20);
    c.nscale8(ringComet(ledPos[i], pos, 9));
    l[i] = c;
  }
}

static void sceneSaveJustine(CRGB* l, uint32_t t, uint32_t now) {
  uint8_t breath = beatsin8(12, 90, 200);
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_PLAYFIELD)) continue;
    CRGB c = blend(CRGB(255, 50, 70), CRGB(255, 120, 20), sin8(t / 20 + ledX[i]));
    c.nscale8(breath);
    l[i] = c;
  }
  // Kerzenflackern
  for (int k = 0; k < TOP_LEDS; k++) {
    CRGB c(255, 110, 20);
    c.nscale8(100 + scale8(inoise8(k * 40, t / 3), 155));
    l[TOP_FIRST + k] = c;
  }
  fillMask(l, MASK_RINGS, CRGB(beatsin8(8, 30, 160), beatsin8(8, 12, 70), 0));
  fillMask(l, MASK_CREA, CRGB(60, 15, 20));
}

static void sceneStoning(CRGB* l, uint32_t t, uint32_t now) {
  // Fackeln: Rauschen als Hitze
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_PLAYFIELD | MASK_TOP)) continue;
    uint8_t heat = scale8(inoise8(i * 60, t / 2), 230);
    heat = qadd8(heat, random8(20));
    l[i] = HeatColor(heat);
  }
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_RINGS)) continue;
    l[i] = CHSV(18, 255, 90 + scale8(inoise8(ledPos[i] * 50, t / 2 + ledSeg[i] * 1000), 165));
  }
  fillMask(l, MASK_CREA, CRGB(120, 20, 0));
}

static void sceneGraveyard(CRGB* l, uint32_t t, uint32_t now) {
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_PLAYFIELD)) continue;
    l[i] = CHSV(130, 200, 20 + scale8(inoise8(ledX[i] * 3, ledY[i] * 3, t / 8), 120));
  }
  // Geister-Funken auf der Top-Bar
  static uint8_t spark[TOP_LEDS];
  static uint32_t last = 0;
  if (now - last >= FRAME_MS) {
    last = now;
    for (int k = 0; k < TOP_LEDS; k++) spark[k] = qsub8(spark[k], 6);
    if (random8() < 8) spark[random8(TOP_LEDS)] = 220;
  }
  for (int k = 0; k < TOP_LEDS; k++) {
    CRGB c = CHSV(130, 220, 12);
    nblend(c, CRGB(150, 255, 230), spark[k]);
    l[TOP_FIRST + k] = c;
  }
  fillMask(l, MASK_RINGS, CHSV(125, 230, beatsin8(8, 10, 90)));
  fillMask(l, MASK_CREA, CRGB(20, 60, 30));
}

// Glitzern (Millions, High Voltage): pro LED abklingender Funke
static uint8_t glitter[NUM_LEDS];
static void updateGlitter(uint32_t now, uint8_t decay, uint8_t chance) {
  static uint32_t last = 0;
  if (now - last < FRAME_MS) return;
  last = now;
  for (int i = 0; i < NUM_LEDS; i++) glitter[i] = qsub8(glitter[i], decay);
  for (int n = 0; n < 3; n++)
    if (random8() < chance) glitter[random8(NUM_LEDS)] = 255;
}

static void sceneMillions(CRGB* l, uint32_t t, uint32_t now) {
  updateGlitter(now, 10, 120);
  for (int i = 0; i < NUM_LEDS; i++) {
    CRGB c(70, 40, 0);
    nblend(c, CRGB(255, 220, 120), glitter[i]);
    l[i] = c;
  }
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_RINGS)) continue;
    CRGB c = C_GOLD;
    c.nscale8(qadd8(40, ringComet(ledPos[i], t * 256 / 45, 10)));
    l[i] = c;
  }
}

static void sceneHighVoltage(CRGB* l, uint32_t t, uint32_t now) {
  updateGlitter(now, 40, 200);
  for (int i = 0; i < NUM_LEDS; i++) {
    CRGB c;
    if (inMask(i, MASK_PLAYFIELD)) {
      bool arc = inoise8(i * 80, t) > 150;
      c = CHSV(150 + (i % 20), 255, arc ? 255 : 40);
    } else {
      c = CRGB(0, 0, 40);
    }
    if (!inMask(i, MASK_PLAYFIELD)) nblend(c, C_FLASH, glitter[i]);
    l[i] = c;
  }
  fillMask(l, MASK_CREA, CRGB(0, 40, random8() < 40 ? 255 : 160));
}

static void sceneCreature(CRGB* l, uint32_t t, uint32_t now) {
  for (int i = 0; i < NUM_LEDS; i++) {
    if (!inMask(i, MASK_PLAYFIELD | MASK_TOP)) continue;
    uint8_t w = sin8(ledY[i] - t / 6);
    w = qsub8(w, 128) * 2;
    l[i] = CHSV(96, 255, 40 + scale8(w, 215));
  }
  uint8_t v = beatsin8(70, 180, 255);
  fillMask(l, MASK_CREA, CRGB(0, v, v / 8));
  fillMask(l, MASK_RINGS, CHSV(96, 255, beatsin8(35, 40, 200)));
}

static void sceneFrozen(CRGB* l, uint32_t t, uint32_t now) {
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t n = inoise8(ledX[i] * 4 + i * 7, ledY[i] * 4, t / 6);
    l[i] = CHSV(135, 40 + scale8(n, 90), 110 + scale8(n, 145));
  }
  fillMask(l, MASK_CREA, CRGB(80, 160, 200));
}

static void sceneLive(CRGB* l, uint32_t t, uint32_t now) {
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t hue;
    if (inMask(i, MASK_RINGS)) hue = ledPos[i] * 10 + t / 5;
    else if (inMask(i, MASK_TOP)) hue = (i - TOP_FIRST) * 8 + t / 8;
    else hue = ledY[i] + t / 10;
    l[i] = CHSV(hue, 255, 255);
  }
  uint8_t hb = heartbeat(t, 800);
  fillMask(l, MASK_CREA, blend(CRGB(0, 120, 10), CRGB(255, 0, 0), hb));
}

// Segmenttest: ein Segment nach dem anderen weiß, erste LED rot (zeigt Richtung)
static void sceneTest(CRGB* l, uint32_t t, uint32_t now) {
  fill_solid(l, NUM_LEDS, CRGB::Black);
  uint8_t s = (t / 1000) % SEG_COUNT;
  const Segment& g = SEGMENTS[s];
  for (int i = g.first; i < g.first + g.count; i++) l[i] = CRGB(150, 150, 150);
  l[g.first] = CRGB(255, 0, 0);
}

// Farbtest: alles Rot, Grün, Blau, Weiß im Wechsel (je 2 s). Ein Segment mit
// falscher Farbe hat eine falsche Farbreihenfolge (Reg 0x08 / Weboberfläche).
static void sceneColorTest(CRGB* l, uint32_t t, uint32_t now) {
  static const CRGB cols[4] = {CRGB(TEST_LEVEL, 0, 0), CRGB(0, TEST_LEVEL, 0), CRGB(0, 0, TEST_LEVEL),
                              CRGB(TEST_LEVEL, TEST_LEVEL, TEST_LEVEL)};
  fill_solid(l, NUM_LEDS, cols[(t / 2000) % 4]);
}

// ---------------------------------------------------------------------------

typedef void (*SceneFn)(CRGB*, uint32_t, uint32_t);
struct SceneDef {
  const char* name;
  SceneFn fn;
};

static void sceneOff(CRGB* l, uint32_t, uint32_t) { fill_solid(l, NUM_LEDS, CRGB::Black); }

static const SceneDef SCENES[SC_COUNT] = {
    {"OFF", sceneOff},
    {"ATTRACT", sceneAttract},
    {"NORMAL", sceneNormal},
    {"NORMAL_ROCK", sceneNormalRock},
    {"SHOOTER", sceneShooter},
    {"INTRO", sceneIntro},
    {"END_OF_BALL", sceneEndOfBall},
    {"GAME_OVER", sceneGameOver},
    {"GENEVA_MB", sceneGenevaMB},
    {"CREATURE_MB", sceneCreatureMB},
    {"SAVE_JUSTINE", sceneSaveJustine},
    {"STONING", sceneStoning},
    {"GRAVEYARD", sceneGraveyard},
    {"MILLIONS", sceneMillions},
    {"HIGH_VOLTAGE", sceneHighVoltage},
    {"CREATURE", sceneCreature},
    {"FROZEN", sceneFrozen},
    {"LIVE", sceneLive},
    {"TEST", sceneTest},
    {"COLORTEST", sceneColorTest},
};

void renderScene(uint8_t scene, CRGB* l, uint32_t t, uint32_t now) {
  if (scene >= SC_COUNT) scene = SC_OFF;
  SCENES[scene].fn(l, t, now);
}

const char* sceneName(uint8_t scene) { return scene < SC_COUNT ? SCENES[scene].name : "?"; }
