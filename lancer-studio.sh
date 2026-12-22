#!/usr/bin/env bash
# Lance Studio Compagnon (Linux / macOS). macOS : double-clic sur lancer-studio.command
cd "$(dirname "$0")"
command -v python3 >/dev/null || { echo "Python 3 est requis (https://www.python.org/downloads/)"; exit 1; }
python3 -c "import PIL, numpy, scipy" 2>/dev/null || python3 -m pip install -r requirements.txt
exec python3 studio/server.py
