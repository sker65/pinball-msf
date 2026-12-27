# Lichtshow für Mary Shelley's Frankenstein – Vorschlag

Steuerung der RGB-Kette (116 LEDs) über I²C aus TILT!Audio heraus. Jeder Sound der
Maschine kann beim Start (`serial.txt`) und beim Ende (`stopcmd.txt`) einen
Lua-Befehl schicken. Dieses Dokument legt fest:

1. was der bestehende Code schon kann,
2. ein I²C-Protokoll für den LED-Controller,
3. neue Szenen und Effekte,
4. welcher Sound welchen Befehl schickt (Tabelle).

Die Sound-IDs stammen aus `Mary Shelleys Frankenstein remix 1.0/config.raspisnd`
(ID → PinSound-Ordner). Alles, was aus Sound-Namen erschlossen ist, ist mit
**(Annahme)** markiert und sollte einmal im TILT!Audio-Log gegengeprüft werden
(dort steht jede gespielte ID).

---

## 1. Bestand

| Effekt | Segmente | Wirkung |
|---|---|---|
| `NormalPlay` | Spielfeld-GI | Palette Warmweiß → Blau → Rot, hält auf Warmweiß |
| `SpeakerFlash` | beide Lautsprecher-Ringe | zufällige Farbe, zufällige Dauer, dann dunkel |
| `Flash` (Kreatur) | Figur 78–79 | 50 ms grün, zufällig ca. alle 3 s |
| `Attract` (aus) | alle | Paletten-Lauflicht (Regenbogen, Streifen, Lila/Grün …) |
| `MultiBallPlay` (aus) | alle | Weiß/Schwarz-Streifen laufend |
| `Flash` Slings (aus) | 103–104, 107–108 | weiß 500 ms per Schalter |

Brauchbar als Grundlage: das Zwei-Ebenen-Rendering im `LedDriver` (Hintergrund,
dann Overlay). Es gibt noch **keinen I²C-Code**, und der Sketch kompiliert in der
jetzigen Form nicht (Details im README).

### Segmente (Grundlage für alle Effekte)

| Nr | Kürzel | LEDs | Segment |
|---|---|---|---|
| 0 | `SPK_R` | 0–23 | Ring rechter Lautsprecher |
| 1 | `SPK_L` | 24–47 | Ring linker Lautsprecher |
| 2 | `TOP` | 48–77 | Top-Bar, links → rechts (Mitte ≈ 62/63, über der Figur) |
| 3 | `CREA` | 78–79 | Frankenstein-Figur |
| 4 | `GI_UP` | 80–91 | GI, linke Seite oben |
| 5 | `SCOOP_UP` | 92–93 | oberes Scoop |
| 6 | `GI_L` | 94–98 | GI, linke Seite unten |
| 7 | `SCOOP_LO` | 99–100 | unteres Scoop |
| 8 | `GI_LO1` | 101–102 | GI unten links |
| 9 | `SLING_L` | 103–104 | linke Schleuder |
| 10 | `GI_LO2` | 105–106 | GI Unterkante |
| 11 | `SLING_R` | 107–108 | rechte Schleuder |
| 12 | `GI_R` | 109–115 | GI, rechte Seite (aufwärts) |

Das Spielfeld-GI läuft als **U**: ab LED 80 die linke Seite hinunter, über die
Schleudern und die Unterkante, die rechte Seite wieder hinauf bis 115. Die Firmware
gibt jeder LED eine geschätzte Position (x/y) auf dem Spielfeld. Wellen und Wischer
laufen deshalb räumlich (oben → unten, rechts → links …), nicht entlang der Kette.
Die Werte stehen in `esp32c3/src/segments.cpp` und lassen sich mit der Szene TEST
prüfen.

---

## 2. I²C-Protokoll

**Adresse `0x60`** – das ist die Adresse, die in `tiltaudio-extensions` für
WS2812-Controller vorgesehen ist, und kollidiert nicht mit den belegten Adressen
(0x05, 0x34, 0x3C).

Was auf dem Bus ankommt (aus `lua_binding.c`):

| Lua | Bytes auf dem Bus |
|---|---|
| `sendI2C(0x60, reg, b)` | `reg, b` (2 Bytes) |
| `sendI2CW(0x60, reg, w)` | `reg, w & 0xFF, w >> 8` (3 Bytes, Low-Byte zuerst) |
| `readI2C(0x60, reg)` | schreibt `reg`, liest 2 Bytes |

Der Controller muss daher Nachrichten mit 2 **und** 3 Bytes annehmen.

