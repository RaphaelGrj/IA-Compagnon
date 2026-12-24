#!/usr/bin/env python3
# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
"""Lit le journal série de la carte pendant N secondes (et l'affiche). Usage : serial_log.py PORT [secondes]
Ouvrir le port redémarre souvent la carte : on voit donc son démarrage (bilan de boot, fps, mémoire)."""
import sys, time
try:
    import serial
except ImportError:
    sys.exit("pyserial est introuvable : il s'installe avec PlatformIO (python -m pip install platformio)")
port = sys.argv[1]
dur = float(sys.argv[2]) if len(sys.argv) > 2 else 15
try:
    s = serial.Serial(port, 115200, timeout=0.5)
except Exception as e:  # noqa: BLE001
    sys.exit("Impossible d'ouvrir %s : %s\n(un autre programme, comme un moniteur série ou VS Code, utilise peut-être le port)" % (port, e))
t0 = time.time(); n = 0
try:
    s.dtr = False; s.rts = True; time.sleep(0.1); s.rts = False   # petit coup de reset pour revoir le démarrage
except Exception:  # noqa: BLE001
    pass
while time.time() - t0 < dur:
    line = s.readline()
    if line:
        n += 1
        print(line.decode("utf-8", "replace").rstrip(), flush=True)
if not n:
    print("(rien reçu : vérifie le câble USB de données, ou passe la carte en mode BOOT puis RESET)")
s.close()
