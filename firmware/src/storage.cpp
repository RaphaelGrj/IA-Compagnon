// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
#include <LittleFS.h>
#include <SD_MMC.h>
#include "board_pins.h"
#include "storage.h"

static bool mounted = false, active = false;

bool sdReady() {
  if (mounted) return true;
  SD_MMC.setPins(PIN_SD_CLK, PIN_SD_CMD, PIN_SD_D0);
  mounted = SD_MMC.begin("/sdcard", true);        // une seule ligne de données ; jamais de formatage automatique
  if (mounted && SD_MMC.cardType() == CARD_NONE) { SD_MMC.end(); mounted = false; }
  return mounted;
}
bool sdActive() { return active; }
fs::FS &storeFs(bool sd) { return sd ? (fs::FS &)SD_MMC : (fs::FS &)LittleFS; }
String storePath(bool sd, const char *path) { return sd ? String("/porthole") + path : String(path); }
File storeOpen(const char *path, const char *mode) { return storeFs(active).open(storePath(active, path), mode); }
void storageInit() {
  active = LittleFS.exists("/sd.txt") && sdReady() && SD_MMC.exists("/porthole/c.txt");
}