| Reg | Name | Aufruf | Bedeutung |
|---|---|---|---|
| `0x01` | SCENE | `sendI2C(0x60,0x01,szene)` | Hintergrundprogramm (Spielphase). Bleibt, bis eine andere Szene kommt. Dieselbe Szene noch einmal = keine Änderung. |
| `0x02` | FX | `sendI2C(0x60,0x02,fx)` | Einmal-Effekt über der Szene, endet von selbst. |
| `0x02` | FX mit Dauer | `sendI2CW(0x60,0x02,fx + 256*n)` | wie oben, Dauer n × 100 ms (n = 0: Standarddauer). Zum Feintuning ohne Neu-Flashen. |
| `0x03` | HOLD | `sendI2C(0x60,0x03,fx)` | Effekt läuft, bis RELEASE kommt. Zähler pro Effekt (zwei überlappende Sprachsamples → erst das zweite RELEASE beendet ihn). Sicherheits-Timeout 15 s. |
| `0x04` | RELEASE | `sendI2C(0x60,0x04,fx)` | beendet HOLD von `fx`; `fx = 0` beendet alle. |
| `0x05` | BRIGHTNESS | `sendI2C(0x60,0x05,0..255)` | Gesamthelligkeit |
| `0x06` | SEGCOLOR | `sendI2CW(0x60,0x06,seg + 256*hue)` | Segment statisch einfärben (Test/Einrichtung), Segment-Nr. 0–12 aus der Segmenttabelle, `seg + 0x80` = weiß statt Farbton, `seg = 0xFF` löscht. |
| `0x07` | BEAT | `sendI2C(0x60,0x07,bpm)` | optional: Ringe pulsieren im Takt (0 = aus). BPM nach Gehör einstellen. |
| `0x08` | COLORORDER | `sendI2CW(0x60,0x08,seg + 256*o)` | Farbreihenfolge eines Segments: o = 0 RGB, 1 RBG, 2 GRB, 3 GBR, 4 BRG, 5 BGR. Wird im Flash gespeichert. Normalerweise über den Assistenten der Weboberfläche. |
| `0x09` | TESTCOLOR | `sendI2C(0x60,0x09,n)` | alles fest einfärben: 0 aus, 1 rot, 2 grün, 3 blau, 4 weiß. Endet mit der nächsten Szene. |
| `0x0A` | SHAKE | `sendI2C(0x60,0x0A,n)` | Shaker n × 100 ms (max. 5 s), `n = 0` stoppt sofort. Mit `sendI2CW(0x60,0x0A,n + 256*stärke)` eigene Stärke. |
| `0x0B` | SHAKE_PATTERN | `sendI2C(0x60,0x0B,m)` | Shaker-Muster m (Tabelle in 3.3), `sendI2CW` + 256*stärke für eigene Stärke |
| `0x0C` | SHAKER_STRENGTH | `sendI2C(0x60,0x0C,s)` | Standardstärke 0–255, wird gespeichert |
| `0x0D` | SHAKER_KICK | `sendI2CW(0x60,0x0D,ms/10 + 256*s)` | Anlaufstoß: Dauer in 10 ms (0 = aus) und Stärke, wird gespeichert |
| `0x0E` | LEADPIXEL | `sendI2C(0x60,0x0E,1)` | Vorschalt-LED (Dioden-Trick) vor der Kette: `1` = vorhanden, blinkt rot im Sekundentakt, alle LEDs rücken um eins nach hinten; `0` = keine. Wird gespeichert. |
| `0x0F` | OTA | `sendI2C(0x60,0x0F,1)` | WLAN und OTA-Update für 10 min einschalten (`0` = sofort aus). Ohne Wirkung, solange `WIFI_ALWAYS_ON` gesetzt ist. |
| `0x10` | PINTEST | `sendI2C(0x60,0x10,1)` | Fehlersuche: GPIO10 wechselt jede Sekunde zwischen 3,3 V und 0 V, LEDs werden nicht angesteuert. `0` (oder nach 2 min) startet den C3 neu. Normalerweise über die Weboberfläche. |
| `0x00` | STATUS | `readI2C(0x60,0x00)` | liefert Low = aktuelle Szene, High = Firmware-Version. Für den Test-Tab. |

Rangfolge beim Zeichnen: **Szene → HOLD-Effekte → FX**. Jeder Effekt belegt nur
seine Segmente; alles andere zeigt weiter die Szene. Nach Ende eines Effekts
übernimmt die Szene die LEDs beim nächsten Frame wieder (kein „Schwarz-Loch“ wie
beim heutigen `Flash`).

Beim Einschalten startet der Controller in `ATTRACT`.

---

## 3. Szenen und Effekte

Farbwelt aus dem Spielfeld: Blitze in Weiß/Eisblau, Feuer in Orange/Gelb unten,
Kreatur grün, Gold für Punkte. Die Figur oben in der Mitte ist der Blickfang: fast
jeder große Effekt beginnt oder endet an `CREA` und der Top-Bar-Mitte darüber.

### 3.1 Szenen (Reg `0x01`)

| Nr | Name | Wann | Bild |
|---|---|---|---|
| `0x00` | OFF | – | alles aus |
| `0x01` | ATTRACT | niemand spielt | Wechselt alle 20 s (weich überblendet) zwischen fünf Programmen: **Labor bei Nacht** (GI dunkelblau/violett atmend, Blitze auf der Top-Bar, Kometen in den Ringen, Kreatur glimmt grün) – **Laborfarben fließen von oben nach unten** – **warmweiße Hell-Wellen von rechts nach links** – **Regenbogen steigt von unten nach oben** – **Glut läuft von links nach rechts**. Alle 15–25 s ein Gewitter (FX LIGHTNING). |
| `0x02` | NORMAL | Hauptspiel, Filmmusik | **Bestand**: `NormalPlay` auf GI, `SpeakerFlash` auf Ringen, zufälliges Grün an der Kreatur. Top-Bar neu: Warmweiß mit langsam wanderndem blauem Glanz. Alle 20–40 s zieht eine Hell/Dunkel-Welle in zufälliger Richtung durch (FX DIM_WAVE). |
| `0x03` | NORMAL_ROCK | Hauptspiel, Edgar-Winter-Soundtrack | wie NORMAL, aber Ringe pulsieren kräftiger und schneller (Rock), Top-Bar mit Rot statt Blau. |
| `0x04` | SHOOTER | Ball in der Abschussbahn | GI Warmweiß 60 %. Top-Bar „lädt sich auf“: füllt sich in ca. 3 s von außen zur Mitte, pulsiert dann. Kreatur langsam heller. |
| `0x05` | INTRO | Spielstart (Intro-Musik) | „Strom an im Labor“: alles dunkel, dann schaltet das GI segmentweise von unten nach oben ein (je 300 ms, mit Flackern wie alte Röhren), Kreatur zuletzt mit Blitz, danach Warmweiß. |
| `0x06` | END_OF_BALL | Bonuszählung | GI auf 30 % Warmweiß, Ringe aus, Top-Bar zählt mit einem goldenen Lauflicht. |
| `0x07` | GAME_OVER | Game-Over-Musik | alles blendet über ca. 15 s nach Dunkelrot und aus; die Kreatur bleibt als Letztes (grün) an. |
| `0x08` | GENEVA_MB | Geneva-Multiball | Gold/Blau: Top-Bar schnelles Lauflicht, GI laufende Streifen (bestehender `MultiBallPlay` in Gold statt Weiß), Ringe drehen gegenläufig. |
| `0x09` | CREATURE_MB | Creature-Multiball | Grün/Violett im Wechsel, Kreatur voll grün pulsierend, grüne Kometen in den Ringen, gelegentliche Blitze. |
| `0x0A` | SAVE_JUSTINE | Modus „Save Justine“ (ruhig) | Rosé/Bernstein, langsames Atmen, Top-Bar Kerzenflackern. |
| `0x0B` | STONING | Modus Stoning / Lynch Mob | „Fackeln“: Feuer-Effekt (Fire2012) auf GI und Top-Bar, Ringe orange flackernd. |
| `0x0C` | GRAVEYARD | Modus Graveyard | Mondlicht: GI dunkles Cyan mit Nebel (Noise), Top-Bar einzelne Geister-Funken, Ringe Türkis atmend. |
| `0x0D` | MILLIONS | Modus Frankenstein Millions | Goldglitzer überall, Ringe gold rotierend. |
| `0x0E` | HIGH_VOLTAGE | Modus High Voltage | Strom: Top-Bar knistert weiß/blau, GI flackert in Bögen, Ringe zufällige weiße Funken, Kreatur blau. |
| `0x0F` | CREATURE | Modus Creature Feature | giftgrün, Pulse wandern von unten nach oben zur Figur, die Figur leuchtet hell. |
| `0x10` | FROZEN | Modus North Pole / Frozen | Eis: Weiß/Cyan, langsames Schimmern. |
| `0x11` | LIVE | Modus „Live“ (großes Finale) | Regenbogen in voller Helligkeit, Blitze, Kreatur Herzschlag. |
| `0x12` | TEST | Sound-Test im Service-Menü | geht die Segmente einzeln weiß durch (je 1 s), erste LED rot, hilft beim Einbau. |
| `0x13` | COLORTEST | Einrichtung | alles Rot, Grün, Blau, Weiß im Wechsel (je 2 s). Zeigt ein Segment falsche Farben, stimmt seine Farbreihenfolge nicht. |

