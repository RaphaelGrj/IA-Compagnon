#!/usr/bin/env python3
# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
"""Envoie un compagnon sur la carte microSD de la carte, par le câble USB. Usage : send_usb.py PORT IDENTIFIANT
La microSD reste dans la carte : le programme de la carte reçoit les fichiers et les y écrit."""
import struct, sys, time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import build_device  # noqa: E402

BLOCK = 4096


def pack(folder):
    """Paquet CPK1. /sd.txt en premier (destination), /c.txt en dernier : un envoi coupé ne laisse pas un compagnon à moitié."""
    files = [("/sd.txt", b"1")]
    files += [("/s/" + f.name, f.read_bytes()) for f in sorted((folder / "s").glob("*.spr"))]
    files += [("/" + n, (folder / n).read_bytes()) for n in ("h.txt", "c.txt") if (folder / n).stat().st_size]
    return b"CPK1" + b"".join(bytes([len(n)]) + n.encode() + struct.pack("<I", len(d)) + d for n, d in files) + b"\0"


def expect(s, start, seconds):
    """Attend la ligne de la carte qui commence par `start` (ou « FINI », qui arrête tout)."""
    end = time.time() + seconds
    while time.time() < end:
        line = s.readline().decode("utf-8", "replace").strip()
        if line.startswith(start) or line.startswith("FINI"):
            return line
    return ""


def send(s, data):
    s.reset_input_buffer()
    s.write(b"X %d\n" % len(data))
    line = expect(s, "PRET", 15)
    if line != "PRET":
        sys.exit("La carte ne répond pas à l'envoi. Envoie d'abord « programme + compagnon » : il faut le nouveau programme.")
    done = 0
    for i in range(0, len(data), BLOCK):
        s.write(data[i:i + BLOCK])
        line = expect(s, "OK", 90)          # le premier bloc attend l'effacement de l'ancien compagnon
        if line != "OK":
            break
        pct = min(100, (i + BLOCK) * 100 // len(data))
        if pct >= done + 10:
            done = pct
            print("%d %%" % pct, flush=True)
    if not line.startswith("FINI"):
        line = expect(s, "FINI", 60)
    return line


def main():
    try:
        import serial
    except ImportError:
        sys.exit("pyserial est introuvable : il s'installe avec PlatformIO (python -m pip install platformio)")
    port, pid = sys.argv[1], sys.argv[2]
    data = pack(build_device.build(pid))
    s, ready, end = None, False, time.time() + 45          # la carte redémarre peut-être : on patiente
    while time.time() < end and not ready:
        try:
            if s is None:
                s = serial.Serial()
                s.port, s.baudrate, s.timeout, s.write_timeout = port, 115200, 0.5, 20
                s.dtr = s.rts = False
                s.open()
            s.write(b"i\n")
            ready = expect(s, "COMPAGNON ", 1.5).startswith("COMPAGNON ")
        except OSError:
            s = None
            time.sleep(0.5)
    if not ready:
        sys.exit("La carte ne répond pas sur %s (câble, port occupé, ou programme pas encore envoyé)." % port)
    print("Envoi de %.2f Mo sur la microSD..." % (len(data) / 1048576), flush=True)
    line = send(s, data)
    s.close()
    if line != "FINI ok":
        sys.exit("Échec : " + (line[5:] or "la carte n'a pas confirmé") + ". Vérifie que la microSD est en place (format FAT32).")
    print("Reçu : la carte redémarre.")


if __name__ == "__main__":
    main()
