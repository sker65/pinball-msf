# MSF Lights – Firmware für ESP32-C3

Firmware für die RGB-Beleuchtung des Flippers *Mary Shelley's Frankenstein* auf einem
**ESP32-C3 SuperMini**. Sie ersetzt den alten Arduino-Mega-Sketch im Hauptverzeichnis.

Gesteuert wird sie per I²C von TILT!Audio: Jeder Sound kann beim Start und beim Ende
einen Befehl schicken (`sendI2C(0x60, reg, wert)`). Welcher Sound welchen Befehl
schickt, steht in [../docs/LIGHTSHOW.md](../docs/LIGHTSHOW.md).

Zum Ausprobieren ohne Flipper gibt es eine Weboberfläche und eine serielle Konsole.

## Verdrahtung

![Verdrahtung](docs/wiring.svg)

Das Board ist von oben gezeichnet (Bauteilseite, USB-C oben). Vor dem Löten die
Pinbelegung mit dem Aufdruck auf deinem Board vergleichen, es gibt Varianten.

| Von | Nach | Hinweis |
|---|---|---|
| TILT!Audio `I2C_3V3` Pin 1 (SDA) | C3 GPIO6 | direkt, Pull-ups sitzen auf dem Pi (3,3 V) |
| TILT!Audio `I2C_3V3` Pin 2 (SCL) | C3 GPIO7 | direkt |
| TILT!Audio `I2C_3V3` Pin 4 (GND) | C3 GND | |
| TILT!Audio `I2C_3V3` Pin 5 (+5V) | C3 5V | Pin 3 (+3V3) bleibt frei |
| C3 GPIO10 | 74AHCT125 1A (2) | LED-Daten, 3,3 V |
| 74AHCT125 1Y (3) | 330 Ω → DIN der Kette | 5 V, Kabel kurz halten |
| 74AHCT125 1OE (1), GND (7) | GND | 100 nF zwischen VCC und GND |
| 74AHCT125 2A, 3A, 4A (5, 9, 12) | GND | unbenutzte Eingänge |
| 74AHCT125 2OE, 3OE, 4OE (4, 10, 13) | VCC | unbenutzte Ausgänge abgeschaltet |
| LED-Netzteil 5 V | +5V/GND der Kette, 74AHCT125 VCC (14) | 1000 µF am Eingang, Masse mit allem verbinden |
| C3 GPIO4 | PWM-Eingang des Motortreibers (Shaker) | 10 kΩ zwischen GPIO4 und GPIO3, damit der Motor beim Booten aus bleibt |
| C3 GPIO3 | Signal-GND des Motortreibers | GPIO3 liegt fest auf LOW; nur Signalmasse, siehe Abschnitt Shaker |

Warum der Pegelwandler: Die LEDs erwarten bei 5 V Versorgung als High mindestens
3,5 V, der C3 liefert 3,3 V. Es muss ein **AHCT** (oder HCT) sein; AHC/HC ohne „T“
erkennt 3,3 V nicht sicher. BSS138-Module sind für 800 kHz zu langsam.

Ohne Pegelwandler geht der **Dioden-Trick** (so läuft es im Flipper): Vor die Kette
kommt eine zusätzliche WS2812B, deren +5V über eine Diode (z. B. 1N4148 oder 1N4001)
läuft. Mit rund 4,3 V Versorgung erkennt sie die 3,3 V vom C3 als High und gibt das
Signal mit ihrem Pegel an die Kette weiter. GPIO10 dann über 330 Ω direkt an DIN
dieser LED.

- Die 5 V dieser LED dürfen **nur** über die Diode kommen. Ist ihr 5V-Pad mit den
  5 V der Kette verbunden (z. B. durchgehende Bahn auf einem Strip-Stück), ist die
  Diode wirkungslos und die LED erkennt das Signal nicht. Gemessen: 4,4 V an der LED.
- GND und die Datenleitung DOUT → DIN der Kette bleiben durchverbunden.
- In der Weboberfläche „Vorschalt-LED“ einschalten (oder `14 1` seriell, Reg `0x0E`):
  Die Vorschalt-LED blinkt rot im Sekundentakt, alle anderen rücken um eins nach
  hinten. Blinkt sie, kommen die Daten an. Die Einstellung wird gespeichert.

Nicht benutzen: GPIO2, 8, 9 (Strapping-Pins; 8 ist die blaue LED, 9 die BOOT-Taste).
Keinen Pro Mini gleichzeitig auf dem Steckplatz des TILT!Audio-Boards betreiben.

Alle Pins stehen in [src/config.h](src/config.h).

## LED-Kette

116 LEDs in einer Kette, Reihenfolge ab dem Controller:

| LEDs | Segment |
|---|---|
| 0–23 | Ring rechter Lautsprecher |
| 24–47 | Ring linker Lautsprecher |
| 48–77 | Top-Bar, links → rechts |
| 78–79 | Frankenstein-Figur |
| 80–115 | Spielfeld-GI als U: ab 80 links hinunter, Scoops, Schleudern, Unterkante, rechts hinauf bis 115 |

