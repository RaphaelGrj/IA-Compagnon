#!/usr/bin/env python3
# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
"""Studio Compagnon — créer, modifier, essayer des compagnons et les envoyer sur la carte Waveshare.

Lancement : python3 studio/server.py   (page sur http://127.0.0.1:8766, rien n'est envoyé sur Internet)
Chaque compagnon est un dossier companions/<id>/ : companion.json + sprites/*.png.
Une sauvegarde est faite avant chaque changement (.studio_backups/, onglet Historique)."""
import argparse, base64, io, json, os, platform, re, secrets, shutil, subprocess, sys, tempfile, threading, time, webbrowser, zipfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse
import urllib.request

from PIL import Image

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import images, model  # noqa: E402

ROOT = HERE.parent
COMP = ROOT / "companions"
BACKUPS = ROOT / ".studio_backups"
ACTIVE_FILE = ROOT / ".studio_active"
TOKEN = secrets.token_hex(16)
LOCK = threading.Lock()
JOBS = {}


def configure(root):
    """Change de dossier de travail (tests)."""
    global ROOT, COMP, BACKUPS, ACTIVE_FILE
    ROOT = Path(root)
    COMP, BACKUPS, ACTIVE_FILE = ROOT / "companions", ROOT / ".studio_backups", ROOT / ".studio_active"


# ---------------------------------------------------------------- compagnons
def pdir(pid, must=True):
    if not isinstance(pid, str) or not model.ID_RE.match(pid):
        raise ValueError("identifiant de compagnon invalide")
    d = COMP / pid
    if must and not (d / "companion.json").is_file():
        raise ValueError("compagnon inconnu : %s" % pid)
    return d


def load(pid):
    return model.normalize(json.loads((pdir(pid) / "companion.json").read_text(encoding="utf-8")))


