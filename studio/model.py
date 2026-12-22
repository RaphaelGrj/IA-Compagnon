"""Modèle d'un compagnon : valeurs connues, contrôle et mise au format, fichier pour la carte.
Partagé par le Studio, l'outil de préparation de la carte et les tests."""
import re

from anims import ANIMS, frame_names

EVENTS = [
    ("reveil", "Réveil", "Allumage ou fin de veille", True), ("tape_douce", "Tape", "Un appui court sur l'écran", True),
    ("tapes_repetees", "Tapes répétées", "Cinq appuis de suite", True), ("caresse", "Caresse", "Le doigt glisse sur l'écran", True),
    ("secoue", "Secoué", "Plusieurs à-coups (capteur de mouvement)", True), ("incline", "Incliné", "La carte change nettement de position", True),
    ("face_contre_table", "Face contre table", "Écran vers le bas", True), ("pose_45", "Posé à 45°", "Stable sur sa béquille", True),
    ("ignore_longtemps", "Ignoré longtemps", "Aucune interaction (selon le réglage bavard/discret)", True),
    ("tentative_evasion", "Tentative d'évasion", "Au hasard, selon la jauge d'évasion", True),
    ("batterie_faible", "Batterie faible", "15 % ou moins", True), ("en_charge", "En charge", "USB branché", True),
    ("deplacement_gps", "En balade", "Carte avec GPS : vitesse de marche détectée", True),
    ("notification", "Notification", "Pas encore détectée par la carte : déclenchable depuis le Studio", False),
    ("bonne_nuit", "Bonne nuit", "Vers 22 h 30, si la carte est à l'heure", True),
]
EVENT_IDS = [e[0] for e in EVENTS]
EXPRESSIONS = [  # nom, importance, consigne de dessin, libellé affiché
    ('neutre', 1, "Visage au repos, de face. C'est l'image la plus affichée.", 'Au repos'),
    ('clignement', 1, 'Même cadrage que « Au repos », yeux fermés un instant.', 'Clignement'),
    ('content', 1, 'Content, détendu, souriant.', 'Heureux'),
    ('grands_ouverts', 1, 'Surpris ou tout juste réveillé, yeux grands ouverts.', 'Surpris'),
    ('fermes', 1, 'Yeux fermés, paisible.', 'Calme'),
    ('fronces', 1, 'Agacé, sourcils froncés.', 'En colère'),
    ('tristes', 2, 'Triste, regard vers le bas.', 'Triste'),
    ('spirales', 2, 'Sonné après une secousse.', 'Étourdi'),
    ('mi_clos', 2, 'Paupières lourdes.', 'Fatigué'),
    ('fermes_souriants', 2, 'Yeux fermés et grand sourire (quand il se recharge).', 'Aux anges'),
    ('alertes', 2, 'Attentif, sur ses gardes.', 'En alerte'),
    ('parle', 2, 'Bouche ouverte : alterne avec « Au repos » quand il parle.', 'Parle'),
    ('regard_gauche', 2, 'Comme « Au repos », yeux tournés vers la gauche.', 'Regarde à gauche'),
    ('regard_droite', 2, 'Comme « Au repos », yeux tournés vers la droite.', 'Regarde à droite'),
    ('glissent', 3, 'Visage qui penche ou glisse sur le côté.', 'Penché'),
    ('concentres', 3, 'Sérieux, au travail.', 'Concentré'),
    ('cherchent', 3, "Cherche les bords de l'écran pour s'échapper.", 'Cherche la sortie'),
    ('endormi', 3, 'Dort.', 'Endormi'),
]
# Trois façons de montrer le compagnon. Chaque mode a ses propres images : préfixe devant le nom du fichier.
VIEWS = ["visage", "portrait", "corps"]
PREFIX = {"visage": "", "portrait": "p_", "corps": "c_"}
EXPRESSIONS += [  # poses : importance 0 ici, voir VIEW_IMPORTANCE
    ("marche", 0, "Marche, de profil ou de trois quarts VERS LA DROITE (la gauche est obtenue en miroir). 2e image : l'autre jambe en avant.", "Marche"),
    ("saute", 0, "En plein saut, bras levés.", "Saute"), ("assis", 0, "Assis par terre.", "Assis"), ("couche", 0, "Allongé, qui se repose.", "Couché"),
    ("salut", 0, "Fait coucou de la main.", "Salue"), ("toque", 0, "De face, tout près, la main posée ou tapant sur la vitre.", "Toque à la vitre"),
    ("tombe", 0, "En train de tomber, bras et jambes en désordre.", "Tombe"),
]
VIEW_IMPORTANCE = {   # nom -> importance dans ce mode (1 indispensable, 2 recommandé, 3 bonus) ; absent = non demandé
    "visage": {e[0]: e[1] for e in EXPRESSIONS if e[1]},
    "portrait": {**{e[0]: e[1] for e in EXPRESSIONS if e[1]}, "salut": 2, "toque": 2},
    "corps": {"neutre": 1, "marche": 1, "content": 1, "assis": 1, "clignement": 2, "tristes": 2, "grands_ouverts": 2, "parle": 2, "couche": 2, "saute": 2,
              "salut": 2, "fronces": 2, "tombe": 3, "toque": 3, "fermes": 3, "spirales": 3, "mi_clos": 3, "fermes_souriants": 3, "alertes": 3,
              "glissent": 3, "concentres": 3, "cherchent": 3, "endormi": 3, "regard_gauche": 3, "regard_droite": 3},
}
MOVES = [("immobile", "Sur place"), ("saute", "Saute"), ("approche", "S'approche"), ("recule", "Recule"), ("secoue", "Tremble"), ("tombe", "Tombe d'en haut"),
         ("cache", "Se cache puis passe la tête"), ("toque", "Toque à la vitre"), ("salut", "Fait coucou"), ("marche", "Fait les cent pas"),
         ("assis", "S'assoit"), ("couche", "Se couche"), ("tourne", "Tourne en rond")]