### 3.2 Effekte (Reg `0x02` FX, `0x03` HOLD)

| Nr | Name | Segmente | Wirkung, Standarddauer |
|---|---|---|---|
| `0x01` | LIGHTNING | alle | Doppelblitz weiß-blau mit Nachflackern, 500 ms |
| `0x02` | LIGHTNING_TOP | TOP, CREA | kurzer Blitz oben, 300 ms |
| `0x03` | SPARK | CREA, TOP-Mitte | Funkenknistern um die Figur, 600 ms |
| `0x04` | SHOCK | GI, Ringe | GI flackert blau, Ringe knistern, 800 ms |
| `0x05` | EXPLOSION | alle | Orange/weißer Blitz aus der Mitte, klingt aus, 900 ms |
| `0x06` | SHOCKWAVE | alle | Welle von der Figur nach außen; Ringe von innen nach außen, 1,2 s |
| `0x07` | JACKPOT | alle | Gold-Strobe, Ringe drehen gold, 1,5 s |
| `0x08` | SUPER_JACKPOT | alle | Regenbogen-Strobe, 3 s |
| `0x09` | ROAR | CREA, TOP, GI | Figur rot, roter Puls von der Top-Bar-Mitte, GI kurz rot gedimmt, 1 s |
| `0x0A` | HEARTBEAT | CREA, Ringe | 3 rote Doppelschläge, 2 s |
| `0x0B` | ALIVE | alle | Blitz → Figur gleißend grün → Herzschlag in den Ringen, 2,5 s |
| `0x0C` | WHOOSH_LR | TOP | Komet links → rechts, 400 ms |
| `0x0D` | WHOOSH_RL | TOP | Komet rechts → links, 400 ms |
| `0x0E` | RISE | GI, TOP | Farbwischer von unten nach oben, 600 ms |
| `0x0F` | FALL | GI, TOP | Farbwischer von oben nach unten, 600 ms |
| `0x10` | SPINNER | TOP | 3 Funken an zufälliger Stelle, 150 ms (verträgt schnelle Wiederholung) |
| `0x11` | SHOT | TOP-Mitte | weißer Blitz, 80 ms |
| `0x12` | CHORD | Ringe | kurzer weißer Puls, 300 ms |
| `0x13` | WIN | alle | goldener Wischer, 1,2 s |
| `0x14` | MODE_START | alle | weißer Wischer über alles, danach die Szene, 1 s |
| `0x15` | LIT | Ringe | Komet einmal rundum, 600 ms |
| `0x16` | BALL_SAVE | GI_LO, Slings, Ringe | grün-weißer Puls von unten, 1 s |
| `0x17` | DRAIN | alle | fadet auf Rot und zurück, 1,5 s |
| `0x18` | EXTRA_BALL | Ringe, TOP | Ringe füllen sich im Uhrzeigersinn grün, dann Blitz, 3 s |
| `0x19` | REPLAY | Ringe, TOP | weiß/gold Strobe, 4 s |
| `0x1A` | MATCH | Ringe | links/rechts im Wechsel, 4 s |
| `0x1B` | MB_START | alle | 3 Blitze mit steigender Helligkeit, dann Ausblenden in die Szene, 3 s |
| `0x1C` | TILT | alle | 3× rot, danach dunkel, bis eine neue Szene kommt |
| `0x1D` | RAIN | GI | blaue Tropfen fallen nach unten (gut als HOLD), 3 s |
| `0x1E` | STREAM | GI | blauer Fluss entlang des GI, 2 s |
| `0x1F` | CHOPPER | TOP, Ringe | rhythmischer Strobe ~12 Hz, Ringe drehen schnell, 1,5 s |
| `0x20` | DOOR | TOP | schließt sich von außen zur Mitte und wird dunkel, 800 ms |
| `0x21` | EJECT | SCOOP_UP, GI_UP | Puls am oberen Scoop, 400 ms |
| `0x22` | STONE_HIT | zufälliges GI-Segment | orange Treffer, 250 ms |
| `0x23` | INLANE | Slings, GI_LO | weißer Puls, 200 ms |
| `0x24` | FROST | alle | eisweiß-cyan Schimmer, 1,5 s |
| `0x25` | MYSTERY | alle | zufällige Farben, 1,5 s |
| `0x26` | SEGA | Ringe | Sega-Blau, 1 s |
| `0x27` | WAVE_DOWN | alle | Farbwelle von oben nach unten, Farbe zufällig, 1,8 s |
| `0x28` | WAVE_UP | alle | Farbwelle von unten nach oben, 1,8 s |
| `0x29` | WAVE_RL | alle | Farbwelle von rechts nach links, 1,8 s |
| `0x2A` | WAVE_LR | alle | Farbwelle von links nach rechts, 1,8 s |
| `0x2B` | DIM_WAVE | alles außer CREA | dunkles Band zieht in zufälliger Richtung über die Szene, 2,5 s (läuft in NORMAL, NORMAL_ROCK und SHOOTER von selbst) |
| `0x30` | CREATURE_TALK | CREA, TOP-Mitte | **HOLD**: Figur flackert grün „sprechend“, solange die Kreatur redet |
| `0x31` | VOICE_GLOW | Ringe | **HOLD**: Ringe leuchten warmweiß mit sprachartigem Flackern, solange eine Stimme läuft |
| `0x32` | SPK_R | SPK_R | **HOLD**: rechter Ring weiß (Lautsprechertest) |
| `0x33` | SPK_L | SPK_L | **HOLD**: linker Ring weiß |
| `0x34` | SPK_BOTH | Ringe | **HOLD**: beide Ringe weiß |

