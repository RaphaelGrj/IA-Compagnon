# Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
"""Animations : pour chaque expression, la durée d'une image, si elle tourne en boucle, et la pose de chaque image.
Chaque image : (description affichée, description pour l'IA en anglais, plus fiable avec les générateurs d'images)."""


def a(ms, loop, *frames):
    return {"ms": ms, "loop": loop, "frames": [tuple(f.split(" | ")) for f in frames]}


ANIMS = {
    "neutre": a(160, True, "repos, début d'inspiration | relaxed neutral pose, start of inhale", "poitrine qui se soulève un peu | chest slightly rising",
                "à moitié inspiré | half inhaled, shoulders a bit higher", "poumons pleins, épaules hautes | full inhale, shoulders at their highest",
                "début d'expiration | start of exhale", "à moitié expiré | half exhaled", "épaules presque basses | shoulders almost down", "fin d'expiration | end of exhale, relaxed"),
    "clignement": a(45, False, "paupières à moitié baissées | eyelids half closed", "yeux fermés | eyes fully closed", "paupières qui remontent | eyelids reopening"),
    "parle": a(100, True, "bouche à peine ouverte (M, B) | mouth barely open (M, B sound)", "bouche moyenne ouverte (E) | mouth medium open (E sound)",
               "bouche grande ouverte (A) | mouth wide open (A sound)", "bouche ronde (O) | round mouth (O sound)",
               "bouche étirée, dents visibles (I) | wide stretched mouth, teeth visible (I sound)", "bouche qui se referme | mouth closing"),
    "marche": a(90, True, "contact : jambe droite devant, talon qui touche | walk contact pose, right leg forward, heel touching",
                "amorti : poids sur la jambe droite, corps au plus bas | walk down pose, weight on right leg, body at lowest",
                "passage : jambe gauche passe près de la droite | walk passing pose, left leg passing the right leg",
                "poussée : corps au plus haut sur la jambe droite | walk up pose, body at highest on right leg",
                "contact : jambe gauche devant | walk contact pose, left leg forward", "amorti sur la jambe gauche | walk down pose on left leg",
                "passage : jambe droite passe près de la gauche | walk passing pose, right leg passing the left leg", "poussée sur la jambe gauche | walk up pose on left leg"),
    "saute": a(62, True, "accroupi, prêt à bondir | crouching, ready to jump", "jambes qui poussent | legs pushing off", "décollage, bras qui montent | take-off, arms swinging up",
               "en l'air, bras levés | in the air, arms raised", "sommet du saut, jambes repliées | top of the jump, legs tucked", "début de descente | starting to fall",
               "jambes tendues vers le sol | legs reaching for the ground", "réception, genoux pliés | landing, knees bent"),
    "assis": a(110, False, "debout, genoux qui fléchissent | standing, knees starting to bend", "à mi-hauteur | halfway down", "fesses presque au sol | almost touching the floor",
               "assis, encore penché en avant | just sat down, still leaning forward", "assis détendu | sitting relaxed on the floor"),
    "couche": a(140, False, "assis qui bascule sur le côté | sitting, starting to lean sideways", "appuyé sur un coude | propped on one elbow", "presque allongé | almost lying down",
                "allongé sur le côté, yeux ouverts | lying on the side, eyes open", "allongé, paupières lourdes | lying, heavy eyelids", "allongé, yeux fermés | lying, eyes closed, peaceful"),
    "salut": a(100, True, "main à hauteur d'épaule | hand raised to shoulder height", "bras levé, main vers l'extérieur | arm up, hand tilted outward", "main à la verticale | hand vertical",
               "main vers l'intérieur | hand tilted inward", "main à la verticale, sourire plus grand | hand vertical, bigger smile", "main vers l'extérieur | hand tilted outward again"),
    "toque": a(100, True, "s'approche de la vitre, main levée | leaning toward the viewer, fist raised", "poing en arrière | fist pulled back", "poing qui avance | fist moving forward",
               "poing contre la vitre | knuckles touching the glass, seen from front", "petit rebond du poing | fist bouncing back slightly", "regard curieux à travers la vitre | peering curiously through the glass"),
    "tombe": a(90, False, "perd l'équilibre | losing balance", "bras qui moulinent | arms flailing", "jambes en l'air | legs kicking in the air", "en chute, tête en bas de côté | tumbling sideways while falling",
               "impact, écrasé au sol | squashed on impact", "assis sonné au sol | sitting dazed on the floor"),
    "content": a(110, True, "début de sourire | smile starting", "sourire franc | big smile", "yeux qui plissent de joie | eyes squinting with joy", "petit rebond joyeux vers le haut | happy bounce up",
                 "rebond au plus haut, rire | top of the bounce, laughing", "retour, toujours souriant | coming down, still smiling"),
    "grands_ouverts": a(80, True, "sursaut : épaules qui montent | startled, shoulders jumping up", "yeux écarquillés, bouche en O | wide eyes, O-shaped mouth",
                        "au maximum de la surprise | peak surprise, leaning back", "relâchement, encore étonné | relaxing, still amazed"),
    "fermes": a(200, True, "yeux fermés, visage paisible | eyes closed, peaceful face", "tête qui s'incline un peu | head tilting slightly", "tête inclinée, petit sourire | head tilted, faint smile", "retour vers le centre | head returning to center"),
    "fronces": a(110, True, "sourcils qui descendent | eyebrows lowering", "froncement net, bouche pincée | clear frown, pursed mouth", "joues gonflées, poings serrés | puffed cheeks, clenched fists", "souffle d'agacement | annoyed huff"),
    "tristes": a(150, True, "regard qui baisse | gaze dropping", "coins de la bouche qui tombent | mouth corners turning down", "épaules affaissées | slumped shoulders", "tête basse, yeux brillants | head down, teary shiny eyes",
                 "grand soupir | big sigh", "petit reniflement | small sniff"),
    "spirales": a(90, True, "yeux en spirale, tête penchée à gauche | spiral eyes, head tilted left", "tête vers l'arrière | head rolling backward", "tête penchée à droite | head tilted right",
                  "tête vers l'avant | head rolling forward", "vacille à gauche | wobbling left", "vacille à droite | wobbling right"),
    "mi_clos": a(220, True, "paupières à moitié | half-lidded eyes", "tête qui pique un peu | head drooping", "début de bâillement | starting to yawn", "bâillement complet | full yawn"),
    "fermes_souriants": a(150, True, "yeux fermés, sourire | closed eyes, smile", "sourire plus large, menton levé | wider smile, chin up", "soupir d'aise | content sigh", "retour au sourire calme | back to a calm smile"),
    "alertes": a(100, True, "se redresse d'un coup | straightening up quickly", "yeux ouverts, sourcils hauts | alert eyes, raised eyebrows", "coup d'œil à gauche | quick glance left", "coup d'œil à droite | quick glance right"),
    "regard_gauche": a(70, False, "yeux à mi-chemin vers la gauche | eyes halfway to the left", "yeux à gauche, tête qui suit | eyes left, head starting to follow", "tête tournée vers la gauche | head turned to the left"),
    "regard_droite": a(70, False, "yeux à mi-chemin vers la droite | eyes halfway to the right", "yeux à droite, tête qui suit | eyes right, head starting to follow", "tête tournée vers la droite | head turned to the right"),
    "glissent": a(110, True, "penche un peu | leaning slightly", "penche davantage, bras écartés | leaning more, arms out", "presque en perte d'équilibre | almost losing balance", "se rattrape | catching balance"),
    "concentres": a(160, True, "regard fixe | focused stare", "langue qui dépasse un peu | tongue slightly out", "sourcils serrés | brows drawn together", "petit hochement de tête | small nod"),
    "cherchent": a(130, True, "regarde à gauche | looking left", "main en visière à gauche | hand over eyes, searching left", "palpe le bord gauche | feeling the left edge of the screen", "se retourne vers le centre | turning back to center",
                   "regarde à droite | looking right", "main en visière à droite | hand over eyes, searching right", "palpe le bord droit | feeling the right edge", "hausse les épaules | shrugging"),
    "endormi": a(260, True, "dort, inspiration | sleeping, inhaling", "dort, poumons pleins | sleeping, full breath", "petite bulle au nez | small snot bubble appears", "bulle plus grosse | bubble growing", "dort, expiration | sleeping, exhaling", "bulle qui éclate | bubble popping"),
    "mange": a(120, True, "les mains devant lui, comme s'il tenait de la nourriture | hands in front of him as if holding food", "porte les mains à la bouche | bringing hands to the mouth", "grande bouchée, bouche ouverte | big bite, mouth wide open",
               "croque | biting down", "mâche, joues gonflées | chewing, puffed cheeks", "mâche, yeux plissés de plaisir | chewing, eyes closed with pleasure"),
    "boit": a(130, True, "une main devant lui, comme s'il tenait un verre | one hand in front as if holding a glass", "lève la main | raising the hand", "boit, tête un peu en arrière | drinking, head slightly back",
              "continue de boire | still drinking", "baisse la main | lowering the hand", "soupir de satisfaction | satisfied ahh"),
    "biere": a(130, True, "une main devant lui, comme s'il tenait une bière | one hand in front as if holding a beer", "lève la main pour trinquer | raising the hand for a toast", "boit à grandes gorgées, tête en arrière | gulping, head back",
               "continue de boire | still drinking", "moustache de mousse | foam moustache on the upper lip", "baisse la main, ravi | lowering the hand, delighted"),
    "fume": a(160, True, "une main près de la bouche, deux doigts tendus | one hand near the mouth, two fingers extended", "porte les doigts aux lèvres | bringing the fingers to the lips", "inspire, joues creusées, yeux fermés | inhaling, cheeks drawn in, eyes closed",
              "retient son souffle, joues gonflées | holding breath, puffed cheeks", "souffle un petit nuage de fumée | blowing out a small smoke cloud", "sourire béat, yeux rouges mi-clos | goofy smile, red half-closed eyes"),
    "plane": a(220, True, "yeux très rouges mi-clos, sourire béat | very red half-closed eyes, goofy smile", "se balance doucement à gauche | swaying gently to the left", "paupières qui tombent, presque endormi | eyelids drooping, almost asleep",
               "sursaute à peine, yeux rouges | barely startles, red eyes", "se balance à droite | swaying to the right", "regarde sa main, fasciné | staring at his own hand, fascinated"),
    "noel": a(180, True, "bonnet de Noël rouge à pompon blanc, pose neutre | wearing a red Santa hat with a white pompom, relaxed neutral pose", "le pompon se balance à gauche | the pompom swinging to the left",
              "petit clignement joyeux | quick happy blink", "le pompon se balance à droite | the pompom swinging to the right"),
    "halloween": a(180, True, "petit chapeau pointu violet et cape noire, pose neutre | wearing a small purple pointed hat and a black cape, relaxed neutral pose", "sourire malicieux | mischievous grin",
                   "la cape qui ondule, yeux plissés | cape fluttering, narrowed eyes", "petit « bouh ! » bouche ouverte | playful boo, mouth open"),
    "rire": a(100, True, "pouffe, yeux rouges plissés | snickering, red squinting eyes", "bouche grande ouverte de rire | mouth wide open laughing", "plié en avant, mains sur le ventre | bent forward, hands on belly",
              "tête en arrière, éclat de rire | head thrown back, bursting with laughter", "essuie une larme de rire | wiping a tear of laughter", "essaie de se retenir, joues gonflées | trying to hold it in, puffed cheeks"),
    "ivre": a(160, True, "titube vers la gauche, joues rouges | staggering to the left, red cheeks", "au bord de tomber à gauche, bras qui compensent | about to fall left, arms flailing for balance", "se redresse, sourire béat | straightening up, goofy smile",
              "hoquet, épaules qui sursautent | hiccup, shoulders jumping", "titube vers la droite | staggering to the right", "au bord de tomber à droite | about to fall right",
              "paupières lourdes, un œil à moitié fermé | heavy eyelids, one eye half closed", "se ressaisit, air très sérieux | pulling himself together, overly serious face"),
}


def frame_names(n):
    k = len(ANIMS[n]["frames"]) if n in ANIMS else 1
    return [n] + ["%s_%d" % (n, i) for i in range(2, k + 1)]
