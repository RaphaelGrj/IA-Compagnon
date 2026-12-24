#!/usr/bin/env python3
# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
"""Prépare firmware/data (ce que la carte lit) pour un compagnon. Usage : build_device.py [identifiant]"""
import json, shutil, struct, sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "studio"))
import model  # noqa: E402

FS_MAX = int(0xCF0000 * 0.97)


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


def build(pid, root=ROOT, out=None):
    if not model.ID_RE.match(pid):
        raise SystemExit("identifiant invalide")
    src = root / "companions" / pid
    c = model.normalize(json.loads((src / "companion.json").read_text(encoding="utf-8")))
    out = out or root / "firmware" / "data"
    shutil.rmtree(out, ignore_errors=True)
    (out / "s").mkdir(parents=True)
    have = {p.stem for p in (src / "sprites").glob("*.png")}
    used = sorted({model.PREFIX[c["view"]] + f for x in c["expressions"].values() for f in x["frames"]} & have)
    side = model.SIZES[c["style"]][c["view"]][0]
    for n in used:
        im = Image.open(src / "sprites" / (n + ".png")).convert("RGBA")
        if max(im.size) > side:
            im.thumbnail((side, side), Image.NEAREST if c["style"] == "pixel" else Image.LANCZOS)
        (out / "s" / (n + ".spr")).write_bytes(pack(im))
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
    (out / "h.txt").write_text(model.home_file(c), encoding="utf-8", newline="\n")
    (out / "c.txt").write_text(model.device_file(c, set(used)), encoding="utf-8", newline="\n")
    total = sum(f.stat().st_size for f in out.rglob("*") if f.is_file())
    if total > FS_MAX:
        shutil.rmtree(out)
        raise SystemExit("trop d'images pour la carte : %.1f Mo (maximum %.1f Mo). Réduis leur taille ou leur nombre." % (total / 1048576, FS_MAX / 1048576))
    print("%s : %d image(s) et %d icône(s), %.2f Mo pour la carte" % (c["name"], len(used), extra, total / 1048576))
    return out


if __name__ == "__main__":
    sys.path.insert(0, str(ROOT / "studio"))
    pid = sys.argv[1] if len(sys.argv) > 1 else None
    if not pid:
        import server
        pid = server.active()
    build(pid)