`SLING_L`/`SLING_R` und die Scoops bekommen keine eigenen Sounds; Effekte über
Schalter (`SwitchScanner`) sind später möglich, gehören aber nicht zum I²C-Teil.

### 3.3 Shaker (Reg `0x0A`/`0x0B`)

Der Shaker ist ein 12-V-Motor mit Unwucht, angesteuert über einen PWM-Motortreiber
(ein Pin, Drehrichtung egal). Er läuft immer mit konstanter Stärke, die
Standardstärke wird einmal in der Weboberfläche eingestellt („dreht gerade gut“).
Ein kurzer Anlaufstoß (Standard 80 ms) hilft dem Motor beim Losdrehen.

| Nr | Muster | Ablauf (ms an/aus) |
|---|---|---|
| 1 | TAP | 150 |
| 2 | SHORT | 300 |
| 3 | DOUBLE | 200 / 150 / 200 |
| 4 | LONG | 800 |
| 5 | RUMBLE | 4 × 150 mit 100 Pause |
| 6 | HEARTBEAT | 120 / 150 / 120, 500 Pause, 120 / 150 / 120 |
| 7 | QUAKE | 2000 |

Ein Muster ersetzt ein laufendes. Ein Rüttler so lang wie ein Sound geht mit
Start `sendI2C(0x60,0x0A,30)` (max. 3 s) und Stop `sendI2C(0x60,0x0A,0)`.

---

## 4. Befehle pro Sound

### Wo die Befehle hinkommen

Dieses Set ist im **PinSound-Format**: jeder Sound ist ein Ordner, z. B.
`voice/2404538148-its_alive/`. Die Zahl im Ordnernamen ist ein Hash, nicht die
Sound-ID – die Zuordnung steht in `config.raspisnd`. In den Tabellen steht deshalb
beides.

- Startbefehl → Datei `serial.txt` im Sound-Ordner (erste Zeile)
- Stopbefehl → Datei `stopcmd.txt` im Sound-Ordner
- oder im Web-UI: *Sounds* → Sound → *Details* → *SerialCmd* / *StopCmd*
- mehrere Befehle mit `;` trennen

Für dauerhaften Betrieb braucht TILT!Audio die Lizenz-Option **LUA** (sonst nach
10 Minuten Erinnerungsansage).

### Regeln

- **Musik setzt nur die Szene** (Startbefehl), nie einen Stopbefehl. Grund: beim
  Wechsel von Musik A nach B läuft der Stopbefehl von A asynchron und kann *nach*
  dem Startbefehl von B ankommen (`MUSIC_FINISHED` in `sdl_sound.c`). Die Szene
  bleibt also einfach, bis die nächste Musik eine andere setzt.
- **Jingles** unterbrechen die Musik nur; die Szene läuft darunter weiter, der
  Jingle bekommt einen FX.
- **Singles** beenden die Musik → Start- *und* Stopbefehl.
- **Stimmen** benutzen HOLD/RELEASE, damit das Licht genau so lange spricht wie die
  Stimme.

### 4.1 Musik (Spielphase)

| ID | Ordner | Sound | Phase | Start (`serial.txt`) |
|---|---|---|---|---|
| `0x0006` | music/2974122017 | intro_theme | Spielstart | `sendI2C(0x60,0x01,0x05)` |
| `0x0003` | music/1406633893 | edgar_winter_s_frankenstein_shooter_lane | Abschussbahn, Soundtrack-Wahl | `sendI2C(0x60,0x01,0x04)` |
| `0x0004` | music/3499283921 | original_film_score_shooter_lane | Abschussbahn | `sendI2C(0x60,0x01,0x04)` |
| `0x000A` | music/2246441421 | original_film_score_shooter_lane | Abschussbahn (Datei heißt „end of ball“ – Annahme) | `sendI2C(0x60,0x01,0x04)` |
| `0x0001` | music/4108345697 | edgar_winter_s_frankenstein_main_play | Normalspiel, Rock | `sendI2C(0x60,0x01,0x03)` |
| `0x0007` | music/4222724690 | edgar_winter_s_frankenstein | Normalspiel, Rock | `sendI2C(0x60,0x01,0x03)` |
| `0x0002` | music/3663359492 | original_film_score_main_play | Normalspiel | `sendI2C(0x60,0x01,0x02)` |
| `0x000E`, `0x0031`, `0x0033`, `0x0035`, `0x0037`, `0x0039`, `0x003B`, `0x003D`, `0x003F` | music/2634857458 | original_film_score_main_play | zurück ins Normalspiel nach einem Modus (Annahme) | `sendI2C(0x60,0x01,0x02)` |
| `0x0009` | music/3792059017 | geneva_multiball | Geneva-Multiball | `sendI2C(0x60,0x01,0x08)` |
| `0x003C` | music/0794736585 | creature_multiball | Creature-Multiball | `sendI2C(0x60,0x01,0x09)` |
| `0x0030` | music/0763158993 | save_justine | Modus | `sendI2C(0x60,0x01,0x0A)` |
| `0x0032` | music/2213056358 | stoning | Modus | `sendI2C(0x60,0x01,0x0B)` |
| `0x00F8` | music/2019294326 | stoning | Modus | `sendI2C(0x60,0x01,0x0B)` |
| `0x0034` | music/1840084956 | graveyard | Modus | `sendI2C(0x60,0x01,0x0C)` |
| `0x00FA` | music/1548689729 | graveyard | Modus | `sendI2C(0x60,0x01,0x0C)` |
| `0x0036` | music/2842618667 | millions | Modus | `sendI2C(0x60,0x01,0x0D)` |
| `0x00FB` | music/2483192036 | frankenstein_millions | Modus | `sendI2C(0x60,0x01,0x0D)` |
| `0x0038` | music/0357209344 | high_voltage | Modus | `sendI2C(0x60,0x01,0x0E)` |
| `0x00FC` | music/2482691910 | high_voltage | Modus | `sendI2C(0x60,0x01,0x0E)` |
| `0x0005` | music/1267467626 | creature | Modus | `sendI2C(0x60,0x01,0x0F)` |
| `0x0008` | music/0587619254 | creature | Modus | `sendI2C(0x60,0x01,0x0F)` |
| `0x003A` | music/1730518542 | creature | Modus | `sendI2C(0x60,0x01,0x0F)` |
| `0x00FD` | music/2222878123 | creature_feature | Modus | `sendI2C(0x60,0x01,0x0F)` |
| `0x00F9` | music/3069039375 | frozen | Modus North Pole | `sendI2C(0x60,0x01,0x10)` |
| `0x003E` | music/0816325814 | live | Finale (Annahme) | `sendI2C(0x60,0x01,0x11)` |
| `0x00F7` | music/1518936806 | violin_theme | Modus (Annahme; die Datei ist die Creature-Multiball-Musik – falls es zu ruhig wirkt, `0x09` nehmen) | `sendI2C(0x60,0x01,0x0A)` |

