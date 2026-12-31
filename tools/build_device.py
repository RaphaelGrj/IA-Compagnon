#!/usr/bin/env python3
# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
"""Prépare firmware/data (ce que la carte lit) pour un compagnon. Usage : build_device.py [identifiant] [--watch]"""
import json, shutil, struct, sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "studio"))
import model  # noqa: E402

# Partition des images moins 512 Ko gardés libres (message vocal, mise à jour, table des fichiers).
FS_MAX = 0x9F0000 - 512 * 1024
MIN_ZOOM = 0.7                                                  # en dessous, la qualité se verrait trop


def blocks(n):
    """La carte range les fichiers par blocs de 4 Ko."""
    return (n + 4095) // 4096 * 4096


def pack(im):
    """En-tête (cadre, position, taille), palette de 256 couleurs RGB565, un octet par pixel, puis transparence sur 4 bits."""
    cw, ch = im.size
    x, y, x2, y2 = im.getchannel("A").getbbox() or (0, 0, 1, 1)
    part = im.crop((x, y, x2, y2))
    q = part.convert("RGB").quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    pal = np.array((q.getpalette() or [])[:768] + [0] * (768 - len((q.getpalette() or [])[:768])), dtype=np.uint16).reshape(256, 3)
    rgb = ((pal[:, 0] >> 3) << 11) | ((pal[:, 1] >> 2) << 5) | (pal[:, 2] >> 3)
    alpha = ((np.array(part)[..., 3].astype(np.uint16) + 8) // 17).astype(np.uint8).ravel()
    if alpha.size % 2:
        alpha = np.append(alpha, 0)
    nib = (alpha[0::2] | (alpha[1::2] << 4)).astype(np.uint8)
    return struct.pack("<6H", cw, ch, x, y, *part.size) + rgb.astype("<u2").tobytes() + np.array(q, dtype=np.uint8).tobytes() + nib.tobytes()


def build(pid, root=ROOT, out=None, lang=None, sd=None, watch=False):
    if not model.ID_RE.match(pid):
        raise SystemExit("identifiant invalide")
    src = root / "companions" / pid
    d = json.loads((src / "companion.json").read_text(encoding="utf-8"))
    if sd:                                              # envoi à plusieurs : tout va sur la microSD
        d = dict(d, sd=True)
    if watch:                                           # la montre n'a pas de lecteur microSD
        d = dict(d, sd=False)
    c = model.normalize(dict(d, lang=lang) if lang else d)
    out = out or root / "firmware" / ("data_sd" if c["sd"] else "data")
    shutil.rmtree(out, ignore_errors=True)
    (out / "s").mkdir(parents=True)
    files = {p.stem: p for p in (src / "sprites").glob("*.png")}
    if c["render"] in model.SEQ_DIRS:
        files.update({p.stem: p for p in (src / model.SEQ_DIRS[c["render"]]).glob("r_*.png")})
    extra = 0
    for n in model.image_names(c):                      # objets, menu, jauges : l'image du compagnon, sinon celle de départ
        p = src / "sprites" / (n + ".png")
        p = p if p.is_file() else root / "studio" / "icons" / (n + ".png")
        if p.is_file():
            im = Image.open(p).convert("RGBA")
            if max(im.size) > model.ICON_SIDE:
                im.thumbnail((model.ICON_SIDE, model.ICON_SIDE), Image.LANCZOS)
            (out / "s" / (n + ".spr")).write_bytes(pack(im))
            extra += 1
    # Images des pièces du menu « Maison » : en pleine taille sur la microSD, réduites de moitié dans la mémoire de la carte.
    home = c["home"]
    for key in ["ensemble"] + [r["key"] for r in home["rooms"]] if home["enabled"] and home["rooms"] else []:
        p = src / "pieces" / (key + ".png")
        if p.is_file():
            im = Image.open(p).convert("RGBA")
            side = 466 if c["sd"] else 233
            im.thumbnail((side, side), Image.LANCZOS)
            (out / "s" / ("z_" + key + ".spr")).write_bytes(pack(im))
    (out / "h.txt").write_text(model.home_file(c), encoding="utf-8", newline="\n")
    # Le personnage prend la place qui reste ; si ça dépasse, ses images sont un peu réduites (et agrandies à l'écran).
    # Sur la microSD la place ne manque pas : les images ne sont jamais réduites.
    room = float("inf") if c["sd"] else FS_MAX - 32768 - sum(blocks(f.stat().st_size) for f in out.rglob("*") if f.is_file())
    base, side = model.SIZES[c["style"]][c["view"]][0], model.image_side(c)
    # Montre : l'écran ne fait que 240 points de large, des images réduites de moitié restent nettes. Si cela ne
    # suffit pas, les animations gardent leur durée avec moins d'images.
    zoom, floor, steps = (0.62, 0.45, (model.CARD_MS, 150, 225, 300, 450)) if watch and c["style"] == "3d" else (1.0, MIN_ZOOM, (model.CARD_MS,))
    first, step = zoom, 0
    while True:
        c["_card_ms"] = steps[step]
        used = sorted({f for n in c["expressions"] for f in model.card_frames(c, n, files)[1]})
        packed, size = {}, 0
        for n in used:
            im = Image.open(files[n]).convert("RGBA")
            big = max(im.size)
            target = max(1, round(min(base, big) * zoom))
            if side > base:        # microSD : tout à la même échelle, les anciennes images sont agrandies ici
                target = side if big >= base else round(big * side / base)
            if big != target:
                im = im.resize((max(1, round(im.width * target / big)), max(1, round(im.height * target / big))), Image.NEAREST if c["style"] == "pixel" else Image.LANCZOS)
            packed[n] = pack(im)
            size += blocks(len(packed[n]))
        if size <= room:
            break
        zoom *= (max(room, 0) / size) ** 0.5 * 0.995
        if zoom < floor and step + 1 < len(steps):
            step, zoom = step + 1, first
        elif zoom < floor:
            raise SystemExit("trop d'images pour la carte, même réduites. Retires-en (maximum %.1f Mo)." % (FS_MAX / 1048576))
    for n, data in packed.items():
        (out / "s" / (n + ".spr")).write_bytes(data)
    (out / "c.txt").write_text(model.device_file(c, set(files), zoom * side / base), encoding="utf-8", newline="\n")
    if watch and step:
        print("Montre : une image d'animation toutes les %d ms pour que tout tienne (tes fichiers ne sont pas modifiés)." % steps[step])
    if zoom < 1 and not watch:
        print("Images du personnage réduites de %d %% pour tenir sur la carte (tes fichiers ne sont pas modifiés)." % max(1, round((1 - zoom) * 100)))
    total = sum(f.stat().st_size for f in out.rglob("*") if f.is_file())
    print("%s : %d image(s) et %d icône(s), %.2f Mo pour la %s" % (c["name"], len(used), extra, total / 1048576, "microSD" if c["sd"] else "montre" if watch else "carte"))
    return out


if __name__ == "__main__":
    sys.path.insert(0, str(ROOT / "studio"))
    args = [a for a in sys.argv[1:] if a != "--watch"]
    pid = args[0] if args else None
    if not pid:
        import server
        pid = server.active()
    build(pid, watch="--watch" in sys.argv)
