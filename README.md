# pinball-msf

Arduino-based RGB replacement for the general illumination (GI) of a Sega
*Mary Shelley's Frankenstein* pinball machine.

One long chain of WS2811/WS2812 LEDs replaces the GI bulbs and also lights the
speaker rings in the backbox, a top bar and the Frankenstein figure. Depending on
the game state a different light show runs.

Background and photos: http://pinball-mods.de/2015/08/27/general-illumination-durch-rgb-leds-ersetzen/

> **Status:** the new firmware is in [esp32c3/](esp32c3/README.md). It runs on an
> ESP32-C3 and takes I²C commands from [TILT!Audio](https://tiltaudio.com), the
> sound board of the machine. It builds, but has not been tested on the machine yet.
> The I²C protocol, the effects and the mapping of every sound to a light command
> are in [docs/LIGHTSHOW.md](docs/LIGHTSHOW.md) (German).
>
> The Arduino Mega sketch in this directory is the old version. It has no I²C and
> runs a fixed "normal play" show on its own.

## Hardware

| What | Value in the code |
|---|---|
| Board | Arduino **Mega 2560** (the code uses `PORTA`/`PINA` and pin 34, which a Pro Mini does not have) |
| LED type | `WS2811`, colour order `RGB`, FastLED with `TypicalPixelString` correction |
| LED data pin | 34 (`LedDriver.cpp`) |
| GI sense input | pin 8, input with pull-up (read code is commented out) |
| Switch matrix (unused) | column strobe on pin 2 (INT0), row returns on `PORTA` (pins 22–29) |

Libraries: [FastLED](https://github.com/FastLED/FastLED), [TimerOne](https://github.com/PaulStoffregen/TimerOne).
The project was created with the Eclipse Arduino plugin (`.project`, `.cproject`).

## LED segments

All LEDs are one chain. Index 0 is the first LED after the controller.

| Index | Count | Segment |
|---|---|---|
| 0–23 | 24 | right speaker ring (backbox) |
| 24–47 | 24 | left speaker ring (backbox) |
| 48–77 | 30 | top bar, left to right |
| 78–79 | 2 | Frankenstein figure (creature) |
| 80–91 | 12 | GI upper playfield |
| 92–93 | 2 | upper scoop |
| 94–98 | 5 | GI left |
| 99–100 | 2 | lower scoop |
| 101–102 | 2 | GI |
| 103–104 | 2 | left slingshot |
| 105–106 | 2 | GI |
| 107–108 | 2 | right slingshot |
| 109–115 | 7 | GI right |

That makes **116 LEDs**.

## How the code works

- `LedDriver` owns the LED buffer and renders all registered `Effect`s in two
  levels: level 0 first (backgrounds), then level 1 (overlays). `FastLED.show()`
  is only called when an effect changed something.
- Every `Effect` has a list of LED indices it draws to, an `active` flag and
  `start()`.

### Effects

| Class | Level | What it does | Used |
|---|---|---|---|
| `NormalPlay` | 0 | Playfield GI cycles through a palette of warm white, blue and red, with a hold on warm white | yes, on all GI LEDs |
| `SpeakerFlash` | 0 | Both speaker rings flash in a random colour for a random time, then go dark for a random time | yes |
| `Flash` | 0/1 | Lights a set of LEDs in one colour for a fixed time, then turns them off | yes, creature: green 50 ms, started at random (about every 3 s) |
| `Attract` | 0 | Scrolling palettes (rainbow, stripes, purple/green, random, red-white-blue), palette changes every 10–20 s | no |
| `MultiBallPlay` | 0 | White/black stripes running along the LEDs | no |
| `SlingFlash` | – | `SwitchAction` that starts a `Flash` on a slingshot switch | no (switch scanner disabled) |
| `BallStore` | – | `SwitchAction` that counts balls in the trough | no |

`SwitchScanner` reads the Sega switch matrix directly (column strobe interrupt +
Timer1). It is disabled in `setup()`, the switch-driven effects are not used.

## Known problems in the current code

- `Attract.cpp` and `MultiBallPlay.cpp` define `void updateLeds(...)`, but the
  headers declare `bool updateLeds(...)`. Because the Arduino build compiles every
  `.cpp` in the sketch folder, **the sketch does not compile as it is**. Both
  functions need to return `bool` (`true` if they changed LEDs).
- `NUM_LEDS` in `LedDriver.cpp` is `24+24+28+2+36 = 114`, but the top bar has 30
  LEDs and the GI uses indices up to 115. LEDs 114 and 115 are written outside the
  `leds` array. It must be 116.
- `allLeds` in `pinball-msf.ino` contains `198` instead of `108`.
- `LedDriver(int updatesPerSecond)` computes a frame time, but `update()` does
  not use it.
- `LedDriver.h` declares `rightBat`/`leftBat` (left over from another machine);
  they are not defined.

## Building

1. Install FastLED and TimerOne in the Arduino IDE (or PlatformIO).
2. Fix the compile error above.
3. Select *Arduino Mega 2560*, open `pinball-msf.ino`, upload.

## License

GPL v2, see [LICENSE](LICENSE).
