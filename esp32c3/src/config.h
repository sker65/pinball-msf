#pragma once

// ---------------------------------------------------------------------------
// Hardware
// ---------------------------------------------------------------------------
#define FW_VERSION 1

#define I2C_ADDRESS 0x60
#define PIN_SDA 6
#define PIN_SCL 7

// Datenleitung zur LED-Kette, über 74AHCT125 auf 5 V gehoben
#define PIN_LED_DATA 10
// blaue LED auf dem SuperMini, LOW = an
#define PIN_STATUS_LED 8

#define NUM_LEDS 116
// Ausgabe immer mit einer LED mehr: Mit dem Dioden-Trick (erste LED über eine
// Diode mit ~4,3 V versorgt, statt Pegelwandler) sitzt diese Vorschalt-LED vorne
// und bleibt dunkel; ohne Vorschalt-LED geht das letzte Pixel ins Leere.
// Umschalten per Reg 0x0E oder Weboberfläche, wird gespeichert.
#define WIRE_LEDS (NUM_LEDS + 1)

// Shaker: PWM an den Motortreiber (ein Pin, Drehrichtung egal).
// 10 kOhm Pull-down am Pin, damit der Motor beim Booten/Flashen aus bleibt.
#define PIN_SHAKER 4
// GPIO3 liegt direkt neben GPIO4 und wird fest auf LOW gelegt: Signalmasse für den
// Motortreiber (nur Signal, der Motorstrom muss über die 12-V-Masse zurück!)
#define PIN_SHAKER_GND 3
#define SHAKER_PWM_FREQ 20000   // 20 kHz, unhörbar; bei trägen Treibern ggf. 1000
#define SHAKER_MAX_MS 5000      // längster einzelner Rüttler
// LED-Timing (WS2811/WS2812, 800 kHz) steht in src/ledout.cpp
// Farbreihenfolge ist pro Segment einstellbar, siehe colorfix.cpp

// ---------------------------------------------------------------------------
// Verhalten
// ---------------------------------------------------------------------------
// Helligkeit der Testfarben (Reg 0x09) und der Szene COLORTEST: niedrig, damit
// alles Weiß bzw. Rot nicht zu viel Strom zieht
#define TEST_LEVEL 64
#define DEFAULT_BRIGHTNESS 255
#define FRAME_MS 16               // ca. 60 Bilder pro Sekunde
#define SCENE_FADE_MS 400         // Überblendung zwischen zwei Szenen
#define HOLD_TIMEOUT_MS 15000     // HOLD endet spätestens nach dieser Zeit
#define MAX_FX 8                  // gleichzeitig laufende Einmal-Effekte

// WLAN: 1 = immer an (zum Ausprobieren), 0 = nur nach dem Einschalten für
// WIFI_BOOT_MS und nach dem I2C-Befehl OTA für WIFI_OTA_MS
#define WIFI_ALWAYS_ON 1
#define WIFI_BOOT_MS (2UL * 60 * 1000)
#define WIFI_OTA_MS (10UL * 60 * 1000)
#define WIFI_CONNECT_TIMEOUT_MS 20000
// Sendeleistung: Die C3-SuperMini-Boards haben eine schlecht abgestimmte Antenne,
// bei voller Leistung (19.5 dBm) verlieren sie Pakete. 8.5 dBm laeuft stabil.
#define WIFI_TX_POWER WIFI_POWER_8_5dBm

#define HOSTNAME "msf-lights"
