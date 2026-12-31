// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// La maison : la carte rejoint le Wi-Fi domestique, prend l'heure, et parle avec Home Assistant.
//   POST /evenement?cle=...  (e=notification, texte=...)   -> le compagnon réagit et affiche le texte
//   GET  /etat?cle=...                                      -> son état, pour un capteur Home Assistant
// Les identifiants Wi-Fi sont saisis sur la page de réception (wifi.cpp) et restent dans la carte.
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Preferences.h>
#include <time.h>
#include <esp_now.h>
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
// ---------- météo : Open-Meteo (sans clé), toutes les 30 minutes ----------
extern const uint8_t caStart[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t caEnd[] asm("_binary_x509_crt_bundle_end");
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static Weather weather;
static float gpsLat = 0, gpsLon = 0;
static volatile bool hasGps = false, refresh = true;
void netSetPosition(float lat, float lon) {
  portENTER_CRITICAL(&lock); gpsLat = lat; gpsLon = lon; portEXIT_CRITICAL(&lock);
  if (!hasGps) { hasGps = true; refresh = true; }
}
Weather netWeather() { portENTER_CRITICAL(&lock); Weather w = weather; portEXIT_CRITICAL(&lock); return w; }
static std::string fetch(const String &url) {
  NetworkClientSecure tls; tls.setCACertBundle(caStart, caEnd - caStart);
  HTTPClient http;
  http.setConnectTimeout(8000); http.setTimeout(8000);
  if (!http.begin(tls, url)) return "";
  std::string out;
  if (http.GET() == 200) out = http.getString().c_str();
  http.end();
  return out;
}
static String encoded(const String &s) {
  String out;
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = s[i];
    if (isalnum(c) || c == '-') out += (char)c; else { char h[4]; snprintf(h, sizeof h, "%%%02X", c); out += h; }
  }
  return out;
}
static void weatherTask(void *) {
  uint32_t last = 0;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(5000));
    if (WiFi.status() != WL_CONNECTED || (!refresh && millis() - last < 1800000u)) continue;
    refresh = false; last = millis();
    Preferences p; p.begin("net", false);
    float lat = p.getFloat("lat", 999), lon = p.getFloat("lon", 999);
    String city = p.getString("ville", "");
    p.end();
    if (hasGps) { portENTER_CRITICAL(&lock); lat = gpsLat; lon = gpsLon; portEXIT_CRITICAL(&lock); }
    else if (lat > 900 && city.length()) {              // ville -> position, une fois
      std::string r = fetch("https://geocoding-api.open-meteo.com/v1/search?count=1&name=" + encoded(city) + TR("&language=fr", "&language=en"));
      if (!jsonNumber(r, "latitude", lat) || !jsonNumber(r, "longitude", lon)) continue;
      p.begin("net", false); p.putFloat("lat", lat); p.putFloat("lon", lon); p.end();
    }
    if (lat > 900) continue;                            // ni GPS ni ville : pas de météo
    char url[200];                                      // position arrondie (environ 1 km)
    snprintf(url, sizeof url, "https://api.open-meteo.com/v1/forecast?latitude=%.2f&longitude=%.2f&current=temperature_2m,weather_code", lat, lon);
    Weather w = weatherParse(fetch(url));
    if (w.known) { portENTER_CRITICAL(&lock); weather = w; portEXIT_CRITICAL(&lock); Serial.printf("meteo: %s %.0f\n", weatherName(w.sky), w.temp); }
  }
}