Für Wellen und Wischer hat jede LED eine Position auf dem Spielfeld. Die Werte in
[src/segments.cpp](src/segments.cpp) sind geschätzt. Mit der Szene `TEST` (`0x12`)
leuchtet ein Segment nach dem anderen weiß, die erste LED jedes Segments rot. So lässt
sich prüfen, ob Lage und Richtung stimmen.

## Shaker

Der Shaker (12-V-Motor mit Unwucht) hängt über einen PWM-Motortreiber an GPIO4.
Ein Pin reicht, die Drehrichtung ist egal. Der Nachbarpin GPIO3 liegt fest auf LOW
und dient als Signalmasse für den Treiber, so passt ein zweipoliger Stecker auf 4 und 3.

**Achtung:** GPIO3 verträgt nur wenige mA. Der Motorstrom muss über die 12-V-Masse
zum Netzteil zurück. Ist auf dem Treiber die Signal-GND mit der Leistungs-GND
verbunden und fehlt die 12-V-Masse, fließt der Motorstrom durch GPIO3 und der Pin
ist hin. Ein Widerstand von etwa 100 Ω in der GPIO3-Leitung schützt den Pin. Die meisten Treiber-Module nehmen
3,3-V-PWM direkt; die PWM-Frequenz ist 20 kHz (`SHAKER_PWM_FREQ` in `config.h`),
bei trägen Treibern (z. B. mit Optokoppler) auf 1000 Hz senken.

In der Weboberfläche (Abschnitt „Shaker“):
- **Stärke** so einstellen, dass der Motor gerade gut dreht (Standard 140 von 255).
- **Anlaufstoß**: die ersten ms mit mehr Leistung, damit der Motor sicher
  losdreht (Standard 80 ms mit 255; 0 = aus).
- Testknöpfe für Dauer und die sieben Muster.

Beides wird im Flash gespeichert. Ein einzelner Rüttler dauert höchstens 5 s;
beim Booten und während eines OTA-Updates ist der Motor aus. Befehle und Muster
stehen in [../docs/LIGHTSHOW.md](../docs/LIGHTSHOW.md) (Reg `0x0A`–`0x0D`, Abschnitt 3.3).

## Farbreihenfolge

Die GI-Lichterkette und die WS2812B-Teile (Ringe, Figur, Scoops, Top-Bar) erwarten die
Farbkanäle in unterschiedlicher Reihenfolge. Deshalb rechnet die Firmware überall in
RGB und sortiert die Kanäle erst bei der Ausgabe pro Segment um ([src/colorfix.cpp](src/colorfix.cpp)). Dort wird auch die
Farbkorrektur angewendet: `TypicalPixelString` für die Kette, `TypicalLEDStrip` für
die Strips.

Voreinstellung, am Flipper getestet: Ringe, Top-Bar, Figur und Scoops `GRB`, die
GI-Lichterkette (inkl. Schleudern) `RGB`.

**Einrichten in der Weboberfläche** (Abschnitt „Farbreihenfolge einrichten“):

1. „Alles Rot“ drücken und pro Segment eintragen, welche Farbe tatsächlich leuchtet.
2. Dasselbe mit „Alles Grün“.
3. „Übernehmen“: Die Seite errechnet die Reihenfolge pro Segment, speichert sie im
   Flash und startet zur Kontrolle den Farbtest (Rot, Grün, Blau, Weiß je 2 s).

Die Reihenfolge lässt sich dort auch direkt pro Segment auswählen. Sie bleibt auch
nach einem Firmware-Update erhalten.

## Bauen und flashen

PlatformIO (VS-Code-Erweiterung oder `pio` auf der Kommandozeile).

1. `include/secrets.h.example` nach `include/secrets.h` kopieren, WLAN und
   OTA-Passwort eintragen. `secrets.h` wird nicht eingecheckt.
2. Erstes Flashen per USB-C:
   ```
   pio run -e usb -t upload
   pio device monitor
   ```
3. Danach per WLAN:
   ```
   export MSF_OTA_PASSWORD=<OTA-Passwort>
   pio run -e ota -t upload --upload-port <IP>
   ```
   Die Variable am besten in `~/.zshrc` setzen: Ändert sich ihr Wert, baut PlatformIO
   alles neu (ebenso, wenn Quelldateien hinzukommen oder wegfallen). Ist schon
   gebaut, lädt `pio run -e ota -t nobuild -t upload` nur hoch. macOS muss Python
   eingehende Verbindungen erlauben, sonst hängt der Upload.
   Während des Updates zeigt die Top-Bar den Fortschritt grün an.