Hinweis: Die IDs `0x0030`–`0x003F` sind abwechselnd Modus (gerade) und
„zurück zur Hauptmusik“ (ungerade). Der Ordner `2634857458` liegt zusätzlich unter
`single/` (Datei `bonusmusic.ogg`), siehe 4.2.

### 4.2 Singles (beenden die Musik)

| ID | Ordner | Sound | Start (`serial.txt`) | Stop (`stopcmd.txt`) |
|---|---|---|---|---|
| `0x0010` | single/0974842342 **und** sfx/0974842342 | game over music / end of game | `sendI2C(0x60,0x01,0x07)` | `sendI2C(0x60,0x01,0x01)` |
| `0x000E` u. a. | single/2634857458 | original_film_score_main_play (Datei `bonusmusic.ogg`) | `sendI2C(0x60,0x01,0x06)` | – (nächste Musik setzt die Szene) |

Game Over → nach Ende der Musik automatisch ATTRACT.

### 4.3 Jingles (Musik pausiert und läuft danach weiter)

| ID | Ordner | Sound | Start (`serial.txt`) | Stop |
|---|---|---|---|---|
| `0x0051` | jingle/0496829822 | dont_worry_sir (Ball gerettet) | `sendI2C(0x60,0x02,0x16)` | – |
| `0x0071` | jingle/0584864131 **und** voice/0584864131 | extra ball music | `sendI2C(0x60,0x02,0x18)` | – |
| `0x0072` | jingle/2366173604 | match_credit | `sendI2C(0x60,0x02,0x1A)` | – |
| `0x0074` | jingle/1519368377 | special | `sendI2C(0x60,0x02,0x19)` | – |
| `0x0076` | jingle/3519673530 **und** voice/3519673530 | multiball | `sendI2C(0x60,0x02,0x1B);sendI2C(0x60,0x0B,0x07)` | – |
| `0x0078` | jingle/0431690239 | replay | `sendI2C(0x60,0x02,0x19)` | – |

### 4.4 Effekte (sfx)

