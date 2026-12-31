
/* ---------- IA : prompts ---------- */
let iaAnim = "neutre", iaLang = "en", iaBg = "#FF00FF";
const STYLE = {
  "3d": { fr: "Animation 3D (type film d'animation)", en: "high-quality 3D animated feature film style, soft rounded shapes, expressive large eyes, smooth materials, subtle subsurface scattering, soft studio key light from the top left, clean readable silhouette, no motion blur",
    frt: "style film d'animation 3D de grande qualité, formes rondes et douces, grands yeux expressifs, matières lisses, lumière studio douce venant d'en haut à gauche, silhouette très lisible, sans flou de mouvement" },
  pixel: { fr: "Pixel art", en: "clean retro pixel art, crisp square pixels, no anti-aliasing, no gradients, limited palette of 32 colors, 1-pixel dark outline, flat cel shading, each frame designed on a {px}x{px} pixel grid",
    frt: "pixel art net, pixels carrés, sans lissage ni dégradé, palette limitée à 32 couleurs, contour sombre d'un pixel, aplats, chaque image conçue sur une grille de {px}x{px} pixels" } };
const FRAMING = { visage: ["Only the face (eyes and mouth), centered, front view, no body", "Seulement le visage (yeux et bouche), centré, de face, sans corps"],
  portrait: ["Head and shoulders bust, front view, centered, the bust cut off exactly at the bottom edge of the cell", "Buste tête et épaules, de face, centré, coupé exactement au bord bas de la case"],
  corps: ["Full body, entire character visible from head to feet, centered, feet resting on the same invisible ground line near the bottom of the cell, same camera distance in every cell", "Corps entier, de la tête aux pieds, centré, les pieds sur la même ligne de sol invisible près du bas de la case, même distance de caméra partout"] };
const side = n => n === "marche" && D.view === "corps" ? (iaLang === "en" ? " Side view (three-quarter) facing RIGHT." : " Vue de côté (trois quarts), tourné vers la DROITE.") : "";
function base() {
  const en = iaLang === "en", st = STYLE[D.style][en ? "en" : "frt"].replaceAll("{px}", S.model.sizes[D.style][D.view][0]), who = D.appearance.trim();
  return en ? `Character: exactly the character from the attached reference image${who ? " (" + who + ")" : ""}. Keep the identical design, proportions, colors and outfit in every image.\nStyle: ${st}.\nFraming: ${FRAMING[D.view][0]}.\nBackground: perfectly flat solid ${iaBg}, no shadow, no floor, no text, no border, no grid lines, never use ${iaBg} on the character.`
    : `Personnage : exactement celui de l'image de référence jointe${who ? " (" + who + ")" : ""}. Même design, mêmes proportions, couleurs et tenue sur toutes les images.\nStyle : ${st}.\nCadrage : ${FRAMING[D.view][1]}.\nFond : uni ${iaBg}, sans ombre, sans sol, sans texte, sans bordure ni lignes de grille ; jamais de ${iaBg} sur le personnage.`;
}
const poses = n => D.expressions[n].frames.map((f, i) => { const p = S.model.anims[n]?.frames[i]; return p ? p[iaLang === "en" ? 1 : 0] : D.expressions[n].brief; });
function held(n) {
  if (n === "noel" || n === "halloween") return iaLang === "en" ? " Costume exception: same character and colors, only add the costume accessories, and keep them inside the cell." : " Exception pour le déguisement : même personnage et mêmes couleurs, ajoute seulement les accessoires, sans qu'ils sortent de la case.";
  if (!["mange", "boit", "biere", "fume"].includes(n)) return "";
  return iaLang === "en" ? " Do NOT draw the food, drink or object itself: only the gesture, the app adds the object image on top." : " Ne dessine PAS la nourriture, la boisson ou l'objet : seulement le geste, l'application ajoute l'image de l'objet par-dessus.";
}
function sheetPrompt(n) {
  const p = poses(n), [c, r] = gridOf(p.length), en = iaLang === "en";
  return (en ? `Animation sprite sheet, "${n}" animation, ${p.length} consecutive frames of a smooth loop.\nLayout: ${c} columns x ${r} rows of equal square cells, read left to right then top to bottom.`
    : `Planche d'animation « ${L(n)} », ${p.length} images consécutives d'un mouvement fluide.\nDisposition : ${c} colonnes x ${r} lignes de cases carrées égales, lues de gauche à droite puis de haut en bas.`)
    + side(n) + held(n) + "\n" + base() + "\n" + (en ? "Frames (small, progressive changes between neighbours; head size and position stay stable):" : "Images (petits changements progressifs ; la tête garde la même taille et la même place) :") + "\n" + p.map((x, i) => `${i + 1}. ${x}`).join("\n");
}
// Icônes : une image carrée par objet ou bulle, nommée comme le fichier attendu (« Importer plusieurs fichiers » les range).
const ICON_HINT = { m_telephone: ["smartphone with a small bluetooth symbol", "téléphone avec un petit symbole Bluetooth"], m_lieux: ["map location pin", "repère de carte"], m_capteurs: ["small radar gauge", "petit radar"], m_costume: ["red Santa hat", "bonnet de Noël"], m_apropos: ["letter i inside a circle", "lettre i dans un rond"], i_labyrinthe: ["small round maze with a star in the middle", "petit labyrinthe rond avec une étoile"], m_outils: ["small toolbox", "petite boîte à outils"], m_reveil: ["twin bell alarm clock", "réveil à deux cloches"], m_veilleuse: ["glowing crescent moon night light", "veilleuse en croissant de lune"], m_blague: ["laughing speech bubble", "bulle qui rit"], m_devinette: ["big question mark", "gros point d'interrogation"], m_de: ["white die showing five", "dé blanc montrant cinq"], m_piece: ["golden coin with a star", "pièce d'or avec une étoile"], m_pas: ["two footprints", "deux empreintes de pas"], m_dates: ["calendar page with a heart", "page de calendrier avec un cœur"], i_chifumi: ["hand making the scissors sign", "main qui fait ciseaux"], i_simon: ["round toy with four colored quarters", "jouet rond à quatre quartiers colorés"], i_boule: ["purple crystal ball with stars", "boule de cristal violette"], i_perroquet: ["colorful parrot head", "tête de perroquet colorée"], i_chaudfroid: ["half red half blue thermometer", "thermomètre rouge et bleu"], m_niveau: ["spirit level with a green bubble", "niveau à bulle vert"], m_respirer: ["soft blue concentric breathing circles", "cercles de respiration bleus"], m_compteur: ["hand tally counter", "compteur à main"], m_message: ["microphone with a heart", "micro avec un cœur"] };
const NEW_ICONS = ["i_labyrinthe", "m_lieux", "m_capteurs", "m_costume", "m_apropos", "i_chifumi", "m_outils", "m_reveil", "m_veilleuse", "m_blague", "m_devinette", "m_de", "m_piece", "m_pas", "m_dates", "i_simon", "i_boule", "i_perroquet", "i_chaudfroid", "m_niveau", "m_respirer", "m_compteur", "m_message", "m_telephone"];
function iconList() {
  const en = iaLang === "en", items = D.care.items.map(x => ["i_" + x.id, x.name]), ui = S.model.ui_images.map(([n, l]) => [n, l.replace("Menu : ", "").replace("Jauge : ", en ? "gauge: " : "jauge ")]);
  return [...items, ...ui].map(([n, l]) => ({ file: n + ".png", name: n, text: ICON_HINT[n]?.[en ? 0 : 1] || l }));
}
function iconPrompt(list) {
  const en = iaLang === "en";
  return (en ? `Icons for a small round screen: one SEPARATE square image per line, ${D.style === "pixel" ? "pixel art" : "soft 3D render"}, same style and lighting for all, one simple object centered and filling the frame, readable at very small size, flat solid ${iaBg} or transparent background, no text, no shadow, no character. Give each image the file name shown.`
    : `Icônes pour un petit écran rond : une image carrée SÉPARÉE par ligne, ${D.style === "pixel" ? "pixel art" : "rendu 3D doux"}, même style et même éclairage, un objet simple centré qui remplit le cadre, lisible en tout petit, fond uni ${iaBg} ou transparent, sans texte, sans ombre, sans personnage. Donne à chaque image le nom de fichier indiqué.`)
    + "\n" + list.map(x => `${x.file} : ${x.text}`).join("\n");
}
function newPrompt() {                                          // ce qui s'est ajouté aux demandes précédentes
  const en = iaLang === "en", imp = S.model.views[D.view];
  const sheets = ["noel", "halloween"].filter(n => imp[n] && D.expressions[n]);
  return (en ? "Additional sheets, in addition to the previous ones. Same reference image, same rules: one sheet at a time, wait for \"next\"." : "Planches supplémentaires, à ajouter aux précédentes. Même image de référence, mêmes règles : une planche à la fois, attends « suivant ».")
    + "\n\n" + sheets.map((n, i) => `## ${i + 1}.\n${sheetPrompt(n)}`).join("\n\n") + `\n\n## ${sheets.length + 1}.\n` + iconPrompt(iconList().filter(x => NEW_ICONS.includes(x.name)));
}
const framePrompt = (n, i) => (iaLang === "en" ? `Single animation frame ${i + 1} of ${D.expressions[n].frames.length} for "${n}", one character only, square image.` : `Une seule image d'animation (${i + 1} sur ${D.expressions[n].frames.length}) pour « ${L(n)} », un seul personnage, image carrée.`) + side(n) + held(n) + "\n" + base() + "\n" + (iaLang === "en" ? "Pose: " : "Pose : ") + poses(n)[i] + ".";
const refPrompt = () => (iaLang === "en" ? "Character reference sheet: front view, three-quarter view and side view of the same character, neutral relaxed pose." : "Fiche de référence : le même personnage de face, de trois quarts et de profil, pose neutre.") + "\n" + base().replace(iaLang === "en" ? "exactly the character from the attached reference image" : "exactement celui de l'image de référence jointe", iaLang === "en" ? "my character, described here" : "mon personnage, décrit ici");
function allPrompt(list) {
  const en = iaLang === "en", total = list.reduce((s, n) => s + D.expressions[n].frames.length, 0);
  return (en ? `You will produce every sprite of an animated companion: ${list.length} animations, ${total} frames.\nRules: generate ONE sprite sheet per animation, in the order below. After each sheet, stop and wait for me to say "next". Never change the character design between sheets; always reuse the reference image.`
    : `Tu vas produire tous les sprites d'un compagnon animé : ${list.length} animations, ${total} images.\nRègles : génère UNE planche par animation, dans l'ordre ci-dessous. Après chaque planche, arrête-toi et attends que je dise « suivant ». Ne change jamais le design ; réutilise toujours l'image de référence.`)
    + "\n\n" + base() + "\n" + list.map((n, k) => { const p = poses(n), [c, r] = gridOf(p.length); return `\n## ${k + 1}. ${n} (${c}x${r})${side(n)}${held(n)}\n` + p.map((x, i) => `${i + 1}. ${x}`).join("\n"); }).join("\n")
    + `\n\n## ${list.length + 1}. ${en ? "Icons (after all the animations)" : "Icônes (après toutes les animations)"}\n` + iconPrompt(iconList());
}
const NEG = "different character, inconsistent design, extra limbs, extra fingers, cropped head, cut off feet, text, watermark, grid lines, borders, drop shadow, floor, gradient background, motion blur";
// Marionnette : les planches attendues (l'ordre des cases sert au découpage).
const RIG_FACES = [["clignement", "yeux fermés (clignement)", "eyes closed (blink)"], ["parle", "bouche ouverte (il parle)", "mouth open (talking)"], ["content", "grand sourire joyeux", "big happy smile"], ["grands_ouverts", "surpris, yeux grands ouverts", "surprised, wide open eyes"],
  ["fronces", "en colère, sourcils froncés", "angry, frowning"], ["tristes", "triste", "sad"], ["fermes_souriants", "aux anges, yeux fermés et sourire", "blissful, closed smiling eyes"], ["fermes", "calme, yeux fermés", "calm, eyes closed"], ["mi_clos", "fatigué, paupières à moitié", "tired, half-closed eyelids"],
  ["endormi", "endormi", "asleep"], ["spirales", "étourdi, yeux en spirale", "dizzy, spiral eyes"], ["alertes", "en alerte, aux aguets", "on alert"], ["concentres", "concentré", "focused"], ["regard_gauche", "regarde vers le bord gauche de l'image", "eyes looking to the left edge of the image"], ["regard_droite", "regarde vers le bord droit de l'image", "eyes looking to the right edge of the image"]];
