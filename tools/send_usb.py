#!/usr/bin/env python3
# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
"""Envoie un compagnon sur la carte microSD de la carte, par le câble USB. Usage : send_usb.py PORT IDENTIFIANT [IDENTIFIANT...]
La microSD reste dans la carte : le programme de la carte reçoit les fichiers et les y écrit."""
import struct, sys, time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import build_device  # noqa: E402

BLOCK = 4096


def pack(folder):
    """Paquet CPK1. /sd.txt en premier (destination), /c.txt en dernier : un envoi coupé ne laisse pas un compagnon à moitié."""
    line = next((l for l in (folder / "c.txt").read_text(encoding="utf-8").split("\n") if l.startswith("I\t")), "I\t1")
    files = [("/sd.txt", line.split("\t")[1][:16].encode())]           # son dossier sur la microSD
    files += [("/s/" + f.name, f.read_bytes()) for f in sorted((folder / "s").glob("*.spr"))]
    files += [("/" + n, (folder / n).read_bytes()) for n in ("h.txt", "c.txt") if (folder / n).stat().st_size]
    return b"CPK1" + b"".join(bytes([len(n)]) + n.encode() + struct.pack("<I", len(d)) + d for n, d in files) + b"\0"


def expect(s, start, seconds, heard=None):
    """Attend la ligne de la carte qui commence par `start` (ou « FINI », qui arrête tout).
    « ATTENTE » : la carte travaille encore, le délai repart. Les autres lignes sont gardées dans `heard`."""
    end = time.time() + seconds
    while time.time() < end:
        line = s.readline().decode("utf-8", "replace").strip()
        if line.startswith(start) or line.startswith("FINI"):
            return line
        if line == "ATTENTE":
            end = time.time() + seconds
        elif line and heard is not None:
            heard.append(line)
    return ""


def send(s, data):
    s.reset_input_buffer()
    s.write(b"X %d\n" % len(data))
    line = expect(s, "PRET", 15)
    if line != "PRET":
        sys.exit("La carte ne répond pas à l'envoi. Envoie d'abord « programme + compagnon » : il faut le nouveau programme.")
    done, heard, sent, begin, first = 0, [], 0, time.time(), 0
    try:
        for i in range(0, len(data), BLOCK):
            s.write(data[i:i + BLOCK])
            line = expect(s, "OK", 180 if i == 0 else 90, heard)   # le premier bloc attend l'effacement de l'ancien compagnon
            if line != "OK":
                break
            sent = min(len(data), i + BLOCK)
            if sent * 100 // len(data) >= done + 2:
                done = sent * 100 // len(data)
                rest = ""
                if first and sent > BLOCK:          # la durée du premier bloc (effacement) ne compte pas
                    rest = ", encore environ %d min" % max(1, round((len(data) - sent) * (time.time() - first) / (sent - BLOCK) / 60))
                print("%d %% (%.1f Mo, %d s%s)" % (done, sent / 1048576, time.time() - begin, rest), flush=True)
            first = first or time.time()
        if not line.startswith("FINI"):
            line = expect(s, "FINI", 180, heard)
    except OSError as e:
        line = ""
        heard.append("liaison USB coupée (la carte a sans doute redémarré) : %s" % e)
    if line != "FINI ok":
        print("Arrêt après %d octets sur %d, en %d s." % (sent, len(data), time.time() - begin))
        for h in heard[-12:]:
            print("  carte > " + h)
    return line


def wait_card(port, serial):
    """Ouvre le port et attend que la carte réponde (elle redémarre peut-être : on patiente)."""
    s, end = None, time.time() + 45
    while time.time() < end:
        try:
            if s is None:
                s = serial.Serial()
                s.port, s.baudrate, s.timeout, s.write_timeout = port, 115200, 0.5, 20
                s.dtr = s.rts = False
                s.open()
            s.write(b"i\n")
            if expect(s, "COMPAGNON ", 1.5).startswith("COMPAGNON "):
                return s
        except OSError:
            s = None
            time.sleep(0.5)
    sys.exit("La carte ne répond pas sur %s (câble, port occupé, ou programme pas encore envoyé)." % port)


def main():
    try:
        import serial
    except ImportError:
        sys.exit("pyserial est introuvable : il s'installe avec PlatformIO (python -m pip install platformio)")
    port, pids = sys.argv[1], sys.argv[2:]
    # Tout est préparé avant d'envoyer : une erreur dans un personnage n'arrête pas l'envoi à moitié.
    # À plusieurs, ils vont forcément sur la microSD (la mémoire de la carte n'en garde qu'un).
    packs = [(pid, pack(build_device.build(pid, sd=len(pids) > 1 or None))) for pid in pids]
    for i, (pid, data) in enumerate(packs):
        if i:
            time.sleep(5)          # la carte redémarre après chaque personnage
        s = wait_card(port, serial)
        print("Envoi de %s (%d/%d) : %.2f Mo sur la microSD..." % (pid, i + 1, len(packs), len(data) / 1048576), flush=True)
        line = send(s, data)
        s.close()
        if line != "FINI ok":
            sys.exit("Échec pour %s : %s. Vérifie que la microSD est en place (format FAT32)." % (pid, line[5:] or "la carte n'a pas confirmé"))
    print("Reçu : la carte redémarre.")


if __name__ == "__main__":
    main()
