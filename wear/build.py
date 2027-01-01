#!/usr/bin/env python3
"""Construit l'APK de la montre. Usage : python3 wear/build.py [sortie.apk]  (cle de signature : $PAL_KEYSTORE)."""
import json, os, re, shutil, subprocess, sys, zipfile
from pathlib import Path
from PIL import Image

W = Path(__file__).resolve().parent
ROOT = W.parent
JAR = "/usr/lib/android-sdk/platforms/android-23/android.jar"
B = W / "build"
OUT = Path(sys.argv[1]) if len(sys.argv) > 1 else W / "porthole-pal-montre.apk"
KEY = Path(os.environ.get("PAL_KEYSTORE", Path.home() / ".porthole-montre.keystore"))


def run(*a):
    subprocess.run([str(x) for x in a], check=True)


shutil.rmtree(B, ignore_errors=True)
assets, res, classes = B / "assets", B / "res", B / "classes"
for d in (assets / "icons", res / "drawable", classes):
    d.mkdir(parents=True)
shutil.copytree(W / "res" / "values", res / "values")
# Lumo, le personnage public : ses images au meme rangement qu'un zip du Studio
comp = json.loads((ROOT / "companions/generic/companion.json").read_text(encoding="utf-8"))
assert not comp.get("private")
(assets / "lumo.json").write_text(json.dumps({k: comp[k] for k in ("name", "view", "expressions", "events", "care", "chatter", "jokes")}, ensure_ascii=False), encoding="utf-8")
sprites = ROOT / "companions/generic/sprites"
for name, x in comp["expressions"].items():
    d = assets / "lumo" / name
    k = 0
    for f in x["frames"]:
        src = sprites / ("c_" + f + ".png")
        if src.is_file():
            d.mkdir(parents=True, exist_ok=True)
            k += 1
            shutil.copy(src, d / ("%04d.png" % k))
assert (assets / "lumo/neutre").is_dir()
for p in (ROOT / "studio/icons").glob("[im]_*.png"):
    shutil.copy(p, assets / "icons" / p.name)
icon = Image.new("RGBA", (192, 192), (0, 0, 0, 255))
lumo = Image.open(assets / "lumo/neutre/0001.png").convert("RGBA")
lumo = lumo.crop(lumo.getchannel("A").getbbox())
lumo.thumbnail((150, 150), Image.LANCZOS)
icon.alpha_composite(lumo, ((192 - lumo.width) // 2, (192 - lumo.height) // 2))
icon.save(res / "drawable" / "icon.png")

run("aapt2", "compile", "--dir", res, "-o", B / "res.zip")
run("aapt2", "link", "-o", B / "base.apk", "-I", JAR, "--manifest", W / "AndroidManifest.xml", "-A", assets,
    "--min-sdk-version", "30", "--target-sdk-version", "34", "--version-code", "2", "--version-name", "0.2", B / "res.zip")
run("javac", "--release", "8", "-nowarn", "-encoding", "utf-8", "-cp", JAR, "-d", classes, *sorted((W / "src").rglob("*.java")))
run("dalvik-exchange", "--dex", "--min-sdk-version=26", "--output=" + str(B / "classes.dex"), classes)
with zipfile.ZipFile(B / "base.apk", "a", zipfile.ZIP_DEFLATED) as z:
    z.write(B / "classes.dex", "classes.dex")
run("zipalign", "-f", "4", B / "base.apk", B / "aligned.apk")
if not KEY.is_file():
    run("keytool", "-genkeypair", "-keystore", KEY, "-storepass", "android", "-keypass", "android", "-alias", "pal",
        "-keyalg", "RSA", "-keysize", "2048", "-validity", "10000", "-dname", "CN=Porthole Pal")
OUT.parent.mkdir(parents=True, exist_ok=True)
run("apksigner", "sign", "--ks", KEY, "--ks-pass", "pass:android", "--out", OUT, B / "aligned.apk")
run("apksigner", "verify", "--min-sdk-version", "30", OUT)
print("APK :", OUT, "%.2f Mo" % (OUT.stat().st_size / 1048576))
