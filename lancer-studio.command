#!/usr/bin/env bash
# Double-clic sur macOS : même préparation que sous Linux (bibliothèques dans .venv, rien d'autre n'est touché).
cd "$(dirname "$0")" || exit 1
if ! python3 -c "import venv" >/dev/null 2>&1; then
  echo "Python 3 n'est pas installé. La page de téléchargement s'ouvre : installe-le, puis relance ce fichier."
  open "https://www.python.org/downloads/" 2>/dev/null
  read -r -p "Appuie sur Entrée pour fermer. "
  exit 1
fi
bash ./lancer-studio.sh "$@" || read -r -p "Le Studio s'est arrêté sur une erreur. Appuie sur Entrée pour fermer. "
