#pragma once
#include <stdint.h>

// I2C-Register, siehe docs/LIGHTSHOW.md Abschnitt 2.
// sendI2C(0x60, reg, b)  -> Bytes: reg, b
// sendI2CW(0x60, reg, w) -> Bytes: reg, w & 0xFF, w >> 8
namespace Reg {
enum : uint8_t {
  STATUS = 0x00,
  SCENE = 0x01,
  FX = 0x02,
  HOLD = 0x03,
  RELEASE = 0x04,
  BRIGHTNESS = 0x05,
  SEGCOLOR = 0x06,
  BEAT = 0x07,
  COLORORDER = 0x08,  // sendI2CW(0x60, 0x08, seg + 256*reihenfolge)
  TESTCOLOR = 0x09,   // alles fest einfärben: 0 aus, 1 rot, 2 grün, 3 blau, 4 weiß
  // Shaker
  SHAKE = 0x0A,            // sendI2C: n x 100 ms rütteln (0 = aus); sendI2CW: + 256*stärke
  SHAKE_PATTERN = 0x0B,    // sendI2C: Muster 1..7; sendI2CW: + 256*stärke
  SHAKER_STRENGTH = 0x0C,  // Standardstärke 0..255, wird gespeichert
  SHAKER_KICK = 0x0D,      // sendI2CW: anlauf_ms/10 + 256*anlaufstärke, wird gespeichert
  LEADPIXEL = 0x0E,  // 1 = Vorschalt-LED (Dioden-Trick) vor der Kette, 0 = keine; wird gespeichert
  OTA = 0x0F,
  PINTEST = 0x10,  // 1 = GPIO10 im Sekundentakt 3,3 V / 0 V, 0 = aus (Neustart)
};
}

enum Scene : uint8_t {
  SC_OFF = 0x00,
  SC_ATTRACT = 0x01,
  SC_NORMAL = 0x02,
  SC_NORMAL_ROCK = 0x03,
  SC_SHOOTER = 0x04,
  SC_INTRO = 0x05,
  SC_END_OF_BALL = 0x06,
  SC_GAME_OVER = 0x07,
  SC_GENEVA_MB = 0x08,
  SC_CREATURE_MB = 0x09,
  SC_SAVE_JUSTINE = 0x0A,
  SC_STONING = 0x0B,
  SC_GRAVEYARD = 0x0C,
  SC_MILLIONS = 0x0D,
  SC_HIGH_VOLTAGE = 0x0E,
  SC_CREATURE = 0x0F,
  SC_FROZEN = 0x10,
  SC_LIVE = 0x11,
  SC_TEST = 0x12,
  SC_COLORTEST = 0x13,
  SC_COUNT
};

enum FxId : uint8_t {
  FX_NONE = 0x00,
  FX_LIGHTNING = 0x01,
  FX_LIGHTNING_TOP = 0x02,
  FX_SPARK = 0x03,
  FX_SHOCK = 0x04,
  FX_EXPLOSION = 0x05,
  FX_SHOCKWAVE = 0x06,
  FX_JACKPOT = 0x07,
  FX_SUPER_JACKPOT = 0x08,
  FX_ROAR = 0x09,
  FX_HEARTBEAT = 0x0A,
  FX_ALIVE = 0x0B,
  FX_WHOOSH_LR = 0x0C,
  FX_WHOOSH_RL = 0x0D,
  FX_RISE = 0x0E,
  FX_FALL = 0x0F,
  FX_SPINNER = 0x10,
  FX_SHOT = 0x11,
  FX_CHORD = 0x12,
  FX_WIN = 0x13,
  FX_MODE_START = 0x14,
  FX_LIT = 0x15,
  FX_BALL_SAVE = 0x16,
  FX_DRAIN = 0x17,
  FX_EXTRA_BALL = 0x18,
  FX_REPLAY = 0x19,
  FX_MATCH = 0x1A,
  FX_MB_START = 0x1B,
  FX_TILT = 0x1C,
  FX_RAIN = 0x1D,
  FX_STREAM = 0x1E,
  FX_CHOPPER = 0x1F,
  FX_DOOR = 0x20,
  FX_EJECT = 0x21,
  FX_STONE_HIT = 0x22,
  FX_INLANE = 0x23,
  FX_FROST = 0x24,
  FX_MYSTERY = 0x25,
  FX_SEGA = 0x26,
  FX_WAVE_DOWN = 0x27,  // Farbwelle oben -> unten
  FX_WAVE_UP = 0x28,    // unten -> oben
  FX_WAVE_RL = 0x29,    // rechts -> links
  FX_WAVE_LR = 0x2A,    // links -> rechts
  FX_DIM_WAVE = 0x2B,   // dunkles Band, zufällige Richtung (für das Spiel)
  FX_CREATURE_TALK = 0x30,
  FX_VOICE_GLOW = 0x31,
  FX_SPK_R = 0x32,
  FX_SPK_L = 0x33,
  FX_SPK_BOTH = 0x34,
  FX_ID_LIMIT = 0x40  // alle IDs liegen darunter
};

enum CmdSource : uint8_t { SRC_I2C, SRC_WEB, SRC_SERIAL };

struct Cmd {
  uint8_t reg;
  uint16_t val;  // Low-Byte = erstes Datenbyte, High-Byte = zweites (nur sendI2CW)
  uint8_t len;   // Anzahl empfangener Bytes inkl. Register (2 oder 3)
  CmdSource src;
};
