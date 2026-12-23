#!/usr/bin/env bash
# Lance Studio Compagnon (Linux / macOS). macOS : double-clic sur lancer-studio.command
cd "$(dirname "$0")"
command -v python3 >/dev/null || { echo "Python 3 est requis (https://www.python.org/downloads/)"; exit 1; }
# Les bibliothèques vont dans un dossier .venv à côté du Studio : les Linux récents refusent « pip install » ailleurs.
[ -x .venv/bin/pip ] || python3 -m venv --clear .venv || { echo "Il manque le module venv : sudo apt install python3-venv"; exit 1; }
.venv/bin/python -c "import PIL, numpy, scipy, serial" 2>/dev/null || .venv/bin/python -m pip install -r requirements.txt pyserial || exit 1
exec .venv/bin/python studio/server.py "$@"
