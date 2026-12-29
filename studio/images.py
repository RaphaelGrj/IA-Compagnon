# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
"""Traitement des images (repris du Studio d'origine) : détourage, rognage, taille, découpe de planches."""
import base64, io

import numpy as np
from PIL import Image


def remove_background(im, tol=42, color=None):
    """Image sans transparence : retire le fond uni (couleur des coins) relié aux bords."""
    from scipy import ndimage as ndi
    a = np.array(im.convert("RGBA"))
    rgb = a[..., :3].astype(int)
    corners = np.array([rgb[0, 0], rgb[0, -1], rgb[-1, 0], rgb[-1, -1]])
    bg = np.array(color[:3]) if color else np.median(corners, axis=0)
    close = (np.abs(rgb - bg).sum(axis=2) < tol * 3)
    lab, _ = ndi.label(close)
    edge = set(np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]]))) - {0}
    mask = np.isin(lab, list(edge))
    a[..., 3] = np.where(mask, 0, a[..., 3])
    return Image.fromarray(a)


def process_image(data_url, trim=True, rmbg=True, fit_height=None, max_side=400, tol=42, color=None, nearest=False):
    raw = base64.b64decode(data_url.split(",", 1)[1])
    if len(raw) > 12_000_000:
        raise ValueError("image trop lourde (12 Mo max)")
    im = Image.open(io.BytesIO(raw)).convert("RGBA")
    if im.width > 4000 or im.height > 4000:
        raise ValueError("image trop grande (4000 px max)")
    if rmbg and (color or np.array(im)[..., 3].min() == 255):
        im = remove_background(im, int(tol), color)
    if trim:
        a = np.array(im)[..., 3] > 8
        if not a.any():
            raise ValueError("l'image est entièrement transparente")
        ys, xs = np.nonzero(a)
        im = im.crop((xs.min(), ys.min(), xs.max() + 1, ys.max() + 1))
    if fit_height:
        k = fit_height / im.height
        im = im.resize((max(1, round(im.width * k)), fit_height), (Image.NEAREST if nearest else Image.LANCZOS))
    if max(im.size) > max_side:
        k = max_side / max(im.size)
        im = im.resize((max(1, round(im.width * k)), max(1, round(im.height * k))), (Image.NEAREST if nearest else Image.LANCZOS))
    return im


def slice_sheet(b):
    """Découpe une planche d'images : chaque pièce séparée devient un sprite candidat (rangée par rangée, de gauche à droite)."""
    from scipy import ndimage as ndi
    raw = base64.b64decode(b["image"].split(",", 1)[1])
    if len(raw) > 20_000_000:
        raise ValueError("image trop lourde (20 Mo max)")
    im = Image.open(io.BytesIO(raw)).convert("RGBA")
    if max(im.size) > 6000:
        raise ValueError("image trop grande (6000 px max)")
    if np.array(im)[..., 3].min() == 255:
        im = remove_background(im, int(b.get("tol", 42)), b.get("color"))
    a = np.array(im)
    solid = a[..., 3] > 16
    gap = max(0, min(40, int(b.get("gap", 6))))
    lab, n = ndi.label(ndi.binary_dilation(solid, iterations=gap) if gap else solid)
    minpx = max(16, int(b.get("min", 24)))
    boxes = []
    for i, sl in enumerate(ndi.find_objects(lab), 1):
        if sl is None:
            continue
        ys, xs = sl
        if (ys.stop - ys.start) < minpx or (xs.stop - xs.start) < minpx:
            continue
        m = (lab[sl] == i) & solid[sl]
        if m.sum() < minpx * minpx // 3:
            continue
        crop = a[sl].copy()
        crop[..., 3] = np.where(m, crop[..., 3], 0)
        nz = np.argwhere(m)
        (y0, x0), (y1, x1) = nz.min(0), nz.max(0) + 1
        boxes.append((ys.start + int(y0), xs.start + int(x0), crop[y0:y1, x0:x1]))
    if not boxes:
        raise ValueError("aucune pièce trouvée : baisse la tolérance ou la distance de regroupement")
    if len(boxes) > 120:
        raise ValueError("%d pièces trouvées : monte la distance de regroupement" % len(boxes))
    hh = float(np.median([c.shape[0] for _, _, c in boxes]))
    boxes.sort(key=lambda t: (round(t[0] / max(1.0, hh * 0.8)), t[1]))
    out = []
    for y, x, crop in boxes:
        buf = io.BytesIO(); Image.fromarray(crop).save(buf, "PNG")
        out.append({"x": int(x), "y": int(y), "w": int(crop.shape[1]), "h": int(crop.shape[0]), "image": "data:image/png;base64," + base64.b64encode(buf.getvalue()).decode()})
    return {"pieces": out}


