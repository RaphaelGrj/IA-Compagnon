# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
"""Vérifie le Studio sur une copie temporaire : rien n'est modifié dans ton dossier."""
import base64, io, json, shutil, sys, tempfile, zipfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO / "studio"))
sys.path.insert(0, str(REPO / "tools"))
import server                                                   # noqa: E402
import model                                                    # noqa: E402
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
    from PIL import Image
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

        # la marionnette voyage avec l'archive (PC vers PC, et depuis l'appli Android)
        png = sorted((server.pdir(pid) / "sprites").glob("*.png"))[0].read_bytes()
        server.api_puppet_save({"id": pid, "data": {"essai": 1}, "images": {"face": server.data_url("image/png", png)}})
        ex = server.api_export({"id": pid})
        assert server.api_import({"zip": ex["data"]})["conflict"]
        new = server.api_import({"zip": ex["data"], "mode": "new"})["id"]
        assert new != pid and server.load(new)["name"] != server.load(pid)["name"]
        got = server.api_puppet_get({"id": new})
        assert got["data"] == {"essai": 1} and list(got["images"]) == ["face"]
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
        other = next(d.name for d in server.COMP.iterdir() if (d / "companion.json").is_file() and d.name != pid)
        real, server.valid_port = server.valid_port, lambda p: p            # pas de carte pendant les tests
        steps = server.task_steps("data", "COM3", pid, [other, pid])          # plusieurs cochés : un seul envoi, sur la microSD
        assert len(steps) == 1 and steps[0][-3:] == ["COM3", other, pid] and steps[0][1].endswith("send_usb.py")
        import card as cardtool
        for task, action in (("card_save", "save"), ("card_delete", "delete"), ("card_save_delete", "save-delete"), ("card_restore", "restore")):
            what = "lumo-20261230-120000.cpk" if action == "restore" else "lumo"
            assert server.task_steps(task, "COM3", pid, None, what)[0][-3:] == ["COM3", action, what]
        for bad in ("", "../x", "lumo x", "a.cpk"):
            try:
                server.task_steps("card_delete", "COM3", pid, None, bad)
                raise AssertionError("cible acceptée : " + bad)
            except ValueError:
                pass
        assert cardtool.NAME_RE.match("lumo-20261230-120000.cpk") and not cardtool.NAME_RE.match("../lumo-20261230-120000.cpk")
        server.valid_port = real
        assert (build_device.build(other, server.COMP.parent, tmp / "other", sd=True) / "c.txt").is_file()
        card = Card()
        assert send_usb.send(card, data) == "FINI ok" and card.got == data
        (server.pdir(pid) / "companion.json").write_text(json.dumps(doc), encoding="utf-8")
        # séquences 3D : importées à part, utilisées seulement en mode « 3d », jamais dans les sauvegardes
        png = io.BytesIO()
        Image.new("RGBA", (320, 320), (200, 80, 20, 255)).save(png, "PNG")
        zs = io.BytesIO()
        with zipfile.ZipFile(zs, "w") as z:
            for k in range(1, 13):
                z.writestr("neutre/%04d.png" % k, png.getvalue())
            z.writestr("inconnu/0001.png", png.getvalue())
        zurl = "data:application/zip;base64," + base64.b64encode(zs.getvalue()).decode()
        (server.pdir(pid) / "companion.json").write_text(json.dumps(dict(server.load(pid), render="3d", appearance="robot rond")), encoding="utf-8")
        assert server.load(pid)["appearance"] == "robot rond"      # le champ de l'onglet IA est conservé
        got = server.api_seq_import({"id": pid, "zip": zurl})
        assert got == {"animations": 1, "images": 12, "ignored": 1}
        before = model.device_file(server.load(pid), {"neutre"})
        (server.pdir(pid) / "companion.json").write_text(json.dumps(dict(server.load(pid), render="3d", sd=False)), encoding="utf-8")
        d3 = server.load(pid)
        assert d3["sd"] is True and len(server.seq_of(d3)["neutre"]) == 12
        out3 = build_device.build(pid, tmp / "s", tmp / "out3d")
        line = next(l for l in (out3 / "c.txt").read_text(encoding="utf-8").splitlines() if l.startswith("X\tneutre\t"))
        assert line.split("\t")[2] == "75" and line.split("\t")[4].count("r_") == 8 and len(list((out3 / "s").glob("r_*.spr"))) == 8
        assert "r_" not in before
        name = server.backup("essai-3d")
        assert not any("seq3d" in n for n in zipfile.ZipFile(server.BACKUPS / name).namelist())
        server.api_restore({"name": name})
        assert len(server.seq_of(server.load(pid))["neutre"]) == 12, "les séquences 3D doivent survivre à une restauration"
        server.api_seq_delete({"id": pid})
        assert server.seq_of(server.load(pid)) == {}
        (server.pdir(pid) / "companion.json").write_text(json.dumps(dict(server.load(pid), render="images", sd=False)), encoding="utf-8")
        import struct, images
        from PIL import ImageDraw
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
        h = model.normalize_home({"enabled": True, "url": "http://ha:8123", "entities": [{"id": "light.a", "name": "A"}],
                                  "rooms": [{"name": "Salon", "entities": [{"id": "Light.B", "name": "B"}, {"id": "pas bon"}]}, {"key": "p0", "name": "Bureau"}, "n'importe"]}, {})
        assert [r["key"] for r in h["rooms"]] == ["p0", "p1"]
        rows = model.home_file({"home": h, "lang": "fr"}).splitlines()
        assert rows[1:] == ["HE\tlight.a\tA", "HZ\tp0\tSalon", "ZE\tlight.b\tB", "HZ\tp1\tBureau"]
        pid = server.active()
        buf = io.BytesIO()
        Image.new("RGB", (900, 600), (20, 30, 40)).save(buf, "PNG")
        data = "data:image/png;base64," + base64.b64encode(buf.getvalue()).decode()
        server.api_room_image({"id": pid, "key": "p0", "data": data})
        with Image.open(server.piece_path(pid, "p0")) as im:
            assert max(im.size) == 466
        for bad in ({"url": "http://ha:8123", "path": "/api/states"}, {"url": "http://ha:8123", "path": "/local/../x"}, {"url": "file:///", "path": "/local/a.png"}):
            try:
                server.api_room_fetch(dict(bad, id=pid, key="p0"))
                raise AssertionError("adresse acceptée : %r" % bad)
            except ValueError as e:
                assert "refusée" in str(e)
        doc = server.load(pid)
        doc["home"] = dict(doc["home"], enabled=True, rooms=h["rooms"])
        (server.pdir(pid) / "companion.json").write_text(json.dumps(doc), encoding="utf-8")
        build_device.build(pid, tmp / "s", tmp / "maison")
        assert (tmp / "maison/s/z_p0.spr").is_file() and "HZ\tp0\tSalon" in (tmp / "maison/h.txt").read_text(encoding="utf-8")
        assert not any("pieces" in n for n in zipfile.ZipFile(io.BytesIO(server.export_bytes(pid))).namelist())
        print("studio : OK")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    main()
