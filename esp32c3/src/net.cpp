#include "net.h"
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>
#include "colorfix.h"
#include "commands.h"
#include "effects.h"
#include "i2c_link.h"
#include "pintest.h"
#include "scenes.h"
#include "shaker.h"
#include "web_ui.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#warning "include/secrets.h fehlt - es gelten die Werte aus secrets.h.example"
#include "secrets.h.example"
#endif

static LightShow* show;
static CRGB* leds;
static void (*present)();
static WebServer server(80);
static bool active = false, apMode = false, servicesUp = false;
static uint32_t connectStart = 0, offAt = 0;

static void startServices() {
  if (servicesUp) return;
  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() {
    shaker.stop();
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    present();
  });
  // Fortschritt auf der Top-Bar
  ArduinoOTA.onProgress([](unsigned int done, unsigned int total) {
    int n = total ? (uint32_t)done * TOP_LEDS / total : 0;
    for (int k = 0; k < TOP_LEDS; k++) leds[TOP_FIRST + k] = k < n ? CRGB(0, 60, 0) : CRGB::Black;
    present();
  });
  ArduinoOTA.onError([](ota_error_t e) { Serial.printf("OTA Fehler %u\n", e); });
  ArduinoOTA.begin();
  MDNS.addService("http", "tcp", 80);
  server.begin();
  servicesUp = true;
  Serial.printf("WLAN: %s  IP %s  http://%s.local  RSSI %d dBm\n", apMode ? "Access Point" : WiFi.SSID().c_str(),
                (apMode ? WiFi.softAPIP() : WiFi.localIP()).toString().c_str(), HOSTNAME,
                apMode ? 0 : (int)WiFi.RSSI());
}

static void wifiOn(uint32_t now) {
  if (active) return;
  active = true;
  apMode = false;
  servicesUp = false;
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  WiFi.setTxPower(WIFI_TX_POWER);
  connectStart = now;
}

static void wifiOff() {
  if (!active) return;
  server.stop();
  ArduinoOTA.end();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  active = servicesUp = false;
  Serial.println("WLAN aus");
}

// ---------------------------------------------------------------------------
// Web-API
// ---------------------------------------------------------------------------

static void handleCmd() {
  Cmd c;
  c.reg = server.arg("reg").toInt();
  c.val = server.arg("val").toInt() & 0xFF;
  c.len = 2;
  if (server.hasArg("hi")) {
    c.val |= (server.arg("hi").toInt() & 0xFF) << 8;
    c.len = 3;
  }
  c.src = SRC_WEB;
  server.send(cmdSubmit(c) ? 200 : 503, "text/plain", "ok");
}

static void handleRaw() {
  Cmd c;
  if (!cmdParse(server.arg("c").c_str(), SRC_WEB, c)) {
    server.send(400, "text/plain", "Format: reg wert [high]");
    return;
  }
  server.send(cmdSubmit(c) ? 200 : 503, "text/plain", "ok");
}

static void handleMeta() {
  String j = "{\"scenes\":[";
  for (int i = 0; i < SC_COUNT; i++) {
    if (i) j += ',';
    j += '"';
    j += sceneName(i);
    j += '"';
  }
  j += "],\"fx\":[";
  size_t n;
  const FxDef* f = fxTable(n);
  for (size_t i = 0; i < n; i++) {
    if (i) j += ',';
    j += "{\"id\":" + String(f[i].id) + ",\"name\":\"" + f[i].name + "\"}";
  }
  j += "],\"segs\":[";
  for (int i = 0; i < SEG_COUNT; i++) {
    if (i) j += ',';
    j += '"';
    j += SEGMENTS[i].name;
    j += '"';
  }
  j += "],\"orderNames\":[";
  for (int o = 0; o < CO_COUNT; o++) {
    if (o) j += ',';
    j += '"';
    j += colorOrderName(o);
    j += '"';
  }
  j += "]}";
  server.send(200, "application/json", j);
}