| ID | Ordner | Sound | Start (`serial.txt`) | Stop (`stopcmd.txt`) |
|---|---|---|---|---|
| `0x0040` | sfx/0927875752 | wooosh | `sendI2C(0x60,0x02,0x0C)` | – |
| `0x0042` | sfx/0779646569 | spinner | `sendI2C(0x60,0x02,0x10)` | – |
| `0x0043` | sfx/4269966672 (3 Ordner: fx, lightning 3, lightning again) | Blitz | `sendI2C(0x60,0x02,0x01)` | – |
| `0x0044` | sfx/1493843963 | swosh | `sendI2C(0x60,0x02,0x0D)` | – |
| `0x0045` | sfx/1062969493 | electric | `sendI2C(0x60,0x02,0x02)` | – |
| `0x0047` | sfx/4129264516 | electric | `sendI2C(0x60,0x02,0x03)` | – |
| `0x0048` | sfx/2709053123 | electric_shock | `sendI2C(0x60,0x02,0x04);sendI2C(0x60,0x0B,0x03)` | – |
| `0x0049` | sfx/0540872981 | door_closing | `sendI2C(0x60,0x02,0x20);sendI2C(0x60,0x0B,0x01)` | – |
| `0x004A` | sfx/0130117204 | thunder | `sendI2C(0x60,0x02,0x01);sendI2C(0x60,0x0B,0x05)` | – |
| `0x004C` | sfx/3386977159 | bell | `sendI2C(0x60,0x02,0x12)` | – |
| `0x004D` | sfx/3601199329 (more thunder, thunder again) | Donner | `sendI2C(0x60,0x02,0x01);sendI2C(0x60,0x0B,0x05)` | – |
| `0x004E` | sfx/4258391323 | stoning hits | `sendI2C(0x60,0x02,0x22);sendI2C(0x60,0x0B,0x01)` | – |
| `0x0052` | sfx/1094009832 | loosing | `sendI2C(0x60,0x02,0x0F)` | – |
| `0x0055` | sfx/0869469979 | chord_1 | `sendI2C(0x60,0x02,0x12)` | – |
| `0x0056` | sfx/2847772804 | spring | `sendI2C(0x60,0x02,0x0E)` | – |
| `0x0057` | sfx/0433289639 (flipper lane, unknown) | Inlane | `sendI2C(0x60,0x02,0x23)` | – |
| `0x0058` | sfx/0206727759 | ring_up | `sendI2C(0x60,0x02,0x0E)` | – |
| `0x0059` | sfx/2792920809 | explosion | `sendI2C(0x60,0x02,0x05);sendI2C(0x60,0x0B,0x02)` | – |
| `0x005A` | sfx/3218367496 | rejected_orbit | `sendI2C(0x60,0x02,0x0D)` | – |
| `0x005B` | sfx/2994335692 | synth_short | `sendI2C(0x60,0x02,0x12)` | – |
| `0x005F` | sfx/0826877068 | sound_test | `sendI2C(0x60,0x01,0x12)` | `sendI2C(0x60,0x01,0x01)` |
| `0x0060` | sfx/3318976927 | tilt | `sendI2C(0x60,0x02,0x1C)` | – |
| `0x0061` | sfx/4136902855 | tilt | `sendI2C(0x60,0x02,0x1C)` | – |
| `0x0065` | sfx/0952588645 | chord_up | `sendI2C(0x60,0x02,0x0E)` | – |
| `0x006A` | sfx/2538499873 | rain | `sendI2C(0x60,0x03,0x1D)` | `sendI2C(0x60,0x04,0x1D)` |
| `0x006B` | sfx/3814871264 | eject | `sendI2C(0x60,0x02,0x21);sendI2C(0x60,0x0B,0x01)` | – |
| `0x006D` | sfx/0070112572 | chopter | `sendI2C(0x60,0x02,0x1F);sendI2C(0x60,0x0B,0x05)` | – |
| `0x006E` | sfx/3527128849 | stairs_up | `sendI2C(0x60,0x02,0x0E)` | – |
| `0x006F` | sfx/2488676359 | loud_explosion | `sendI2C(0x60,0x02,0x05);sendI2C(0x60,0x0B,0x04)` | – |
| `0x0075` | sfx/2776373344 | down_and_up | `sendI2C(0x60,0x02,0x0F)` | `sendI2C(0x60,0x02,0x0E)` |
| `0x0077` | sfx/3034025522 | chord_winning | `sendI2C(0x60,0x02,0x13)` | – |
| `0x007A` | sfx/1545771977 | echo_loud_explosion | `sendI2C(0x60,0x02,0x06);sendI2C(0x60,0x0B,0x05)` | – |
| `0x007B` | sfx/1361872752 | explosion | `sendI2C(0x60,0x02,0x05);sendI2C(0x60,0x0B,0x02)` | – |
| `0x007C` | sfx/2695435598 | explosion_2 | `sendI2C(0x60,0x02,0x05);sendI2C(0x60,0x0B,0x02)` | – |
| `0x007D` | sfx/4247154371 | explosion_3 | `sendI2C(0x60,0x02,0x05);sendI2C(0x60,0x0B,0x02)` | – |
| `0x007E` | sfx/0190307913 | shot | `sendI2C(0x60,0x02,0x11)` | – |
| `0x0093` | sfx/3044456105 **und** voice/3044456105 | roar franky | `sendI2C(0x60,0x02,0x09);sendI2C(0x60,0x0A,30)` | `sendI2C(0x60,0x0A,0)` |
| `0x0094` | sfx/1093482395 | stream | `sendI2C(0x60,0x02,0x1E)` | – |
| `0x00B6` | sfx/0917641359 | say_my_name (Kreatur) | `sendI2C(0x60,0x03,0x30)` | `sendI2C(0x60,0x04,0x30)` |
| `0x00CE` | sfx/0852817464 | mode change | `sendI2C(0x60,0x02,0x14)` | – |
| `0x00F1` | sfx/2528824091 | right_speaker_test_tone | `sendI2C(0x60,0x03,0x32)` | `sendI2C(0x60,0x04,0x32)` |
| `0x00F2` | sfx/2213585752 | left_speaker_test_tone | `sendI2C(0x60,0x03,0x33)` | `sendI2C(0x60,0x04,0x33)` |
| `0x00F3` | sfx/3915013874 | both_speakers_test_tone | `sendI2C(0x60,0x03,0x34)` | `sendI2C(0x60,0x04,0x34)` |

`down_and_up` nutzt Start und Stop: beim Start fällt das Licht, am Ende steigt es.

### 4.5 Stimmen (voice)

Wer spricht, ist aus dem Namen erschlossen **(Annahme)**: Sätze der Kreatur →
`CREATURE_TALK` (die Figur „spricht“), alle anderen Stimmen → `VOICE_GLOW`
(die Lautsprecher-Ringe leuchten mit der Stimme). Ansagen, zu denen ein passender
Effekt existiert, bekommen einen FX statt HOLD.

