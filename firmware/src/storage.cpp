// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
#include <algorithm>
#include <LittleFS.h>
#include <SD_MMC.h>
#include "board_pins.h"
#include <Arduino.h>
#include "storage.h"

static bool mounted = false, active = false;
static String slot;

bool sdReady() {
#ifdef BOARD_WATCH
  return false;                                   // pas de lecteur sur la montre
#else
  if (mounted) return true;
  SD_MMC.setPins(PIN_SD_CLK, PIN_SD_CMD, PIN_SD_D0);
  mounted = SD_MMC.begin("/sdcard", true);        // une seule ligne de données ; jamais de formatage automatique
  if (mounted && SD_MMC.cardType() == CARD_NONE) { SD_MMC.end(); mounted = false; }
  return mounted;
#endif
}
bool sdActive() { return active; }
String storeSlot() { return slot; }
String slotOf(const String &id) { return id.substring(0, 16); }
fs::FS &storeFs(bool sd) { return sd ? (fs::FS &)SD_MMC : (fs::FS &)LittleFS; }
String storePath(bool sd, const char *path, const String &who) { return sd ? String("/porthole/") + who + path : String(path); }
File storeOpen(const char *path, const char *mode) { return storeFs(active).open(storePath(active, path), mode); }

// La ligne « I <identifiant> <nom> » d'un c.txt.
static bool identity(bool sd, const String &path, String &id, String &name) {
  File f = storeFs(sd).open(path, "r");
  if (!f) return false;
  bool found = false;
  while (!found && f.available()) {
    String l = f.readStringUntil('\n');
    if (!l.startsWith("I\t")) continue;
    int tab = l.indexOf('\t', 2);
    id = l.substring(2, tab < 0 ? l.length() : tab);
    name = tab < 0 ? id : l.substring(tab + 1);
    name.trim();
    found = id.length() > 0;
  }
  f.close();
  return found;
}
String storeIdentity(bool sd, const String &path, String *title) {
  String id, name;
  if (!identity(sd, path, id, name)) return String();
  if (title) *title = name;
  return id;
}

bool storeCopy(bool fromSd, const String &from, bool toSd, const String &to) {
  File in = storeFs(fromSd).open(from, "r");
  if (!in) return false;
  File out = storeFs(toSd).open(to, "w");
  if (!out) return false;
  static uint8_t buf[1024];
  for (int n; (n = in.read(buf, sizeof buf)) > 0;) if (out.write(buf, n) != (size_t)n) return false;
  return true;
}

std::vector<String> storeImages(bool sd, const String &who) {
  std::vector<String> all;
  File dir = storeFs(sd).open(storePath(sd, "/s", who));
  if (!dir) return all;
  // le nom seul suffit : ouvrir chaque fichier prend des minutes sur une microSD qui en a des centaines
  for (String p = dir.getNextFileName(); p.length(); p = dir.getNextFileName()) {
    all.push_back(p);
    if (all.size() % 50 == 0) Serial.println("ATTENTE");   // le PC sait que la carte travaille encore
  }
  dir.close();
  return all;
}

void storeRemoveImages(bool sd, const String &who) {
  int n = 0;
  for (const String &p : storeImages(sd, who)) {   // la liste d'abord : plus rapide avec des centaines d'images
    storeFs(sd).remove(p);
    if (++n % 10 == 0) Serial.println("ATTENTE");
  }
}

void storeMark(const String &who) {
  if (!who.length()) { LittleFS.remove("/sd.txt"); return; }
  File m = LittleFS.open("/sd.txt", "w");
  if (m) { m.print(who); m.close(); }
}

// Avant de passer à un autre : le personnage installé dans la mémoire de la carte est copié sur la microSD.
bool storeKeepInternal(const String &incoming) {
  if (LittleFS.exists("/sd.txt")) return true;    // il est déjà sur la microSD
  String id = storeIdentity(false, "/c.txt");
  if (!id.length() || slotOf(id) == incoming) return true;
  String who = slotOf(id);
  SD_MMC.mkdir("/porthole"); SD_MMC.mkdir("/porthole/" + who); SD_MMC.mkdir(storePath(true, "/s", who));
  File dir = LittleFS.open("/s");
  if (dir) for (File e = dir.openNextFile(); e; e = dir.openNextFile())
    if (!storeCopy(false, e.path(), true, storePath(true, "/s/", who) + e.name())) return false;
  if (LittleFS.exists("/h.txt") && !storeCopy(false, "/h.txt", true, storePath(true, "/h.txt", who))) return false;
  return storeCopy(false, "/c.txt", true, storePath(true, "/c.txt", who));    // en dernier : c'est lui qui le fait apparaître
}

