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
#define LED_TYPE WS2811
// Farbreihenfolge ist pro Segment einstellbar, siehe colorfix.cpp

// ---------------------------------------------------------------------------
// Verhalten
// ---------------------------------------------------------------------------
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

#define HOSTNAME "msf-lights"