| ID | Ordner | Sound | Start (`serial.txt`) | Stop (`stopcmd.txt`) |
|---|---|---|---|---|
| `0x0041` | voice/0574192814 | sega | `sendI2C(0x60,0x02,0x26)` | – |
| `0x00CA` | voice/4182032848 | sega | `sendI2C(0x60,0x02,0x26)` | – |
| `0x0046` | voice/1467167966 | shout | `sendI2C(0x60,0x02,0x09);sendI2C(0x60,0x0B,0x02)` | – |
| `0x004B` | voice/1031247349 | mode final score | `sendI2C(0x60,0x02,0x13)` | – |
| `0x005C` | voice/0187747334 | live_live_live | `sendI2C(0x60,0x02,0x0A);sendI2C(0x60,0x0B,0x06)` | – |
| `0x0088` | voice/1379099204 | live_live_live | `sendI2C(0x60,0x02,0x0A);sendI2C(0x60,0x0B,0x06)` | – |
| `0x009A` | voice/1464736242 | alive | `sendI2C(0x60,0x02,0x0A);sendI2C(0x60,0x0B,0x06)` | – |
| `0x0086` | voice/2404538148 | its_alive | `sendI2C(0x60,0x02,0x0B);sendI2C(0x60,0x0B,0x06)` | – |
| `0x005E` | voice/3672734450 | north pole voice | `sendI2C(0x60,0x02,0x24)` | – |
| `0x00A4` | voice/2949800818 | frozen | `sendI2C(0x60,0x02,0x24)` | – |
| `0x0063` | voice/2075947761 | drained_ball | `sendI2C(0x60,0x02,0x17)` | – |
| `0x0099` | voice/4006311132 | ballsaver | `sendI2C(0x60,0x02,0x16)` | – |
| `0x00AD` | voice/0295814080 | live_again | `sendI2C(0x60,0x02,0x16)` | – |
| `0x0070` | voice/1410767636 | jackpot | `sendI2C(0x60,0x02,0x07);sendI2C(0x60,0x0B,0x03)` | – |
| `0x00AB` | voice/2540949157 | jackpot | `sendI2C(0x60,0x02,0x07);sendI2C(0x60,0x0B,0x03)` | – |
| `0x00C4` | voice/3665695688 | jackpot_lip | `sendI2C(0x60,0x02,0x07);sendI2C(0x60,0x0B,0x03)` | – |
| `0x0079` | voice/3461194205 | super_super_super_jackpot | `sendI2C(0x60,0x02,0x08);sendI2C(0x60,0x0B,0x04)` | – |
| `0x00B8` | voice/1352780954 | super_super_super | `sendI2C(0x60,0x02,0x08);sendI2C(0x60,0x0B,0x04)` | – |
| `0x00AE` | voice/0928914255 | millions | `sendI2C(0x60,0x02,0x13)` | – |
| `0x00C7` | voice/2747972289 | millions | `sendI2C(0x60,0x02,0x13)` | – |
| `0x0081` | voice/2442572641 | electricity_is_the_key | `sendI2C(0x60,0x02,0x02)` | – |
| `0x00AA` | voice/3640879788 | its_overloading | `sendI2C(0x60,0x02,0x04);sendI2C(0x60,0x0B,0x05)` | – |
| `0x00AF` | voice/1646415719 | we_need_more_power | `sendI2C(0x60,0x02,0x0E)` | – |
| `0x00A1` | voice/2589418735 | creature | `sendI2C(0x60,0x02,0x09)` | – |
| `0x00A5` | voice/0892407091 | graveyard | `sendI2C(0x60,0x02,0x14)` | – |
| `0x00C3` | voice/3591238151 | graveyard | `sendI2C(0x60,0x02,0x14)` | – |
| `0x00A9` | voice/2080725408 | it_s_a_lynch_mob_ | `sendI2C(0x60,0x02,0x14)` | – |
| `0x00B5` | voice/2098066692 | save_justine_ | `sendI2C(0x60,0x02,0x14)` | – |
| `0x00C1` | voice/0170600754 | extra_ball_is_lit | `sendI2C(0x60,0x02,0x15)` | – |
| `0x00C2` | voice/3495604163 | geneva_ | `sendI2C(0x60,0x02,0x15)` | – |
| `0x00C6` | voice/3745957501 | lock_is_lit | `sendI2C(0x60,0x02,0x15)` | – |
| `0x00C8` | voice/0237798750 | mystery | `sendI2C(0x60,0x02,0x25)` | – |
| `0x0080` | voice/3443600532 | all that I once loved | `sendI2C(0x60,0x03,0x30)` | `sendI2C(0x60,0x04,0x30)` |
| `0x0085` | voice/1122063670 | who are you | `sendI2C(0x60,0x03,0x30)` | `sendI2C(0x60,0x04,0x30)` |
| `0x0092` | voice/0594307661 | i_keep_my_promises | `sendI2C(0x60,0x03,0x30)` | `sendI2C(0x60,0x04,0x30)` |
| `0x0097` | voice/0628364078 | victor_ | `sendI2C(0x60,0x03,0x30)` | `sendI2C(0x60,0x04,0x30)` |
| `0x00BC` | voice/0438743580 | come_to_me | `sendI2C(0x60,0x03,0x30)` | `sendI2C(0x60,0x04,0x30)` |
| `0x0082` | voice/2833339715 | elisabeth | `sendI2C(0x60,0x03,0x31)` | `sendI2C(0x60,0x04,0x31)` |
| `0x0084` | voice/0274930021 | lisabeth | `sendI2C(0x60,0x03,0x31)` | `sendI2C(0x60,0x04,0x31)` |
| `0x0091` | voice/4086552397 | frankenstein | `sendI2C(0x60,0x03,0x31)` | `sendI2C(0x60,0x04,0x31)` |
| `0x0096` | voice/1457704150 | have_we_your_permission_to_continue | `sendI2C(0x60,0x03,0x31)` | `sendI2C(0x60,0x04,0x31)` |
| `0x00A6` | voice/0103310130 | i_m_scared | `sendI2C(0x60,0x03,0x31)` | `sendI2C(0x60,0x04,0x31)` |
| `0x00A7` | voice/1320845258 | i_m_not_ready | `sendI2C(0x60,0x03,0x31)` | `sendI2C(0x60,0x04,0x31)` |
| `0x00B0` | voice/1223207691 | multiball | `sendI2C(0x60,0x03,0x31)` | `sendI2C(0x60,0x04,0x31)` |
| `0x00B7` | voice/2856810312 | standing | `sendI2C(0x60,0x03,0x31)` | `sendI2C(0x60,0x04,0x31)` |
| `0x00BE` | voice/2500001603 | dont_brothers | `sendI2C(0x60,0x03,0x31)` | `sendI2C(0x60,0x04,0x31)` |
| `0x008A` | voice/1267017845 | no | `sendI2C(0x60,0x03,0x31)` | `sendI2C(0x60,0x04,0x31)` |
| `0x008B` | voice/0165489265 | thats_it | `sendI2C(0x60,0x03,0x31)` | `sendI2C(0x60,0x04,0x31)` |
| `0x008C` | voice/0999104647 | that_s_the_combination_ | `sendI2C(0x60,0x03,0x31)` | `sendI2C(0x60,0x04,0x31)` |
| `0x008D` | voice/3303379935 | yes | `sendI2C(0x60,0x03,0x31)` | `sendI2C(0x60,0x04,0x31)` |
| `0x0050` | voice/0656621330 | ukjent (unbekannt) | – | – |
| `0x00BD` | voice/1910999683 | unknown | – | – |

`voice/0553383434-she's dead` hat keine ID in `config.raspisnd` und wird nie
gespielt.

`0x00B0` (Sprachansage „Multiball“) bekommt bewusst keinen MB_START, weil der
Jingle `0x0076` ihn schon auslöst.

---

## 5. Attract zuverlässig erkennen

Im Attract läuft keine Musik. Game Over schaltet per Stopbefehl auf ATTRACT
(siehe 4.2). Damit es auch nach dem Einschalten, nach einem Reset oder einem
abgebrochenen Spiel stimmt, prüft `init.lua` im Sound-Set-Ordner zusätzlich:
60 s ohne Musik → ATTRACT.

