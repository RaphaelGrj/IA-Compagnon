// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Mise à jour du programme par Wi-Fi. La mémoire a deux emplacements : le nouveau programme s'écrit dans
// celui qui ne sert pas, et la carte ne bascule qu'une fois le fichier complet. Le compagnon n'est pas touché.
#include <WiFi.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Update.h>
#include "version.h"
#include "app.h"

#define SITE "https://raphaelgrj.github.io/IA-Compagnon/site/installer/"
extern const uint8_t caStart[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t caEnd[] asm("_binary_x509_crt_bundle_end");

const char *otaRun(void (*status)(const char *)) {
#ifdef BOARD_WATCH
  return TR("Pas encore de mise à jour Wi-Fi pour la montre.", "No Wi-Fi update for the watch yet.");   // surtout pas le programme du Porthole Pal
#endif
  if (WiFi.status() != WL_CONNECTED) return TR("Pas de Wi-Fi pour l'instant.", "No Wi-Fi right now.");
  NetworkClientSecure tls; tls.setCACertBundle(caStart, caEnd - caStart);   // certificat toujours vérifié
  HTTPClient http;
  http.setConnectTimeout(8000); http.setTimeout(15000);
  status(TR("Recherche...", "Checking..."));
  if (!http.begin(tls, SITE "manifest.json") || http.GET() != 200) { http.end(); return TR("Site injoignable.", "Site unreachable."); }
  std::string latest = jsonString(http.getString().c_str(), "version");
  http.end();
  if (latest.empty()) return TR("Site injoignable.", "Site unreachable.");
  if (!versionNewer(latest, FW_VERSION)) return TR("Déjà à jour (" FW_VERSION ").", "Already up to date (" FW_VERSION ").");
  if (!http.begin(tls, SITE "firmware.bin") || http.GET() != 200) { http.end(); return TR("Téléchargement impossible.", "Download failed."); }
  int size = http.getSize();
  if (size <= 0 || !Update.begin(size)) { http.end(); return TR("Fichier refusé.", "File refused."); }
  static int shown; shown = -1;
  static void (*report)(const char *); report = status;
  Update.onProgress([](size_t done, size_t total) {
    int pct = (int)(100ULL * done / total);
    if (pct / 5 != shown) { shown = pct / 5; char t[32]; snprintf(t, sizeof t, TR("Mise à jour %d %%", "Updating %d %%"), pct); report(t); }
  });
  size_t written = Update.writeStream(*http.getStreamPtr());
  http.end();
  if (written != (size_t)size || !Update.end()) { Update.abort(); return TR("Mise à jour interrompue.", "Update interrupted."); }
  return nullptr;                                          // réussie : redémarrer
}