MOVE_IDS = [m[0] for m in MOVES]
DEFAULT_MOVE = {"reveil": "salut", "tape_douce": "saute", "tapes_repetees": "secoue", "caresse": "approche", "secoue": "tombe", "incline": "immobile",
                "face_contre_table": "cache", "pose_45": "assis", "ignore_longtemps": "assis", "tentative_evasion": "toque", "batterie_faible": "couche",
                "en_charge": "assis", "deplacement_gps": "marche", "notification": "salut", "bonne_nuit": "couche"}
EXPR_NAMES = [e[0] for e in EXPRESSIONS]
# Taille des images gardées (côté du cadre) et agrandissement à l'écran, selon le style et le mode.
SIZES = {"3d": {"visage": (320, 1.25), "portrait": (350, 1.2), "corps": (284, 1.2)},
         "pixel": {"visage": (128, 3), "portrait": (140, 3), "corps": (112, 3)}}
STYLES = list(SIZES)
FX = ["none", "respire", "rebond", "balance", "tremble", "tourne", "glisse"]
SOUNDS = ["none", "bip", "chirp", "grogne", "ronron", "alarme", "melodie"]
WHEN = ["any", "matin", "apresmidi", "soir", "nuit"]
TALK = ["discret", "normal", "bavard"]
GAUGES = ["confiance", "humeur", "evasion"]
EVOLVING = EVENT_IDS
ID_RE = re.compile(r"^[a-z][a-z0-9_]{1,19}$")
NAME_RE = re.compile(r"^[a-z][a-z0-9_]{0,30}$")
COLOR_RE = re.compile(r"^#[0-9a-fA-F]{6}$")


def _int(v, lo, hi, default=0):
    try:
        return max(lo, min(hi, int(v)))
    except (TypeError, ValueError):
        return default


def _text(v, n):
    return re.sub(r"[\t\r\n]+", " ", str(v or "")).strip()[:n]


def _lines(lst, chatter=False):
    out = []
    for p in (lst or [])[:60]:
        if isinstance(p, str):
            p = {"text": p}
        t = _text(p.get("text"), 120)
        if not t:
            continue
        o = {"text": t, "level": _int(p.get("level"), 0, 100)}
        if chatter:
            o["when"] = p.get("when") if p.get("when") in WHEN else "any"
        out.append(o)
    return out


