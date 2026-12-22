// Réception d'un compagnon envoyé par le téléphone : la carte crée son réseau Wi-Fi et sert une petite page.
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include "app.h"

static const char PAGE[] PROGMEM = R"HTML(<!doctype html><html lang="fr"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Compagnon</title><body style="font:18px system-ui;max-width:420px;margin:30px auto;padding:0 16px;background:#f6efe4;color:#4a3a2c">
<h2>Envoyer un compagnon</h2><p>Choisis le fichier <b>.cpk</b> créé par le Studio (dans Téléchargements).</p>
<input type="file" id="f" style="font:inherit;width:100%"><p><button id="b" style="font:inherit;padding:12px 22px;border:0;border-radius:12px;background:#e39a5b;color:#fff">Envoyer</button></p>
<progress id="p" max="100" value="0" style="width:100%"></progress><p id="m"></p>
<script>b.onclick=()=>{const file=f.files[0];if(!file){m.textContent="Choisis d'abord le fichier.";return}
const d=new FormData();d.append("cpk",file,"compagnon.cpk");const x=new XMLHttpRequest();
x.open("POST","/upload?t="+Math.floor(Date.now()/1000-new Date().getTimezoneOffset()*60));b.disabled=true;m.textContent="Envoi en cours, ne ferme pas la page.";
x.upload.onprogress=e=>{p.value=100*e.loaded/e.total};x.onload=()=>{m.textContent=x.responseText;b.disabled=x.status==200};
x.onerror=()=>{m.textContent="Connexion perdue : vérifie le Wi-Fi puis recommence.";b.disabled=false};x.send(d)}</script></body></html>)HTML";

static WebServer web(80);
static CpkReader reader;
static bool failed = false, started = false;
static uint32_t received = 0;

struct FsSink : CpkSink {
  File f;
  bool wiped = false;
  void wipe() {                                   // l'ancien compagnon n'est effacé que si le paquet est valide
    LittleFS.remove("/c.txt");
    for (;;) {
      File dir = LittleFS.open("/s");
      if (!dir) break;
      File e = dir.openNextFile();
      if (!e) break;
      String path = e.path(); e.close(); dir.close();
      if (!LittleFS.remove(path)) break;
    }
    LittleFS.mkdir("/s");
    wiped = true;
  }
  bool open(const std::string &name, uint32_t size) override {
    if (!wiped) wipe();
    if (LittleFS.totalBytes() - LittleFS.usedBytes() < size + 8192) return false;
    f = LittleFS.open(name.c_str(), "w");
    return (bool)f;
  }
  bool write(const uint8_t *d, size_t n) override { return f.write(d, n) == n; }
  bool close() override { f.close(); return true; }
};
static FsSink sink;

static void screen(const char *ssid, const char *pass, const char *state) {
  canvas->fillScreen(RGB565_BLACK);
  drawCentered("Réseau Wi-Fi", 90, 0x8410);
  drawCentered(ssid, 125, RGB565_WHITE);
  drawCentered("Mot de passe", 180, 0x8410);
  drawCentered(pass, 215, RGB565_WHITE);
  drawCentered("Puis ouvre", 270, 0x8410);
  drawCentered("192.168.4.1", 305, RGB565_WHITE);
  drawCentered(state, 375, 0x47FF);
  canvas->flush();
}

// Ne revient pas : la carte redémarre après un envoi réussi, un appui long ou 10 minutes sans rien.
void receiveMode(bool hasCompanion, bool (*held)(), void (*setTime)(time_t)) {
  char ssid[24], pass[9];
  snprintf(ssid, sizeof ssid, "Compagnon-%04X", (unsigned)(ESP.getEfuseMac() >> 32) & 0xFFFF);
  snprintf(pass, sizeof pass, "%08lu", (unsigned long)(esp_random() % 100000000UL));
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, pass, 1, 0, 1);
  static const char *s, *p;
  static void (*clockSet)(time_t);
  s = ssid; p = pass; clockSet = setTime;
  web.on("/", HTTP_GET, []() { web.send_P(200, "text/html; charset=utf-8", PAGE); });
  web.on("/upload", HTTP_POST,
    []() {
      bool ok = started && !failed && reader.done();
      web.send(ok ? 200 : 400, "text/plain; charset=utf-8", ok ? "Compagnon reçu. La carte redémarre." : "Envoi refusé ou incomplet. Recrée le fichier dans le Studio et recommence.");
      if (!ok) { screen(s, p, "Envoi raté"); return; }
      if (web.hasArg("t")) clockSet((time_t)strtoll(web.arg("t").c_str(), nullptr, 10));
      screen(s, p, "Reçu !");
      delay(1500);
      ESP.restart();
    },
    []() {
      HTTPUpload &u = web.upload();
      if (u.status == UPLOAD_FILE_START) { reader = CpkReader(); sink.wiped = false; failed = false; started = true; received = 0; screen(s, p, "Réception..."); }
      else if (u.status == UPLOAD_FILE_WRITE && !failed) { if (!reader.feed(u.buf, u.currentSize, sink)) { failed = true; sink.close(); } }
      else if (u.status == UPLOAD_FILE_ABORTED) { failed = true; sink.close(); }
    });
  web.onNotFound([]() { web.send(404, "text/plain", "?"); });
  web.begin();
  screen(ssid, pass, hasCompanion ? "Appui long : quitter" : "En attente");
  uint32_t idle = millis();
  while (true) {
    web.handleClient();
    if (WiFi.softAPgetStationNum()) idle = millis();
    if (hasCompanion && (held() || millis() - idle > 600000)) ESP.restart();
    delay(2);
  }
}