const RIG_SHEETS = {
  views: { title: "Planche A : les 6 vues", cols: 3, rows: 2, cells: ["face", "droite", "gauche", "diag_d", "diag_g", "dos"] },
  faces: { title: "Planche B : les expressions de face", cols: 4, rows: 4, cells: ["neutre", ...RIG_FACES.map(f => f[0])] },
  sides: { title: "Planche C : les clignements de profil", cols: 2, rows: 2, cells: ["droite", "droite__clignement", "gauche", "gauche__clignement"] },
};
function rigPrompt(kind) {
  const en = iaLang === "en", g = RIG_SHEETS[kind];
  const views = en ? ["front view", "side view, facing the RIGHT edge of the image", "side view, facing the LEFT edge of the image", "three-quarter front view, turned towards the right", "three-quarter front view, turned towards the left", "back view (no face visible)"]
    : ["vue de face", "vue de profil, tourné vers le bord DROIT de l'image", "vue de profil, tourné vers le bord GAUCHE de l'image", "trois quarts avant, tourné vers la droite", "trois quarts avant, tourné vers la gauche", "vue de dos (aucun visage visible)"];
  const cells = kind === "views" ? views : kind === "faces" ? [en ? "neutral face" : "visage neutre", ...RIG_FACES.map(f => f[en ? 2 : 1])]
    : en ? ["side view facing RIGHT, neutral face", "exactly the same as 1, eyes closed", "side view facing LEFT, neutral face", "exactly the same as 3, eyes closed"] : ["profil tourné à DROITE, visage neutre", "exactement la case 1, yeux fermés", "profil tourné à GAUCHE, visage neutre", "exactement la case 3, yeux fermés"];
  const what = en ? { views: "Character turnaround sheet: the same character seen from 6 angles, in the same neutral standing pose, arms held slightly away from the body, legs slightly apart.", faces: "Facial expression sheet, FRONT view: the exact same image in every cell (same pose, same size, same place), ONLY the face changes.", sides: "Side view sheet: the same images as the side views of the turnaround, only the eyes change." }
    : { views: "Fiche de rotation : le même personnage vu sous 6 angles, dans la même pose neutre debout, les bras légèrement écartés du corps, les jambes un peu écartées.", faces: "Planche d'expressions, vue de FACE : exactement la même image dans chaque case (même pose, même taille, même place), SEUL le visage change.", sides: "Planche de profil : les mêmes images que les profils de la fiche de rotation, seuls les yeux changent." };
  return what[kind] + "\n" + (en ? `Layout: ${g.cols} columns x ${g.rows} rows of equal square cells, read left to right then top to bottom. Full body, whole character inside its cell with a margin, same scale everywhere, feet on the same line.`
    : `Disposition : ${g.cols} colonnes x ${g.rows} lignes de cases carrées égales, lues de gauche à droite puis de haut en bas. Corps entier, le personnage entier dans sa case avec une marge, même échelle partout, les pieds sur la même ligne.`)
    + "\n" + base() + "\n" + (en ? "Cells:" : "Cases :") + "\n" + cells.map((c, i) => `${i + 1}. ${c}`).join("\n");
}
async function openPuppet(sheets) {
  if (!window.marionnetteLoaded) await new Promise((ok, ko) => { const s = document.createElement("script"); s.src = S.model.phone ? "marionnette.js" : "/marionnette.js"; s.onload = () => ok(window.marionnetteLoaded = true); s.onerror = ko; document.body.append(s); });
  await Marionnette.open(sheets).catch(err => toast(err.message, true));
}
function fichePrompt() {                                         // la zone « À REMPLIR » reprend ce que le Studio sait déjà
  const set = (s, k, v) => s.replace(new RegExp(`^(${k} +: ).*$`, "m"), (m, a) => a + v);
  let s = window.FICHE_PROMPT || "";
  s = set(s, "PERSONNAGE", D.name);
  if (D.appearance.trim()) s = set(s, "APPARENCE", D.appearance.replace(/\s+/g, " ").trim());
  return set(set(s, "LANGUE", D.lang === "en" ? "anglais" : "français"), "USAGE", D.private ? "privé" : "partagé");
}
function vIA() {
  const imp = S.model.views[D.view], list = Object.keys(D.expressions).filter(n => imp[n]).sort((a, b) => imp[a] - imp[b]);
  if (!list.includes(iaAnim)) iaAnim = list[0];
  const total = list.reduce((s, n) => s + D.expressions[n].frames.length, 0), ess = list.filter(n => imp[n] === 1).reduce((s, n) => s + D.expressions[n].frames.length, 0);
  const box = (title, text, rows = 8) => `<div class="card"><div class="row"><h2 style="margin:0;flex:1">${title}</h2><button class="b" data-copy>Copier</button></div><textarea rows="${rows}" readonly>${esc(text)}</textarea></div>`;
  $("#main").innerHTML = `<div class="card"><div class="row"><h2 style="margin:0;flex:1">Nouveau personnage : tous ses textes</h2><button class="b" data-copy>Copier</button></div><p class="hint">Complète la zone « À REMPLIR » au début, copie le tout dans ton IA, puis colle sa réponse dans l'onglet Personnalité → « Importer une fiche (JSON) ».</p><textarea rows="12">${esc(fichePrompt())}</textarea></div>
    <div class="card"><h2>Générer les sprites avec une IA</h2>
      <div class="row"><label>Mode <select id="iv">${opts(VIEWS, D.view)}</select></label><label>Style <select id="is">${opts(Object.entries(STYLE).map(([k, v]) => [k, v.fr]), D.style)}</select></label>
      <label>Langue des prompts <select id="il">${opts([["en", "Anglais (conseillé)"], ["fr", "Français"]], iaLang)}</select></label><label>Fond <select id="ib">${opts([["#FF00FF", "Magenta"], ["#00FF00", "Vert"], ["#FFFFFF", "Blanc"]], iaBg)}</select></label></div>
      <textarea id="ap" rows="3" placeholder="Apparence du personnage (facultatif si tu joins une image de référence) : forme, couleurs, tenue…">${esc(D.appearance)}</textarea>
      <p class="hint"><b>${total} images</b> au total pour ce mode (${ess} pour les animations indispensables). Ordre conseillé : 1. la fiche de référence, à garder et joindre à chaque demande ; 2. une planche par animation ; 3. ici, « Importer » sur la planche obtenue.</p></div>
    ${D.render === "rig" ? `<div class="card"><h2>Animation 2D (rig) : les planches</h2><p class="hint">Génère ces trois planches avec ton image de référence, puis « Importer les planches » : l'atelier marionnette montre chaque case à sa place, avec le fond retiré, et propose les contours. Il reste à les vérifier.</p><div class="row"><button class="b" id="rigimp">Importer les planches</button></div></div>${Object.keys(RIG_SHEETS).map(k => box(RIG_SHEETS[k].title, rigPrompt(k), 10)).join("")}<h2>Image par image</h2>` : `<p class="hint">Pour les planches de l'animation 2D (rig), choisis ce mode dans l'onglet Images.</p>`}
    ${box("1. Fiche de référence", refPrompt(), 6)}
    <div class="card"><h2>2. Une animation</h2><div class="row"><select id="ia">${opts(list.map(n => [n, `${L(n)} (${D.expressions[n].frames.length} images)`]), iaAnim)}</select><button class="b sec" id="imp">Importer la planche obtenue</button></div></div>
    ${box("Planche entière", sheetPrompt(iaAnim), 14)}
    <details><summary><b>Une image à la fois</b> <span class="hint">si l'IA rate les planches</span></summary>${D.expressions[iaAnim].frames.map((f, i) => box(`Image ${i + 1} (${esc(f)}.png) ${has(f) ? "✅" : ""}`, framePrompt(iaAnim, i), 4)).join("")}</details>
    ${box("Tout d'un coup, pour un assistant (LLM) qui génère des images", allPrompt(list), 14)}
    ${box("Seulement les nouveautés, si tu as déjà généré les planches précédentes", newPrompt(), 10)}
    ${box("Toutes les icônes (objets, menu, jauges) : à importer avec « Importer plusieurs fichiers » dans l'onglet Images", iconPrompt(iconList()), 6)}
    ${box("Prompt négatif (IA locale : Stable Diffusion, ComfyUI…)", NEG, 2)}`;
  $("#main").onclick = e => { if (e.target.dataset.copy === undefined) return; const t = e.target.closest(".card").querySelector("textarea"); navigator.clipboard.writeText(t.value).then(() => toast("Prompt copié"), () => { t.select(); toast("Copie avec Ctrl+C", true); }); };
  $("#iv").onchange = async e => { D.view = e.target.value; setDirty(); await save(); };
  $("#is").onchange = async e => { D.style = e.target.value; setDirty(); await save(); };
  $("#il").onchange = e => { iaLang = e.target.value; vIA(); }; $("#ib").onchange = e => { iaBg = e.target.value; vIA(); };
  $("#ap").onchange = async e => { D.appearance = e.target.value; setDirty(); await save(); };
  $("#ia").onchange = e => { iaAnim = e.target.value; vIA(); };
  $("#imp").onclick = () => pickFile(async f => gridDialog(await readFile(f), iaAnim));
  if ($("#rigimp")) $("#rigimp").onclick = async () => { if (await save()) await openPuppet(true); };
}
// En corps entier / portrait, on ne rogne pas : toutes les poses gardent la même échelle.
// Comme studio/model.py (image_side) : sur microSD (3D), les images gardées sont à la taille exacte de l'écran.
const imageSide = () => { const [side, k] = S.model.sizes[D.style][D.view]; return D.sd && D.style === "3d" ? Math.round(side * k) : side; };
const SIZE = () => ({ max_side: imageSide(), nearest: D.style === "pixel" });
const TRIM = () => false;          // le cadre est gardé : toutes les images d'une animation restent alignées
const mySprites = () => S.sprites.map(s => s.name).filter(n => PFX() ? n.startsWith(PFX()) : !/^[pc]_/.test(n)).map(n => n.slice(PFX().length));
async function sendImages(files, o, msg, then) { const all = files.map(f => ({ ...f, name: PFX() + f.name })), o2 = { id: D.id, ...o, ...SIZE() };
  const r = await act(async () => { let last; for (let i = 0; i < all.length; i += 100) last = await api("/api/sprites", { ...o2, files: all.slice(i, i + 100) }); return last; }, msg);   // le serveur prend 120 images au plus par envoi
  if (r) { aid++; if (then) await then(); render(); } }
async function importDialog(src, name, label, then) {
  let color = null, tol = 42, t = 0; const o = { rmbg: true, trim: TRIM() };
  const img = await new Promise((ok, ko) => { const i = new Image(); i.onload = () => ok(i); i.onerror = ko; i.src = src; });
  $("#side").innerHTML = `<div class="card"><h2>Image « ${esc(label)} »</h2><div class="hint">Original (clique pour désigner la couleur du fond)</div><canvas id="ic" style="max-width:100%;max-height:160px;cursor:crosshair;background:#eee;border-radius:8px"></canvas>
    <div class="hint">Résultat (sur fond noir, comme la carte)</div><div class="pre"><img id="ip"></div>
    <div class="row"><label><input type="checkbox" id="d-bg" ${o.rmbg ? "checked" : ""}> Retirer le fond</label><label><input type="checkbox" id="d-trim" ${o.trim ? "checked" : ""}> Rogner</label><button class="b sec s" id="d-auto">fond auto</button></div>
    <div class="row"><label>Tolérance <input type="range" id="d-tol" min="0" max="140" value="42"> <b id="d-tv">42</b></label></div>
    <div class="row"><button class="b" id="d-save">Enregistrer</button><button class="b sec" id="d-cancel">Annuler</button></div></div>`;
  modal(true); const cv = $("#ic"); cv.width = img.naturalWidth; cv.height = img.naturalHeight; cv.getContext("2d").drawImage(img, 0, 0);
  const o2 = () => ({ rmbg: $("#d-bg").checked, trim: $("#d-trim").checked, tol, color });
  const refresh = () => { clearTimeout(t); t = setTimeout(async () => { try { const r = await api("/api/sprite/preview", { image: src, ...SIZE(), ...o2() }); if ($("#ip")) $("#ip").src = r.image; } catch (e) { toast(e.message, true); } }, 180); };
  cv.onclick = e => { const r = cv.getBoundingClientRect(); color = [...cv.getContext("2d").getImageData(Math.floor((e.clientX - r.left) * cv.width / r.width), Math.floor((e.clientY - r.top) * cv.height / r.height), 1, 1).data].slice(0, 3); refresh(); };
  $("#d-auto").onclick = () => { color = null; refresh(); }; $("#d-bg").onchange = $("#d-trim").onchange = refresh;
  $("#d-tol").oninput = () => { tol = +$("#d-tol").value; $("#d-tv").textContent = tol; refresh(); };
  $("#d-cancel").onclick = () => modal(false);
  $("#d-save").onclick = () => sendImages([{ name, image: src }], o2(), "Image enregistrée", then);
  refresh();
}
function assignDialog(items, o) {
  const names = [...new Set([...Object.values(D.expressions).flatMap(x => x.frames), ...mySprites()])];
  $("#side").innerHTML = `<div class="card"><h2>Nommer ${items.length} image(s)</h2><p class="hint">Choisis un nom dans la liste ou tape-en un (minuscules, chiffres, _). Vide = ignorée.</p><datalist id="dl">${names.map(n => `<option value="${n}">${has(n) ? "remplace l'image" : "à fournir"}</option>`).join("")}</datalist>
    <div style="max-height:55vh;overflow:auto">${items.map((it, i) => `<div class="row"><img src="${it.src}" style="height:52px;max-width:80px;object-fit:contain;background:#111;border-radius:6px"><input class="an" data-i="${i}" list="dl" value="${esc(it.name)}" placeholder="nom"></div>`).join("")}</div>
    <div class="row"><button class="b" id="as-go">Importer</button><button class="b sec" id="as-x">Annuler</button></div></div>`;
  modal(true); $("#as-x").onclick = () => modal(false);
  $("#as-go").onclick = () => { const files = $$(".an").map(e => ({ name: e.value.trim().toLowerCase(), image: items[+e.dataset.i].src })).filter(f => f.name); if (!files.length) return toast("Aucun nom saisi", true); sendImages(files, o, files.length + " image(s) importée(s)"); };
}
function sliceDialog(src) {
  let gap = 6, tol = 42, t = 0;
  $("#side").innerHTML = `<div class="card"><h2>Découper une planche</h2><div class="row"><label>Regrouper les morceaux proches <input type="range" id="sg" min="0" max="30" value="6"></label></div><div class="row"><label>Tolérance du fond <input type="range" id="st" min="0" max="140" value="42"></label></div><p class="hint" id="si">Analyse…</p><div class="row"><button class="b" id="sgo" disabled>Nommer ces pièces</button><button class="b sec" id="sx">Annuler</button></div></div>`;
  modal(true); let pieces = [];
  const run = async () => { try { pieces = (await api("/api/slice", { image: src, gap, tol })).pieces; $("#si").textContent = pieces.length + " pièce(s), dans l'ordre de lecture."; $("#sgo").disabled = false; } catch (e) { $("#si") && ($("#si").textContent = e.message); } };
  const later = () => { clearTimeout(t); t = setTimeout(run, 250); };
  $("#sg").oninput = e => { gap = +e.target.value; later(); }; $("#st").oninput = e => { tol = +e.target.value; later(); };
  $("#sx").onclick = () => modal(false); $("#sgo").onclick = () => assignDialog(pieces.map(p => ({ src: p.image, name: "" })), { rmbg: false, trim: TRIM() }); run();
}

/* ---------- visage (mêmes règles que la carte : draw.cpp) ---------- */
function eyes(c, e, cx, cy, col, bg, ms) {
  const rr = (x, y, w, h, r, fill = col) => { c.fillStyle = fill; c.beginPath(); c.roundRect(x, y, w, h, r); c.fill(); };
  const disc = (x, y, r, fill = col) => { c.fillStyle = fill; c.beginPath(); c.arc(x, y, r, 0, 7); c.fill(); };
  for (const side of [-1, 1]) {
    let x = cx + side * 80, w = 74, h = 100, y = cy;
    if (["clignement", "fermes", "endormi"].includes(e)) { rr(x - 37, y - 8, 74, 16, 8); continue; }
    if (e === "content" || e === "fermes_souriants") { disc(x, y, 40); disc(x, y + (e === "content" ? 16 : -16), 38, bg); continue; }
    if (e === "grands_ouverts") { w = 96; h = 124; } else if (e === "mi_clos" || e === "concentres") { h = 50; y += 16; } else if (e === "tristes") { h = 70; y += 16; }
    else if (e === "alertes") { w = 64; h = 118; } else if (e === "glissent") { x += 26; y += 14; } else if (e === "cherchent") x += Math.sin(ms / 400) * 36;
    else if (e === "spirales") { c.strokeStyle = col; c.lineWidth = 3; for (let r = 46; r > 6; r -= 16) { c.beginPath(); c.arc(x, y, r - 1, 0, 7); c.stroke(); } continue; }
    else if (e === "fronces") { h = 70; y += 14; }
    rr(x - w / 2, y - h / 2, w, h, Math.min(w, h) / 2);
    const tri = tipx => { c.fillStyle = bg; c.beginPath(); c.moveTo(x - 50, y - 46); c.lineTo(x + 50, y - 46); c.lineTo(tipx, y - 6); c.fill(); };
    if (e === "fronces") tri(x - side * 50); if (e === "tristes") tri(x + side * 50);
  }
  if (e === "parle" || e === "grands_ouverts") disc(cx, cy + 108, 22);
}
// Vie au repos : même calcul que lifeAt() dans firmware/src/core.cpp.
const mix = k => { let h = Math.imul(k, 2654435761) >>> 0; h = (h ^ (h >>> 15)) >>> 0; h = Math.imul(h, 2246822519) >>> 0; return (h ^ (h >>> 13)) >>> 0; };
function life(now) {
  now = Math.floor(now); const t = now / 1000, breath = Math.sin(t * 1.4);
  const l = { sy: 1 + .022 * breath, sx: 1 - .01 * breath, dx: Math.round(2 * Math.sin(t * .21)), dy: Math.round(-2 * breath) };
  const h = mix(Math.floor(now / 5000)), p = now % 5000, o = 500 + h % 4000;
  l.blink = (p >= o && p < o + 140) || (h % 6 === 0 && p >= o + 260 && p < o + 400);
  const r = mix(Math.floor(now / 18000) + 1000), q = now % 18000, from = 3000 + r % 9000;
  l.glance = r % 3 && q >= from && q < from + 1500 + (r >>> 8) % 1000 ? ((r >>> 20) & 1 ? 1 : -1) : 0;
  return l;
}
// Positions et déplacements : mêmes calculs que wanderAt() et moveAt() dans firmware/src/core.cpp.
const MOMENT_MS = 150000, wanderPos = k => mix(Math.floor(k / 2) + 5000) % 181 - 90;
function wander(view, now, rest = 0) {
  const w = { x: 0, walking: false, left: false, act: "" }; if (view === "visage") return w;
  now = Math.floor(now); if (view === "portrait") { w.x = 5 * Math.sin(now / 1000 * .2); return w; }
  const k = Math.floor(now / MOMENT_MS), p = now % MOMENT_MS;
  const from = wanderPos(k ? k - 1 : 0), to = wanderPos(k), d = to - from, dur = Math.abs(d) * 1000 / 55;
  if (p < dur) { w.x = from + d * p / dur; w.walking = true; w.left = d < 0; return w; }
  w.x = to; w.act = rest >= 2 ? "couche" : rest === 1 || mix(k + 6000) % 4 === 0 ? "assis" : "";
  return w;
}
const needy = n => n.faim >= 75 || n.soif >= 75 || n.bonheur <= 30;
const restLevel = (hour, n) => hour >= 23 || (hour >= 0 && hour < 6) ? 2 : needy(n) || hour >= 21 ? 1 : 0;
const ramp = (u, over) => { const k = Math.min(1, u / over); return k * k * (3 - 2 * k); };
function moveAt(move, ms) {
  const m = { x: 0, y: 0, zoom: 1, left: false, walking: false, pose: "" }, u = ms / 1000;
  if (move === "saute") { const a = 1 - u / 2; if (a > 0) { m.y = -Math.abs(Math.sin(u * 6.2832)) * 55 * a; m.pose = "saute"; } }
  else if (move === "approche") m.zoom = 1 + .3 * ramp(u, .5);
  else if (move === "recule") m.zoom = 1 - .3 * ramp(u, .5);
  else if (move === "secoue") { const a = 1 - u / 1.5; if (a > 0) m.x = Math.sin(u * 40) * 18 * a; }
  else if (move === "tombe") { if (u < .6) m.y = -(1 - (u / .6) ** 2) * 300; else if (u < 1) m.y = -Math.sin((u - .6) * 7.854) * 24; m.pose = "tombe"; }
  else if (move === "cache") m.y = u < 1.8 ? 330 * ramp(u, .4) : 330 - 190 * ramp(u - 1.8, .5);
  else if (move === "toque") { m.zoom = 1.18 + .1 * Math.max(0, Math.sin(u * 11)); m.pose = "toque"; }
  else if (move === "salut") { m.x = Math.sin(u * 8) * 5; m.pose = "salut"; }
  else if (move === "marche") { m.x = Math.sin(u * 1.5) * 100; m.left = Math.cos(u * 1.5) < 0; m.walking = true; }
  else if (move === "assis" || move === "couche") m.pose = move;
  else if (move === "tourne") { m.x = Math.cos(u * 5) * 45; m.y = Math.sin(u * 5) * 22; m.pose = "tourne"; }
  return m;
}
const pos = new WeakMap();
// Rejoue fn à chaque rafraîchissement de l'écran, tant que le canvas est affiché.
function animate(cv, fn) {
  const watch = isWatch();
  if (watch) { cv.classList.add("watch"); cv.height = 466 + 2 * BAND; cv.getContext("2d").setTransform(1, 0, 0, 1, 0, BAND); }
  const f = () => { if (!cv.isConnected) return; if (watch) { const c = cv.getContext("2d"); c.save(); c.setTransform(1, 0, 0, 1, 0, 0); c.fillStyle = "#000"; c.fillRect(0, 0, cv.width, cv.height); c.restore(); } fn(); if (watch) watchFrame(cv); requestAnimationFrame(f); }; requestAnimationFrame(f);
}
// Fondu entre deux dessins qui se suivent : même calcul que fadeAt() dans firmware/src/core.cpp.
const fadeAt = (since, ms) => { if (ms < 80) return 0; const win = Math.min(ms * .4, 90), p = since % ms; return p > ms - win ? (p - (ms - win)) / win : 0; };
const mixer = document.createElement("canvas"); mixer.width = mixer.height = 466;
setInterval(() => { for (const n of Object.keys(D?.expressions || {})) framesOf(n).forEach(getImg); }, 1500);   // préchargement
let stage = null;   // { on, x, y, zoom, woozy (1 ivre, 2 planant, 3 fou rire) } pendant un essai : jeux et ivresse, comme dans firmware/src/draw.cpp
// Image d'un objet, du menu ou d'une jauge : celle du compagnon, sinon celle de départ.
const own = n => S.sprites.some(x => x.name === n);
const iconUrl = n => own(n) ? rawUrl(n) : (S.model.icons[n] || "");
const iconImgs = {};
function drawIcon(c, name, cx, cy, size) {
  const url = iconUrl(name); if (!url) return;
  const im = iconImgs[url] || (iconImgs[url] = Object.assign(new Image(), { src: url }));
  if (!im.complete || !im.naturalWidth) return;
  const k = size / Math.max(im.naturalWidth, im.naturalHeight), w = im.naturalWidth * k, h = im.naturalHeight * k;
  c.drawImage(im, cx - w / 2, cy - h / 2, w, h);
}
function drawAmbiance(c, e, ms) {
  if (e === "fume") for (let i = 0; i < 6; i++) { const p = (Math.floor(ms / 12) + i * 37) % 220; c.fillStyle = `rgb(${190 - p / 2},${200 - p / 2},${190 - p / 2})`; c.beginPath(); c.arc(300 + Math.sin(p / 25 + i) * 22, 270 - p, 7 + p / 14, 0, 7); c.fill(); }
  const x = D.expressions[e];
  if ((e === "rire" || e === "plane") && (!x || !x.frames.some(has))) { const p = Math.floor(ms / 20) % 60; c.font = "bold 22px Helvetica,Arial"; c.textAlign = "left"; c.fillStyle = "#ff5a50";
    c.fillText(e === "rire" ? "HA HA !" : "hé hé...", 96, 130 - p / 3); if (e === "rire") c.fillText("hi hi", 300, 170 - p / 3); }
}
// Sa vie derrière l'écran (identique à lifeStep dans firmware/src/core.cpp) :
// [x, secondes, moments (1 matin, 2 journée, 4 soir, 8 nuit), expression, geste, posture, début, fin]
const SCENES = [
  [88, 20, 7, "content", "immobile", "", "Je fais le tour de mon écran.", "Voilà. C'est vite fait."],
  [0, 25, 7, "content", "toque", "", "Toc toc... elle est épaisse, cette vitre.", "Rien à faire, elle tient."],
  [90, 25, 7, "cherchent", "immobile", "", "Qu'est-ce qu'il y a, après le bord ?", "Du noir. Beaucoup de noir."],
  [-90, 25, 7, "regard_gauche", "immobile", "", "Il doit bien y avoir une sortie par là.", "Non. Toujours pas."],
  [-50, 75, 7, "concentres", "immobile", "assis", "Je lis le mode d'emploi de mon écran.", "Fini. Je n'ai rien compris."],
  [40, 60, 6, "cherchent", "immobile", "assis", "Je compte les pixels. Un, deux, trois...", "Zut, j'ai perdu le compte."],
  [0, 20, 3, "content", "saute", "", "Un peu d'exercice, ça détend.", "Ouf !"],
  [-60, 80, 6, "fermes", "immobile", "couche", "Petite pause, je m'allonge.", "J'ai rêvé que je sortais d'ici."],
  [30, 70, 7, "fermes_souriants", "immobile", "assis", "C'est calme, de ce côté de l'écran.", ""],
  [0, 20, 6, "content", "tourne", "", "J'ai une chanson dans la tête.", ""],
  [60, 45, 3, "concentres", "immobile", "", "Je range mon coin.", "Voilà. Enfin... c'est vide."],
  [-70, 40, 7, "regard_droite", "immobile", "", "Je te vois, tu sais.", "Fais comme si je n'étais pas là."],
  [0, 20, 1, "mi_clos", "immobile", "", "Haaa... bien dormi, et toi ?", ""],
  [0, 60, 4, "concentres", "immobile", "assis", "Je repense à la journée.", ""],
  [-40, 90, 8, "mi_clos", "immobile", "couche", "Il est tard...", ""],
  [-40, 150, 8, "endormi", "immobile", "couche", "", ""],
  [0, 60, 8, "fermes_souriants", "immobile", "assis", "La nuit, l'écran est tout à moi.", ""]
];
const OFFERS = ["On joue ? Tape deux fois si tu veux.", "J'ai une blague. Tape deux fois pour l'entendre.", "Une devinette ? Tape deux fois.", "J'ai faim... tape deux fois pour me servir.", "J'ai soif. Tape deux fois, s'il te plaît.", "Je m'ennuie. Tape deux fois et on joue."];
const needKind = n => n.faim >= 75 ? 4 : n.soif >= 75 ? 5 : n.bonheur <= 30 ? 6 : 0;
const newLife = () => ({ scene: -1, prev: -1, count: 0, offer: 0, at: 0, walkMs: 0, busyMs: 0, pauseMs: 0, from: 0, to: 0, arrived: false, ended: false });
function lifeStep(l, now, hour, rest, need, talk, have, rnd) {
  const count = SCENES.length, when = hour >= 23 || (hour >= 0 && hour < 6) ? 8 : hour >= 18 ? 4 : hour >= 11 || hour < 0 ? 2 : 1;
  const v = { x: 0, walking: false, left: false, expression: null, pose: "", arrive: false, line: "", move: "immobile", offer: 0 };
  if (l.scene < 0 || now - l.at >= l.walkMs + l.busyMs + l.pauseMs) {
    const here = l.scene < 0 ? 0 : l.to, before = l.scene, every = talk >= 2 ? 3 : talk === 1 ? 5 : 10;
    l.count++; l.offer = 0;
    if (when !== 8 && need && l.count % 3 === 0) l.offer = need;
    else if (when !== 8 && !need && have && l.count % every === 0) { let k = 1 + rnd % 3; while (!(have & (1 << (k - 1)))) k = k % 3 + 1; l.offer = k; }
    let pick = (rnd >>> 3) % count;
    for (let i = 0; i < count; i++, pick = (pick + 1) % count) if ((SCENES[pick][2] & when) && pick !== before && pick !== l.prev) break;
    l.prev = before; l.scene = pick; l.at = now; l.from = here; l.to = l.offer ? 0 : SCENES[pick][0];
    l.walkMs = Math.floor(Math.abs(l.to - l.from) * 1000 / 45);
    l.busyMs = l.offer ? 20000 : SCENES[pick][1] * 1000;
    l.pauseMs = talk >= 2 ? 6000 + (rnd >>> 9) % 10000 : talk === 1 ? 10000 + (rnd >>> 9) % 25000 : 40000 + (rnd >>> 9) % 50000;
    l.arrived = l.ended = false;
  }
  const [, , , expression, move, pose, start, end] = SCENES[l.scene], p = now - l.at;
  v.x = l.to;
  if (p < l.walkMs) { v.x = l.from + (l.to - l.from) * p / l.walkMs; v.walking = true; v.left = l.to < l.from; return v; }
  if (p < l.walkMs + l.busyMs) {
    v.expression = l.offer ? "content" : expression;
    v.pose = l.offer ? (l.offer >= 4 ? "assis" : "") : pose;
    if (!l.arrived) { l.arrived = v.arrive = true; v.offer = l.offer;
      v.move = l.offer ? (l.offer >= 4 ? "assis" : "approche") : pose || move;
      v.line = l.offer ? OFFERS[l.offer - 1] : talk === 0 && rnd % 3 ? "" : start; }
    return v;
  }
  v.pose = rest >= 2 ? "couche" : rest === 1 ? "assis" : "";
  if (!l.ended) { l.ended = true;
    const last = l.offer && l.offer < 4 ? "Bon... je m'occupe tout seul." : l.offer ? "" : end;
    if (last && (talk >= 2 || (talk === 1 && rnd % 2))) Object.assign(v, { arrive: true, line: last, move: v.pose || "immobile", expression: "content" }); }
  return v;
}
function drawFace(c, expr, ms, move, since, reacting) {
  const face = D.view === "visage", body = D.view === "corps", lf = life(ms), w = stage && (stage.on || stage.woozy) ? { x: 0, walking: false, left: false, act: "" } : stage?.w ? stage.w : wander(D.view, ms, stage?.rest || 0);
  const m = moveAt(reacting ? move : (["approche", "toque", "saute"].includes(w.act) ? w.act : "immobile"), reacting ? since : Math.floor(ms) % 9000);
  const st = pos.get(c) || { x: 0, last: ms }; pos.set(c, st);
  const target = reacting ? st.x : w.x, step = Math.min(ms - st.last, 100) * .09, gap = target - st.x; st.last = ms;
  st.x += Math.max(-step, Math.min(step, gap));
  const walking = m.walking || (body && !reacting && (w.walking || Math.abs(gap) > 3)), left = m.walking ? m.left : (Math.abs(gap) > 3 ? gap < 0 : w.left);
  const usable = n => !!D.expressions[n] && framesOf(n).length > 0;
  let name = expr;
  if (m.pose && usable(m.pose)) name = m.pose; else if (!reacting && w.act && usable(w.act)) name = w.act;
  if (walking && usable("marche")) name = "marche";
  const own = walking && left && usable("marche_gauche"); if (own) name = "marche_gauche";   // vraie vue de gauche : pas de miroir
  const x = D.expressions[name] || D.expressions.neutre, t = ms / 1000; let dx = 0, dy = 0, sx = lf.sx, sy = lf.sy;
  switch (face ? x.effect : "none") { case "respire": dy = Math.sin(t * 2) * 4; break; case "rebond": dy = -Math.abs(Math.sin(t * 5) * 14); break; case "balance": dx = Math.sin(t * 2.5) * 14; break;
    case "tremble": dx = Math.sin(t * 38) * 6; break; case "tourne": dx = Math.cos(t * 7) * 10; dy = Math.sin(t * 7) * 10; break; case "glisse": dx = Math.sin(t * 1.3) * 30; break; }
  if (name === "tourne" && seqOf("tourne")) m.x = m.y = 0;   // il se retourne sur place
  dx += lf.dx + m.x + st.x; dy += lf.dy + m.y; if (walking && !(name.startsWith("marche") && framesOf(name).length >= 3)) dy -= Math.abs(Math.sin(t * 9) * 7);
  if (stage && stage.woozy === 1) { dx += Math.sin(t * 2.1) * 30; dy += Math.sin(t * 3.3) * 8; }
  if (stage && stage.woozy === 2) { dx += Math.sin(t * .8) * 24; dy += Math.sin(t * 1.1) * 6 + 6; }
  if (stage && stage.woozy === 3) dy -= Math.abs(Math.sin(t * 14) * 12);
  if (stage && stage.on) { dx = stage.x + m.x; dy = stage.y + m.y; }
  if (stage && stage.px) dx += stage.px;
  const zoom = m.zoom * (stage && stage.on ? stage.zoom : 1);
  const look = name === "regard_gauche" ? -1 : name === "regard_droite" ? 1 : 0, pose = m.pose || w.act;
  if (st.name !== name) { st.name = name; st.from = ms; }
  const rest = D.expressions.neutre; if (framesOf("neutre").length >= 3 && name !== "assis" && name !== "couche") sx = sy = 1;
  const pickF = (e, t0 = st.from, key = name) => { const real = D.expressions[key] === e ? key : "neutre", f = e ? framesOf(real) : []; if (!f.length) return null; const step = seqOf(real) ? 50 : e.ms, i = Math.floor((ms - t0) / step), loop = S.model.anims[key] ? S.model.anims[key].loop : true; const at = k => f[loop ? k % f.length : Math.min(k, f.length - 1)]; return [at(i), at(i + 1), fadeAt(ms - t0, step)]; };
  let [n, nx, mix] = pickF(x) || [];
  if (!n) { [n, nx, mix] = pickF(rest, 0, "neutre") || []; if (n) { if (name === "clignement") sy *= .93; if (name === "parle") sy *= 1.04; dx += look * 18; } }
  if (n && body && name !== pose) { if (pose === "assis") sy *= .82; if (pose === "couche") { sy *= .6; sx *= 1.15; } }
  if (n) {
    const im = getImg(n); if (!im.complete || !im.naturalWidth) return;
    const [side, k] = S.model.sizes[D.style][D.view], fit = Math.min(1, side / Math.max(im.naturalWidth, im.naturalHeight)) * k;
    const h0 = Math.round(im.naturalHeight * fit), dw = Math.round(im.naturalWidth * fit * sx * zoom), dh = Math.round(h0 * sy * zoom);
    const cy = stage && stage.on ? 233 : face ? 196 - (dh - h0) / 2 : (body ? 415 : 474) - dh / 2;
    c.save(); c.imageSmoothingEnabled = D.style !== "pixel"; c.translate(233 + dx, cy + dy); if (walking && left && !own) c.scale(-1, 1); const im2 = mix > 0 && nx !== n && D.style !== "pixel" ? getImg(nx) : null;
    if (im2 && im2.complete && im2.naturalWidth === im.naturalWidth && im2.naturalHeight === im.naturalHeight) {
      const g = mixer.getContext("2d"); g.setTransform(1, 0, 0, 1, 0, 0); g.globalCompositeOperation = "source-over"; g.clearRect(0, 0, 466, 466);
      g.setTransform(c.getTransform()); g.globalAlpha = 1 - mix; g.drawImage(im, -dw / 2, -dh / 2, dw, dh);
      g.globalCompositeOperation = "lighter"; g.globalAlpha = mix; g.drawImage(im2, -dw / 2, -dh / 2, dw, dh); g.globalAlpha = 1;
      c.setTransform(1, 0, 0, 1, 0, 0); c.drawImage(mixer, 0, 0);
    } else c.drawImage(im, -dw / 2, -dh / 2, dw, dh);
    c.restore();
  } else { let en = D.expressions[name] ? name : "neutre", col = D.accent;
    if (en === "plane" || en === "rire") { col = "#ff3c32"; en = en === "plane" ? "mi_clos" : "content"; } else if (en === "ivre") en = "spirales";
    eyes(c, en, 233 + dx + look * 30, 190 + dy, col, D.background, ms); }
}
// Ce que montre l'écran : expression demandée, réplique éventuelle, et la vie au repos par-dessus.
function screenFrame(c, expr, text, ms, move = "immobile", since = 0, reacting = expr !== "neutre") {
  let ex = expr;
  if (ex === "neutre") { const l = life(ms); if (text && (framesOf("parle").length >= 3 || Math.floor(ms / 220) % 2)) ex = "parle"; else if (l.blink) ex = "clignement"; else if (l.glance) ex = l.glance < 0 ? "regard_gauche" : "regard_droite";
    if (ex !== "parle" && seqOf("neutre") && !seqOf(ex)) ex = "neutre"; }   // le repos animé cligne déjà : pas de saut vers une image fixe
  const watch = isWatch(), clock = watch && D.face.on && !stage?.on && !(tab === "essai" && sim && sim.mode), k = clock ? asideNow(ms) : 0;
  c.fillStyle = D.background; c.fillRect(0, watch ? -BAND : 0, 466, watch ? 466 + 2 * BAND : 466);
  if (clock && !D.face.front) drawClock(c, k);
  c.save(); moveAside(c, k); drawFace(c, ex, ms, move, since, reacting); c.restore();
  if (clock && D.face.front) drawClock(c, k);
  if (!text) return;
  c.font = "bold 22px Helvetica,Arial"; c.textAlign = "center"; const out = []; let line = "";
  for (const w of text.split(" ")) { const t = line ? line + " " + w : w; if (line && c.measureText(t).width > 300) { out.push(line); line = w; } else line = t; }
  out.push(line); const Lg = out.slice(0, 4), y = 370 - (Lg.length - 1) * 13;
  if (D.view !== "visage") { c.fillStyle = "#181820"; c.beginPath(); c.roundRect(70, y - 30, 326, Lg.length * 27 + 18, 18); c.fill(); }
  c.fillStyle = "#fff"; Lg.forEach((l, i) => c.fillText(l, 233, y + i * 27));
}

/* ---------- Expressions ---------- */
function vExpr() {
  if (!D.expressions[selExpr]) selExpr = "neutre";
  const x = D.expressions[selExpr], custom = !S.model.expressions.some(e => e[0] === selExpr);
  const names = [...new Set([selExpr, ...x.frames, ...mySprites()])];
  $("#main").innerHTML = `<div class="split"><div class="card"><h2>Expressions</h2><div class="row">${Object.keys(D.expressions).map(n => `<button class="b s ${n === selExpr ? "" : "sec"}" data-e="${n}">${esc(L(n))}</button>`).join("")}</div>
      <div class="row"><input id="ne" placeholder="nouvelle_expression"><button class="b sec" id="add">＋ Ajouter</button></div></div>
    <div class="card"><h2>${esc(L(selExpr))}</h2><canvas id="cv" width="466" height="466"></canvas>
      <div class="row"><label>Effet <select id="fx">${opts(S.model.fx, x.effect)}</select></label><label>ms par image <input id="ms" type="number" min="40" max="10000" step="10" value="${x.ms}" style="width:90px"></label></div>
      ${x.frames.map((f, i) => `<div class="row"><span style="width:60px">Image ${i + 1}</span><select data-f="${i}">${opts(names.map(n => [n, n + (has(n) ? "" : " (à fournir)")]), f)}</select>${x.frames.length > 1 ? `<button class="b sec s" data-rm="${i}">retirer</button>` : ""}</div>`).join("")}
      <div class="row"><button class="b sec" id="addf" ${x.frames.length >= 16 ? "disabled" : ""}>＋ Image</button>${custom ? `<button class="b bad" id="delx">Supprimer l'expression</button>` : ""}</div>
      <div class="row"><input class="grow" id="brief" value="${esc(x.brief)}" placeholder="Consigne de dessin"></div></div></div>`;
  const change = () => { setDirty(); vExpr(); };
  $("#main").onclick = e => { const t = e.target.dataset; if (t.e) { selExpr = t.e; clearInterval(timer); vExpr(); } if (t.rm !== undefined) { x.frames.splice(+t.rm, 1); clearInterval(timer); change(); } };
  $("#main").onchange = e => { if (e.target.dataset.f !== undefined) { x.frames[+e.target.dataset.f] = e.target.value; clearInterval(timer); change(); } };
  $("#fx").onchange = e => { x.effect = e.target.value; setDirty(); }; $("#ms").onchange = e => { x.ms = +e.target.value || 160; setDirty(); }; $("#brief").oninput = e => { x.brief = e.target.value; setDirty(); };
  $("#addf").onclick = () => { x.frames.push(x.frames[x.frames.length - 1]); clearInterval(timer); change(); };
  $("#add").onclick = () => { const n = $("#ne").value.trim().toLowerCase().replace(/[^a-z0-9_]+/g, "_"); if (!/^[a-z][a-z0-9_]{0,30}$/.test(n) || D.expressions[n]) return toast("Nom invalide ou déjà pris", true); D.expressions[n] = { frames: [n], ms: 600, effect: "respire", brief: "" }; selExpr = n; clearInterval(timer); change(); };
  if (custom) $("#delx").onclick = () => { const used = Object.entries(D.events).filter(([, r]) => r.expression === selExpr).map(([k]) => evName(k)); if (used.length) return toast("Utilisée par : " + used.join(", "), true); delete D.expressions[selExpr]; selExpr = "neutre"; clearInterval(timer); change(); };
  clearInterval(timer); const c = $("#cv").getContext("2d");
  animate($("#cv"), () => screenFrame(c, selExpr, "", performance.now()));
}

/* ---------- Réactions ---------- */
let openEv = new Set();
function lines(list, path, chatter) {
  return list.map((p, i) => `<div class="row"><input class="grow" data-p="${path}.${i}.text" value="${esc(p.text)}" maxlength="120" placeholder="Réplique">${chatter ? `<select data-p="${path}.${i}.when">${opts(S.model.when, p.when)}</select>` : ""}<label title="Confiance minimale">dès <input type="number" min="0" max="100" data-p="${path}.${i}.level" value="${p.level}" style="width:66px"></label><button class="b sec s" data-rm="${path}.${i}">✕</button></div>`).join("") + `<button class="b sec s" data-add="${path}">＋ réplique</button>`;
}
function vReact() {
  $("#main").innerHTML = `<div class="card"><h2>Réactions aux événements</h2><p class="hint">À chaque événement : une expression, un son et une réplique tirée au hasard parmi celles que la confiance permet. Les trois nombres disent comment les jauges bougent.</p>
    ${S.model.events.map(([id, label, desc, onboard]) => { const r = D.events[id], v = D.evolution[id] || {}; return `<details data-ev="${id}" ${openEv.has(id) ? "open" : ""}><summary><b>${label}</b> <span class="hint">${desc} · ${r.phrases.length} réplique(s)</span></summary>
      <div class="row"><label>Expression <select data-p="events.${id}.expression">${opts(Object.keys(D.expressions).map(n => [n, L(n)]), r.expression)}</select></label><label>Son <select data-p="events.${id}.sound">${opts(S.model.sounds, r.sound)}</select></label><label title="Portrait et corps entier">Mouvement <select data-p="events.${id}.move">${opts(S.model.moves, r.move)}</select></label>
      ${G.map(([k, l]) => `<label>${l} <input type="number" min="-100" max="100" data-p="evolution.${id}.${k}" value="${v[k] || 0}" style="width:66px"></label>`).join("")}<button class="b sec s" data-try="${id}">▶ Essayer</button></div>${lines(r.phrases, `events.${id}.phrases`)}</details>`; }).join("")}</div>
    <div class="card"><h2>Bavardage spontané</h2>${lines(D.chatter, "chatter", true)}</div>`;
  bindFields();
  $$("details").forEach(d => d.ontoggle = () => openEv[d.open ? "add" : "delete"](d.dataset.ev));
  const at = p => p.split(".").reduce((o, k) => o[k], D);
  $("#main").onclick = e => { const t = e.target.dataset, y = scrollY;
    if (t.add) { at(t.add).push(t.add === "chatter" ? { text: "", level: 0, when: "any" } : { text: "", level: 0 }); setDirty(); vReact(); scrollTo(0, y); }
    else if (t.rm) { const ks = t.rm.split("."), i = +ks.pop(); at(ks.join(".")).splice(i, 1); setDirty(); vReact(); scrollTo(0, y); }
    else if (t.try) { tab = "essai"; render(); fire(t.try); } };
}
