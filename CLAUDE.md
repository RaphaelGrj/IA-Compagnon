# Studio Compagnon — guide pour l'assistant

Studio local (Python + une page HTML) pour créer un compagnon à écran rond et l'envoyer sur une carte Waveshare ESP32-S3-Touch-AMOLED-1.75. Réponds en français, simplement.

## Règles
1. Sauvegarde avant de modifier `companions/` (Studio → Historique, ou copie datée).
2. Ne publie rien et n'envoie rien sur la carte sans demande explicite.
3. Un compagnon « private » ne doit jamais entrer dans la version publique ni dans git.
4. Après des changements : `bash tests/run_all.sh`.
5. Après une modification faite hors du Studio : recharger la page (F5).

## Où est quoi
- `companions/<id>/companion.json` + `sprites/*.png` : un compagnon.
- `studio/` : `server.py` (serveur local), `index.html` (interface), `model.py` (événements, expressions, format), `images.py`.
- `tools/build_device.py` : prépare les données de la carte dans `firmware/data/`.
- `firmware/src/` : `core.cpp` (logique, testée sur PC), `main.cpp`, `draw.cpp`, `hw.cpp`. Images par mode : `nom.png` (visage), `p_nom.png` (portrait), `c_nom.png` (corps). Le visage de secours, la « vie au repos » (`lifeAt` / `life`) et les déplacements (`wanderAt` / `wander`, `moveAt`) existent en C++ et dans `index.html` : garder les deux identiques.