static void handleState() {
  String j = "{\"scene\":" + String(show->scene());
  j += ",\"blackout\":" + String(show->blackedOut() ? "true" : "false");
  j += ",\"brightness\":" + String(show->brightness());
  j += ",\"bpm\":" + String(show->bpm());
  j += ",\"fw\":" + String(FW_VERSION);
  j += ",\"uptime\":" + String(millis());
  j += ",\"i2c\":" + String(i2cMessages());
  j += ",\"i2cBad\":" + String(i2cBadMessages());
  j += ",\"dropped\":" + String(cmdDropped());
  j += ",\"heap\":" + String(ESP.getFreeHeap());
  j += ",\"ssid\":\"" + String(apMode ? AP_SSID : WiFi.SSID().c_str()) + "\"";
  j += ",\"ip\":\"" + (apMode ? WiFi.softAPIP() : WiFi.localIP()).toString() + "\"";
  j += ",\"rssi\":" + String(apMode ? 0 : WiFi.RSSI());
  j += ",\"testColor\":" + String(show->testColor());
  j += ",\"shaker\":{\"on\":" + String(shaker.running() ? "true" : "false") + ",\"duty\":" + String(shaker.duty()) +
       ",\"strength\":" + String(shaker.strength()) + ",\"kickMs\":" + String(shaker.kickMs()) +
       ",\"kickStrength\":" + String(shaker.kickStrength()) + "}";
  j += ",\"lead\":" + String(leadPixels());
  j += ",\"pintest\":" + String(pinTestActive() ? (pinTestLevel() ? 2 : 1) : 0);
  j += ",\"orders\":[";
  for (int s = 0; s < SEG_COUNT; s++) {
    if (s) j += ',';
    j += String(colorOrder(s));
  }
  j += "]";
  j += ",\"holds\":[";
  bool first = true;
  for (int id = 0; id < FX_ID_LIMIT; id++)
    if (show->holdSlots()[id].count) {
      if (!first) j += ',';
      j += String(id);
      first = false;
    }
  j += "],\"fx\":[";
  first = true;
  for (int k = 0; k < MAX_FX; k++)
    if (show->fxSlots()[k].used) {
      if (!first) j += ',';
      j += String(show->fxSlots()[k].id);
      first = false;
    }
  j += "],\"log\":[";
  CmdLogEntry e;
  for (int i = 0; cmdLogGet(i, e); i++) {
    if (i) j += ',';
    j += "{\"ms\":" + String(e.ms) + ",\"src\":" + String(e.cmd.src) + ",\"reg\":" + String(e.cmd.reg) +
         ",\"val\":" + String(e.cmd.val) + ",\"len\":" + String(e.cmd.len) + "}";
  }
  j += "]}";
  server.send(200, "application/json", j);
}

// ---------------------------------------------------------------------------

void netBegin(LightShow* s, CRGB* l, void (*p)()) {
  show = s;
  leds = l;
  present = p;
  server.on("/", []() { server.send_P(200, "text/html", WEB_UI); });
  server.on("/api/cmd", handleCmd);
  server.on("/api/raw", handleRaw);
  server.on("/api/meta", handleMeta);
  server.on("/api/state", handleState);
  uint32_t now = millis();
  wifiOn(now);
  offAt = WIFI_ALWAYS_ON ? 0 : now + WIFI_BOOT_MS;
}

void netRequestWindow(uint32_t ms, uint32_t now) {
  if (WIFI_ALWAYS_ON) return;
  if (ms == 0) {
    wifiOff();
    return;
  }
  wifiOn(now);
  offAt = now + ms;
}

bool netActive() { return active; }

void netLoop(uint32_t now) {
  if (!active) return;
  if (offAt && (int32_t)(now - offAt) >= 0) {
    wifiOff();
    return;
  }
  if (!servicesUp) {
    if (WiFi.status() == WL_CONNECTED) {
      startServices();
    } else if (now - connectStart > WIFI_CONNECT_TIMEOUT_MS) {
      Serial.printf("WLAN '%s' nicht erreichbar, starte Access Point '%s'\n", WIFI_SSID, AP_SSID);
      WiFi.disconnect(true);
      WiFi.mode(WIFI_AP);
      WiFi.softAP(AP_SSID, AP_PASSWORD);
      WiFi.setTxPower(WIFI_TX_POWER);
      apMode = true;
      startServices();
    }
    return;
  }
  ArduinoOTA.handle();
  server.handleClient();
}
