// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Où est rangé le compagnon : mémoire de la carte (LittleFS) ou carte microSD.
// La mémoire de la carte fait foi : son fichier /sd.txt dit « les images sont sur la microSD ».
// Le texte du compagnon y reste aussi : sans la microSD, il garde sa personnalité et un visage dessiné.
#pragma once
#include <FS.h>
#include <string>

bool sdReady();                     // une microSD lisible est là (essaie de la monter au besoin)
bool sdActive();                    // le compagnon installé est lu sur la microSD
void storageInit();                 // à appeler après LittleFS.begin()
fs::FS &storeFs(bool sd);
String storePath(bool sd, const char *path);        // sur la microSD, tout est dans le dossier /porthole
File storeOpen(const char *path, const char *mode = "r");   // dans le stockage actif