// Ancien rangement (un seul personnage, directement dans /porthole) : il prend son dossier.
static void migrate() {
  String id = SD_MMC.exists("/porthole/c.txt") ? storeIdentity(true, "/porthole/c.txt") : String();
  if (!id.length()) return;
  String dir = "/porthole/" + slotOf(id);
  SD_MMC.mkdir(dir);
  for (const char *n : {"/s", "/h.txt", "/c.txt"}) {
    String from = String("/porthole") + n;
    if (SD_MMC.exists(from)) SD_MMC.rename(from, dir + n);
  }
}

void storageInit() {
  active = false; slot = "";
  if (sdReady()) migrate();
  File m = LittleFS.open("/sd.txt", "r");
  if (!m) return;
  slot = m.readStringUntil('\n'); slot.trim(); m.close();
  if (slot == "1") {                              // ancienne marque : la copie gardée dit de qui il s'agit
    String id = storeIdentity(false, "/c.txt");
    if (id.length()) { slot = slotOf(id); if (sdReady()) storeMark(slot); }
  }
  active = slot.length() && sdReady() && SD_MMC.exists(storePath(true, "/c.txt"));
}

std::vector<Persona> storeList() {
  std::vector<Persona> all;
  if (!sdReady()) return all;
  File dir = SD_MMC.open("/porthole");
  if (!dir) return all;
  for (File e = dir.openNextFile(); e; e = dir.openNextFile()) {
    if (!e.isDirectory()) continue;
    String folder = e.name(), id, name;
    if (identity(true, storePath(true, "/c.txt", folder), id, name)) all.push_back({folder, name});
  }
  std::sort(all.begin(), all.end(), [](const Persona &a, const Persona &b) { return strcmp(a.name.c_str(), b.name.c_str()) < 0; });
  return all;
}

bool storeSelect(const String &who) {
  if (!sdReady() || !SD_MMC.exists(storePath(true, "/c.txt", who))) return false;
  if (!storeKeepInternal(who)) return false;      // carte pleine : on ne perd rien, on ne change pas
  storeRemoveImages(false, "");
  LittleFS.remove("/h.txt");
  storeCopy(true, storePath(true, "/h.txt", who), false, "/h.txt");
  if (!storeCopy(true, storePath(true, "/c.txt", who), false, "/c.txt")) return false;
  storeMark(who);
  slot = who; active = true;
  return true;
}

String storeShown() { return slot.length() ? slot : slotOf(storeIdentity(false, "/c.txt")); }

bool storeDelete(const String &who) {
  if (!who.length() || (LittleFS.exists("/sd.txt") && !sdReady())) return false;   // sans la microSD, il ne serait effacé qu'à moitié
  bool shown = who == storeShown();
  bool inMemory = who == slotOf(storeIdentity(false, "/c.txt"));
  bool onSd = sdReady() && SD_MMC.exists(storePath(true, "/c.txt", who));
  if (!inMemory && !onSd) return false;
  if (onSd) {
    for (const char *n : {"/c.txt", "/h.txt", "/c.txt.tmp", "/h.txt.tmp"}) SD_MMC.remove(storePath(true, n, who));   // c.txt d'abord : il disparaît de la liste
    storeRemoveImages(true, who);
    SD_MMC.rmdir(storePath(true, "/s", who));
    SD_MMC.rmdir("/porthole/" + who);
  }
  if (inMemory) {
    for (const char *n : {"/c.txt", "/h.txt", "/sd.txt"}) LittleFS.remove(n);
    storeRemoveImages(false, "");
  }
  if (shown) {                                    // le premier qui reste prend sa place ; sinon la carte attend un envoi
    slot = ""; active = false;
    std::vector<Persona> rest = storeList();
    if (!rest.empty()) storeSelect(rest[0].id);
  }
  return true;
}
