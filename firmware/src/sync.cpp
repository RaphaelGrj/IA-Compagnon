// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Réception de fichiers envoyés par le téléphone, sur la page de la carte comme par le Wi-Fi de la maison.
//   paquet complet : remplace le compagnon
//   mise à jour    : commence par /sync.txt (identifiant puis fichiers à garder) ; seuls les changements arrivent
//   réglages seuls : /h.txt
// Les jauges et les réglages de la carte (NVS) ne sont pas touchés.
#include <WiFi.h>
#include <LittleFS.h>
#include "app.h"

static CpkReader reader;
static bool failed = false, started = false;

struct FsSink : CpkSink {
  File f;
  std::string name, keep;
  bool wiped = false, sync = false, inKeep = false, first = true;
  void reset() { if (f) f.close(); keep.clear(); wiped = sync = inKeep = false; first = true; }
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
  bool open(const std::string &n, uint32_t size) override {
    name = n; inKeep = n == "/sync.txt";
    if (inKeep) { if (!first || size > 8000) return false; sync = true; first = false; return true; }
    first = false;
    if (!sync && !wiped && n != "/h.txt") wipe();
    if (LittleFS.totalBytes() - LittleFS.usedBytes() < size + 8192) return false;
    LittleFS.mkdir("/s");
    f = LittleFS.open((n + ".tmp").c_str(), "w");   // l'ancien fichier reste entier tant que le nouveau n'est pas arrivé
    return (bool)f;
  }
  bool write(const uint8_t *d, size_t n) override {
    if (inKeep) { keep.append((const char *)d, n); return true; }
    return f.write(d, n) == n;
  }
  bool close() override {
    if (inKeep) return true;
    f.close();
    LittleFS.remove(name.c_str());
    return LittleFS.rename((name + ".tmp").c_str(), name.c_str());
  }
  void prune() {                                  // mise à jour réussie : on retire les images qui n'existent plus
    std::vector<String> gone;
    File dir = LittleFS.open("/s");
    for (File e = dir.openNextFile(); e; e = dir.openNextFile())
      if (!keptBy(keep, std::string("/s/") + e.name())) gone.push_back(e.path());
    for (const String &p : gone) LittleFS.remove(p);
  }
};
static FsSink sink;

void uploadChunk(HTTPUpload &u) {
  if (u.status == UPLOAD_FILE_START) { reader = CpkReader(); sink.reset(); failed = false; started = true; }
  else if (u.status == UPLOAD_FILE_WRITE && !failed) { if (!reader.feed(u.buf, u.currentSize, sink)) { failed = true; if (sink.f) sink.f.close(); } }
  else if (u.status == UPLOAD_FILE_ABORTED) { failed = true; if (sink.f) sink.f.close(); }
}
bool uploadDone() {
  bool ok = started && !failed && reader.done();
  started = false;
  if (ok && sink.sync) sink.prune();
  return ok;
}

static String fileList() {
  std::string id;
  File c = LittleFS.open("/c.txt", "r");
  if (c) {                                       // la ligne « I » : identifiant du compagnon installé
    while (c.available()) { String l = c.readStringUntil('\n'); if (l.startsWith("I\t")) { id = l.substring(2, l.indexOf('\t', 2)).c_str(); break; } }
    c.close();
  }
  String out = "{\"id\":\""; out += id.c_str(); out += "\",\"fichiers\":{";
  bool comma = false;
  static uint8_t buf[1024];
  auto add = [&](const String &path) {
    File f = LittleFS.open(path, "r");
    if (!f || f.isDirectory()) return;
    uint32_t crc = 0;
    for (int n; (n = f.read(buf, sizeof buf)) > 0;) crc = crc32(buf, n, crc);
    f.close();
    if (comma) out += ',';
    comma = true;
    out += "\""; out += path; out += "\":"; out += String(crc);
  };
  add("/c.txt"); add("/h.txt");
  File dir = LittleFS.open("/s");
  if (dir) for (File e = dir.openNextFile(); e; e = dir.openNextFile()) add(String(e.path()));
  out += "}}";
  return out;
}

// Adresses réservées à l'appli du téléphone : protégées par la clé de la carte.
void attachSync(WebServer &web, void (*status)(const char *)) {
  static WebServer *w; static void (*show)(const char *);
  w = &web; show = status;
  web.on("/fichiers", HTTP_GET, []() { if (netAllowed(*w)) w->send(200, "application/json", fileList()); });
  web.on("/sync", HTTP_POST,
    []() {
      if (!netAllowed(*w)) return;
      bool ok = uploadDone();
      w->send(ok ? 200 : 400, "text/plain; charset=utf-8", ok ? TR("Mise à jour reçue. La carte redémarre.", "Update received. The board is restarting.") : TR("Envoi refusé ou incomplet. Recommence.", "Upload refused or incomplete. Try again."));
      show(ok ? TR("Reçu !", "Received!") : TR("Envoi raté", "Upload failed"));
      if (ok) { delay(1500); ESP.restart(); }
    },
    []() { if (w->arg("cle") == netKey()) uploadChunk(w->upload()); });
}
