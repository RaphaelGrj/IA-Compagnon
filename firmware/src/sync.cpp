// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Réception de fichiers envoyés par le téléphone (Wi-Fi) ou par le Studio (câble USB).
//   paquet complet : remplace le compagnon
//   mise à jour    : commence par /sync.txt (identifiant puis fichiers à garder) ; seuls les changements arrivent
//   réglages seuls : /h.txt
//   microSD        : le paquet commence par /sd.txt ; les fichiers vont sur la carte microSD
// Les jauges et les réglages de la carte (NVS) ne sont pas touchés.
#include <WiFi.h>
#include <LittleFS.h>
#include "app.h"
#include "storage.h"

static CpkReader reader;
static bool failed = false, started = false;

// Efface un compagnon (texte et images) d'un des deux stockages.
static void removeImages(bool sd) {
  std::vector<String> gone;                       // la liste d'abord : plus rapide avec des centaines d'images
  File dir = storeFs(sd).open(storePath(sd, "/s"));
  if (!dir) return;
  for (File e = dir.openNextFile(); e; e = dir.openNextFile()) gone.push_back(e.path());
  dir.close();
  for (const String &p : gone) storeFs(sd).remove(p);
}
static bool copyFile(bool fromSd, const char *path) {       // de la microSD vers la mémoire de la carte
  File in = storeFs(fromSd).open(storePath(fromSd, path), "r");
  if (!in) return false;
  File out = LittleFS.open(path, "w");
  if (!out) return false;
  static uint8_t buf[1024];
  for (int n; (n = in.read(buf, sizeof buf)) > 0;) if (out.write(buf, n) != (size_t)n) return false;
  return true;
}