// ---------- entités Home Assistant : états lus et commandes envoyées, sans bloquer l'écran ----------
static SemaphoreHandle_t haLock;
static std::string haUrl, haToken, haProgressId, haStateId, haTimeId, haRoomId, haTodoId, haCalendarId;
static std::vector<std::string> haIds, haWatchIds;
static std::vector<HaState> haWatched;
static std::string haPersonId, haNightId;
static HaState haPerson, haNight;
static bool (*onNote)(const std::string &) = nullptr;
static Appointment haNext;
static volatile bool haTodoError = false;
struct TodoItem { char text[80]; };
static QueueHandle_t haTodos;
static std::vector<HaState> haStates;
static HaState haDone, haJobNow, haLeft, haRoom;
static volatile bool haOpen = false, haNow = false;
static volatile size_t haFrom = 0, haCount = 1000;   // la pièce affichée : on ne relit qu'elle
static const char *volatile haError = "";
static QueueHandle_t haCalls;
static int haRequest(const std::string &path, const char *body, std::string *out) {
  HTTPClient http;
  http.setConnectTimeout(2500); http.setTimeout(2500);
  if (!http.begin((haUrl + path).c_str())) return -1;
  http.addHeader("Authorization", ("Bearer " + haToken).c_str());
  http.addHeader("Content-Type", "application/json");
  int code = body ? http.POST((uint8_t *)body, strlen(body)) : http.GET();
  if (code == 200 && out) *out = http.getString().c_str();
  http.end();
  haError = code == 401 || code == 403 ? TR("Jeton refusé", "Token refused") : code <= 0 ? TR("Home Assistant injoignable", "Home Assistant unreachable") : "";
  return code;
}
static HaState haRead(const std::string &id) {
  std::string json;
  return haRequest("/api/states/" + id, nullptr, &json) == 200 ? haParse(json) : HaState();
}
static void haTask(void *) {
  uint32_t lastList = 0, lastProgress = 0;
  for (;;) {
    int call = -1;
    bool asked = xQueueReceive(haCalls, &call, pdMS_TO_TICKS(250)) == pdTRUE;
    if (haToken.empty() || haUrl.empty() || WiFi.status() != WL_CONNECTED) continue;
    TodoItem todo;
    if (haTodoId.size() && xQueueReceive(haTodos, &todo, 0) == pdTRUE) {
      std::string body = "{\"entity_id\":\"" + haTodoId + "\",\"item\":\"" + jsonEscape(todo.text) + "\"}";
      if (haRequest("/api/services/todo/add_item", body.c_str(), nullptr) != 200) haTodoError = true;
    }
    int mode = call < 0 ? 0 : call % 3;                  // 0 toucher, 1 allumer, 2 éteindre
    if (call >= 0) call /= 3;
    std::string service;
    if (asked && call >= 0 && call < (int)haIds.size()) service = mode ? haSetService(haIds[call], mode == 1) : haService(haIds[call]);
    if (!service.empty()) {
      std::string body = "{\"entity_id\":\"" + haIds[call] + "\"}";
      int code = haRequest("/api/services/" + service, body.c_str(), nullptr);
      Serial.printf("maison: commande %d\n", code);
      vTaskDelay(pdMS_TO_TICKS(400));                  // le temps que la lampe réponde
      haNow = true;
    }
    if (haOpen && (haNow || millis() - lastList > 5000)) {
      haNow = false; lastList = millis();
      for (size_t i = haFrom; i < haIds.size() && i < haFrom + haCount && haOpen && !uxQueueMessagesWaiting(haCalls); i++) {
        HaState s = haRead(haIds[i]);
        xSemaphoreTake(haLock, portMAX_DELAY); haStates[i] = s; xSemaphoreGive(haLock);
        if (*haError) break;                           // inutile d'insister quand rien ne répond
      }
    }
    if ((haProgressId.size() || haRoomId.size() || haCalendarId.size() || haWatchIds.size() || haPersonId.size() || haNightId.size()) && (!lastProgress || millis() - lastProgress > 20000)) {
      lastProgress = millis();
      HaState job = haStateId.size() ? haRead(haStateId) : HaState();
      HaState s = haProgressId.size() ? haRead(haProgressId) : HaState();
      HaState left = haTimeId.size() ? haRead(haTimeId) : HaState();
      HaState room = haRoomId.size() ? haRead(haRoomId) : HaState();
      xSemaphoreTake(haLock, portMAX_DELAY); haDone = s; haJobNow = job; haLeft = left; haRoom = room; xSemaphoreGive(haLock);
      for (size_t i = 0; i < haWatchIds.size(); i++) {
        HaState w = haRead(haWatchIds[i]);
        xSemaphoreTake(haLock, portMAX_DELAY); haWatched[i] = w; xSemaphoreGive(haLock);
        if (*haError) break;
      }
      if (haPersonId.size() || haNightId.size()) {
        HaState who = haPersonId.size() ? haRead(haPersonId) : HaState(), lamp = haNightId.size() ? haRead(haNightId) : HaState();
        xSemaphoreTake(haLock, portMAX_DELAY); haPerson = who; haNight = lamp; xSemaphoreGive(haLock);
      }
      if (haCalendarId.size()) {
        std::string json;
        if (haRequest("/api/states/" + haCalendarId, nullptr, &json) == 200) {
          Appointment a = appointmentParse(json);
          xSemaphoreTake(haLock, portMAX_DELAY); haNext = a; xSemaphoreGive(haLock);
        }
      }
    }
  }
}
bool netHasToken() { return !haToken.empty(); }
void netHomeSetup(const Companion &c) {
  Preferences p; p.begin("net", false); haToken = p.getString("jeton", "").c_str(); p.end();
  haUrl = c.homeUrl; haProgressId = c.progress.id; haStateId = c.progressState; haTimeId = c.progressTime; haRoomId = c.room.id;
  haTodoId = c.todo; haCalendarId = c.calendar; haPersonId = c.person; haNightId = c.night;
  for (const HomeEntity &e : c.entities) haIds.push_back(e.id);
  for (const auto &w : c.watches) haWatchIds.push_back(w.id);
  haStates.resize(haIds.size()); haWatched.resize(haWatchIds.size());
  if (haUrl.empty() || (haIds.empty() && haProgressId.empty() && haRoomId.empty() && haTodoId.empty() && haCalendarId.empty() && haWatchIds.empty() && haPersonId.empty() && haNightId.empty())) return;
  haLock = xSemaphoreCreateMutex();
  haCalls = xQueueCreate(4, sizeof(int));
  haTodos = xQueueCreate(4, sizeof(TodoItem));
  xTaskCreatePinnedToCore(haTask, "entites", 8192, nullptr, 1, nullptr, 0);
}
HaState netHomeWatched(size_t index) {
  HaState s;
  if (haLock) { xSemaphoreTake(haLock, portMAX_DELAY); if (index < haWatched.size()) s = haWatched[index]; xSemaphoreGive(haLock); }
  return s;
}
HaState netHomePerson() { HaState s; if (haLock) { xSemaphoreTake(haLock, portMAX_DELAY); s = haPerson; xSemaphoreGive(haLock); } return s; }
HaState netHomeNight() { HaState s; if (haLock) { xSemaphoreTake(haLock, portMAX_DELAY); s = haNight; xSemaphoreGive(haLock); } return s; }
bool netConnected() { return WiFi.status() == WL_CONNECTED; }
void netNotes(bool (*note)(const std::string &)) { onNote = note; }
Appointment netAppointment() {
  Appointment a;
  if (haLock) { xSemaphoreTake(haLock, portMAX_DELAY); a = haNext; xSemaphoreGive(haLock); }
  return a;
}
void netTodo(const std::string &item) { TodoItem t; snprintf(t.text, sizeof t.text, "%s", item.c_str()); if (haTodos) xQueueSend(haTodos, &t, 0); }
bool netTodoFailed() { bool f = haTodoError; haTodoError = false; return f; }

