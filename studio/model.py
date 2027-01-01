# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
"""Modèle d'un compagnon : valeurs connues, contrôle et mise au format, fichier pour la carte.
Partagé par le Studio, l'outil de préparation de la carte et les tests."""
import json
import re
from pathlib import Path

from anims import ANIMS, frame_names

EVENTS = [
    ("reveil", "Réveil", "Allumage ou fin de veille", True), ("tape_douce", "Double tape", "Deux appuis rapides sur l'écran", True),
    ("tapes_repetees", "Tapes répétées", "Cinq appuis de suite", True), ("caresse", "Caresse", "Le doigt glisse sur l'écran", True),
    ("secoue", "Secoué", "Plusieurs à-coups (capteur de mouvement)", True), ("incline", "Incliné", "La carte change nettement de position", True),
    ("face_contre_table", "Face contre table", "Écran vers le bas", True), ("pose_45", "Posé à 45°", "Stable sur sa béquille", True),
    ("ignore_longtemps", "Ignoré longtemps", "Aucune interaction (selon le réglage bavard/discret)", True),
    ("tentative_evasion", "Tentative d'évasion", "Au hasard, selon la jauge d'évasion", True),
    ("batterie_faible", "Batterie faible", "15 % ou moins", True), ("en_charge", "En charge", "USB branché", True),
    ("deplacement_gps", "En balade", "Carte avec GPS : vitesse de marche détectée", True),
    ("notification", "Notification", "Message envoyé par Home Assistant (Wi-Fi de la maison)", True),
    ("bonne_nuit", "Bonne nuit", "Vers 22 h 30, si la carte est à l'heure", True),
    ("bruit_fort", "Bruit fort", "Claquement de mains, choc sonore (micro)", True),
    ("on_parle", "On parle", "Des voix ou un son continu près de lui (micro, sans comprendre les mots)", True),
    ("calme", "Au calme", "Deux minutes sans bruit, écran allumé (micro)", True),
    ("bonjour", "Bonjour", "Entre 6 h et 11 h, une fois par jour", True),
    ("midi", "Midi", "Entre 12 h et 14 h, une fois par jour", True),
    ("bonsoir", "Bonsoir", "Entre 18 h et 22 h, une fois par jour", True),
    ("soleil", "Beau temps", "Météo (Wi-Fi) : ciel dégagé", True),
    ("pluie", "Pluie", "Météo (Wi-Fi) : il pleut", True),
    ("orage", "Orage", "Météo (Wi-Fi) : orage", True),
    ("neige", "Neige", "Météo (Wi-Fi) : il neige", True),
    ("froid", "Froid", "Météo (Wi-Fi) : 3 °C ou moins", True),
    ("chaud", "Forte chaleur", "Météo (Wi-Fi) : 28 °C ou plus", True),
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
    ('mange', 2, 'Mange quelque chose qu’il tient à la main.', 'Mange'),
    ('boit', 2, 'Boit un verre d’eau qu’il tient à la main.', 'Boit'),
    ('biere', 2, 'Boit une chope de bière mousseuse.', 'Boit une bière'),
    ('ivre', 2, 'A trop bu : titube, joues rouges, yeux de travers, sourire béat.', 'Éméché'),
    ('fume', 2, 'Fume : porte la main à la bouche, puis souffle la fumée.', 'Fume'),
    ('plane', 2, 'Il plane : yeux rouges mi-clos, sourire béat, tout mou et somnolent.', 'Planant'),
    ('rire', 2, 'Fou rire : yeux rouges plissés, bouche grande ouverte, plié de rire.', 'Fou rire'),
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
EXPRESSIONS += [  # déguisements de saison : en dernier, pour que les planches déjà demandées gardent leur numéro
    ("noel", 3, "Au repos, avec un bonnet de Noël. Affiché en décembre.", "Noël"),
    ("halloween", 3, "Au repos, déguisé pour Halloween. Affiché fin octobre.", "Halloween"),
]
VIEW_IMPORTANCE = {   # nom -> importance dans ce mode (1 indispensable, 2 recommandé, 3 bonus) ; absent = non demandé
    "visage": {e[0]: e[1] for e in EXPRESSIONS if e[1]},
    "portrait": {**{e[0]: e[1] for e in EXPRESSIONS if e[1]}, "salut": 2, "toque": 2},
    "corps": {"neutre": 1, "marche": 1, "content": 1, "assis": 1, "clignement": 2, "tristes": 2, "grands_ouverts": 2, "parle": 2, "couche": 2, "saute": 2,
              "salut": 2, "fronces": 2, "tombe": 3, "toque": 3, "fermes": 3, "spirales": 3, "mi_clos": 3, "fermes_souriants": 3, "alertes": 3,
              "glissent": 3, "concentres": 3, "cherchent": 3, "endormi": 3, "regard_gauche": 3, "regard_droite": 3,
              "mange": 2, "boit": 2, "biere": 2, "ivre": 2, "fume": 2, "plane": 2, "rire": 2, "noel": 3, "halloween": 3},
}
MOVES = [("immobile", "Sur place"), ("saute", "Saute"), ("approche", "S'approche"), ("recule", "Recule"), ("secoue", "Tremble"), ("tombe", "Tombe d'en haut"),
         ("cache", "Se cache puis passe la tête"), ("toque", "Toque à la vitre"), ("salut", "Fait coucou"), ("marche", "Fait les cent pas"),
         ("assis", "S'assoit"), ("couche", "Se couche"), ("tourne", "Tourne en rond")]
MOVE_IDS = [m[0] for m in MOVES]
DEFAULT_MOVE = {"reveil": "salut", "tape_douce": "saute", "tapes_repetees": "secoue", "caresse": "approche", "secoue": "tombe", "incline": "immobile",
                "face_contre_table": "cache", "pose_45": "assis", "ignore_longtemps": "assis", "tentative_evasion": "toque", "batterie_faible": "couche",
                "en_charge": "assis", "deplacement_gps": "marche", "notification": "salut", "bonne_nuit": "couche",
                "bruit_fort": "saute", "on_parle": "approche", "calme": "couche",
                "bonjour": "salut", "midi": "approche", "bonsoir": "salut", "soleil": "saute", "pluie": "immobile", "orage": "secoue", "neige": "saute", "froid": "secoue", "chaud": "assis"}
# Expression d'un événement absent du fichier (compagnons créés avant le micro).
DEFAULT_EXPR = {"bruit_fort": "grands_ouverts", "on_parle": "alertes", "calme": "endormi", "bonjour": "content", "midi": "content", "bonsoir": "content",
                "soleil": "fermes_souriants", "pluie": "tristes", "orage": "grands_ouverts", "neige": "grands_ouverts", "froid": "fronces", "chaud": "mi_clos"}
# Répliques des événements qu'un compagnon plus ancien ne connaît pas encore (heure et météo).
DEFAULT_PHRASES = {
    "bonjour": ["Bonjour ! Bien dormi ?", "Salut ! Nouvelle journée dans ma boîte."],
    "midi": ["C'est l'heure de manger, non ?", "Midi ! Mon ventre le sait."],
    "bonsoir": ["Bonsoir ! Alors, cette journée ?", "La soirée commence !"],
    "soleil": ["Grand soleil dehors ! Tu m'emmènes ?", "Il fait beau. Moi je suis sous verre."],
    "pluie": ["Il pleut... prends un parapluie.", "Plic, ploc. Je reste au sec."],
    "orage": ["Oh ! Un orage !", "Ça gronde dehors..."],
    "neige": ["Il neige ! Il neige !", "Tout blanc dehors !"],
    "froid": ["Brrr... couvre-toi bien.", "Même mes pixels grelottent."],
    "chaud": ["Quelle chaleur... pense à boire !", "Je fonds. Littéralement."],
}
EXPR_NAMES = [e[0] for e in EXPRESSIONS]
# Taille des images gardées (côté du cadre) et agrandissement à l'écran, selon le style et le mode.
SIZES = {"3d": {"visage": (320, 1.25), "portrait": (350, 1.2), "corps": (284, 1.2)},
         "pixel": {"visage": (128, 3), "portrait": (140, 3), "corps": (112, 3)}}
STYLES = list(SIZES)


def image_side(c):
    """Côté des images gardées. Sur microSD (3D), à la taille exacte de l'écran : même dessin, plus net."""
    side, zoom = SIZES[c["style"]][c["view"]]
    return round(side * zoom) if c.get("sd") and c["style"] == "3d" else side
FX = ["none", "respire", "rebond", "balance", "tremble", "tourne", "glisse"]
SOUNDS = ["none", "bip", "chirp", "grogne", "ronron", "alarme", "melodie", "croque", "mache", "leche", "glouglou", "soda", "biere", "sirote", "aspire"]
# bruit joué avec un objet : propre à l'objet, sinon celui de sa rubrique
ITEM_SOUNDS = {"hamburger": "mache", "gateau": "mache", "tacos": "croque", "pizza": "croque", "frites": "croque", "pomme": "croque", "glace": "leche",
               "eau": "glouglou", "jus": "glouglou", "soda": "soda", "biere": "biere", "cafe": "sirote", "joint": "aspire"}
CAT_SOUNDS = {"manger": "mache", "boire": "glouglou", "fumer": "aspire"}


def item_sound(rid, cat):
    return ITEM_SOUNDS.get(rid) or CAT_SOUNDS.get(cat, "none")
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


# Complicité : ce que débloquent les niveaux 2 à 5 (expression, geste, phrases).
DEFAULT_BOND = [{"expression": "content", "move": "salut", "phrases": ["Tiens, te revoilà ! Je commence à te reconnaître.", "On prend des habitudes, toi et moi."]},
                {"expression": "content", "move": "saute", "phrases": ["Je t'ai gardé ma plus belle acrobatie.", "Toi, tu sais comment t'y prendre avec moi."]},
                {"expression": "fermes_souriants", "move": "approche", "phrases": ["Approche... je te dis un secret : je t'aime bien.", "Je reconnaîtrais ta façon de taper entre mille."]},
                {"expression": "fermes_souriants", "move": "tourne", "phrases": ["Ma boîte est petite, mais je n'en changerais plus.", "On fait une sacrée équipe, tous les deux."]}]


def normalize_bond(b, ex):
    out = []
    for i, d in enumerate(DEFAULT_BOND):
        x = b[i] if isinstance(b, list) and i < len(b) and isinstance(b[i], dict) else d
        out.append({"expression": x.get("expression") if x.get("expression") in ex else "content",
                    "move": x.get("move") if x.get("move") in MOVE_IDS else "immobile",
                    "phrases": _phrases(x.get("phrases"), d["phrases"])[:10]})
    return out


# Rappels proposés, tous éteints : on coche ceux qu'on veut.
DEFAULT_REMINDERS = [{"on": False, "at": "", "every": 90, "day": 0, "expression": "boit", "text": "Bois un verre d'eau !"},
                     {"on": False, "at": "", "every": 60, "day": 0, "expression": "content", "text": "Pause ! Lève-toi et étire-toi."},
                     {"on": False, "at": "19:00", "every": 0, "day": 2, "expression": "alertes", "text": "Les poubelles ! C'est ce soir."}]
TIME_RE = re.compile(r"^([01]\d|2[0-3]):[0-5]\d$")


def normalize_reminders(r, ex):
    out = []
    for x in (r if isinstance(r, list) else DEFAULT_REMINDERS)[:8]:
        if not isinstance(x, dict):
            continue
        at = str(x.get("at") or "")
        at = at if TIME_RE.match(at) else ""
        every = _int(x.get("every"), 0, 720, 0)
        out.append({"on": bool(x.get("on")), "at": at, "every": 0 if at else (max(10, every) if every else 0), "day": _int(x.get("day"), 0, 7, 0),
                    "expression": x.get("expression") if x.get("expression") in ex else "content", "text": _text(x.get("text"), 90)})
    return out


# Comportements : 0 = coupé ; bercement, danse et glissade ont une sensibilité de 1 à 3 ; la bouderie est en heures.
BEHAVE = [("rock", 2, 3), ("dance", 2, 3), ("slide", 2, 3), ("sulk", 6, 48), ("routine", 1, 1), ("dream", 1, 1), ("season", 1, 1), ("journal", 1, 1), ("costume", 1, 3), ("weekday", 1, 1)]
DAYS_IN = (31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31)


def normalize_behave(b):
    b = b if isinstance(b, dict) else {}
    return {k: _int(b.get(k), 0, top, dflt) for k, dflt, top in BEHAVE}


DEFAULT_JOKES = [
    "Que fait une fraise sur un cheval ? Tagada, tagada.",
    "Pourquoi les plongeurs plongent-ils en arrière ? Sinon ils tombent dans le bateau.",
    "Quel est le comble pour un électricien ? Ne pas être au courant.",
    "C'est l'histoire d'un pingouin qui respire par les fesses. Un jour il s'assoit, et il meurt.",
    "Que dit un zéro à un huit ? Jolie ceinture !",
    "Pourquoi l'écran est rond ? Pour que je ne me cogne pas dans les coins.",
    "Quel est le comble pour un jardinier ? Raconter des salades.",
    "Deux puces sortent du cinéma : on rentre à pied ou on prend un chien ?",
    "Ma batterie et moi, c'est une relation à charge.",
    "Que fait un geek quand il a froid ? Il se met près de Windows.",
]
DEFAULT_RIDDLES = [
    {"q": "Plus j'ai de gardiens, moins je suis gardé. Qui suis-je ?", "a": "Un secret !"},
    {"q": "Qu'est-ce qui a des dents mais ne mord pas ?", "a": "Un peigne !"},
    {"q": "Plus je sèche, plus je suis mouillée. Qui suis-je ?", "a": "Une serviette !"},
    {"q": "Qu'est-ce qui monte et descend sans bouger ?", "a": "Un escalier !"},
    {"q": "On me casse en disant mon nom. Qui suis-je ?", "a": "Le silence !"},
    {"q": "J'ai des villes mais pas de maisons. Qui suis-je ?", "a": "Une carte !"},
    {"q": "Qu'est-ce qui a un cou mais pas de tête ?", "a": "Une bouteille !"},
    {"q": "Plus on m'en enlève, plus je grandis. Qui suis-je ?", "a": "Un trou !"},
]


def normalize_jokes(v):
    return [t for t in (_text(x, 90) for x in (v if isinstance(v, list) else DEFAULT_JOKES)[:30]) if t][:20]


def normalize_riddles(v):
    out = []
    for x in (v if isinstance(v, list) else DEFAULT_RIDDLES)[:30]:
        if isinstance(x, dict) and _text(x.get("q"), 90) and _text(x.get("a"), 60):
            out.append({"q": _text(x.get("q"), 90), "a": _text(x.get("a"), 60)})
    return out[:20]


def normalize_alarm(a):
    a = a if isinstance(a, dict) else {}
    at = str(a.get("at") or "")
    return {"at": at if re.match(r"^([01]\d|2[0-3]):[0-5]\d$", at) else "07:00", "days": _int(a.get("days"), 0, 2, 0)}


def normalize_dates(v):
    out = []
    for x in (v if isinstance(v, list) else [])[:12]:
        if not isinstance(x, dict):
            continue
        month = _int(x.get("month"), 1, 12, 1)
        out.append({"month": month, "day": _int(x.get("day"), 1, DAYS_IN[month - 1], 1), "label": _text(x.get("label"), 40)})
    return out


LANGS = ["fr", "en"]
FR_EN = json.loads((Path(__file__).with_name("lang_en.json")).read_text(encoding="utf-8"))
EN_FR = {v: k for k, v in FR_EN.items() if v != k}


def localize(c, lang):
    """Passe les textes de départ (menu, repas, blagues, phrases de Lumo...) dans la langue du compagnon.
    Seules les phrases restées telles que livrées changent : ce qui a été écrit à la main reste tel quel."""
    table = FR_EN if lang == "en" else EN_FR
    t = lambda s: table.get(s, s)
    def at(o, *keys):
        for k in keys:
            if o.get(k):
                o[k] = t(o[k])
    at(c, "description", "system_prompt")
    at(c["chat"], "persona")
    for x in c["levels"]:
        at(x, "note")
    for x in [p for r in c["events"].values() for p in r["phrases"]] + c["chatter"] + c["reminders"]:
        at(x, "text")
    for x in c["menu"]:
        at(x, "name")
    for x in c["care"]["items"]:
        at(x, "name", "text")
    for k in ("drunk", "high"):
        c["care"][k] = [t(s) for s in c["care"][k]]
    c["jokes"] = [t(s) for s in c["jokes"]]
    for x in c["riddles"]:
        at(x, "q", "a")
    for x in c["bond"]:
        x["phrases"] = [t(s) for s in x["phrases"]]
    return c


def normalize_face(f):
    """Cadran de la montre : où et comment l'heure s'affiche (écran de 466 × 544 en unités du dessin)."""
    f = f if isinstance(f, dict) else {}
    color = f.get("color")
    return {"on": bool(f.get("on", True)), "style": f.get("style") if f.get("style") in ("pile", "ligne") else "pile",
            "x": _int(f.get("x"), 0, 466, 233), "y": _int(f.get("y"), 0, 544, 272), "size": _int(f.get("size"), 40, 320, 230),
            "front": bool(f.get("front")), "color": color if isinstance(color, str) and re.fullmatch(r"#[0-9a-fA-F]{6}", color) else "#ffffff",
            "opacity": _int(f.get("opacity"), 10, 100, 45), "away": f.get("away") if f.get("away") in ("cote", "bas", "petit") else "cote"}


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
           "style": d.get("style") if d.get("style") in STYLES else "3d", "sd": bool(d.get("sd")) or d.get("render") in SEQ_DIRS,
           "size": _int(d.get("size"), 50, 200, 100),          # taille du personnage à l'écran, en %
           "face": normalize_face(d.get("face")),
           "render": d.get("render") if d.get("render") in SEQ_DIRS else "images",    # rig : marionnette 2D ; 3d : rendu d'un modèle
           "appearance": str(d.get("appearance") or "")[:1500],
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
        out["events"][e] = {"expression": r.get("expression") if r.get("expression") in ex else ("neutre" if r else DEFAULT_EXPR.get(e, "neutre")),
                            "sound": r.get("sound") if r.get("sound") in SOUNDS else "none",
                            "move": r.get("move") if r.get("move") in MOVE_IDS else DEFAULT_MOVE[e],
                            "phrases": _lines(r.get("phrases") if "phrases" in r else DEFAULT_PHRASES.get(e))}
    out["chatter"] = _lines(d.get("chatter"), True)
    out["home"] = normalize_home(d.get("home"), ex)
    out["care"] = normalize_care(d.get("care"), ex, out["private"])
    out["menu"] = normalize_menu(d.get("menu"))
    out["bond"] = normalize_bond(d.get("bond"), ex)
    out["reminders"] = normalize_reminders(d.get("reminders"), ex)
    out["meet"] = bool(d.get("meet"))
    out["behave"] = normalize_behave(d.get("behave"))
    out["dates"] = normalize_dates(d.get("dates"))
    out["alarm"] = normalize_alarm(d.get("alarm"))
    out["jokes"] = normalize_jokes(d.get("jokes"))
    out["riddles"] = normalize_riddles(d.get("riddles"))
    chat = d.get("chat") if isinstance(d.get("chat"), dict) else {}
    out["chat"] = {"enabled": bool(chat.get("enabled")), "persona": _text(chat.get("persona"), 600)}
    out["lang"] = d.get("lang") if d.get("lang") in LANGS else "fr"
    return localize(out, out["lang"])


CARE_CATS = [("manger", "Manger"), ("boire", "Boire"), ("fumer", "Fumer"), ("jeu", "Activités")]
GAMES = [("attrape", "Attrape-moi (le toucher avant qu'il s'échappe)"), ("devine", "Gauche ou droite (deviner où il regarde)"), ("danse", "Danse (taper pour le faire bouger)"), ("labyrinthe", "Labyrinthe (pencher la carte)"), ("chifumi", "Pierre-feuille-ciseaux"), ("simon", "Simon (suite de couleurs)"), ("boule", "Boule magique (secouer)"), ("perroquet", "Perroquet (il répète)"), ("chaudfroid", "Chaud-froid (GPS)")]
EFFECTS = ["faim", "soif", "bonheur", "humeur", "alcool", "herbe"]      # ce qui bouge dans ses jauges
BOOSTS = [("", "Aucun"), ("rire", "Fou rire"), ("dodo", "Somnolent"), ("energie", "Surexcité"), ("calin", "Aux anges"), ("etourdi", "Étourdi")]  # pendant 90 s
MAX_CAT, MAX_CARE = 15, 48
# Images du menu et des jauges ; chaque objet a en plus la sienne : i_<identifiant>.
UI_IMAGES = [("m_parler", "Menu : Parler"), ("m_activites", "Menu : Activités"), ("m_manger", "Menu : Manger"), ("m_boire", "Menu : Boire"), ("m_fumer", "Menu : Fumer"),
             ("m_jauges", "Menu : Jauges"), ("m_reglages", "Menu : Réglages"), ("m_dormir", "Menu : Dormir"), ("m_lumiere", "Menu : Lumière"), ("m_son", "Menu : Son"), ("m_veille", "Menu : Veille"), ("m_bavardage", "Menu : Bavardage"),
             ("m_maison", "Menu : Maison"), ("m_minuteur", "Menu : Minuteur"), ("m_wifi", "Menu : Wi-Fi"), ("m_recevoir", "Menu : Recevoir"), ("m_lieux", "Menu : Lieux"), ("m_capteurs", "Menu : Capteurs"), ("m_costume", "Menu : Costume"), ("m_apropos", "Menu : À propos"), ("m_outils", "Menu : Outils"), ("m_reveil", "Menu : Réveil"), ("m_veilleuse", "Menu : Veilleuse"), ("m_blague", "Menu : Blague"), ("m_devinette", "Menu : Devinette"), ("m_de", "Menu : Dé"), ("m_piece", "Menu : Pile ou face"), ("m_pas", "Menu : Pas"), ("m_dates", "Menu : Compte à rebours"), ("m_niveau", "Menu : Niveau à bulle"), ("m_respirer", "Menu : Respirer"), ("m_compteur", "Menu : Compteur"), ("m_message", "Menu : Message vocal"), ("m_telephone", "Menu : Téléphone"), ("g_bonheur", "Jauge : Bonheur"), ("g_humeur", "Jauge : Humeur"), ("g_faim", "Jauge : Faim"), ("g_soif", "Jauge : Soif")]
# Bulles du menu principal, dans l'ordre d'origine. L'ordre et les noms se changent dans le Studio.
MENU = [("parler", "Parler"), ("jeu", "Activités"), ("manger", "Manger"), ("boire", "Boire"), ("fumer", "Fumer"), ("jauges", "Jauges"), ("dormir", "Dormir"), ("maison", "Maison"), ("reglages", "Réglages"), ("minuteur", "Outils")]


def normalize_menu(m):
    names, out = dict(MENU), []
    for x in (m if isinstance(m, list) else [])[:16]:
        i = x.get("id") if isinstance(x, dict) else None
        if i in names and i not in [o["id"] for o in out]:
            label = _text(x.get("name"), 12) or names[i]
            out.append({"id": i, "name": names[i] if (i, label) == ("minuteur", "Minuteur") else label})   # la bulle est devenue « Outils »
    return out + [{"id": i, "name": n} for i, n in MENU if i not in [o["id"] for o in out]]


ICON_SIDE = 128                                                        # taille gardée sur la carte


def _care(i, cat, name, text="", expression="content", game="", boost="", **fx):
    return {"id": i, "cat": cat, "name": name, "expression": expression, "game": game, "boost": boost, "sound": item_sound(i, cat), "text": text, **{k: fx.get(k, 0) for k in EFFECTS}}


DEFAULT_CARE = [
    _care("hamburger", "manger", "Hamburger", "Miam, un bon hamburger !", "mange", faim=-45, bonheur=8, soif=5),
    _care("tacos", "manger", "Tacos", "Ça, c'est du tacos !", "mange", faim=-45, bonheur=8, soif=10),
    _care("pizza", "manger", "Pizza", "Une part... ou huit.", "mange", faim=-40, bonheur=10),
    _care("frites", "manger", "Frites", "Croustillantes à souhait.", "mange", faim=-20, bonheur=6, soif=8),
    _care("glace", "manger", "Glace", "Brrr, mais quel délice !", "mange", faim=-10, bonheur=12, humeur=5),
    _care("gateau", "manger", "Gâteau", "Du gâteau ! Trop bien !", "mange", faim=-15, bonheur=12, humeur=8, soif=5),
    _care("pomme", "manger", "Pomme", "Sain. Très sain. Trop sain ?", "mange", faim=-15, soif=-5, bonheur=2),
    _care("eau", "boire", "Eau", "Ahh, rafraîchissant.", "boit", soif=-45),
    _care("soda", "boire", "Soda", "Ça pétille !", "boit", soif=-30, bonheur=6, humeur=4),
    _care("jus", "boire", "Jus de fruits", "Plein de vitamines !", "boit", soif=-35, bonheur=4),
    _care("cafe", "boire", "Café", "Je sens l'énergie qui monte !", "boit", boost="energie", soif=-15, humeur=6),
    _care("biere", "boire", "Bière", "Santé !", "biere", soif=-15, bonheur=10, humeur=8, alcool=25),
    _care("joint", "fumer", "Joint", "Oh... les couleurs...", "fume", herbe=40, faim=20, soif=15, bonheur=10, humeur=10),
    _care("attrape", "jeu", "Attrape-moi", game="attrape"),
    _care("devine", "jeu", "Gauche ou droite", game="devine"),
    _care("danse", "jeu", "Danse", game="danse"),
    _care("labyrinthe", "jeu", "Labyrinthe", game="labyrinthe"),
    _care("chifumi", "jeu", "Chifumi", game="chifumi"),
    _care("simon", "jeu", "Simon", game="simon"),
    _care("boule", "jeu", "Boule magique", game="boule"),
    _care("perroquet", "jeu", "Perroquet", game="perroquet"),
    _care("chaudfroid", "jeu", "Chaud-froid", game="chaudfroid"),
]
SINCE_V2 = ["hamburger", "tacos", "pizza", "frites", "glace", "pomme", "jus", "cafe", "joint"]   # ajoutés aux compagnons existants
SINCE_V3 = ["labyrinthe"]
SINCE_V4 = ["chifumi"]
SINCE_V5 = ["simon", "boule", "perroquet", "chaudfroid"]
DEFAULT_DRUNK = ["Hips ! Tout va très bien !", "Tu sais que je t'aime bien, toi ?", "L'écran tourne... ou c'est moi ?", "J'ai une idée géniale. Je l'ai oubliée.",
                 "Une dernière ? Non... si ? Non.", "Pourquoi vous êtes deux ?", "Je vais juste fermer les yeux...", "Et là je lui dis... je sais plus."]
DEFAULT_HIGH = ["Hé hé... mes pixels ont des pixels.", "Et si l'écran... c'était toi qui étais dedans ?", "J'ai tellement faim que je mangerais la batterie.",
                "Pourquoi on dit un écran et pas une écrane ? Ha ha ha !", "Je réfléchis. Ça fait trois jours. Ou trois secondes.", "Chuuut... le Wi-Fi nous écoute.",
                "Mon bouton reset a une tête rigolote.", "C'est l'histoire d'un octet... non, j'ai perdu l'octet.", "Je suis rond. L'écran est rond. Tout s'explique !",
                "HA HA ! Tu as vu ta tête ? Elle est géniale."]


def _phrases(v, default):
    v = v if isinstance(v, list) else default
    return [t for t in (_text(p, 90) for p in v[:20]) if t]


def default_care(private):
    """Le cannabis n'est mis d'office que sur un compagnon privé : à ajouter soi-même pour une version partagée."""
    return [dict(x) for x in DEFAULT_CARE if private or x["cat"] != "fumer"]


def normalize_care(k, ex, private=False):
    """Repas, boissons, fumée, activités et phrases. Absent ou d'une version précédente : complété avec les nouveautés."""
    k = k if isinstance(k, dict) else {}
    src = k.get("items") if isinstance(k.get("items"), list) else default_care(private)
    if isinstance(k.get("items"), list) and k.get("v") != 5:
        have = {str(x.get("id")) for x in src if isinstance(x, dict)}
        new = (SINCE_V2 if k.get("v") not in (2, 3, 4) else []) + (SINCE_V3 if k.get("v") not in (3, 4) else []) + (SINCE_V4 if k.get("v") != 4 else []) + SINCE_V5
        src = src + [x for x in default_care(private) if x["id"] in new and x["id"] not in have]
    items, seen, count = [], set(), {}
    for x in src[:96]:
        if not isinstance(x, dict) or len(items) >= MAX_CARE:
            continue
        rid, cat = str(x.get("id", "")), x.get("cat")
        if not NAME_RE.match(rid) or len(rid) > 24 or rid in seen or cat not in dict(CARE_CATS) or count.get(cat, 0) >= MAX_CAT:
            continue
        seen.add(rid)
        count[cat] = count.get(cat, 0) + 1
        o = {"id": rid, "cat": cat, "name": _text(x.get("name"), 18) or rid,
             "expression": x.get("expression") if x.get("expression") in ex else "content",
             "game": x.get("game") if x.get("game") in dict(GAMES) else ("attrape" if cat == "jeu" else ""),
             "boost": x.get("boost") if x.get("boost") in dict(BOOSTS) else "", "text": _text(x.get("text"), 90),
             "sound": x.get("sound") if x.get("sound") in SOUNDS else item_sound(rid, cat)}
        o.update({e: _int(x.get(e), -100, 100) for e in EFFECTS})
        items.append(o)
    return {"v": 5, "items": items, "drunk": _phrases(k.get("drunk"), DEFAULT_DRUNK), "high": _phrases(k.get("high"), DEFAULT_HIGH)}


def image_names(c):
    """Toutes les images d'objets, de menu et de jauges que la carte peut afficher."""
    return sorted({"i_" + x["id"] for x in c["care"]["items"]} | {n for n, _ in UI_IMAGES})


ACTION_ON = ["menu"] + EVENT_IDS
URL_RE = re.compile(r"^http://[A-Za-z0-9.\-]+(:\d{1,5})?$")
HOOK_RE = re.compile(r"^[A-Za-z0-9_-]{1,64}$")
ENTITY_RE = re.compile(r"^[a-z_]{1,30}\.[a-z0-9_]{1,64}$")


ROOMS_MAX, ROOM_ENTITIES, ROOMS_TOTAL = 8, 16, 64    # pièces du menu « Maison », une diapo chacune
ROOM_RE = re.compile(r"^p[0-9]{1,3}$")


def normalize_home(h, ex):
    """Réglages Home Assistant : activés ou non, réactions ajoutées par l'utilisateur, actions vers la maison."""
    h = h if isinstance(h, dict) else {}
    url = str(h.get("url") or "").strip().rstrip("/")[:80]
    out = {"enabled": bool(h.get("enabled")), "url": url if URL_RE.match(url) else "", "reactions": [], "actions": []}
    seen = set(EVENT_IDS)
    for r in (h.get("reactions") or [])[:20]:
        rid = str(r.get("id", ""))
        if not NAME_RE.match(rid) or rid in seen:
            continue
        seen.add(rid)
        out["reactions"].append({"id": rid, "label": _text(r.get("label"), 30) or rid, "expression": r.get("expression") if r.get("expression") in ex else "neutre",
                                 "sound": r.get("sound") if r.get("sound") in SOUNDS else "none", "move": r.get("move") if r.get("move") in MOVE_IDS else "immobile",
                                 "text": _text(r.get("text"), 90)})
    for a in (h.get("actions") or [])[:8]:
        hook = str(a.get("webhook") or "").strip()
        out["actions"].append({"on": a.get("on") if a.get("on") in ACTION_ON else "menu", "label": _text(a.get("label"), 24),
                               "webhook": hook if HOOK_RE.match(hook) else ""})
    out["entities"] = []
    for e in (h.get("entities") if isinstance(h.get("entities"), list) else [])[:14]:
        eid = str((e or {}).get("id") or "").strip().lower() if isinstance(e, dict) else ""
        if isinstance(e, dict):
            out["entities"].append({"id": eid if ENTITY_RE.match(eid) else "", "name": _text(e.get("name"), 12)})
    out["rooms"], keys, total = [], set(), 0
    for r in (h.get("rooms") if isinstance(h.get("rooms"), list) else [])[:ROOMS_MAX]:
        if not isinstance(r, dict):
            continue
        key = str(r.get("key") or "")
        if not ROOM_RE.match(key) or key in keys:
            key = next("p%d" % i for i in range(1000) if "p%d" % i not in keys)
        keys.add(key)
        items = []
        for e in (r.get("entities") if isinstance(r.get("entities"), list) else [])[:min(ROOM_ENTITIES, ROOMS_TOTAL - total)]:
            if isinstance(e, dict):
                eid = str(e.get("id") or "").strip().lower()
                items.append({"id": eid if ENTITY_RE.match(eid) else "", "name": _text(e.get("name"), 12)})
        total += len(items)
        out["rooms"].append({"key": key, "name": _text(r.get("name"), 14), "entities": items})
    pid = str(h.get("progress") or "").strip().lower()
    out["progress"] = pid if ENTITY_RE.match(pid) else ""
    out["progress_name"] = _text(h.get("progress_name"), 12)
    sid = str(h.get("progress_state") or "").strip().lower()
    out["progress_state"] = sid if ENTITY_RE.match(sid) else ""
    for k in ("progress_time", "room"):
        v = str(h.get(k) or "").strip().lower()
        out[k] = v if ENTITY_RE.match(v) else ""
    out["room_name"] = _text(h.get("room_name"), 12)
    for k in ("todo", "calendar", "night", "person"):
        v = str(h.get(k) or "").strip().lower()
        out[k] = v if ENTITY_RE.match(v) else ""
    out["watch"] = []
    for w in (h.get("watch") if isinstance(h.get("watch"), list) else [])[:8]:
        if not isinstance(w, dict):
            continue
        wid = str(w.get("id") or "").strip().lower()
        out["watch"].append({"id": wid if ENTITY_RE.match(wid) else "", "op": w.get("op") if w.get("op") in ("=", ">", "<") else "=",
                             "value": _text(w.get("value"), 24), "minutes": _int(w.get("minutes"), 0, 720, 0), "text": _text(w.get("text"), 90)})
    return out


def home_file(c):
    """Fichier des réglages maison, à part : il peut être envoyé seul à la carte."""
    h = c["home"]
    rows = [["H", int(h["enabled"]), h["url"]]]
    rows += [["HR", r["id"], r["expression"], r["sound"], r["move"], screen_text(r["text"])] for r in h["reactions"]]
    rows += [["HA", a["on"], a["webhook"], screen_text(a["label"]) or a["webhook"]] for a in h["actions"] if a["webhook"]]
    rows += [["HE", e["id"], screen_text(e["name"]) or e["id"].split(".")[1][:12]] for e in h["entities"] if e["id"]]
    for r in h["rooms"]:                                 # après les entités « partout » : chaque pièce puis ses entités
        rows.append(["HZ", r["key"], screen_text(r["name"]) or r["key"]])
        rows += [["ZE", e["id"], screen_text(e["name"]) or e["id"].split(".")[1][:12]] for e in r["entities"] if e["id"]]
    if h["progress"]:
        more = [h["progress_state"], h["progress_time"]]
        while more and not more[-1]:
            more.pop()
        rows.append(["HP", h["progress"], screen_text(h["progress_name"]) or ("Print" if c.get("lang") == "en" else "Impression")] + more)
    if h["room"]:
        rows.append(["HT", h["room"], screen_text(h["room_name"]) or ("Room" if c.get("lang") == "en" else "Pièce")])
    rows += [[k, h[n]] for k, n in (("HL", "todo"), ("HC", "calendar"), ("HN", "night"), ("HO", "person")) if h[n]]
    rows += [["HW", w["id"], w["op"], w["value"], w["minutes"], screen_text(w["text"])] for w in h["watch"] if w["id"] and w["value"] and w["text"]]
    return "".join("\t".join(str(v) for v in r) + "\n" for r in rows)


def screen_text(t):
    """La police de la carte ne connaît que le latin-1 : on remplace ou retire le reste."""
    for a, b in (("\u2026", "..."), ("\u0153", "oe"), ("\u0152", "OE"), ("\u2019", "'"), ("\u2018", "'"), ("\u2013", "-"), ("\u2014", "-"), ("\u00a0", " "), ("\u202f", " ")):
        t = t.replace(a, b)
    return re.sub(r" {2,}", " ", "".join(c for c in t if 32 <= ord(c) <= 255)).strip()


SEQ_MS, SEQ_MAX = 50, 60
SEQ_DIRS = {"rig": "seq2d", "3d": "seq3d"}    # chaque mode d'animation garde ses propres fichiers
              # séquences 3D : 20 images par seconde, 60 images au plus par animation


def seq_name(view, expression, k):
    return "r_%s%s_%03d" % (PREFIX[view], expression, k)


def frames_for(c, n, have):
    """Images envoyées pour l'animation n : (durée d'une image, noms). La séquence 3D si elle existe, sinon les images."""
    x = c["expressions"][n]
    if c.get("render") in SEQ_DIRS:
        stem = "r_%s%s_" % (PREFIX[c["view"]], n)
        seq = sorted(s for s in have if s.startswith(stem) and len(s) == len(stem) + 3 and s[-3:].isdigit())
        if seq:
            return SEQ_MS, seq
    return x["ms"], [PREFIX[c["view"]] + f for f in x["frames"] if PREFIX[c["view"]] + f in have]


CARD_MS = 75   # sur la carte, les séquences sont allégées : 13 images/s au lieu de 20 (cache et microSD limités)


def card_frames(c, n, have):
    """Comme frames_for, pour ce qui part sur la carte : une séquence garde sa durée avec moins d'images."""
    ms, names = frames_for(c, n, have)
    if ms != SEQ_MS or not names or not names[0].startswith("r_"):
        return ms, names
    step = c.get("_card_ms", CARD_MS)                  # la montre allège encore plus quand sa mémoire l'exige
    count = max(1, round(len(names) * ms / step))
    return step, [names[i * len(names) // count] for i in range(count)]


def rgb565(h):
    r, g, b = (int(h[i:i + 2], 16) for i in (1, 3, 5))
    return (r >> 3) << 11 | (g >> 2) << 5 | b >> 3


def screen_scale(c, zoom=1.0):
    """Agrandissement des images à l'écran : celui du mode, compensé si elles ont été réduites, puis la taille choisie."""
    base = SIZES[c["style"]][c["view"]][1]
    k = base if zoom == 1 else round(base / zoom, 4)
    return k if c.get("size", 100) == 100 else round(k * c["size"] / 100, 4)


def device_file(c, have, zoom=1.0):
    """Texte lu par la carte (une ligne par élément, champs séparés par des tabulations). `have` : sprites existants."""
    rows = [["V", 1], ["I", c["id"], screen_text(c["name"])], ["C", rgb565(c["accent"]), rgb565(c["background"])], ["T", c["talk"]], ["W", c["view"], screen_scale(c, zoom), int(c["style"] != "pixel")],
            ["G"] + [c["gauges"][g] for g in GAUGES], ["D", c["evolution"]["max_par_jour"]]]
    if c.get("lang") == "en":
        rows.insert(1, ["LG", "en"])
    f = normalize_face(c.get("face"))                  # cadran : lu par la montre seulement
    rows.append(["F", int(f["on"]), f["style"], f["x"], f["y"], f["size"], int(f["front"]), rgb565(f["color"]), f["opacity"], f["away"]])
    for n, x in c["expressions"].items():
        ms, names = card_frames(c, n, have)
        rows.append(["X", n, ms, x["effect"], ",".join(names), int(ANIMS[n]["loop"]) if n in ANIMS else 1])
    for e, r in c["events"].items():
        d = c["evolution"].get(e, {})
        rows.append(["E", e] + [d.get(g, 0) for g in GAUGES])
        rows.append(["R", e, r["expression"], r["sound"], r["move"]])
        rows += [["P", e, p["level"], screen_text(p["text"])] for p in r["phrases"]]
    rows += [["B", p["when"], p["level"], screen_text(p["text"])] for p in c["chatter"]]
    rows += [["A", int(c["chat"]["enabled"]), screen_text(c["chat"]["persona"])]]
    rows += [["M", x["id"], screen_text(x["name"])] for x in c["menu"]]
    for r in c["reminders"]:
        if r["on"] and r["text"] and (r["at"] or r["every"]):
            at = int(r["at"][:2]) * 60 + int(r["at"][3:]) if r["at"] else -1
            rows.append(["RM", at, r["every"], r["day"], r["expression"], screen_text(r["text"])])
    rows += [["MT", int(c["meet"])]]
    rows += [["BH"] + [c["behave"][k] for k, _, _ in BEHAVE]]
    rows += [["AL", int(c["alarm"]["at"][:2]) * 60 + int(c["alarm"]["at"][3:]), c["alarm"]["days"]]]
    rows += [["JK", screen_text(t)] for t in c["jokes"] if screen_text(t)]
    rows += [["RD", screen_text(x["q"]), screen_text(x["a"])] for x in c["riddles"]]
    rows += [["DT", x["month"], x["day"], screen_text(x["label"])] for x in c["dates"] if screen_text(x["label"])]
    for level, t in enumerate(c["bond"], 2):
        rows.append(["L", level, t["expression"], t["move"]])
        rows += [["LP", level, screen_text(p)] for p in t["phrases"]]
    rows += [["Q", x["id"], x["cat"]] + [x[e] for e in EFFECTS] + [x["expression"], x["game"], x["boost"], screen_text(x["name"]), screen_text(x["text"]), x["sound"]] for x in c["care"]["items"]]
    rows += [["QI", screen_text(t)] for t in c["care"]["drunk"]]
    rows += [["QH", screen_text(t)] for t in c["care"]["high"]]
    return "".join("\t".join(str(v) for v in r) + "\n" for r in rows)
