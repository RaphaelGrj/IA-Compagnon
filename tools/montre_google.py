#!/usr/bin/env python3
"""Installe Porthole Pal sur une montre Google (Wear OS) et lui envoie un personnage, par le Wi-Fi.
Usage : montre_google.py associer CODE [adresse]  |  montre_google.py envoyer PERSONNAGE [adresse]"""
import io, os, platform, shutil, subprocess, sys, tempfile, time, urllib.request, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "studio"))
import server  # noqa: E402

APK = ROOT / "wear" / "porthole-pal-montre.apk"
APP = "fr.rbot.porthole"
DEST = "/sdcard/Android/data/%s/files/" % APP
EXE = "adb.exe" if os.name == "nt" else "adb"


def say(text):
    print(text, flush=True)


def stop(text):
    say(text)
    sys.exit(1)


def find_adb():
    local = ROOT / "tools" / "platform-tools" / EXE
    sdk = Path(os.environ.get("LOCALAPPDATA", "")) / "Android" / "Sdk" / "platform-tools" / EXE
    for c in (os.environ.get("PAL_ADB"), shutil.which("adb"), local, sdk):
        if c and Path(c).is_file():
            return str(c)
    name = {"Windows": "windows", "Darwin": "darwin"}.get(platform.system(), "linux")
    say("Premier usage : téléchargement de l'outil Android officiel de Google (platform-tools)...")
    try:
        with urllib.request.urlopen("https://dl.google.com/android/repository/platform-tools-latest-%s.zip" % name, timeout=120) as r:
            raw = r.read(80_000_000)
        with zipfile.ZipFile(io.BytesIO(raw)) as z:
            z.extractall(ROOT / "tools")
    except (OSError, zipfile.BadZipFile) as e:
        stop("Téléchargement impossible (%s). Vérifie la connexion Internet du PC." % e)
    if os.name != "nt":
        local.chmod(0o755)
    return str(local)


def adb(*args, check=True, quiet=False, timeout=600):
    try:
        r = subprocess.run([ADB, *args], capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=timeout)
    except subprocess.TimeoutExpired:
        stop("La montre ne répond pas. Réveille son écran et recommence.")
    out = (r.stdout + r.stderr).strip()
    if out and not quiet:
        say(out)
    if check and r.returncode:
        stop("La commande a échoué.")
    return out


def found(kind):
    """Adresses annoncées sur le Wi-Fi : « pairing » (écran d'association ouvert) ou « connect »."""
    for _ in range(5):
        lines = adb("mdns", "services", check=False, quiet=True).splitlines()
        hits = [p[-1] for p in (l.split() for l in lines) if len(p) >= 3 and "_adb-tls-%s" % kind in p[1]]
        if hits:
            return list(dict.fromkeys(hits))
        time.sleep(2)
    return []


def watches():
    serials = [p[0] for p in (l.split() for l in adb("devices", check=False, quiet=True).splitlines()[1:]) if len(p) == 2 and p[1] == "device"]
    return [s for s in serials if "watch" in adb("-s", s, "shell", "getprop", "ro.build.characteristics", check=False, quiet=True)]


def pair(code, address):
    addresses = [address] if address else found("pairing")
    if not addresses:
        stop("Montre introuvable. Sur la montre, laisse ouvert l'écran « Associer un appareil », ou recopie son adresse dans le Studio.")
    if len(addresses) > 1:
        stop("Plusieurs appareils attendent une association : recopie l'adresse affichée par la montre.")
    if "Successfully paired" not in adb("pair", addresses[0], code, check=False):
        stop("Association refusée : vérifie le code (il change à chaque fois).")
    say("Montre associée. Tu peux envoyer un personnage.")


def sequences_zip(doc, out):
    """Les animations du Studio (rig 2D ou 3D), rangées comme la montre les lit."""
    if doc.get("render") not in server.model.SEQ_DIRS:
        return False
    files, seq = server.seq_files(doc["id"]), server.seq_of(doc)
    if not seq:
        return False
    with zipfile.ZipFile(out, "w", zipfile.ZIP_STORED) as z:
        for anim, names in seq.items():
            for k, n in enumerate(names):
                z.write(files[n], "%s/%04d.png" % (anim, k + 1))
    return True


def send(pid, address):
    if not APK.is_file():
        stop("Fichier manquant : wear/porthole-pal-montre.apk")
    doc = server.load(pid)
    if not watches():
        for a in ([address] if address else found("connect")):
            adb("connect", a, check=False)
    ready = watches()
    if not ready:
        stop("Montre introuvable. Vérifie : même Wi-Fi que le PC, « Débogage sans fil » activé, écran allumé, association faite.")
    if len(ready) > 1:
        ready = [s for s in ready if s == address] or ready[:1]
    to = ("-s", ready[0])
    say("Installation de l'appli...")
    if "Success" not in adb(*to, "install", "-r", str(APK), check=False):
        stop("Installation refusée. Si l'appli est déjà là, désinstalle-la de la montre puis recommence.")
    start = (*to, "shell", "am", "start", "-n", APP + "/.Main")
    adb(*start, quiet=True)
    time.sleep(3)                                       # le premier lancement crée son dossier
    adb(*to, "shell", "am", "force-stop", APP, quiet=True)
    with tempfile.TemporaryDirectory() as tmp:
        who, anims = Path(tmp) / "personnage.zip", Path(tmp) / "animations.zip"
        who.write_bytes(server.export_bytes(pid))
        say("Envoi de « %s »..." % doc["name"])
        adb(*to, "push", str(who), DEST + who.name)
        if sequences_zip(doc, anims):
            say("Envoi de ses animations...")
            adb(*to, "push", str(anims), DEST + anims.name)
    adb(*start, quiet=True)
    say("« %s » est sur la montre." % doc["name"])


if __name__ == "__main__":
    if len(sys.argv) < 3 or sys.argv[1] not in ("associer", "envoyer"):
        stop(__doc__)
    ADB = find_adb()
    (pair if sys.argv[1] == "associer" else send)(sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else "")
