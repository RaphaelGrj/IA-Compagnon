#!/usr/bin/env python3
# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
"""Construit l'appli téléphone dans mobile/dist/ : la page du Studio PC + le moteur en JavaScript.
Ne contient que les compagnons publics (les privés s'importent en .zip depuis le téléphone)."""
import hashlib, io, json, shutil, sys, zipfile
from pathlib import Path

from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(ROOT / "studio"))
import anims, model, server  # noqa: E402


def sub(s, old, new):
    if old not in s:
        raise SystemExit("la page du Studio a changé, repère introuvable : " + old[:60])
    return s.replace(old, new, 1)


def between(s, start, end, new):
    a, b = s.index(start), s.index(end)
    return s[:a] + new + s[b:]


def page():
    s = (ROOT / "studio" / "index.html").read_text(encoding="utf-8")
    ui = (HERE / "ui.js").read_text(encoding="utf-8")
    s = between(s, "async function api(path, body, again)", "function toast(", "const api = Backend.api;\n")
    s = between(s, "const imgUrl = n =>", "const VIEWS = [", "const imgUrl = n => Backend.url(`${D.id}/${PFX()}${n}`);\nconst rawUrl = n => Backend.url(`${D.id}/${n}`);\n")
    s = between(s, "function download(r)", "function picker(", "function download(r) { const a = document.createElement(\"a\"), u = URL.createObjectURL(r.blob); a.href = u; a.download = r.name; document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(u), 60000); }\n")
    s = between(s, "function vAide()", "load().catch(", "")
    s = between(s, "/* ---------- Carte ---------- */", "function vHisto()", ui)
    s = sub(s, "src: seq ? `/seq/${D.id}/${n}.png?${aid}` : imgUrl(n)", "src: seq ? Backend.url(`${D.id}/seq/${D.render}/${n}`) : imgUrl(n)")
    s = sub(s, "Enregistrer (Ctrl+S)", "Enregistrer")
    s = sub(s, '["carte", "Carte Waveshare"]', '["carte", "Carte"]')
    s = sub(s, '<script src="ha-import.js"></script>\n', "")
    s = sub(s, '["wear", "Montre Google"], ', "")          # l\'envoi à la montre passe par le PC
    s = sub(s, "wear: vWear, ", "")
    s = sub(s, "</style>", (HERE / "mobile.css").read_text(encoding="utf-8") + "</style>")
    s = sub(s, "</title>", '</title>\n<link rel="manifest" href="manifest.webmanifest"><link rel="icon" href="icon-192.png"><meta name="theme-color" content="#ffffff">')
    s = sub(s, "<script>", '<script src="data.js"></script>\n<script src="icons.js"></script>\n<script src="backend.js"></script>\n<script>')
    s = sub(s, 'let TOKEN = "__TOKEN__";\n', 'if ("serviceWorker" in navigator) navigator.serviceWorker.register("sw.js");\n')
    return s


def light(raw):
    """Même archive, images en palette : quatre fois moins à télécharger."""
    src, out = zipfile.ZipFile(io.BytesIO(raw)), io.BytesIO()
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for n in src.namelist():
            d = src.read(n)
            if n.endswith(".png"):
                b = io.BytesIO()
                Image.open(io.BytesIO(d)).convert("RGBA").quantize(256, method=Image.Quantize.FASTOCTREE).save(b, "PNG", optimize=True)
                d = b.getvalue()
            z.writestr(n, d)
    return out.getvalue()


def icon(n):
    """Le hublot du logo Porthole Pal (mêmes proportions que l'animation de démarrage)."""
    side = 2048
    im = Image.new("RGBA", (side, side), "#ffffff")
    d = ImageDraw.Draw(im)
    for k, color in ((1, "#ff7a1f"), (.59, "#ffffff"), (.47, "#262932")):
        r = side * .34 * k                              # dans la zone sûre d'une icône ronde
        d.ellipse((side / 2 - r, side / 2 - r, side / 2 + r, side / 2 + r), fill=color)
    return im.resize((n, n), Image.LANCZOS)


