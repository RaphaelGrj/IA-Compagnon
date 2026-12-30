// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Où sont rangés les personnages : mémoire de la carte (LittleFS) ou carte microSD.
// La mémoire de la carte fait foi : son fichier /sd.txt nomme le personnage lu sur la microSD.
// Son texte y reste aussi : sans la microSD, il garde sa personnalité et un visage dessiné.
// Sur la microSD, chaque personnage a son dossier : /porthole/<identifiant>.
#pragma once
#include <FS.h>
#include <string>
#include <vector>

struct Persona { String id, name; };

bool sdReady();                     // une microSD lisible est là (essaie de la monter au besoin)
bool sdActive();                    // le personnage installé est lu sur la microSD
String storeSlot();                 // son dossier sur la microSD ("" : il est dans la mémoire de la carte)
String slotOf(const String &id);    // nom de dossier d'un identifiant (16 caractères au plus)
void storageInit();                 // à appeler après LittleFS.begin()
fs::FS &storeFs(bool sd);
String storePath(bool sd, const char *path, const String &who = storeSlot());
File storeOpen(const char *path, const char *mode = "r");   // dans le stockage actif
String storeIdentity(bool sd, const String &path, String *title = nullptr);          // identifiant écrit dans un c.txt, "" sinon
std::vector<Persona> storeList();                           // les personnages de la microSD, par nom
String storeShown();                                        // dossier du personnage affiché
std::vector<String> storeImages(bool sd, const String &who);  // chemins complets de ses images
bool storeDelete(const String &who);                         // l'efface de la carte (redémarrer si c'était l'affiché)
bool storeSelect(const String &who);                        // en changer (redémarrer ensuite)
void storeRemoveImages(bool sd, const String &who);
bool storeCopy(bool fromSd, const String &from, bool toSd, const String &to);
bool storeKeepInternal(const String &incoming);             // met à l'abri sur la microSD le personnage de la mémoire
void storeMark(const String &who);                          // "" : le personnage est dans la mémoire de la carte
