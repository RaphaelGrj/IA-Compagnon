# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
"""Vérifie le Studio sur une copie temporaire : rien n'est modifié dans ton dossier."""
import base64, io, json, shutil, sys, tempfile, zipfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO / "studio"))
sys.path.insert(0, str(REPO / "tools"))
import server                                                   # noqa: E402
import build_device                                             # noqa: E402
import send_usb                                                 # noqa: E402


def refused(fn, *a):
    try:
        fn(*a)
    except ValueError:
        return True
    return False


def unzip(r):
    return zipfile.ZipFile(io.BytesIO(base64.b64decode(r["data"].split(",", 1)[1])))


def main():
    tmp = Path(tempfile.mkdtemp())
    try:
        shutil.copytree(REPO, tmp / "s", ignore=shutil.ignore_patterns(".pio", ".git", ".studio*", "__pycache__", "data"))
        server.configure(tmp / "s")
        for c in (tmp / "s/companions").iterdir():              # seul le compagnon fourni sert de base
            if c.name != "generic":
                shutil.rmtree(c)

        server.api_new({"name": "Essai privé", "source": "generic", "private": True})
        pid = server.active()
        assert pid != "generic" and len(server.sprites_of(pid)) == len(server.sprites_of("generic"))

        ex = server.api_export({"id": pid})
        assert server.api_import({"zip": ex["data"]})["conflict"]
        new = server.api_import({"zip": ex["data"], "mode": "new"})["id"]
        assert new != pid and server.load(new)["name"] != server.load(pid)["name"]
        server.api_delete({"id": new})
        assert new not in server.ids()

        pub = unzip(server.api_public({}))
        names = pub.namelist()
        assert any(n.endswith("companions/generic/companion.json") for n in names)
        assert not any(pid in n for n in names), "un compagnon privé est dans la version publique"
        assert not any("firmware/data" in n or ".studio" in n for n in names)

        bad = io.BytesIO()
        with zipfile.ZipFile(bad, "w") as z:
            z.writestr("../dehors.txt", "x")
        assert refused(server.api_import, {"zip": "data:application/zip;base64," + base64.b64encode(bad.getvalue()).decode()})
        assert refused(server.pdir, "../x")

        build_device.build(pid, tmp / "s", tmp / "out")
        assert (tmp / "out/c.txt").is_file() and list((tmp / "out/s").glob("*.spr"))
        # microSD : images non réduites, /sd.txt en premier et /c.txt en dernier
        doc = server.load(pid)
        (server.pdir(pid) / "companion.json").write_text(json.dumps(dict(doc, sd=True)), encoding="utf-8")
        assert server.load(pid)["sd"] is True
        build_device.build(pid, tmp / "s", tmp / "outsd")
        data, names, i = send_usb.pack(tmp / "outsd"), [], 4
        assert data[:4] == b"CPK1" and data[-1] == 0
        while data[i]:
            n = data[i]
            names.append(data[i + 1:i + 1 + n].decode())
            i += 1 + n + 4 + int.from_bytes(data[i + 1 + n:i + 5 + n], "little")
        assert names[0] == "/sd.txt" and names[-1] == "/c.txt" and i == len(data) - 1

        class Card:                                             # fausse carte : acquitte chaque bloc reçu
            def __init__(self): self.out, self.got, self.total = [], b"", 0
            def reset_input_buffer(self): pass
            def write(self, b):
                if b.startswith(b"X ") and not self.total:
                    self.total = int(b.split()[1]); self.out.append(b"PRET\n"); return
                self.got += b; self.out.append(b"OK\n")
                if len(self.got) == self.total: self.out.append(b"FINI ok\n")
            def readline(self): return self.out.pop(0) if self.out else b""
        card = Card()
        assert send_usb.send(card, data) == "FINI ok" and card.got == data
        (server.pdir(pid) / "companion.json").write_text(json.dumps(doc), encoding="utf-8")
        import struct, images
        from PIL import Image, ImageDraw
        cw, ch, x, y, w, h = struct.unpack("<6H", (tmp / "out/s/neutre.spr").read_bytes()[:12]) if (tmp / "out/s/neutre.spr").is_file() else struct.unpack("<6H", sorted((tmp / "out/s").glob("*.spr"))[0].read_bytes()[:12])
        assert x + w <= cw and y + h <= ch
        sheet = Image.new("RGB", (800, 400), (255, 0, 255))        # planche 4 x 2, personnage qui « tremble »
        for i in range(8):
            ox, oy = i % 4 * 200 + 60 + i * 3, i // 4 * 200 + 40 + i * 2
            ImageDraw.Draw(sheet).rectangle((ox, oy, ox + 60, oy + 120), fill=(20, 40, 200))
        buf = io.BytesIO()
        sheet.save(buf, "PNG")
        got = images.grid_sheet({"image": "data:image/png;base64," + base64.b64encode(buf.getvalue()).decode(), "cols": 4, "rows": 2})["pieces"]
        boxes = {Image.open(io.BytesIO(base64.b64decode(p.split(",")[1]))).getchannel("A").getbbox() for p in got}
        assert len(got) == 8 and len(boxes) == 1, "planche non stabilisée"
        print("studio : OK")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    main()