struct FsSink : CpkSink {
  File f;
  std::string name, keep;
  bool wiped = false, sync = false, inKeep = false, inMark = false, first = true, sd = false, noCard = false, content = false;
  void reset() { if (f) f.close(); keep.clear(); wiped = sync = inKeep = inMark = sd = noCard = content = false; first = true; }
  void folders() { if (sd) storeFs(true).mkdir("/porthole"); storeFs(sd).mkdir(storePath(sd, "/s")); }
  void wipe() {                                   // l'ancien compagnon n'est effacé que si le paquet est valide
    storeFs(sd).remove(storePath(sd, "/c.txt"));
    removeImages(sd);
    folders();
    wiped = true;
  }
  bool open(const std::string &n, uint32_t size) override {
    name = n; inKeep = n == "/sync.txt"; inMark = n == "/sd.txt";
    if (inMark) {                                   // toujours en premier : les fichiers vont sur la microSD
      if (!first || sync || size > 16) return false;
      if (!sdReady()) { noCard = true; return false; }
      sd = true; return true;
    }
    if (inKeep) { if (!first || size > 8000) return false; sync = true; first = false; return true; }
    if (first && n == "/h.txt") sd = sdActive();    // réglages seuls : là où est le compagnon
    first = false;
    if (n != "/h.txt") content = true;
    if (!sync && !wiped && n != "/h.txt") wipe();
    if (!sd && LittleFS.totalBytes() - LittleFS.usedBytes() < size + 8192) return false;
    folders();
    f = storeFs(sd).open(storePath(sd, n.c_str()) + ".tmp", "w");   // l'ancien fichier reste entier tant que le nouveau n'est pas arrivé
    return (bool)f;
  }
  bool write(const uint8_t *d, size_t n) override {
    if (inMark) return true;
    if (inKeep) { keep.append((const char *)d, n); return true; }
    return f.write(d, n) == n;
  }
  bool close() override {
    if (inMark || inKeep) return true;
    f.close();
    String path = storePath(sd, name.c_str());
    storeFs(sd).remove(path);
    return storeFs(sd).rename(path + ".tmp", path);
  }
  // Envoi réussi : la mémoire de la carte note où est le compagnon.
  bool commit() {
    if (sync) prune();
    if (!sd) { if (content) LittleFS.remove("/sd.txt"); return true; }
    if (!content) { copyFile(true, "/h.txt"); return true; }
    File m = LittleFS.open("/sd.txt", "w"); if (!m) return false; m.print("1"); m.close();
    removeImages(false);                            // libère la mémoire de la carte
    LittleFS.remove("/h.txt");
    copyFile(true, "/h.txt");
    return copyFile(true, "/c.txt");                // garde sa personnalité si la microSD est retirée
  }
  void prune() {                                  // mise à jour réussie : on retire les images qui n'existent plus
    std::vector<String> gone;
    File dir = storeFs(sd).open(storePath(sd, "/s"));
    for (File e = dir.openNextFile(); e; e = dir.openNextFile())
      if (!keptBy(keep, std::string("/s/") + e.name())) gone.push_back(e.path());
    for (const String &p : gone) storeFs(sd).remove(p);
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
  if (ok) ok = sink.commit();
  return ok;
}

static String fileList() {
  std::string id;
  File c = storeOpen("/c.txt");
  if (c) {                                       // la ligne « I » : identifiant du compagnon installé
    while (c.available()) { String l = c.readStringUntil('\n'); if (l.startsWith("I\t")) { id = l.substring(2, l.indexOf('\t', 2)).c_str(); break; } }
    c.close();
  }
  String out = "{\"id\":\""; out += id.c_str(); out += "\",\"fichiers\":{";
  bool comma = false;
  static uint8_t buf[1024];
  auto add = [&](const String &path) {
    File f = storeOpen(path.c_str());
    if (!f || f.isDirectory()) return;
    uint32_t crc = 0;
    for (int n; (n = f.read(buf, sizeof buf)) > 0;) crc = crc32(buf, n, crc);
    f.close();
    if (comma) out += ',';
    comma = true;
    out += "\""; out += path; out += "\":"; out += String(crc);
  };
  if (sdActive()) { out += "\"/sd.txt\":0"; comma = true; }   // dit à l'appli où sont les fichiers
  add("/c.txt"); add("/h.txt");
  File dir = storeOpen("/s");
  if (dir) for (File e = dir.openNextFile(); e; e = dir.openNextFile()) add(String("/s/") + e.name());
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

// Envoi par le câble USB (tools/send_usb.py) : « X <taille> », puis des blocs de 4096 octets, chacun acquitté.
bool usbCommand(const std::string &l, void (*status)(const char *)) {
  if (l.rfind("X ", 0) != 0) return false;
  long left = strtol(l.c_str() + 2, nullptr, 10);
  if (left <= 0 || left > 256L * 1024 * 1024) return true;
  reader = CpkReader(); sink.reset(); failed = false; started = true;
  status(TR("Réception (câble)...", "Receiving (cable)..."));
  static uint8_t block[4096];
  Serial.println("PRET");
  while (left > 0 && !failed) {
    size_t want = left < (long)sizeof block ? left : sizeof block, got = 0;
    for (uint32_t last = millis(); got < want && millis() - last < 8000;) {
      int n = Serial.read(block + got, want - got);
      if (n > 0) { got += n; last = millis(); } else delay(1);
    }
    if (got < want) { failed = true; break; }
    if (!reader.feed(block, got, sink)) { failed = true; break; }
    left -= got;
    Serial.println("OK");
  }
  if (failed && sink.f) sink.f.close();
  bool ok = uploadDone();
  Serial.println(ok ? "FINI ok" : sink.noCard ? "FINI pas de carte microSD" : "FINI envoi refuse ou incomplet");
  Serial.flush();
  status(ok ? TR("Reçu !", "Received!") : sink.noCard ? TR("Pas de microSD", "No microSD") : TR("Envoi raté", "Upload failed"));
  delay(1500);
  if (ok) ESP.restart();
  return true;
}
