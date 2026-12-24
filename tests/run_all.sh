#!/usr/bin/env bash
# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
set -e
cd "$(dirname "$0")/.."
python3 tests/test_studio.py
python3 mobile/build.py >/dev/null
if command -v node >/dev/null; then node --check mobile/dist/backend.js; node --check mobile/dist/sw.js; node --check mobile/dist/app.js; node --check mobile/dist/app2.js; fi
if command -v g++ >/dev/null; then
  tmp=$(mktemp -d)
  g++ -std=gnu++17 -Wall -Ifirmware/src tests/test_core.cpp firmware/src/core.cpp -o "$tmp/core"
  "$tmp/core"
  rm -rf "$tmp"
fi
echo "Tout est bon."