def pages(out, base):
    """Variante pour l'hébergement en ligne : les gros fichiers et les images viennent du site du projet (GitHub Pages).

    Ils sont copiés dans site/appli/ ; il faut donc pousser le dépôt AVANT de mettre l'appli en ligne.
    """
    pub = ROOT / "site" / "appli"
    pub.mkdir(parents=True, exist_ok=True)
    def url(path, data):
        return base + path + "?v=" + hashlib.sha1(data).hexdigest()[:10]
    ext = []
    for name in ("generic.zip", "icon-192.png", "icon-512.png"):
        data = (out / name).read_bytes()
        (pub / name).write_bytes(data)
        u = url("site/appli/" + name, data)
        ext.append(u)
        for f in ("backend.js", "index.html", "manifest.webmanifest"):
            t = (out / f).read_text(encoding="utf-8")
            (out / f).write_text(t.replace('"%s"' % name, '"%s"' % u), encoding="utf-8")
        (out / name).unlink()
    icons = {p.stem: url("studio/icons/" + p.name, p.read_bytes()) for p in sorted((ROOT / "studio" / "icons").glob("*.png"))}
    (out / "icons.js").write_text("window.MODEL.icons = %s;\n" % json.dumps(icons), encoding="utf-8")
    lang = url("studio/i18n.js", (out / "i18n.js").read_bytes())
    t = (out / "index.html").read_text(encoding="utf-8")
    (out / "index.html").write_text(sub(t, '<script src="i18n.js"></script>', '<script src="%s"></script>' % lang), encoding="utf-8")
    (out / "i18n.js").unlink()
    ext += [lang] + list(icons.values())
    # L'atelier marionnette, chargé à la demande, vient lui aussi du site (les outils d'abord : l'atelier les appelle).
    for name, users in (("marionnette-outils.js", ["marionnette.js"]), ("marionnette.js", sorted(p.name for p in out.glob("app*.js")))):
        data = (out / name).read_bytes()
        (pub / name).write_bytes(data)
        u = url("site/appli/" + name, data)
        old = 'S.model.phone ? "%s"' % name
        found = [f for f in users if old in (out / f).read_text(encoding="utf-8")]
        if not found:
            raise SystemExit("la page du Studio a changé, repère introuvable : " + old)
        for f in found:
            (out / f).write_text((out / f).read_text(encoding="utf-8").replace(old, 'S.model.phone ? "%s"' % u), encoding="utf-8")
        ext.append(u)
        (out / name).unlink()
    html = (out / "index.html").read_text(encoding="utf-8")   # le code et le style aussi : seules la page et sa mise en cache restent hébergées
    for p in sorted(out.iterdir()):
        if p.suffix not in (".js", ".css") or '"%s"' % p.name not in html:               # chargés à la demande (atelier marionnette) : restent à côté de la page
            continue
        data = p.read_bytes()
        (pub / p.name).write_bytes(data)
        u = url("site/appli/" + p.name, data)
        attr = "href" if p.suffix == ".css" else "src"
        html = sub(html, '%s="%s"' % (attr, p.name), '%s="%s"' % (attr, u))
        ext.append(u)
        p.unlink()
    (out / "index.html").write_text(html, encoding="utf-8")
    files = sorted(p.name for p in out.iterdir() if p.name != "sw.js")
    version = hashlib.sha1(b"".join((out / f).read_bytes() for f in files) + "".join(ext).encode()).hexdigest()[:10]
    sw = (out / "sw.js").read_text(encoding="utf-8")
    a, b = sw.index('const V = '), sw.index('self.addEventListener("install"')
    sw = sw[:a] + 'const V = "compagnon-%s", F = %s;\n' % (version, json.dumps(["./"] + files + ext)) + sw[b:]
    origin = "/".join(base.split("/")[:3])
    sw = sub(sw, "new URL(e.request.url).origin === location.origin", '[location.origin, "%s"].includes(new URL(e.request.url).origin)' % origin)
    (pub / "sw-liste.js").write_text(sw, encoding="utf-8")        # la page hébergée n'a qu'une ligne à changer à chaque version
    (out / "sw.js").write_text('importScripts("%s");\n' % url("site/appli/sw-liste.js", sw.encode()), encoding="utf-8")