Findet der Controller das WLAN nicht, öffnet er nach 20 s einen eigenen Access Point
(`AP_SSID` aus `secrets.h`, Oberfläche unter http://192.168.4.1).

WLAN ist zum Ausprobieren immer an (`WIFI_ALWAYS_ON 1` in `config.h`). Für den
Dauerbetrieb `0` setzen: dann ist WLAN nur 2 Minuten nach dem Einschalten an, oder
10 Minuten nach `sendI2C(0x60,0x0F,1)` aus TILT!Audio. Grund: aktives WLAN kann die
LED-Ausgabe stören (Flackern).

## Ausprobieren

**Weboberfläche:** http://msf-lights.local (oder die IP aus der seriellen Ausgabe).
Knöpfe für alle Szenen und Effekte, Umschalt-Klick hält einen Effekt (HOLD).
Außerdem Helligkeit, Takt, Segmenttest und die letzten 32 Befehle mit Quelle
(I²C, Web oder seriell). Dort sieht man auch, ob TILT!Audio wirklich sendet.

**Serielle Konsole** (115200 Baud, USB): `<reg> <wert> [high]`, Zahlen dezimal oder hex.

```
1 2        Szene NORMAL
2 0x07     Effekt JACKPOT
2 7 30     Effekt JACKPOT, 3 s lang
3 0x30     HOLD CREATURE_TALK
4 0        alle HOLD aus
?          Status
```

**Aus TILT!Audio:** im Test-Tab `sendI2C(0x60,0x01,0x12)` (Segmenttest).

## Fehlersuche, wenn die LEDs dunkel bleiben

1. **Vorschalt-LED blinkt?** (nur mit Dioden-Trick) Dann kommen die Daten vom C3 an.
2. **Pintest** in der Weboberfläche: GPIO10 wechselt jede Sekunde zwischen 3,3 V und
   0 V. Mit dem Multimeter an GPIO10 und an DIN der ersten LED messen. Ausschalten
   startet den C3 neu.
3. **Mini-Firmware** in [mini/](mini/): nur WLAN, OTA und alle 117 Pixel blinken rot
   (20 % Helligkeit), ohne FastLED und ohne Weboberfläche. Gleicher Hostname und
   gleiches OTA-Passwort, daher per OTA hin und zurück:
   ```
   cd mini && pio run -e ota -t upload --upload-port <IP>   # Mini
   cd .. && pio run -e ota -t upload --upload-port <IP>     # zurück
   ```
4. **Flackert ein Teil mit seltsamen Mustern**, an der ersten flackernden LED Masse
   und Daten prüfen. Im Flipper war es eine abgerissene Masse am rechten Ring.
   Die Testfarben laufen mit 25 % Helligkeit (`TEST_LEVEL`), damit „alles Weiß“
   nicht zu viel Strom zieht.

## Aufbau

| Datei | Inhalt |
|---|---|
| `main.cpp` | Setup, Hauptschleife (60 Bilder/s), serielle Konsole |
| `lightshow.*` | Zustand: Szene mit Überblendung, HOLD-Effekte, Einmal-Effekte, Register |
| `scenes.cpp` | die 20 Szenen (Attract wechselt alle 20 s zwischen 5 Programmen) |
| `effects.cpp` | die Effekte (`0x01`–`0x2B`, `0x30`–`0x34`) |
| `segments.*` | Segmente und Position jeder LED |
| `shaker.*` | Shaker: Muster, Stärke, Anlaufstoß, gespeichert im Flash |
| `colorfix.*` | Farbreihenfolge, Farbkorrektur und Vorschalt-LED, gespeichert im Flash |
| `ledout.*` | Ausgabe an die Kette über RMT (`rmtWrite` des Arduino-Cores) |
| `pintest.*` | Pintest der Datenleitung |
| `i2c_link.cpp` | I²C-Slave an `0x60` |
| `commands.*` | Befehlswarteschlange und Log für alle Quellen |
| `net.cpp`, `web_ui.h` | WLAN, Access Point, OTA, Weboberfläche |

Befehle aus allen Quellen landen in einer Warteschlange und werden nur in `loop()`
verarbeitet. So ändert nie ein zweiter Task gleichzeitig die Lichtshow.

## Bekannte Grenzen

- `readI2C(0x60, 0)` (Status lesen) funktioniert vielleicht nicht zuverlässig: Der C3
  hält bei Lesezugriffen den Takt fest (Clock Stretching), und der I²C des Raspberry Pi
  verarbeitet das fehlerhaft. Schreibbefehle sind nicht betroffen.
- Die LED-Ausgabe von FastLED 3.10.10 lieferte auf dem C3 kein Signal, das die LEDs
  lesen konnten. Die Ausgabe läuft deshalb über `rmtWrite` des Arduino-Cores
  ([src/ledout.cpp](src/ledout.cpp)); FastLED wird nur noch für Farben und Rechnen
  benutzt.
- Die Positionen der LEDs auf dem Spielfeld und die Laufrichtung des linken Rings
  (`RING_L_REVERSE`) sind geschätzt.
- Ob die Ausgabe bei aktivem WLAN flackert, ist noch nicht auf der Hardware getestet.
- Die Antenne der C3-SuperMini-Boards ist schlecht abgestimmt: Bei voller Sendeleistung
  gingen im Test die meisten Pakete verloren, der Webserver war nicht erreichbar. Die
  Firmware sendet deshalb nur mit 8,5 dBm (`WIFI_TX_POWER` in `src/config.h`). Ist das
  WLAN im Flipper zu schwach, die Stufe vorsichtig erhöhen (z. B. `WIFI_POWER_11dBm`);
  `?` im seriellen Monitor zeigt die Signalstärke (RSSI).