def normalize(d):
    """Renvoie un compagnon complet et sûr à partir d'un dictionnaire quelconque ; ValueError si ce n'en est pas un."""
    if not isinstance(d, dict) or d.get("format") != 1:
        raise ValueError("ce n'est pas un compagnon de ce Studio (format inconnu)")
    cid = str(d.get("id", ""))
    if not ID_RE.match(cid):
        raise ValueError("identifiant invalide : 2 à 20 caractères, minuscules, chiffres, _")
    name = _text(d.get("name"), 30)
    if not name:
        raise ValueError("le compagnon a besoin d'un nom")
    color = lambda k, dflt: d.get(k).lower() if isinstance(d.get(k), str) and COLOR_RE.match(d.get(k)) else dflt
    out = {"format": 1, "id": cid, "name": name, "private": bool(d.get("private")), "description": _text(d.get("description"), 300),
           "system_prompt": str(d.get("system_prompt") or "")[:4000], "accent": color("accent", "#40e0ff"), "background": color("background", "#000000"),
           "talk": d.get("talk") if d.get("talk") in TALK else "normal",
           "view": d.get("view") if d.get("view") in VIEWS else "visage",
           "style": d.get("style") if d.get("style") in STYLES else "3d", "appearance": str(d.get("appearance") or "")[:1500],
           "gauges": {g: _int((d.get("gauges") or {}).get(g), 0, 100, 50) for g in GAUGES}}
    ev = d.get("evolution") or {}
    out["evolution"] = {"max_par_jour": _int(ev.get("max_par_jour"), 0, 100, 10)}
    for e in EVOLVING:
        v = {g: _int((ev.get(e) or {}).get(g), -100, 100) for g in GAUGES}
        if any(v.values()):
            out["evolution"][e] = {k: x for k, x in v.items() if x}
    lv = sorted(({"from": _int(x.get("from"), 0, 100), "note": _text(x.get("note"), 200)} for x in (d.get("levels") or [])[:6]), key=lambda x: x["from"])
    out["levels"] = lv
    ex = {}
    src = d.get("expressions") or {}
    custom = [n for n in src if n not in EXPR_NAMES and NAME_RE.match(n)]
    for n in EXPR_NAMES + custom[:24]:
        x = src.get(n) or {}
        frames = [f for f in (x.get("frames") or []) if isinstance(f, str) and NAME_RE.match(f)][:16]
        full = frame_names(n)
        if n in ANIMS and frames == full[:len(frames)]:    # jamais personnalisé : toute l'animation
            frames = full
        frames = frames or full
        brief = {e[0]: e[2] for e in EXPRESSIONS}.get(n, "")
        ex[n] = {"frames": frames, "ms": ANIMS[n]["ms"] if n in ANIMS and x.get("ms") in (None, 600, 240) else _int(x.get("ms"), 40, 10000, 160), "effect": x.get("effect") if x.get("effect") in FX else "respire",
                 "brief": _text(x.get("brief") or brief, 200)}
    out["expressions"] = ex
    out["events"] = {}
    for e in EVENT_IDS:
        r = (d.get("events") or {}).get(e) or {}
        out["events"][e] = {"expression": r.get("expression") if r.get("expression") in ex else "neutre",
                            "sound": r.get("sound") if r.get("sound") in SOUNDS else "none",
                            "move": r.get("move") if r.get("move") in MOVE_IDS else DEFAULT_MOVE[e], "phrases": _lines(r.get("phrases"))}
    out["chatter"] = _lines(d.get("chatter"), True)
    return out


def screen_text(t):
    """La police de la carte ne connaît que le latin-1 : on remplace ou retire le reste."""
    for a, b in (("\u2026", "..."), ("\u0153", "oe"), ("\u0152", "OE"), ("\u2019", "'"), ("\u2018", "'"), ("\u2013", "-"), ("\u2014", "-"), ("\u00a0", " "), ("\u202f", " ")):
        t = t.replace(a, b)
    return re.sub(r" {2,}", " ", "".join(c for c in t if 32 <= ord(c) <= 255)).strip()


def rgb565(h):
    r, g, b = (int(h[i:i + 2], 16) for i in (1, 3, 5))
    return (r >> 3) << 11 | (g >> 2) << 5 | b >> 3


def device_file(c, have):
    """Texte lu par la carte (une ligne par élément, champs séparés par des tabulations). `have` : sprites existants."""
    rows = [["V", 1], ["I", c["id"], screen_text(c["name"])], ["C", rgb565(c["accent"]), rgb565(c["background"])], ["T", c["talk"]], ["W", c["view"], SIZES[c["style"]][c["view"]][1]],
            ["G"] + [c["gauges"][g] for g in GAUGES], ["D", c["evolution"]["max_par_jour"]]]
    for n, x in c["expressions"].items():
        rows.append(["X", n, x["ms"], x["effect"], ",".join(PREFIX[c["view"]] + f for f in x["frames"] if PREFIX[c["view"]] + f in have), int(ANIMS[n]["loop"]) if n in ANIMS else 1])
    for e, r in c["events"].items():
        d = c["evolution"].get(e, {})
        rows.append(["E", e] + [d.get(g, 0) for g in GAUGES])
        rows.append(["R", e, r["expression"], r["sound"], r["move"]])
        rows += [["P", e, p["level"], screen_text(p["text"])] for p in r["phrases"]]
    rows += [["B", p["when"], p["level"], screen_text(p["text"])] for p in c["chatter"]]
    return "".join("\t".join(str(v) for v in r) + "\n" for r in rows)