def build(out=HERE / "dist"):
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    data = {"events": model.EVENTS, "expressions": model.EXPRESSIONS, "fx": model.FX, "sounds": model.SOUNDS, "when": model.WHEN, "talk": model.TALK,
            "views": model.VIEW_IMPORTANCE, "prefix": model.PREFIX, "moves": model.MOVES, "anims": anims.ANIMS, "sizes": model.SIZES, "default_move": model.DEFAULT_MOVE, "default_expr": model.DEFAULT_EXPR, "care_cats": model.CARE_CATS, "item_sounds": model.ITEM_SOUNDS, "cat_sounds": model.CAT_SOUNDS, "games": model.GAMES, "effects": model.EFFECTS, "fr_en": model.FR_EN, "default_care": model.DEFAULT_CARE, "default_drunk": model.DEFAULT_DRUNK, "boosts": model.BOOSTS, "ui_images": model.UI_IMAGES, "since_v2": model.SINCE_V2, "since_v3": model.SINCE_V3, "since_v4": model.SINCE_V4, "since_v5": model.SINCE_V5, "default_jokes": model.DEFAULT_JOKES, "default_riddles": model.DEFAULT_RIDDLES, "default_high": model.DEFAULT_HIGH, "menu": model.MENU, "default_bond": model.DEFAULT_BOND, "default_reminders": model.DEFAULT_REMINDERS, "default_phrases": model.DEFAULT_PHRASES, "phone": True}
    (out / "data.js").write_text("window.MODEL = %s;\n" % json.dumps(data, ensure_ascii=False), encoding="utf-8")
    server.configure(ROOT)
    shutil.copy(ROOT / "LICENSE.md", out / "LICENSE.md")
    (out / "icons.js").write_text("window.MODEL.icons = %s;\n" % json.dumps(server.icons()), encoding="utf-8")
    shutil.copy(ROOT / "studio" / "i18n.js", out / "i18n.js")
    (out / "index.html").write_text(page(), encoding="utf-8")
    shutil.copy(HERE / "backend.js", out / "backend.js")
    shutil.copy(ROOT / "studio" / "prompt-personnage.js", out / "prompt-personnage.js")
    shutil.copy(ROOT / "studio" / "marionnette.js", out / "marionnette.js")
    shutil.copy(ROOT / "studio" / "marionnette-outils.js", out / "marionnette-outils.js")
    public = []
    for d in sorted((ROOT / "companions").iterdir()):
        if (d / "companion.json").is_file() and d.name == "generic":
            server.configure(ROOT)
            if not server.load(d.name)["private"]:
                (out / "generic.zip").write_bytes(light(server.export_bytes(d.name)))
                public.append(d.name)
    if public != ["generic"]:
        raise SystemExit("le compagnon public « generic » est introuvable")
    html = (out / "index.html").read_text(encoding="utf-8")
    a, b = html.index("<style>"), html.index("</style>")
    (out / "style.css").write_text(html[a + 7:b], encoding="utf-8")
    html = html[:a] + '<link rel="stylesheet" href="style.css">' + html[b + 8:]
    a, b = html.rindex("<script>"), html.rindex("</script>")
    js = html[a + 8:b]
    parts, rest = [], js                                 # plusieurs fichiers de moins de 64 Ko : chacun se met en ligne seul
    while len(rest.encode()) > 60000:
        cut = rest.rfind("\n/* ---------- ", 1, len(rest.encode()[:60000].decode(errors="ignore")))
        if cut <= 0:
            raise SystemExit("une partie de la page dépasse 60 Ko : ajoute un repère « /* ---------- » dedans")
        parts.append(rest[:cut]); rest = rest[cut:]
    names = ["app%s.js" % (i + 1 if i else "") for i in range(len(parts) + 1)]
    for name, part in zip(names, parts + [rest]):
        (out / name).write_text(part, encoding="utf-8")
    tags = "\n".join('<script src="%s"></script>' % n for n in names)
    (out / "index.html").write_text(html[:a] + tags + html[b + 9:], encoding="utf-8")
    for n in (192, 512):
        icon(n).save(out / ("icon-%d.png" % n))
    (out / "manifest.webmanifest").write_text(json.dumps({"name": "Studio Compagnon", "short_name": "Compagnon", "lang": "fr", "start_url": "./", "scope": "./",
        "display": "standalone", "background_color": "#f6efe4", "theme_color": "#ffffff",
        "icons": [{"src": "icon-%d.png" % n, "sizes": "%dx%d" % (n, n), "type": "image/png", "purpose": p} for n, p in ((192, "any"), (512, "any"), (512, "maskable"))]}), encoding="utf-8")
    files = sorted(p.name for p in out.iterdir())
    version = hashlib.sha1(b"".join((out / f).read_bytes() for f in files)).hexdigest()[:10]
    (out / "sw.js").write_text("""// Tout est gardé sur le téléphone : l'appli marche sans réseau (utile quand il est connecté à la carte).
const V = "compagnon-%s", F = %s;
self.addEventListener("install", e => e.waitUntil(caches.open(V).then(c => c.addAll(F.map(u => new Request(u, { cache: "reload" })))).then(() => self.skipWaiting())));
self.addEventListener("activate", e => e.waitUntil(caches.keys().then(k => Promise.all(k.filter(x => x.startsWith("compagnon-") && x !== V).map(x => caches.delete(x)))).then(() => self.clients.claim())));
self.addEventListener("fetch", e => { if (e.request.method === "GET" && new URL(e.request.url).origin === location.origin) e.respondWith(caches.match(e.request, { ignoreSearch: true }).then(r => r || fetch(e.request))); });
""" % (version, json.dumps(["./"] + files)), encoding="utf-8")
    print("appli construite dans %s (%d Ko)" % (out, sum(p.stat().st_size for p in out.iterdir()) // 1024))
    return out


if __name__ == "__main__":
    if sys.argv[1:2] == ["--pages"]:                # pour Hugging Face : python3 mobile/build.py --pages [adresse]
        pages(build(HERE / "dist-pages"), sys.argv[2] if len(sys.argv) > 2 else "https://raphaelgrj.github.io/IA-Compagnon/")
    else:
        build()
