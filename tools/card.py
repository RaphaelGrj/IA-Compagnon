#!/usr/bin/env python3
# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
"""Les personnages rangés sur la carte, par le câble USB.
Usage : card.py PORT list | save ID | delete ID | save-delete ID | restore FICHIER.cpk
Une sauvegarde est un paquet prêt à renvoyer sur la carte, rangé dans sauvegardes_carte/."""
import json, re, struct, sys, time, zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import send_usb  # noqa: E402

BACKUPS = ROOT / "sauvegardes_carte"            # reste chez toi : jamais dans git
ID_RE = re.compile(r"^[a-z0-9_]{1,16}$")
NAME_RE = re.compile(r"^[a-z0-9_]{1,16}-\d{8}-\d{6}\.cpk$")
FILE_RE = re.compile(r"^/(s/[A-Za-z0-9_.-]{1,60}|h\.txt|c\.txt)$")
OLD = "La carte ne répond pas à cette demande. Envoie d'abord « programme + compagnon » : il faut le nouveau programme."


def backups():
    return sorted((p.name for p in BACKUPS.glob("*.cpk") if NAME_RE.match(p.name)), reverse=True)


def line_of(s, seconds=10):
    end = time.time() + seconds
    while time.time() < end:
        line = s.readline().decode("utf-8", "replace").rstrip("\r\n")
        if line.startswith(("PERSO ", "F ", "C ", "FINI")):
            return line
    sys.exit(OLD)


def characters(s):
    s.reset_input_buffer()
    s.write(b"L\n")
    found = []
    while True:
        line = line_of(s)
        if line.startswith("FINI"):
            return found
        pid, shown, where, name = line[6:].split("\t", 3)
        if ID_RE.match(pid):
            found.append({"id": pid, "name": name, "shown": shown == "1", "where": where})


def read_exact(s, n):
    data, end = bytearray(), time.time() + 15
    while len(data) < n:
        part = s.read(n - len(data))
        if part:
            data += part
            end = time.time() + 15
        elif time.time() > end:
            sys.exit("La carte s'est arrêtée pendant la sauvegarde : rien n'a été effacé.")
    return bytes(data)


def download(s, pid):
    """Les fichiers du personnage, chacun vérifié."""
    s.reset_input_buffer()
    s.write(b"G %s\n" % pid.encode())
    files = []
    while True:
        line = line_of(s, 30)
        if line.startswith("FINI"):
            if line != "FINI ok" or not any(n == "/c.txt" for n, _ in files):
                sys.exit("Sauvegarde refusée par la carte (%s) : rien n'a été effacé." % (line[5:] or "?"))
            return files
        name, size = line[2:].split("\t")
        size, data = int(size), bytearray()
        if not FILE_RE.match(name) or size > 8 * 1024 * 1024:
            sys.exit("Réponse inattendue de la carte : rien n'a été effacé.")
        while len(data) < size:
            data += read_exact(s, min(1024, size - len(data)))
            s.write(b"k")
        line = line_of(s)
        if line[:2] != "C " or int(line[2:], 16) != zlib.crc32(data):
            sys.exit("Fichier abîmé pendant le transfert (%s) : rien n'a été effacé. Réessaie." % name)
        files.append((name, bytes(data)))
        if len(files) % 25 == 0:
            print("%d fichiers..." % len(files), flush=True)


def save(s, pid):
    files = [("/sd.txt", pid.encode()), *download(s, pid)]
    blob = b"CPK1" + b"".join(bytes([len(n)]) + n.encode() + struct.pack("<I", len(d)) + d for n, d in files) + b"\0"
    BACKUPS.mkdir(exist_ok=True)
    path = BACKUPS / ("%s-%s.cpk" % (pid, time.strftime("%Y%m%d-%H%M%S")))
    path.with_suffix(".tmp").write_bytes(blob)
    path.with_suffix(".tmp").replace(path)
    print("Sauvegardé sur le PC : sauvegardes_carte/%s (%.2f Mo)" % (path.name, len(blob) / 1048576), flush=True)
    return path


def delete(s, pid, gauges):
    s.reset_input_buffer()
    s.write(b"D %s%s\n" % (pid.encode(), b" g" if gauges else b""))
    line = line_of(s, 120)
    if line != "FINI ok":
        sys.exit("La carte n'a pas effacé %s (personnage absent, ou microSD retirée)." % pid)
    print("%s est effacé de la carte." % pid)


def main():
    try:
        import serial
    except ImportError:
        sys.exit("pyserial est introuvable : il s'installe avec PlatformIO (python -m pip install platformio)")
    port, action, what = sys.argv[1], sys.argv[2], (sys.argv[3] if len(sys.argv) > 3 else "")
    if action == "restore":
        if not NAME_RE.match(what) or not (BACKUPS / what).is_file():
            sys.exit("Sauvegarde introuvable.")
        data = (BACKUPS / what).read_bytes()
        if data[:4] != b"CPK1":
            sys.exit("Ce fichier n'est pas une sauvegarde de la carte.")
    elif action != "list" and not ID_RE.match(what):
        sys.exit("Identifiant de personnage invalide.")
    s = send_usb.wait_card(port, serial)
    try:
        if action == "list":
            print(json.dumps(characters(s), ensure_ascii=False))
        elif action == "save":
            save(s, what)
        elif action == "delete":
            delete(s, what, True)
        elif action == "save-delete":
            save(s, what)                       # effacé seulement si la sauvegarde est complète ; ses jauges restent sur la carte
            delete(s, what, False)
        elif action == "restore":
            print("Envoi de %s (%.2f Mo)..." % (what, len(data) / 1048576), flush=True)
            line = send_usb.send(s, data)
            if line != "FINI ok":
                sys.exit("Échec : %s. Vérifie que la microSD est en place." % (line[5:] or "la carte n'a pas confirmé"))
            print("Reçu : la carte redémarre.")
    finally:
        s.close()


if __name__ == "__main__":
    main()
