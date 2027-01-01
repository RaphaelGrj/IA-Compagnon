// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Réception de fichiers envoyés par le téléphone (Wi-Fi) ou par le Studio (câble USB).
//   paquet complet : remplace le compagnon (sur la microSD : seulement celui du même nom)
//   mise à jour    : commence par /sync.txt (identifiant puis fichiers à garder) ; seuls les changements arrivent
//   réglages seuls : /h.txt
//   microSD        : le paquet commence par /sd.txt ; les fichiers vont sur la carte microSD
// Les jauges et les réglages de la carte (NVS) ne sont pas touchés.
#include <WiFi.h>
#include <LittleFS.h>
#include <Preferences.h>
#include "app.h"
#include "storage.h"

static CpkReader reader;
static bool failed = false, started = false;

struct FsSink : CpkSink {
  File f;
  const char *why = "";                           // ce qui a bloqué, renvoyé au PC
  std::string name, keep, mark;
  String who;                                     // dossier visé sur la microSD
  bool wiped = false, sync = false, inKeep = false, inMark = false, first = true, sd = false, noCard = false, content = false;
  void reset() { why = ""; name.clear(); if (f) f.close(); keep.clear(); mark.clear(); who = ""; wiped = sync = inKeep = inMark = sd = noCard = content = false; first = true; }
  // Dossier : le nom envoyé avec /sd.txt ; un ancien envoi (« 1 ») le donne dans /sync.txt, sinon celui qui est installé.
  void aim() {
    if (!sd || who.length()) return;
    if (mark.size() >= 2 && mark.size() <= 16 && mark.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") == std::string::npos) who = mark.c_str();
    else if (sync) who = slotOf(keep.substr(0, keep.find('\n')).c_str());
    else who = "_nouveau";
  }
  void folders() {
    if (sd) { storeFs(true).mkdir("/porthole"); storeFs(true).mkdir("/porthole/" + who); }
    storeFs(sd).mkdir(storePath(sd, "/s", who));
  }
  void wipe() {                                   // son ancienne version n'est effacée que si le paquet est valide
    storeFs(sd).remove(storePath(sd, "/c.txt", who));
    storeRemoveImages(sd, who);
    folders();
    wiped = true;
  }
  bool open(const std::string &n, uint32_t size) override {
    name = n; inKeep = n == "/sync.txt"; inMark = n == "/sd.txt";
    if (inMark) {                                   // avant les fichiers : ils vont sur la microSD
      if (content || size > 32) return false;
      if (!sdReady()) { noCard = true; return false; }
      mark.clear(); sd = true; return true;
    }
    if (inKeep) { if (!first || size > 8000) return false; sync = true; first = false; return true; }
    if (first && n == "/h.txt" && !sd) { sd = sdActive(); who = storeSlot(); }   // réglages seuls : là où est le personnage
    first = false;
    aim();
    if (n != "/h.txt") content = true;
    if (!sync && !wiped && n != "/h.txt") wipe();
    if (!sd && LittleFS.totalBytes() - LittleFS.usedBytes() < size + 8192) return false;
    folders();
    f = storeFs(sd).open(storePath(sd, n.c_str(), who) + ".tmp", "w");   // l'ancien fichier reste entier tant que le nouveau n'est pas arrivé
    if (!f) why = "creation du fichier impossible";
    else f.setBufferSize(32768);                  // écritures groupées : la microSD est bien plus rapide ainsi
    return (bool)f;
  }
  bool write(const uint8_t *d, size_t n) override {
    if (inMark) { mark.append((const char *)d, n); return true; }
    if (inKeep) { keep.append((const char *)d, n); return true; }
    if (f.write(d, n) == n) return true;
    why = "ecriture impossible";
    return false;
  }
  bool close() override {
    if (inMark || inKeep) return true;
    f.close();
    String path = storePath(sd, name.c_str(), who);
    storeFs(sd).remove(path);
    if (storeFs(sd).rename(path + ".tmp", path)) return true;
    why = "enregistrement impossible";
    return false;
  }
  // Envoi réussi : la mémoire de la carte note quel personnage afficher.
  bool commit() {
    aim();
    if (sync && !complete()) {                    // il manque des images : un autre personnage n'apparaît pas à moitié
      if (sd && who != storeSlot()) storeFs(true).remove(storePath(true, "/c.txt", who));
      return false;
    }
    if (sync) prune();
    if (!sd) { if (content) storeMark(""); return true; }
    if (!content) { storeCopy(true, storePath(true, "/h.txt", who), false, "/h.txt"); return true; }
    String right = slotOf(storeIdentity(true, storePath(true, "/c.txt", who)));   // ancien envoi : le dossier prend son vrai nom
    if (right.length() && right != who) {
      storeFs(true).remove(storePath(true, "/c.txt", right)); storeFs(true).remove(storePath(true, "/h.txt", right));
      storeRemoveImages(true, right);
      storeFs(true).rmdir(storePath(true, "/s", right)); storeFs(true).rmdir("/porthole/" + right);
      if (storeFs(true).rename("/porthole/" + who, "/porthole/" + right)) who = right;
    }
    if (!storeKeepInternal(who)) return false;
    storeMark(who);
    storeRemoveImages(false, "");                   // libère la mémoire de la carte
    LittleFS.remove("/h.txt");
    storeCopy(true, storePath(true, "/h.txt", who), false, "/h.txt");
    return storeCopy(true, storePath(true, "/c.txt", who), false, "/c.txt");   // garde sa personnalité si la microSD est retirée
  }
  bool complete() {                               // mise à jour : tout ce qui est annoncé doit être là
    for (size_t a = 0, b; a < keep.size(); a = b + 1) {
      b = keep.find('\n', a); if (b == std::string::npos) b = keep.size();
      std::string line = keep.substr(a, b - a);
      if (line.rfind("/s/", 0) == 0 && !storeFs(sd).exists(storePath(sd, line.c_str(), who))) return false;
    }
    return true;
  }
  void prune() {                                  // mise à jour réussie : on retire les images qui n'existent plus
    std::vector<String> gone;
    File dir = storeFs(sd).open(storePath(sd, "/s", who));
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
// ---------- personnages de la carte (câble USB) : liste, sauvegarde, suppression ----------
// Envoi d'un morceau ; le PC répond « k » avant la suite.
static bool putChunk(const uint8_t *d, size_t n) {
  for (uint32_t last = millis(); n;) {
    size_t w = Serial.write(d, n);
    if (w) { d += w; n -= w; last = millis(); } else if (millis() - last > 8000) return false; else delay(1);
  }
  Serial.flush();
  for (uint32_t last = millis(); millis() - last < 8000; delay(1))
    if (Serial.available() && Serial.read() == 'k') return true;
  return false;
}
static void listCharacters() {
  std::vector<Persona> all = storeList();
  String title, memory = LittleFS.exists("/sd.txt") ? String() : slotOf(storeIdentity(false, "/c.txt", &title));
  bool seen = false;
  for (const Persona &p : all)
    if (p.id == memory) seen = true;
  if (memory.length() && !seen) all.push_back({memory, title});
  for (const Persona &p : all)
    Serial.printf("PERSO %s\t%d\t%s\t%s\n", p.id.c_str(), p.id == storeShown(), p.id == memory ? "carte" : "microsd", p.name.c_str());
  Serial.println("FINI ok");
}
static void dumpCharacter(const String &who, void (*status)(const char *)) {
  bool sd = LittleFS.exists("/sd.txt") || who != slotOf(storeIdentity(false, "/c.txt"));
  if ((sd && !sdReady()) || !storeFs(sd).exists(storePath(sd, "/c.txt", who))) { Serial.println("FINI absent"); return; }
  status(TR("Sauvegarde...", "Backing up..."));
  std::vector<String> files = storeImages(sd, who);
  for (const char *n : {"/h.txt", "/c.txt"})
    if (storeFs(sd).exists(storePath(sd, n, who))) files.push_back(storePath(sd, n, who));
  static uint8_t buf[1024];
  size_t base = storePath(sd, "", who).length();
  bool ok = true;
  for (const String &path : files) {
    File f = storeFs(sd).open(path, "r");
    if (!f) { ok = false; break; }
    Serial.printf("F %s\t%u\n", path.c_str() + base, (unsigned)f.size());
    uint32_t crc = 0;
    for (int n; ok && (n = f.read(buf, sizeof buf)) > 0;) { crc = crc32(buf, n, crc); ok = putChunk(buf, n); }
    f.close();
    if (!ok) break;
    Serial.printf("C %08lx\n", (unsigned long)crc);
  }
  Serial.println(ok ? "FINI ok" : "FINI sauvegarde interrompue");
  status(ok ? TR("Sauvegardé !", "Backed up!") : TR("Sauvegarde ratée", "Backup failed"));
}
// Ses jauges, sa complicité et ses souvenirs ; les réglages de la carte restent.
static void forgetCharacter(const String &who) {
  Preferences p; p.begin(who.substring(0, 15).c_str(), false);
  for (const char *k : {"mood", "needs", "lien", "souv", "jour", "costume", "costStu", "talk"})
    if (p.isKey(k)) p.remove(k);
  p.end();
}

bool usbCommand(const std::string &l, void (*status)(const char *)) {
  if (l == "L") { listCharacters(); return true; }
  if (l.rfind("G ", 0) == 0) { dumpCharacter(l.substr(2).c_str(), status); return true; }
  if (l.rfind("D ", 0) == 0) {                    // « D <identifiant> » ; « g » à la fin : efface aussi ses jauges
    bool gauges = l.size() > 4 && l.compare(l.size() - 2, 2, " g") == 0;
    String who = l.substr(2, l.size() - (gauges ? 4 : 2)).c_str();
    bool shown = who == storeShown(), ok = storeDelete(who);
    if (ok && gauges) forgetCharacter(who);
    Serial.println(ok ? "FINI ok" : "FINI absent");
    Serial.flush();
    if (ok && shown) { status(TR("Effacé", "Deleted")); delay(1500); ESP.restart(); }
    return true;
  }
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
    if (got < want) { failed = true; sink.why = "transfert coupe par le cable"; break; }
    if (!reader.feed(block, got, sink)) { failed = true; break; }
    left -= got;
    Serial.println("OK");
  }
  if (failed && sink.f) sink.f.close();
  bool ok = uploadDone();
  if (ok) Serial.println("FINI ok");
  else if (sink.noCard) Serial.println("FINI pas de carte microSD");
  else Serial.printf("FINI envoi refuse ou incomplet : %s (fichier %s, %u deja recus)\n",
                     *sink.why ? sink.why : reader.step == 6 ? "fichier refuse" : "paquet incomplet ou images manquantes", sink.name.c_str(), (unsigned)reader.files);
  Serial.flush();
  status(ok ? TR("Reçu !", "Received!") : sink.noCard ? TR("Pas de microSD", "No microSD") : TR("Envoi raté", "Upload failed"));
  delay(1500);
  if (ok) ESP.restart();
  return true;
}