def write(doc, d=None):
    d = d or pdir(doc["id"], must=False)
    (d / "sprites").mkdir(parents=True, exist_ok=True)
    tmp = d / "companion.json.tmp"
    tmp.write_text(json.dumps(doc, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")
    tmp.replace(d / "companion.json")


def ids():
    return sorted(p.parent.name for p in COMP.glob("*/companion.json") if model.ID_RE.match(p.parent.name))


def active():
    cur = ACTIVE_FILE.read_text(encoding="utf-8").strip() if ACTIVE_FILE.exists() else ""
    all_ = ids()
    return cur if cur in all_ else ("generic" if "generic" in all_ else (all_[0] if all_ else ""))


def set_active(pid):
    pdir(pid)
    ACTIVE_FILE.write_text(pid, encoding="utf-8")


def sprites_of(pid):
    out = []
    for p in sorted((pdir(pid) / "sprites").glob("*.png")):
        with Image.open(p) as im:
            out.append({"name": p.stem, "w": im.width, "h": im.height})
    return out


_boxes = {}


def _area(path):
    """Surface utile d'une image (hors transparence), gardée en mémoire tant que le fichier ne change pas."""
    key = (str(path), path.stat().st_mtime_ns)
    if key not in _boxes:
        with Image.open(path) as im:
            box = im.convert("RGBA").getchannel("A").getbbox() or (0, 0, 1, 1)
            _boxes[key] = (box[2] - box[0], box[3] - box[1], max(im.size))
    return _boxes[key]


def seq_dir(pid):
    """Dossier des séquences du mode choisi (marionnette ou modèle 3D), ou None en image par image."""
    name = model.SEQ_DIRS.get(load(pid).get("render"))
    return pdir(pid) / name if name else None


def seq_files(pid):
    d = seq_dir(pid)
    return {p.stem: p for p in d.glob("r_*.png")} if d else {}


def seq_of(doc):
    """Séquences 3D présentes pour le mode d'affichage choisi : {animation: [noms d'image]}."""
    have = seq_files(doc["id"])
    out = {}
    for n in doc["expressions"]:
        names = model.frames_for(doc, n, have)[1]
        if names:
            out[n] = names
    return out


def api_seq_import(b):
    """Archive de tools/rendu_3d.py : un dossier par animation, images numérotées."""
    doc, d = load(b["id"]), pdir(b["id"])
    try:
        z = zipfile.ZipFile(io.BytesIO(from_url(b["zip"], 150_000_000)))
    except zipfile.BadZipFile:
        raise ValueError("ce fichier n'est pas une archive .zip valide")
    entries = [i for i in z.infolist() if not i.is_dir()]
    if len(entries) > 2500 or sum(i.file_size for i in entries) > 300_000_000:
        raise ValueError("archive trop volumineuse")
    found, ignored = {}, set()
    for i in entries:
        m = re.search(r"(?:^|/)([a-z][a-z0-9_]{0,30})/(\d{1,5})\.png$", i.filename)
        if m and m.group(1) in doc["expressions"] and len(model.seq_name(doc["view"], m.group(1), 0)) <= 35:
            found.setdefault(m.group(1), []).append((int(m.group(2)), i))
        else:
            ignored.add(i.filename[:40])
    if not found:
        raise ValueError("aucune animation reconnue dans cette archive (dossiers attendus : neutre/, marche/, parle/...)")
    anims = {}
    for n, items in found.items():                         # tout est vérifié avant de remplacer quoi que ce soit
        if len(items) > model.SEQ_MAX:
            raise ValueError("« %s » : %d images, %d au maximum" % (n, len(items), model.SEQ_MAX))
        anims[n] = [(i.filename[:60], z.read(i)) for _, i in sorted(items, key=lambda x: x[0])]
    return dict(write_sequences(doc, anims), ignored=len(ignored))


def write_sequences(doc, anims):
    if doc.get("render") not in model.SEQ_DIRS:
        raise ValueError("choisis d'abord « Animation 2D (rig) » ou « Animation 3D » dans l'onglet Images")
    """{animation: [(origine, png)]} -> fichiers de companions/<id>/seq2d ou seq3d, qui remplacent les précédents."""
    d, ready, side = pdir(doc["id"]), {}, model.image_side(doc)
    for n, items in anims.items():
        if not items or len(items) > model.SEQ_MAX:
            raise ValueError("« %s » : de 1 à %d images" % (n, model.SEQ_MAX))
        for k, (origin, raw) in enumerate(items):
            try:
                with Image.open(io.BytesIO(raw)) as im:
                    if im.format != "PNG" or max(im.size) > 1000:
                        raise ValueError
                    im = im.convert("RGBA")
            except Exception:
                raise ValueError("image invalide ou trop grande (1000 px max) : %s" % origin)
            im.thumbnail((side, side), Image.LANCZOS)
            buf = io.BytesIO()
            im.save(buf, "PNG")
            ready.setdefault(n, []).append((model.seq_name(doc["view"], n, k), buf.getvalue()))
    folder = d / model.SEQ_DIRS[doc["render"]]
    folder.mkdir(exist_ok=True)
    have = seq_files(doc["id"])
    for n, items in ready.items():
        for old in model.frames_for(doc, n, have)[1]:
            if old in have:
                have[old].unlink()
        for name, raw in items:
            (folder / (name + ".png")).write_bytes(raw)
    return {"animations": len(ready), "images": sum(len(v) for v in ready.values())}


def api_seq_save(b):
    """Images fabriquées par l'atelier marionnette."""
    doc = load(b["id"])
    anims = {}
    for n, urls in dict(b["anims"]).items():
        if n not in doc["expressions"] or len(model.seq_name(doc["view"], n, 0)) > 35:
            raise ValueError("animation inconnue : %s" % str(n)[:30])
        anims[n] = [("%s %d" % (n, k), from_url(u, 2_000_000)) for k, u in enumerate(urls[:model.SEQ_MAX + 1])]
    return write_sequences(doc, anims)


PUPPET_IMAGE = re.compile(r"(face|droite|gauche|dos|diag_d|diag_g)(__[a-z0-9_]{1,30})?")


def api_puppet_get(b):
    d = pdir(load(b["id"])["id"]) / "marionnette"
    f = d / "marionnette.json"
    images_ = {p.stem: "data:image/png;base64," + base64.b64encode(p.read_bytes()).decode() for p in sorted(d.glob("*.png")) if PUPPET_IMAGE.fullmatch(p.stem)}
    return {"data": json.loads(f.read_text(encoding="utf-8")) if f.is_file() else None, "images": images_}


def api_puppet_save(b):
    d = pdir(load(b["id"])["id"]) / "marionnette"
    text = json.dumps(dict(b["data"]), ensure_ascii=False)
    if len(text) > 200_000:
        raise ValueError("marionnette trop grande")
    pngs = {}
    for name, url in dict(b.get("images") or {}).items():
        if not PUPPET_IMAGE.fullmatch(name) or len(pngs) >= 40:
            raise ValueError("nom d'image invalide")
        pngs[name] = from_url(url, 4_000_000)
        if not pngs[name].startswith(b"\x89PNG"):
            raise ValueError("image invalide")
    d.mkdir(exist_ok=True)
    (d / "marionnette.json").write_text(text, encoding="utf-8")
    for old in d.glob("*.png"):                           # ce qui a été retiré dans l'atelier disparaît
        if PUPPET_IMAGE.fullmatch(old.stem) and old.stem not in pngs:
            old.unlink()
    for name, raw in pngs.items():
        (d / (name + ".png")).write_bytes(raw)
    return {}


def api_seq_delete(b):
    doc = load(b["id"])
    have = seq_files(doc["id"])
    for names in seq_of(doc).values():
        for n in names:
            have[n].unlink()


def budget(doc, sprites):
    """Place prise sur la carte par les images du mode choisi (format compact de tools/build_device.py)."""
    folder, side = COMP / doc["id"] / "sprites", model.SIZES[doc["style"]][doc["view"]][0]
    used = 32768
    files = {p.stem: p for p in folder.glob("*.png")}
    if doc.get("render") in model.SEQ_DIRS:
        files.update(seq_files(doc["id"]))
    for n in doc["expressions"]:
        for f in model.card_frames(doc, n, files)[1]:
            w, h, big = _area(files[f])
            k = min(1, side / big)
            used += (int(w * k * h * k * 1.5) + 526 + 4095) // 4096 * 4096
    for n in model.image_names(doc):
        p = folder / (n + ".png")
        p = p if p.is_file() else ROOT / "studio" / "icons" / (n + ".png")
        if p.is_file():
            w, h, big = _area(p)
            k = min(1, model.ICON_SIDE / big)
            used += (int(w * k * h * k * 1.5) + 526 + 4095) // 4096 * 4096
    return {"total": 0x9F0000 - 512 * 1024, "used": used, "sd": bool(doc.get("sd"))}


# ---------------------------------------------------------------- sauvegardes
def backup(label):
    BACKUPS.mkdir(exist_ok=True)
    base = time.strftime("%Y%m%d-%H%M%S") + "-" + (re.sub(r"[^a-z0-9]+", "-", label.lower()).strip("-")[:30] or "x")
    name, n = base + ".zip", 1
    while (BACKUPS / name).exists():
        n += 1
        name = "%s-%d.zip" % (base, n)
    with zipfile.ZipFile(BACKUPS / name, "w", zipfile.ZIP_DEFLATED) as z:
        for f in COMP.rglob("*"):
            if f.is_file() and not set(model.SEQ_DIRS.values()) & set(f.relative_to(COMP).parts):   # trop lourdes, et on peut les refaire
                z.write(f, f.relative_to(COMP).as_posix())
    for old in sorted(BACKUPS.glob("*.zip"), key=lambda p: p.stat().st_mtime)[:-40]:
        old.unlink()
    return name


def api_restore(b):
    p = BACKUPS / Path(b["name"]).name
    if not p.is_file():
        raise ValueError("sauvegarde introuvable")
    with zipfile.ZipFile(p) as z:
        members = [(m, z.read(m)) for m in z.namelist() if ".." not in m.split("/") and not m.startswith("/")]
    backup("avant-restauration")
    with tempfile.TemporaryDirectory(dir=ROOT) as keep:       # les séquences 3D ne sont pas dans les sauvegardes : on les garde
        for d in [x for name in model.SEQ_DIRS.values() for x in COMP.glob("*/" + name)]:
            shutil.move(str(d), Path(keep) / (d.parent.name + "." + d.name))
        shutil.rmtree(COMP, ignore_errors=True)
        for m, data in members:
            (COMP / m).parent.mkdir(parents=True, exist_ok=True)
            (COMP / m).write_bytes(data)
        for d in Path(keep).iterdir():
            pid, name = d.name.split(".")
            if (COMP / pid).is_dir():
                shutil.move(str(d), COMP / pid / name)


# ---------------------------------------------------------------- profils
def free_id(wanted):
    base = re.sub(r"[^a-z0-9]+", "_", wanted.lower().encode("ascii", "ignore").decode()).strip("_")[:17]
    if not model.ID_RE.match(base):
        base = "compagnon"
    cand, n = base, 1
    while (COMP / cand).exists():
        n += 1
        cand = "%s_%d" % (base, n)
    return cand


def api_new(b):
    name = str(b.get("name", "")).strip()
    if not name:
        raise ValueError("donne un nom au compagnon")
    source = b.get("source") or ""
    pid = free_id(name)
    backup("avant-nouveau-" + pid)
    if source:                                             # copie d'un compagnon existant (images comprises)
        doc = load(source)
        shutil.copytree(pdir(source) / "sprites", COMP / pid / "sprites")
    else:
        doc = model.normalize({"format": 1, "id": pid, "name": name})
    doc.update({"id": pid, "name": name[:30], "private": bool(b.get("private", doc["private"] if source else False))})
    if b.get("lang") in model.LANGS:
        doc["lang"] = b["lang"]
    write(model.normalize(doc))
    set_active(pid)
    return {"id": pid}


def api_select(b):
    set_active(b["id"])


def api_delete(b):
    d = pdir(b["id"])
    if len(ids()) < 2:
        raise ValueError("garde au moins un compagnon")
    backup("avant-suppression-" + d.name)
    shutil.rmtree(d)


def api_save(b):
    cur = load(b["id"])
    doc = model.normalize({**b["doc"], "format": 1, "id": cur["id"]})
    backup("modif-" + cur["id"])
    write(doc)


# ---------------------------------------------------------------- export / import
def data_url(mime, raw):
    return "data:%s;base64,%s" % (mime, base64.b64encode(raw).decode())


# ---------------------------------------------------------------- images des pièces (menu « Maison »)
PIECE_RE = re.compile(r"^(ensemble|p[0-9]{1,3})$")
HA_IMAGE_RE = re.compile(r"^/(api/image/serve|local)/[A-Za-z0-9_\-./%]{1,200}$")


def piece_path(pid, key):
    if not PIECE_RE.match(str(key)):
        raise ValueError("pièce inconnue")
    return pdir(pid) / "pieces" / (key + ".png")


def save_piece(pid, key, raw):
    dest = piece_path(pid, key)
    try:
        with Image.open(io.BytesIO(raw)) as im:
            if max(im.size) > 6000:
                raise ValueError
            im = im.convert("RGBA")
    except Exception:
        raise ValueError("image illisible ou trop grande")
    im.thumbnail((466, 466), Image.LANCZOS)
    dest.parent.mkdir(exist_ok=True)
    im.save(dest)


def api_room_image(b):
    if b.get("data"):
        save_piece(b["id"], b["key"], from_url(b["data"], 12_000_000))
    else:
        piece_path(b["id"], b["key"]).unlink(missing_ok=True)


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *a):
        return None


def api_room_fetch(b):
    """Va chercher une image de tableau de bord sur le Home Assistant de la personne (images servies sans jeton)."""
    url, path = str(b["url"]).rstrip("/"), str(b["path"])
    if not model.URL_RE.match(url) or not HA_IMAGE_RE.match(path) or ".." in path:
        raise ValueError("adresse d'image refusée")
    try:
        with urllib.request.build_opener(NoRedirect).open(url + path, timeout=10) as r:
            raw = r.read(12_000_001)
    except OSError as e:
        raise ValueError("image introuvable sur Home Assistant (%s)" % e)
    if len(raw) > 12_000_000:
        raise ValueError("image trop lourde")
    save_piece(b["id"], b["key"], raw)


def from_url(s, limit):
    raw = base64.b64decode(str(s).split(",", 1)[-1])
    if len(raw) > limit:
        raise ValueError("fichier trop lourd (%d Mo max)" % (limit // 1_000_000))
    return raw


def export_bytes(pid):
    doc, d = load(pid), pdir(pid)
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("companion.json", json.dumps(doc, ensure_ascii=False, indent=1))
        for f in sorted((d / "sprites").glob("*.png")):
            z.write(f, "sprites/" + f.name)
        puppet = d / "marionnette"                          # réglages et images de l'atelier marionnette
        if (puppet / "marionnette.json").is_file():
            z.write(puppet / "marionnette.json", "marionnette/marionnette.json")
            for f in sorted(puppet.glob("*.png")):
                if PUPPET_IMAGE.fullmatch(f.stem):
                    z.write(f, "marionnette/" + f.name)
        z.writestr("LISEZMOI.txt", "Compagnon « %s ».\nStudio Compagnon > Compagnons > Importer une archive.\nStudio Compagnon © 2026 RaphaelGrj - R-Bot. Tes images restent à toi.\n%s" %
                   (doc["name"], "PRIVÉ : usage personnel, ne pas publier.\n" if doc["private"] else ""))
    return buf.getvalue()


def api_export(b):
    pid = pdir(b["id"]).name
    return {"name": "compagnon-%s-%s.zip" % (pid, time.strftime("%Y%m%d")), "data": data_url("application/zip", export_bytes(pid))}


def api_import(b):
    try:
        z = zipfile.ZipFile(io.BytesIO(from_url(b["zip"], 60_000_000)))
    except zipfile.BadZipFile:
        raise ValueError("ce fichier n'est pas une archive .zip valide")
    entries = [i for i in z.infolist() if not i.is_dir()]
    if len(entries) > 1500 or sum(i.file_size for i in entries) > 150_000_000:
        raise ValueError("archive trop volumineuse")
    pngs, puppet, puppet_data = {}, {}, None
    for i in entries:
        if i.filename in ("companion.json", "LISEZMOI.txt"):
            continue
        if i.filename == "marionnette/marionnette.json":
            try:
                if i.file_size > 200_000:
                    raise ValueError
                puppet_data = json.loads(z.read(i).decode("utf-8"))
                if not isinstance(puppet_data, dict):
                    raise ValueError
            except (ValueError, RecursionError):
                raise ValueError("marionnette illisible")
            continue
        m = re.fullmatch(r"marionnette/([a-z0-9_]{1,40})\.png", i.filename)
        if m and PUPPET_IMAGE.fullmatch(m.group(1)):
            raw = z.read(i) if i.file_size <= 4_000_000 else b""
            if not raw.startswith(b"\x89PNG") or len(puppet) >= 40:
                raise ValueError("image de marionnette invalide")
            puppet[m.group(1)] = raw
            continue
        m = re.fullmatch(r"sprites/([a-z][a-z0-9_]{0,30})\.png", i.filename)
        if not m:
            raise ValueError("archive refusée : fichier inattendu « %s »" % i.filename[:60])
        pngs[m.group(1)] = z.read(i)
    if "companion.json" not in z.namelist():
        raise ValueError("ce n'est pas une archive de compagnon (companion.json manquant)")
    try:
        doc = model.normalize(json.loads(z.read("companion.json")))
    except (UnicodeDecodeError, json.JSONDecodeError):
        raise ValueError("companion.json illisible")
    for n, raw in pngs.items():                            # tout est vérifié avant d'écrire quoi que ce soit
        try:
            with Image.open(io.BytesIO(raw)) as im:
                if im.format != "PNG" or max(im.size) > 1000:
                    raise ValueError
                im.verify()
        except Exception:
            raise ValueError("image invalide ou trop grande (1000 px max) : %s" % n)
    pid, mode = doc["id"], b.get("mode") or "ask"
    if (COMP / pid).exists():
        if mode == "ask":
            return {"conflict": True, "id": pid, "name": doc["name"]}
        if mode == "new":
            pid = free_id(pid)
            noms = {load(i)["name"] for i in ids()}
            base, k = doc["name"][:25], 2
            while doc["name"] in noms:
                doc["name"], k = "%s (%d)" % (base, k), k + 1
        elif mode != "replace":
            raise ValueError("choix d'import inconnu")
    backup("avant-import-" + pid)
    doc["id"] = pid
    tmp = COMP / (".import-" + secrets.token_hex(4))
    try:
        write(doc, tmp)
        for n, raw in pngs.items():
            (tmp / "sprites" / (n + ".png")).write_bytes(raw)
        if puppet_data is not None:
            (tmp / "marionnette").mkdir()
            (tmp / "marionnette" / "marionnette.json").write_text(json.dumps(puppet_data, ensure_ascii=False), encoding="utf-8")
            for n, raw in puppet.items():
                (tmp / "marionnette" / (n + ".png")).write_bytes(raw)
        # ce que l'archive ne contient pas reste en place quand on remplace un compagnon
        for keep in ["seq3d", "pieces"] + (["marionnette", "seq2d"] if puppet_data is None else []):
            if (COMP / pid / keep).is_dir():
                shutil.copytree(COMP / pid / keep, tmp / keep)
        shutil.rmtree(COMP / pid, ignore_errors=True)
        tmp.rename(COMP / pid)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    set_active(pid)
    return {"id": pid}


# Liste blanche : seul ce qui fait partie du Studio est partagé (un fichier perso posé ailleurs ne part jamais).
PUBLIC_FILES = ["wear/porthole-pal-montre.apk", "tools/montre_google.py", "README.md", "LICENSE.md", "CLAUDE.md", ".gitignore", "requirements.txt", "Lancer-Studio.bat", "DEMARRER-ICI.txt", "lancer-studio.command",
                "lancer-studio.sh", "firmware/platformio.ini", "firmware/partitions.csv"]
PUBLIC_DIRS = ["docs/*.md", "docs/images/*.png", "studio/*.py", "studio/*.html", "studio/i18n.js", "studio/marionnette.js", "studio/marionnette-outils.js", "studio/prompt-personnage.js", "studio/ha-import.js", "studio/lang_en.json", "studio/icons/*.png", "tools/*.py", "firmware/src/*.cpp", "firmware/src/*.h", "tests/*.py", "tests/*.cpp", "tests/*.sh", "mobile/*.py", "mobile/*.js", "mobile/*.css"]


def api_public(b):
    """Archive du Studio sans aucun compagnon marqué « privé » : la version à partager."""
    public = [i for i in ids() if not load(i)["private"]]
    if not public:
        raise ValueError("aucun compagnon public : décoche « privé » sur au moins un")
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w", zipfile.ZIP_DEFLATED) as z:
        files = [ROOT / f for f in PUBLIC_FILES] + [p for g in PUBLIC_DIRS for p in sorted(ROOT.glob(g))]
        for p in files:
            if p.is_file():
                info = zipfile.ZipInfo.from_file(p, "studio-compagnon/" + p.relative_to(ROOT).as_posix())
                if p.suffix in (".sh", ".command"):
                    info.external_attr = 0o100755 << 16
                z.writestr(info, p.read_bytes(), zipfile.ZIP_DEFLATED)
        for pid in public:
            d = COMP / pid
            doc = load(pid)
            doc["home"]["rooms"] = []                       # le plan de chez toi ne part jamais dans la version publique
            z.writestr("studio-compagnon/companions/%s/companion.json" % pid, json.dumps(doc, ensure_ascii=False, indent=1))
            for f in sorted((d / "sprites").glob("*.png")):
                z.write(f, "studio-compagnon/companions/%s/sprites/%s" % (pid, f.name))
    return {"name": "studio-compagnon-public-%s.zip" % time.strftime("%Y%m%d"), "data": data_url("application/zip", buf.getvalue()), "included": public}


# ---------------------------------------------------------------- sprites
def spath(pid, name):
    if not isinstance(name, str) or not model.NAME_RE.match(name):
        raise ValueError("nom d'image invalide : minuscules, chiffres et _, commence par une lettre")
    return pdir(pid) / "sprites" / (name + ".png")


def process(b, data):
    return images.process_image(data, b.get("trim", True), b.get("rmbg", True), None, max_side=_side(b), tol=b.get("tol", 42), color=b.get("color"), nearest=bool(b.get("nearest")))


def _side(b):
    return max(32, min(466, int(b.get("max_side", 400))))


def api_sprite_preview(b):
    im = process(b, b["image"])
    buf = io.BytesIO()
    im.save(buf, "PNG")
    return {"image": data_url("image/png", buf.getvalue()), "size": im.size}


def api_sprite_save(b):
    """Une ou plusieurs images : {files: [{name, image}]}. Tout est préparé avant d'écrire."""
    files = b["files"]
    if not files or len(files) > 120:
        raise ValueError("entre 1 et 120 images")
    done = [(spath(b["id"], f["name"]), process(b, f["image"])) for f in files]
    backup("images-" + b["id"])
    for p, im in done:
        p.parent.mkdir(exist_ok=True)
        im.save(p, optimize=True)
    return {"done": [p.stem for p, _ in done]}


def api_sprite_delete(b):
    p = spath(b["id"], b["name"])
    if not p.is_file():
        raise ValueError("image inconnue")
    backup("suppression-" + p.stem)
    p.unlink()


def api_slice(b):
    return images.slice_sheet(b)


# ---------------------------------------------------------------- carte et tâches
def tools_available():
    pio = shutil.which("pio") or shutil.which("platformio")
    if not pio:
        for c in (Path.home() / ".platformio/penv/bin/pio", Path.home() / ".platformio/penv/Scripts/pio.exe"):
            if c.exists():
                pio = str(c)
    if not pio:
        import importlib.util
        if importlib.util.find_spec("platformio"):
            pio = "python -m platformio"
    return {"pio": pio, "gpp": bool(shutil.which("g++")), "code": bool(shutil.which("code")), "claude": bool(shutil.which("claude")),
            "os": platform.system(), "python": platform.python_version()}


def pio_cmd(*a):
    pio = tools_available()["pio"]
    if not pio:
        raise ValueError("PlatformIO est introuvable : onglet Carte, étape 1")
    base = [sys.executable, "-m", "platformio"] if pio == "python -m platformio" else [pio]
    return [*base, *a, "-d", str(ROOT / "firmware")]


def list_ports():
    try:
        from serial.tools import list_ports as lp
        out = [{"port": p.device, "desc": p.description or "", "esp": p.vid == 0x303A} for p in lp.comports()]
    except ImportError:
        out = []
        if tools_available()["pio"]:
            base = pio_cmd("device", "list", "--json-output")[:-2]
            try:
                r = subprocess.run(base, capture_output=True, text=True, timeout=60)
                out = [{"port": p["port"], "desc": p.get("description", ""), "esp": "303A" in p.get("hwid", "").upper()} for p in json.loads(r.stdout or "[]")]
            except (OSError, ValueError, subprocess.TimeoutExpired):
                pass
    return sorted(out, key=lambda x: (not x["esp"], x["port"]))


def valid_port(port):
    if not port or not any(p["port"] == port for p in list_ports()):
        raise ValueError("port inconnu ou carte débranchée (actualise la liste)")
    return port


def busy():
    return any(not j["done"] for j in JOBS.values())


CMD_RE = re.compile(r"^(i|c|r|t|e (%s))$" % "|".join(model.EVENT_IDS))


def api_board_cmd(b):
    """Parle à la carte : i (qui es-tu), e <événement>, t (mettre à l'heure), c (calibrer à plat), r (remettre les jauges)."""
    cmd = str(b.get("cmd", ""))
    if not CMD_RE.match(cmd):
        raise ValueError("commande inconnue")
    if busy():
        raise ValueError("une tâche est en cours : attends sa fin")
    port = valid_port(b.get("port"))
    try:
        import serial
    except ImportError:
        raise ValueError("pyserial manque : « python -m pip install pyserial »")
    if cmd == "t":
        cmd = "t %d" % (time.time() + (time.localtime().tm_gmtoff or 0))
    try:
        s = serial.Serial()
        s.port, s.baudrate, s.timeout = port, 115200, 0.25
        s.dtr = s.rts = False
        s.open()
        try:
            s.reset_input_buffer()
            s.write((cmd + "\n").encode())
            end, lines = time.time() + 2.0, []
            while time.time() < end:
                ln = s.readline().decode("utf-8", "replace").strip()
                if ln.startswith("COMPAGNON "):
                    lines.append(ln)
                    break
        finally:
            s.close()
    except OSError as e:
        raise ValueError("impossible d'ouvrir %s : %s" % (port, e))
    return {"reply": lines[0] if lines else ""}


CONFIG_KEYS = ("ssid", "pass", "ssid2", "pass2", "ville", "jeton", "type", "url", "mod", "cle", "surl", "smod", "scle", "voix", "turl", "tmod", "tvoix", "tcle")


def config_lines(fields):
    """Lignes à envoyer à la carte. Les valeurs ne sont ni gardées sur le PC ni écrites dans un journal."""
    lines = []
    for k in CONFIG_KEYS:
        v = str((fields or {}).get(k) or "")
        if not v:
            continue
        if "\n" in v or "\r" in v or len(v.encode()) > 600:
            raise ValueError("valeur trop longue ou sur plusieurs lignes : " + k)
        lines.append("P %s %s" % (k, v))
    if not lines:
        raise ValueError("rien à envoyer : remplis au moins un champ")
    return lines + ["P!"]


def api_config(b):
    """Wi-Fi, jeton Home Assistant et IA envoyés par le câble ; « test » : état de la carte ; « sound » : essai du son."""
    if busy():
        raise ValueError("une tâche est en cours : attends sa fin")
    action = b.get("action")
    lines = ["P?"] if action == "test" else ["s"] if action == "sound" else config_lines(b.get("fields"))
    port = valid_port(b.get("port"))
    try:
        import serial
    except ImportError:
        raise ValueError("pyserial manque : « python -m pip install pyserial »")
    try:
        s = serial.Serial()
        s.port, s.baudrate, s.timeout = port, 115200, 0.25
        s.dtr = s.rts = False
        s.open()
        try:
            s.reset_input_buffer()
            for ln in lines:
                s.write((ln + "\n").encode())
                s.flush()
                time.sleep(0.03)
            end = time.time() + 4.0
            while time.time() < end:
                ln = s.readline().decode("utf-8", "replace").strip()
                if ln.startswith("PARAM "):
                    return {"reply": ln[6:]}
        finally:
            s.close()
    except OSError as e:
        raise ValueError("impossible d'ouvrir %s : %s" % (port, e))
    return {"reply": ""}


def api_ports(b):
    return {"ports": list_ports()}


def api_card(b):
    """Les personnages rangés sur la carte, et les sauvegardes faites sur ce PC."""
    if busy():
        raise ValueError("une tâche est en cours : attends sa fin")
    found = None
    if b.get("port"):
        r = subprocess.run([sys.executable, str(ROOT / "tools/card.py"), valid_port(b["port"]), "list"], capture_output=True, encoding="utf-8",
                           errors="replace", env=dict(os.environ, PYTHONUTF8="1", PYTHONIOENCODING="utf-8"), timeout=90)
        if r.returncode:
            raise ValueError((r.stderr.strip().splitlines() or ["la carte ne répond pas"])[-1])
        found = json.loads(r.stdout.strip().splitlines()[-1])
    return {"characters": found, "backups": sorted((p.name for p in (ROOT / "sauvegardes_carte").glob("*.cpk")), reverse=True)}


def task_steps(task, port, pid, ids=None, target=None):
    if task.startswith("card_"):     # personnages déjà sur la carte
        action = {"card_save": "save", "card_delete": "delete", "card_save_delete": "save-delete", "card_restore": "restore"}.get(task)
        if not action:
            raise ValueError("tâche inconnue")
        if not re.match(r"^[a-z0-9_]{1,16}(-\d{8}-\d{6}\.cpk)?$", str(target or "")):
            raise ValueError("personnage ou sauvegarde inconnu")
        return [[sys.executable, str(ROOT / "tools/card.py"), valid_port(port), action, target]]
    ids = list(dict.fromkeys(ids or []))
    for i in ids:
        pdir(i)                      # chaque personnage coché doit exister
    if len(ids) == 1:
        pid = ids[0]
    build = [sys.executable, str(ROOT / "tools/build_device.py"), pid]
    pt = ["--upload-port", valid_port(port)] if port else []
    if task == "install_pio":
        return [[sys.executable, "-m", "pip", "install", "--upgrade", "platformio"]]
    if task.startswith("watch_"):     # Porthole Watch : un seul personnage, dans la mémoire de la montre
        build.append("--watch")
        if task == "watch_compile":
            return [build, pio_cmd("run", "-e", "montre")]
        if task not in ("watch_upload", "watch_data"):
            raise ValueError("tâche inconnue")
        program = [pio_cmd("run", "-e", "montre", "-t", "upload", *pt)] if task == "watch_upload" else []
        return [build, *program, pio_cmd("run", "-e", "montre", "-t", "uploadfs", *pt)]
    if task == "compile":
        return [build, pio_cmd("run", "-e", "compagnon")]
    if task in ("upload", "data"):
        program = [pio_cmd("run", "-e", "compagnon", "-t", "upload", *pt)] if task == "upload" else []
        if len(ids) > 1 or load(pid).get("sd"):          # microSD : le programme de la carte reçoit les fichiers par le câble
            return [*program, [sys.executable, str(ROOT / "tools/send_usb.py"), valid_port(port), *(ids if len(ids) > 1 else [pid])]]
        return [build, *program, pio_cmd("run", "-e", "compagnon", "-t", "uploadfs", *pt)]
    if task == "bringup":
        return [pio_cmd("run", "-e", "bringup", "-t", "upload", *pt)]
    if task == "serial":
        return [[sys.executable, str(ROOT / "tools/serial_log.py"), valid_port(port), "15"]]
    raise ValueError("tâche inconnue")


def run_job(job, steps):
    env = dict(os.environ, PYTHONUNBUFFERED="1", PYTHONIOENCODING="utf-8", PYTHONUTF8="1")
    try:
        for s in steps:
            job["lines"].append("$ " + " ".join([os.path.basename(s[0]), *s[1:]]).replace(str(ROOT) + os.sep, ""))
            p = subprocess.Popen(s, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding="utf-8", errors="replace", env=env)
            for line in p.stdout:
                job["lines"].append(line.rstrip())
            if p.wait():
                job["lines"].append("✖ échec (code %d)" % p.returncode)
                job["code"] = p.returncode
                return
        job["lines"].append("✔ terminé")
        job["code"] = 0
    except Exception as e:  # noqa: BLE001
        job["lines"].append("✖ " + str(e))
        job["code"] = 1
    finally:
        job["done"] = True


def wear_steps(task, b):
    """Porthole Pal sur une montre Google, par le Wi-Fi (voir tools/montre_google.py)."""
    address = str(b.get("address") or "").strip()
    if address and not re.fullmatch(r"\d{1,3}(\.\d{1,3}){3}:\d{2,5}", address):
        raise ValueError("adresse attendue sous la forme 192.168.1.20:37123")
    tool = [sys.executable, str(ROOT / "tools/montre_google.py")]
    extra = [address] if address else []
    if task == "wear_pair":
        code = str(b.get("code") or "").strip()
        if not re.fullmatch(r"\d{6}", code):
            raise ValueError("le code d'association a 6 chiffres")
        return [[*tool, "associer", code, *extra]]
    if task != "wear_send":
        raise ValueError("tâche inconnue")
    pid = pdir(b.get("id") or active()).name
    load(pid)
    return [[*tool, "envoyer", pid, *extra]]


def api_job(b):
    if busy():
        raise ValueError("une tâche est déjà en cours")
    if str(b["task"]).startswith("wear_"):
        steps = wear_steps(b["task"], b)
    else:
        steps = task_steps(b["task"], b.get("port"), pdir(b.get("id") or active()).name, b.get("ids"), b.get("target"))
    jid = secrets.token_hex(4)
    JOBS[jid] = {"lines": [], "done": False, "code": None}
    threading.Thread(target=run_job, args=(JOBS[jid], steps), daemon=True).start()
    return {"job": jid}


def api_assistant(b):
    import shlex
    if not shutil.which("claude"):
        raise ValueError("Claude Code n'est pas installé")
    backup("avant-assistant")
    system = platform.system()
    cmd = "cd %s && claude" % shlex.quote(str(ROOT))
    if system == "Windows":
        args = ["cmd", "/c", "start", "Assistant", "cmd", "/k", "cd /d \"%s\" && claude" % ROOT]
    elif system == "Darwin":
        args = ["osascript", "-e", 'tell application "Terminal" to do script "%s"' % cmd.replace("\\", "\\\\").replace('"', '\\"')]
    elif shutil.which("x-terminal-emulator"):
        args = ["x-terminal-emulator", "-e", "bash", "-lc", cmd]
    else:
        return {"command": cmd}
    subprocess.Popen(args, cwd=ROOT)
    return {"opened": True}


# ---------------------------------------------------------------- état
def icons():
    """Images de départ des objets, du menu et des jauges (celles du compagnon les remplacent)."""
    return {p.stem: data_url("image/png", p.read_bytes()) for p in sorted((ROOT / "studio" / "icons").glob("*.png"))}


def state():
    profiles = []
    for pid in ids():
        try:
            d, sp = load(pid), sprites_of(pid)
        except (ValueError, OSError):
            continue
        have = {s["name"] for s in sp}
        need = [n for n, i in model.VIEW_IMPORTANCE[d["view"]].items() if i == 1]
        done = sum(1 for n in need if any(model.PREFIX[d["view"]] + f in have for f in d["expressions"][n]["frames"]))
        profiles.append({"id": pid, "name": d["name"], "description": d["description"], "private": d["private"], "accent": d["accent"],
                         "sprites": len(sp), "done": done, "need": len(need)})
    pid = active()
    doc, sp = (load(pid), sprites_of(pid)) if pid else (None, [])
    return {"profiles": profiles, "active": pid, "doc": doc, "sprites": sp, "budget": budget(doc, sp) if doc else None, "seq": seq_of(doc) if doc else {},
            "pieces": sorted(p.stem for p in (COMP / pid / "pieces").glob("*.png") if PIECE_RE.match(p.stem)) if pid else [],
            "model": {"events": model.EVENTS, "expressions": model.EXPRESSIONS, "fx": model.FX, "sounds": model.SOUNDS, "when": model.WHEN, "talk": model.TALK,
                      "views": model.VIEW_IMPORTANCE, "prefix": model.PREFIX, "moves": model.MOVES, "anims": model.ANIMS, "sizes": model.SIZES, "boosts": model.BOOSTS, "ui_images": model.UI_IMAGES, "menu": model.MENU, "icons": icons(), "default_high": model.DEFAULT_HIGH,
                      "care_cats": model.CARE_CATS, "games": model.GAMES, "effects": model.EFFECTS, "default_care": model.DEFAULT_CARE, "default_drunk": model.DEFAULT_DRUNK},
            "tools": tools_available(), "backups": [p.name for p in sorted(BACKUPS.glob("*.zip"), key=lambda p: p.stat().st_mtime, reverse=True)] if BACKUPS.exists() else []}


POST = {"/api/new": api_new, "/api/select": api_select, "/api/delete": api_delete, "/api/save": api_save, "/api/export": api_export, "/api/import": api_import,
        "/api/public": api_public, "/api/room/image": api_room_image, "/api/room/fetch": api_room_fetch, "/api/sprites": api_sprite_save, "/api/sprite/preview": api_sprite_preview, "/api/sprite/delete": api_sprite_delete,
        "/api/slice": api_slice, "/api/grid": images.grid_sheet, "/api/backup": lambda b: {"name": backup("manuel")}, "/api/restore": api_restore, "/api/ports": api_ports,
        "/api/board": api_board_cmd, "/api/config": api_config, "/api/card": api_card, "/api/job": api_job, "/api/assistant": api_assistant,
        "/api/seq/import": api_seq_import, "/api/seq/delete": api_seq_delete,
        "/api/seq/save": api_seq_save, "/api/puppet/get": api_puppet_get, "/api/puppet/save": api_puppet_save}


class H(BaseHTTPRequestHandler):
    server_version = "StudioCompagnon"

    def log_message(self, *a):
        pass

    def _host_ok(self):
        return (self.headers.get("Host") or "").split(":")[0] in ("127.0.0.1", "localhost")

    def _send(self, code, body, ctype="application/json"):
        if isinstance(body, (dict, list)):
            body = json.dumps(body, ensure_ascii=False).encode()
        elif isinstance(body, str):
            body = body.encode()
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def _drain(self):
        """Lit la requête refusée avant de répondre : sinon Windows coupe la connexion (« Failed to fetch »)."""
        left = min(int(self.headers.get("Content-Length") or 0), 250_000_000)
        while left > 0:
            got = self.rfile.read(min(left, 1 << 20))
            if not got:
                break
            left -= len(got)

    def do_GET(self):
        if not self._host_ok():
            return self._send(403, {"error": "hôte refusé"})
        u = urlparse(self.path)
        if u.path == "/":
            return self._send(200, (HERE / "index.html").read_text(encoding="utf-8").replace("__TOKEN__", TOKEN), "text/html; charset=utf-8")
        if u.path == "/i18n.js":
            return self._send(200, (HERE / "i18n.js").read_text(encoding="utf-8"), "text/javascript; charset=utf-8")
        if u.path in ("/marionnette.js", "/marionnette-outils.js", "/prompt-personnage.js", "/ha-import.js"):
            return self._send(200, (HERE / u.path[1:]).read_text(encoding="utf-8"), "text/javascript; charset=utf-8")
        m = re.fullmatch(r"/img/([a-z][a-z0-9_]{1,19})/([a-z][a-z0-9_]{0,30})\.png", u.path)
        if m:
            f = COMP / m.group(1) / "sprites" / (m.group(2) + ".png")
            return self._send(200, f.read_bytes(), "image/png") if f.is_file() else self._send(404, {"error": "?"})
        m = re.fullmatch(r"/piece/([a-z][a-z0-9_]{1,19})/(ensemble|p[0-9]{1,3})\.png", u.path)
        if m:
            f = COMP / m.group(1) / "pieces" / (m.group(2) + ".png")
            return self._send(200, f.read_bytes(), "image/png") if f.is_file() else self._send(404, {"error": "?"})
        m = re.fullmatch(r"/seq/([a-z][a-z0-9_]{1,19})/(r_[a-z0-9_]{1,33})\.png", u.path)
        if m:
            with LOCK:
                f = seq_files(m.group(1)).get(m.group(2))
            return self._send(200, f.read_bytes(), "image/png") if f else self._send(404, {"error": "?"})
        if u.path.startswith("/api/"):
            if self.headers.get("X-Token") != TOKEN:
                return self._send(403, {"error": "jeton invalide"})
            if u.path == "/api/state":
                with LOCK:
                    return self._send(200, state())
            if u.path == "/api/job":
                q = parse_qs(u.query)
                j = JOBS.get(q.get("job", [""])[0])
                if not j:
                    return self._send(404, {"error": "tâche inconnue"})
                n = int(q.get("from", ["0"])[0])
                lines = j["lines"][n:]
                return self._send(200, {"lines": lines, "next": n + len(lines), "done": j["done"], "code": j["code"]})
        return self._send(404, {"error": "?"})

    def do_POST(self):
        if not self._host_ok() or self.headers.get("X-Token") != TOKEN:
            self._drain()
            return self._send(403, {"error": "refusé"})
        fn = POST.get(urlparse(self.path).path)
        if not fn:
            return self._send(404, {"error": "?"})
        try:
            n = int(self.headers.get("Content-Length") or 0)
            if n > (220_000_000 if self.path == "/api/seq/import" else 90_000_000):
                self._drain()
                raise ValueError("requête trop grosse")
            body = json.loads(self.rfile.read(n) or b"{}")
            with LOCK:
                res = fn(body)
            self._send(200, {"ok": True, **(res or {})})
        except KeyError as e:
            self._send(400, {"ok": False, "error": "champ manquant : %s" % e})
        except (ValueError, TypeError, AttributeError, OSError) as e:
            self._send(400, {"ok": False, "error": str(e)})
        except Exception as e:  # noqa: BLE001
            self._send(500, {"ok": False, "error": "erreur interne : %r" % e})


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=8766)
    ap.add_argument("--no-browser", action="store_true")
    a = ap.parse_args()
    srv = ThreadingHTTPServer(("127.0.0.1", a.port), H)
    url = "http://127.0.0.1:%d/" % a.port
    print("Studio Compagnon : %s   (Ctrl+C pour quitter)" % url)
    if not a.no_browser:
        threading.Timer(0.6, lambda: webbrowser.open(url)).start()
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