```lua
-- Mary Shelleys Frankenstein remix 1.0/init.lua
LED = 0x60
local silentSince = nil
local attractSent = false

function timer(now)
  if musicPlayingId == 0 then
    silentSince = silentSince or now
    if not attractSent and now - silentSince > 60000 then
      sendI2C(LED, 0x01, 0x01)   -- SCENE ATTRACT
      attractSent = true
    end
  else
    silentSince = nil
    attractSent = false
  end
end
```

Ob `musicPlayingId` während eines Jingles 0 ist, ist nicht geprüft. 60 s sind
länger als jeder Jingle (max. 5,3 s), deshalb ist das unkritisch.

---

## 6. Welcher Prozessor?

Die Kette braucht 116 × 3 = 348 Bytes RAM, das schafft jeder Controller. Wichtiger
sind zwei andere Punkte:

**Problem mit dem Arduino Pro Mini:** `FastLED.show()` sperrt auf dem AVR die
Interrupts, bei 116 LEDs ca. 3,5 ms pro Frame. Kommt währenddessen ein I²C-Byte,
hält der AVR die Clock-Leitung fest (Clock Stretching). Der Hardware-I²C des
Raspberry Pi verarbeitet Clock Stretching fehlerhaft, Bytes können verfälscht
werden. Das tritt sporadisch auf und ist schwer zu finden.

| | Arduino Pro Mini 5 V | RP2040-Zero | **ESP32-C3 SuperMini (gewählt)** |
|---|---|---|---|
| Flashen | FTDI-Adapter nötig | USB-C, UF2 per Drag & Drop | USB-C, zusätzlich OTA über WLAN |
| LED-Ausgabe | blockiert Interrupts | über PIO, blockiert nichts | über RMT, blockiert nichts |
| I²C-Slave | `Wire` | `Wire` (arduino-pico-Core) | `Wire` (ab Core 2.x) |
| Pegel | 5 V, Daten direkt an die LEDs | 3,3 V – passt direkt zum Pi-I²C; LED-Daten über Pegelwandler 74AHCT125 | wie RP2040 |
| Platz auf TILT!Audio | eigener Steckplatz | per Kabel an den I²C-Header | per Kabel an den I²C-Header |

**Entscheidung: ESP32-C3 SuperMini** (vorhanden, OTA-fähig).

**I²C:** Der Header auf TILT!Audio 3.10 heißt `I2C_3V3`, SDA/SCL gehen direkt
an GPIO2/3 des Pi, die Pull-ups (1,8 kΩ auf 3,3 V) sitzen auf dem Pi. Der C3 wird
direkt angeschlossen, ohne Pegelwandler und ohne eigene Pull-ups. Nicht
gleichzeitig einen 5-V-Pro-Mini auf dem Steckplatz betreiben: dessen interne
Pull-ups ziehen den Bus Richtung 5 V.

**LED-Daten: Pegelwandler nötig.** WS281x erwarten als High mindestens
0,7 × 5 V = 3,5 V; der C3 liefert 3,3 V. Das läuft auf dem Tisch oft trotzdem,
im Flipper (lange Leitung, Störungen von Spulen und Massedifferenzen) ist es
unzuverlässig.
- **74AHCT125** oder **SN74AHCT1G125** mit 5 V versorgt, direkt am Controller.
  Wichtig ist das **T** (TTL-Eingang, High ab 2,0 V); 74HC/74AHC ohne T erkennen
  3,3 V an 5 V nicht sicher.
- Ausgang über 330 Ω in die Datenleitung, gemeinsame Masse zwischen Netzteil,
  Kette und Controller.
- Keine BSS138-Module (bidirektional, Pull-up): die Flanken sind für 800 kHz zu
  langsam.
- Notlösung ohne IC: die erste LED über eine Diode mit ca. 4,3 V versorgen
  (Schwelle dann ≈ 3,0 V); sie verstärkt das Signal für den Rest der Kette.

**Pins am SuperMini:** GPIO2, 8 und 9 sind Strapping-Pins (8 = Board-LED,
9 = BOOT-Taste) und scheiden für Daten aus. Vorschlag: LED-Daten **GPIO10**,
I²C **SDA GPIO6 / SCL GPIO7** (`Wire.begin(0x60, 6, 7, 0)`, frei wählbar).

**WLAN und LED-Ausgabe:** Die LEDs werden über RMT ausgegeben; bei 116 LEDs muss
der RMT-Puffer per Interrupt nachgefüllt werden. Aktives WLAN kann das verzögern
und einzelne Frames verfälschen (Flackern). Deshalb WLAN nur für Updates
einschalten: nach dem Einschalten 2 Minuten lang, oder per I²C-Befehl
`sendI2C(0x60,0x0F,1)` (OTA an, mit Timeout). Falls es trotzdem flackert:
Ausgabe über SPI mit DMA (ESP-IDF-Komponente `led_strip`).

Die Kette braucht ihr eigenes 5-V-Netzteil; der 5-V-Ausgang des TILT!Audio-Boards
reicht dafür nicht. Der C3 selbst kann vom 5-V-Pin des Headers versorgt werden.

---

## 7. Nächste Schritte

1. ~~Prozessor festlegen~~ → ESP32-C3 SuperMini, 74AHCT125 für die Daten.
2. ~~Firmware~~ → [esp32c3/](../esp32c3/README.md), baut, auf Hardware noch nicht getestet.
3. Im TILT!Audio-Test-Tab die Szenen und Effekte einzeln auslösen
   (`sendI2C(0x60,0x01,0x12)` für den Segmenttest).
4. ~~`serial.txt`/`stopcmd.txt` in die Sound-Ordner schreiben~~ → erledigt für die
   WAV-Version mit `python3 tools/write_sound_commands.py "<Soundset-Ordner>"`. Das
   Skript liest die Tabellen aus Abschnitt 4; nach Änderungen einfach erneut laufen
   lassen (`--dry-run` zeigt vorher, was sich ändert).
5. Ein Spiel mit Log mitschneiden und die mit **(Annahme)** markierten Zuordnungen
   prüfen.