// ---------- rencontres : chaque compagnon annonce son nom à ses voisins (même Wi-Fi, donc même canal) ----------
static std::string meetName;
static char peerName[24] = "";
static bool meeting = false;
static void heard(const esp_now_recv_info_t *, const uint8_t *data, int len) {
  if (len < 6 || len > 28 || memcmp(data, "CMPG1|", 5) || data[5] != '|') return;
  portENTER_CRITICAL(&lock); int n = len - 6 < 23 ? len - 6 : 23; memcpy(peerName, data + 6, n); peerName[n] = 0; portEXIT_CRITICAL(&lock);
}
static void meetPoll() {
  static uint32_t last = 0;
  if (meetName.empty()) return;
  static const uint8_t ALL[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
  if (!meeting) {
    if (esp_now_init() != ESP_OK) return;
    esp_now_register_recv_cb(heard);
    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, ALL, 6);
    esp_now_add_peer(&peer);
    meeting = true;
  }
  if (millis() - last < 10000) return;
  last = millis();
  std::string hello = "CMPG1|" + meetName;
  esp_now_send(ALL, (const uint8_t *)hello.data(), hello.size());
}
void netMeet(const std::string &name) { meetName = name.substr(0, 20); }
std::string netPeer() {
  portENTER_CRITICAL(&lock); char n[24]; memcpy(n, peerName, sizeof n); peerName[0] = 0; portEXIT_CRITICAL(&lock);
  return cleanText(n, 20);
}
void netHomeWatch(bool open) { if (open && !haOpen) haNow = true; haOpen = open; }
void netHomeShow(size_t first, size_t count) { if (first != haFrom || count != haCount) { haFrom = first; haCount = count; haNow = true; } }
void netHomeCall(size_t index) { int i = (int)index * 3; if (haCalls) xQueueSend(haCalls, &i, 0); }
void netHomeSet(size_t index, bool on) { int i = (int)index * 3 + (on ? 1 : 2); if (haCalls) xQueueSend(haCalls, &i, 0); }
HaState netHomeState(size_t index) {
  HaState s;
  if (haLock) { xSemaphoreTake(haLock, portMAX_DELAY); if (index < haStates.size()) s = haStates[index]; xSemaphoreGive(haLock); }
  return s;
}
HaState netHomeProgress() {
  HaState s;
  if (haLock) { xSemaphoreTake(haLock, portMAX_DELAY); s = haDone; xSemaphoreGive(haLock); }
  return s;
}
HaState netHomeJob() {
  HaState s;
  if (haLock) { xSemaphoreTake(haLock, portMAX_DELAY); s = haJobNow; xSemaphoreGive(haLock); }
  return s;
}
HaState netHomeTime() {
  HaState s;
  if (haLock) { xSemaphoreTake(haLock, portMAX_DELAY); s = haLeft; xSemaphoreGive(haLock); }
  return s;
}
HaState netHomeRoom() {
  HaState s;
  if (haLock) { xSemaphoreTake(haLock, portMAX_DELAY); s = haRoom; xSemaphoreGive(haLock); }
  return s;
}
const char *netHomeError() {
  return haToken.empty() ? TR("Jeton à saisir (page Wi-Fi)", "Enter the token (Wi-Fi page)") : haUrl.empty() ? TR("Adresse HA à régler", "Set the HA address") : WiFi.status() != WL_CONNECTED ? TR("Pas de Wi-Fi", "No Wi-Fi") : haError;
}
void netSaveToken(const String &token) {
  Preferences p; p.begin("net", false);
  if (token.length()) p.putString("jeton", token); else p.remove("jeton");
  p.end();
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
void netSave(const String &s, const String &w, const String &s2, const String &w2, const String &city) {
  Preferences p; p.begin("net", false);
  if (city != p.getString("ville", "")) { p.putString("ville", city); p.remove("lat"); p.remove("lon"); }
  p.putString("ssid", s); p.putString("pass", w); p.putString("ssid2", s2); p.putString("pass2", w2); p.putBool("on", true); p.end();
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
  xTaskCreatePinnedToCore(weatherTask, "meteo", 10240, nullptr, 1, nullptr, 0);
  web.on("/evenement", HTTP_POST, []() {
    if (!netAllowed(web)) return;
    String e = web.hasArg("e") && web.arg("e").length() ? web.arg("e") : String("notification");
    std::string text = cleanText(web.arg("texte").c_str(), 90);
    int code = onEvent(e.c_str(), text.empty() ? nullptr : text.c_str());
    web.send(code, "text/plain; charset=utf-8", code == 200 ? "ok" : code == 403 ? "Home Assistant desactive dans le Studio" : code == 423 ? "il dort (ne pas deranger)" : "reaction inconnue");
  });
  web.on("/etat", HTTP_GET, []() { if (netAllowed(web)) web.send(200, "application/json", onState().c_str()); });
  web.on("/parler", HTTP_POST, []() {
    if (!netAllowed(web)) return;
    std::string text = cleanText(web.arg("texte").c_str(), 200);
    bool ok = !text.empty() && onTalk(text);
    web.send(ok ? 200 : 409, "text/plain; charset=utf-8", ok ? "ok" : TR("Pas disponible : IA non réglée, désactivée ou déjà occupée.", "Unavailable: AI not set up, disabled or busy."));
  });
  web.on("/mot", HTTP_GET, []() {                        // à garder en favori sur les téléphones de la maison
    if (!netAllowed(web)) return;
    web.send(200, "text/html; charset=utf-8", gEnglish ? "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'><title>A note</title>"
             "<body style='font:18px sans-serif;margin:20px'><h3>Leave a note</h3><form method=post><textarea name=texte maxlength=140 rows=4 style='width:100%;font:inherit' required></textarea>"
             "<p><button style='font:inherit;padding:8px 16px'>Send</button></form>" : "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'><title>Un mot</title>"
             "<body style='font:18px sans-serif;margin:20px'><h3>Laisser un mot</h3><form method=post><textarea name=texte maxlength=140 rows=4 style='width:100%;font:inherit' required></textarea>"
             "<p><button style='font:inherit;padding:8px 16px'>Envoyer</button></form>");
  });
  web.on("/mot", HTTP_POST, []() {
    if (!netAllowed(web)) return;
    bool ok = onNote && onNote(web.arg("texte").c_str());
    web.send(ok ? 200 : 409, "text/plain; charset=utf-8", ok ? TR("C'est noté : il le donnera au prochain double appui.", "Noted: it will deliver it at the next double tap.") : TR("Pas enregistré : mot vide, ou déjà 5 mots en attente.", "Not saved: empty note, or 5 notes already waiting."));
  });
  web.on("/ou", HTTP_GET, []() {                         // « Où es-tu ? » : à garder en favori
    if (!netAllowed(web)) return;
    web.send(200, "text/html; charset=utf-8", gEnglish ? "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'><title>Where are you?</title>"
             "<body style='font:18px sans-serif;margin:20px;text-align:center'><h3>Where are you?</h3><form method=post><button style='font:inherit;padding:24px 32px'>Make a sound</button></form>" : "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'><title>Où es-tu ?</title>"
             "<body style='font:18px sans-serif;margin:20px;text-align:center'><h3>Où es-tu ?</h3><form method=post><button style='font:inherit;padding:24px 32px'>Fais-toi entendre</button></form>");
  });
  web.on("/ou", HTTP_POST, []() {
    if (!netAllowed(web)) return;
    onEvent("trouve", nullptr);
    web.send(200, "text/plain; charset=utf-8", TR("Il sonne pendant 30 secondes. Touche-le ou secoue-le pour l'arreter.", "It rings for 30 seconds. Touch or shake it to stop."));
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
  meetPoll();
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
  if (meeting) { esp_now_deinit(); meeting = false; }
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

std::string netLabel() {
  if (!ssid.length()) return TR("Maison : à régler", "Home: set it up");
  if (!enabled) return TR("Maison : coupée", "Home: off");
  if (WiFi.status() != WL_CONNECTED) return TR("Maison : connexion...", "Home: connecting...");
  return std::string(TR("Maison : ", "Home: ")) + WiFi.localIP().toString().c_str();
}
