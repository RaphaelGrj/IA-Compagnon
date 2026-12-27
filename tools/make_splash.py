#!/usr/bin/env python3
# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
"""Prépare les textes de l'animation de démarrage (carte et Studio), en police Fredoka et Nunito.
Demande : pip install pillow fonttools brotli"""
import base64, io, re
from pathlib import Path
from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent


def text(woff2, size, s):
    f = TTFont(ROOT / "site" / "fonts" / woff2)
    f.flavor = None
    buf = io.BytesIO()
    f.save(buf)
    buf.seek(0)
    font = ImageFont.truetype(buf, size)
    box = font.getbbox(s)
    im = Image.new("L", (box[2] - box[0], box[3] - box[1]))
    ImageDraw.Draw(im).text((-box[0], -box[1]), s, font=font, fill=255)
    return im


masks = {"NAME": text("fredoka-latin-600-normal.woff2", 48, "Porthole Pal"),
         "COPY": text("nunito-latin-700-normal.woff2", 19, "© 2026 RaphaelGrj - R-Bot")}

out = ["// Généré par tools/make_splash.py — ne pas modifier à la main.", "#pragma once", "#include <stdint.h>"]
for k, im in masks.items():
    data = im.tobytes()
    out.append(f"#define SPLASH_{k}_W {im.width}\n#define SPLASH_{k}_H {im.height}")
    out.append(f"static const uint8_t SPLASH_{k}[] = {{")
    out += [",".join(map(str, data[i:i + 32])) + "," for i in range(0, len(data), 32)]
    out.append("};")
(ROOT / "firmware" / "src" / "splash_data.h").write_text("\n".join(out) + "\n", encoding="utf-8")


def url(im):
    rgba = Image.new("RGBA", im.size, (255, 255, 255, 0))
    rgba.putalpha(im)
    buf = io.BytesIO()
    rgba.save(buf, "PNG", optimize=True)
    return "data:image/png;base64," + base64.b64encode(buf.getvalue()).decode()


page = ROOT / "studio" / "index.html"
s = page.read_text(encoding="utf-8")
line = "const SPLASH_IMG = {" + ", ".join(f'{k}: {{ w: {im.width}, h: {im.height}, src: "{url(im)}" }}' for k, im in masks.items()) + "};"
s, n = re.subn(r"^const SPLASH_IMG = .*;$", lambda m: line, s, flags=re.M)
assert n == 1, "ligne SPLASH_IMG introuvable dans studio/index.html"
page.write_text(s, encoding="utf-8")
print({k: im.size for k, im in masks.items()})
