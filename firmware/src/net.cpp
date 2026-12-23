// La maison : la carte rejoint le Wi-Fi domestique, prend l'heure, et parle avec Home Assistant.
//   POST /evenement?cle=...  (e=notification, texte=...)   -> le compagnon réagit et affiche le texte
//   GET  /etat?cle=...                                      -> son état, pour un capteur Home Assistant
// Les identifiants Wi-Fi sont saisis sur la page de réception (wifi.cpp) et restent dans la carte.
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <time.h>
#include "app.h"

static WebServer web(80);
static String ssid, pass, ssid2, pass2, key;
static bool second = false;
static uint32_t tried = 0;
static bool (*onTalk)(const std::string &);
static std::string (*onReply)();
static bool enabled = true, serving = false, timeDone = false;
static int (*onEvent)(const std::string &, const char *);   // 200, 400 (inconnu) ou 403 (désactivé)
struct Call { char url[160], body[160]; };
static QueueHandle_t calls;
static void callTask(void *) {
  Call c;
  for (;;) if (xQueueReceive(calls, &c, portMAX_DELAY) && WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.setConnectTimeout(3000); http.setTimeout(3000);
    if (http.begin(c.url)) {
      http.addHeader("Content-Type", "application/json");
      int code = http.POST((uint8_t *)c.body, strlen(c.body));
      Serial.printf("maison: action %d\n", code);
      http.end();
    }
  }
}
void netAction(const std::string &url, const std::string &body) {
  if (!calls) return;
  Call c; snprintf(c.url, sizeof c.url, "%s", url.c_str()); snprintf(c.body, sizeof c.body, "%s", body.c_str());
  xQueueSend(calls, &c, 0);
}
static std::string (*onState)();
static void (*onTime)(const struct tm &);

static void load() {
  Preferences p; p.begin("net", false);
  ssid = p.getString("ssid", ""); pass = p.getString("pass", ""); ssid2 = p.getString("ssid2", ""); pass2 = p.getString("pass2", ""); key = p.getString("cle", ""); enabled = p.getBool("on", true);
  if (key.length() != 16) {                        // clé demandée à Home Assistant, tirée une fois pour toutes
    char k[17]; snprintf(k, sizeof k, "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random());
    key = k; p.putString("cle", key);
  }
  p.end();
}
String netKey() { load(); return key; }
void netSave(const String &s, const String &w, const String &s2, const String &w2) {
  Preferences p; p.begin("net", false); p.putString("ssid", s); p.putString("pass", w); p.putString("ssid2", s2); p.putString("pass2", w2); p.putBool("on", true); p.end();
}
bool netAllowed(WebServer &w) {
  load();
  w.sendHeader("Access-Control-Allow-Origin", "*");      // l'appli du téléphone vient d'une autre adresse ; la clé protège
  if (w.arg("cle") == key) return true;
  w.send(403, "text/plain", "cle refusee");
  return false;
}

static void start() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("compagnon");
  WiFi.begin(second ? ssid2.c_str() : ssid.c_str(), second ? pass2.c_str() : pass.c_str());
  tried = millis();
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org");   // heure de Paris
  timeDone = false;
}

void netInit(int (*event)(const std::string &, const char *), std::string (*state)(), void (*setLocal)(const struct tm &),
             bool (*talk)(const std::string &), std::string (*reply)(), void (*status)(const char *)) {
  onEvent = event; onState = state; onTime = setLocal; onTalk = talk; onReply = reply;
  load();
  calls = xQueueCreate(4, sizeof(Call));
  xTaskCreatePinnedToCore(callTask, "maison", 6144, nullptr, 1, nullptr, 0);
  web.on("/evenement", HTTP_POST, []() {
    if (!netAllowed(web)) return;
    String e = web.hasArg("e") && web.arg("e").length() ? web.arg("e") : String("notification");
    std::string text = cleanText(web.arg("texte").c_str(), 90);
    int code = onEvent(e.c_str(), text.empty() ? nullptr : text.c_str());
    web.send(code, "text/plain; charset=utf-8", code == 200 ? "ok" : code == 403 ? "Home Assistant desactive dans le Studio" : "reaction inconnue");
  });
  web.on("/etat", HTTP_GET, []() { if (netAllowed(web)) web.send(200, "application/json", onState().c_str()); });
  web.on("/parler", HTTP_POST, []() {
    if (!netAllowed(web)) return;
    std::string text = cleanText(web.arg("texte").c_str(), 200);
    bool ok = !text.empty() && onTalk(text);
    web.send(ok ? 200 : 409, "text/plain; charset=utf-8", ok ? "ok" : "Pas disponible : IA non réglée, désactivée ou déjà occupée.");
  });
  web.on("/reponse", HTTP_GET, []() { if (netAllowed(web)) web.send(200, "text/plain; charset=utf-8", onReply().c_str()); });
  attachSync(web, status);
  web.onNotFound([]() { web.send(404, "text/plain", "?"); });
  if (enabled && ssid.length()) start();
}

void netPoll() {
  if (!enabled || !ssid.length()) return;
  if (WiFi.status() != WL_CONNECTED) {
    // deux réseaux possibles (maison, partage de connexion du téléphone) : on alterne tant qu'aucun ne répond
    if (ssid2.length() && millis() - tried > 20000) { second = !second; WiFi.disconnect(); start(); }
    return;
  }
  tried = millis();
  if (!serving) { web.begin(); serving = true; Serial.printf("maison: %s\n", WiFi.localIP().toString().c_str()); }
  web.handleClient();
  struct tm t;
  if (!timeDone && getLocalTime(&t, 0)) { timeDone = true; onTime(t); }
}

void netToggle() {
  if (!ssid.length()) return;
  enabled = !enabled;
  Preferences p; p.begin("net", false); p.putBool("on", enabled); p.end();
  if (enabled) start(); else netStop();
}

void netStop() {
  if (serving) { web.stop(); serving = false; }
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

std::string netLabel() {
  if (!ssid.length()) return "Maison : à régler";
  if (!enabled) return "Maison : coupée";
  if (WiFi.status() != WL_CONNECTED) return "Maison : connexion...";
  return std::string("Maison : ") + WiFi.localIP().toString().c_str();
}