def defringe(im, bg):
    """Retire le liseré de la couleur du fond sur le bord du personnage (les 2 derniers pixels)."""
    from scipy import ndimage as ndi
    a = np.array(im.convert("RGBA"))
    mask = a[..., 3] > 8
    inner = ndi.binary_erosion(mask, iterations=2)
    if not inner.any():
        return im
    y, x = ndi.distance_transform_edt(~inner, return_distances=False, return_indices=True)
    rgb = a[..., :3].astype(float)
    near = rgb[y, x]                                          # couleur franche la plus proche
    way = np.asarray(bg, float) - near
    share = ((rgb - near) * way).sum(axis=2) / np.maximum((way * way).sum(axis=2), 1)    # part de fond mélangée
    spill = mask & ~inner & (share > 0.15)
    a[..., :3][spill] = near[spill]
    return Image.fromarray(a)


def grid_sheet(b):
    """Découpe une planche régulière (colonnes x lignes). Stabilise : mêmes pieds (bas) et même axe d'une image à l'autre."""
    raw = base64.b64decode(b["image"].split(",", 1)[1])
    if len(raw) > 20_000_000:
        raise ValueError("image trop lourde (20 Mo max)")
    im = Image.open(io.BytesIO(raw)).convert("RGBA")
    if max(im.size) > 6000:
        raise ValueError("image trop grande (6000 px max)")
    cols, rows = max(1, min(8, int(b.get("cols", 4)))), max(1, min(8, int(b.get("rows", 2))))
    count = max(1, min(cols * rows, int(b.get("count", cols * rows))))
    opaque = np.array(im)[..., 3].min() == 255
    cw, ch = im.width // cols, im.height // rows
    cells = []
    for i in range(count):
        c = im.crop((i % cols * cw, i // cols * ch, (i % cols + 1) * cw, (i // cols + 1) * ch))
        if opaque:
            bg = b.get("color") or np.array(c.convert("RGB"))[0, 0]
            c = remove_background(c, int(b.get("tol", 42)), b.get("color"))
            if b.get("defringe"):
                c = defringe(c, bg[:3])
        cells.append(c)
    if b.get("stabilize", True):
        out = []
        for c in cells:
            a = np.array(c)[..., 3] > 16
            if not a.any():
                out.append(c)
                continue
            ys, xs = np.nonzero(a)
            low = ys >= ys.max() - (ys.max() - ys.min()) // 5          # le bas du personnage sert de repère
            dx = cw // 2 - int((xs[low].min() + xs[low].max()) // 2)
            dy = ch - 1 - int(ys.max()) - ch // 50
            o = Image.new("RGBA", (cw, ch))
            o.paste(c, (dx, dy))
            out.append(o)
        cells = out
    side = max(cw, ch)
    pieces = []
    for c in cells:                                                    # cadre carré, bas aligné
        o = Image.new("RGBA", (side, side))
        o.paste(c, ((side - cw) // 2, side - ch))
        if side > 1024:
            o = o.resize((1024, 1024), Image.NEAREST if b.get("nearest") else Image.LANCZOS)
        buf = io.BytesIO()
        o.save(buf, "PNG")
        pieces.append("data:image/png;base64," + base64.b64encode(buf.getvalue()).decode())
    return {"pieces": pieces}
