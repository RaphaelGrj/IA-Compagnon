/* Porthole Pal — gestion du site. © 2026 RaphaelGrj - R-Bot. Tous droits réservés.
   Publie directement sur le dépôt avec la clé du propriétaire ; aucun autre serveur. */
"use strict";
const DEPOT = "RaphaelGrj/IA-Compagnon", BRANCHE = "main", FICHIER = "site/contenu.json", CLE = "porthole-cle";
const $ = s => document.querySelector(s);
function el(tag, props, ...kids) { const e = Object.assign(document.createElement(tag), props || {}); e.append(...kids.filter(k => k != null)); return e; }
let cle = "", data = null, shaLu = "", modifie = false;
const ajouts = new Map(), retraits = new Set(), apercus = new Map(), existants = new Set();

async function gh(chemin, corps, methode) {
  const r = await fetch(`https://api.github.com/repos/${DEPOT}${chemin}`, {
    method: methode || (corps ? "POST" : "GET"), cache: "no-store",
    headers: { Authorization: "Bearer " + cle, Accept: "application/vnd.github+json" },
    body: corps ? JSON.stringify(corps) : undefined });
  if (!r.ok) throw new Error(r.status === 401 ? "Clé refusée ou expirée."
    : r.status === 403 || r.status === 404 ? "La clé n'a pas le droit d'écrire dans le dépôt (Contents : Read and write)."
    : `GitHub a répondu ${r.status}. Réessaie dans un moment.`);
  return r.json();
}
const versTexte = b64 => new TextDecoder().decode(Uint8Array.from(atob(b64.replace(/\n/g, "")), c => c.charCodeAt(0)));
const enBase64 = blob => new Promise((ok, ko) => { const f = new FileReader(); f.onload = () => ok(f.result.split(",")[1] || ""); f.onerror = ko; f.readAsDataURL(blob); });

async function ouvrir() {
  $("#err-cle").textContent = "Connexion…";
  try {
    const f = await gh(`/contents/${FICHIER}?ref=${BRANCHE}`);
    shaLu = f.sha; data = JSON.parse(versTexte(f.content));
    existants.clear();
    [...data.compagnons.flatMap(c => [c.photo, c.zip]), ...data.montagePhotos.map(p => p.img)].filter(Boolean).forEach(x => existants.add(x));
    $("#connexion").hidden = true; $("#editeur").hidden = false; $("#barre").hidden = false; $("#err-cle").textContent = "";
    try { localStorage.setItem("pp-auteur", "1"); } catch {}
    dessiner();
  } catch (e) { $("#err-cle").textContent = e.message; }
}

function change() { modifie = true; $("#etat").textContent = "Changements pas encore publiés."; }
/* Un fichier retiré n'est supprimé du dépôt que s'il y était déjà. */
function retirer(chemin) {
  if (!chemin || !chemin.startsWith("site/uploads/")) return;
  ajouts.delete(chemin); if (existants.has(chemin)) retraits.add(chemin);
}
const nomLibre = (base, ext) => `site/uploads/${base}-${Date.now().toString(36)}${Math.random().toString(36).slice(2, 5)}.${ext}`;
const slug = t => t.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-|-$/g, "") || "compagnon";

/* La photo est redessinée : plus petite, et sans les données cachées (dont la position GPS). */
async function photo(fichier, base) {
  const img = await createImageBitmap(fichier).catch(() => { throw new Error(`« ${fichier.name} » n'est pas une image lisible (essaie en JPEG).`); });
  const k = Math.min(1, 1600 / Math.max(img.width, img.height));
  const c = el("canvas", { width: Math.round(img.width * k), height: Math.round(img.height * k) }), g = c.getContext("2d");
  g.fillStyle = "#fff"; g.fillRect(0, 0, c.width, c.height); g.drawImage(img, 0, 0, c.width, c.height);
  const blob = await new Promise(ok => c.toBlob(ok, "image/jpeg", 0.85));
  const chemin = nomLibre(base, "jpg");
  ajouts.set(chemin, blob); apercus.set(chemin, URL.createObjectURL(blob));
  return chemin;
}

const vignette = c => c ? el("img", { src: apercus.get(c) || c, alt: "" }) : null;
const suppr = (quoi, faire) => el("button", { className: "btn gris petit", type: "button", textContent: "Supprimer",
  onclick: () => { if (confirm(`Supprimer ${quoi} ?`)) { faire(); change(); dessiner(); } } });

function lignes(zone, liste, champs, classe) {
  $(zone).replaceChildren(...liste.map((o, i) => el("div", { className: "ligne " + classe },
    ...champs.map(([k, nom]) => { const e = el("input", { value: o[k] || "", placeholder: nom, oninput: () => { o[k] = e.value.trim(); change(); } }); e.setAttribute("aria-label", nom); return e; }),
    suppr("cette ligne", () => liste.splice(i, 1)))));
}

function dessiner() {
  $("#liste-comp").replaceChildren(...data.compagnons.map((c, i) => el("div", { className: "entree" }, vignette(c.photo), el("b", { textContent: c.nom }),
    suppr(c.nom, () => { retirer(c.photo); retirer(c.zip); data.avis = data.avis.filter(a => a.compagnon !== c.id); data.compagnons.splice(i, 1); }))));
  $("#liste-photos").replaceChildren(...data.montagePhotos.map((p, i) => el("div", { className: "entree" }, vignette(p.img), el("span", { textContent: p.legende || "(sans légende)" }),
    suppr("cette photo", () => { retirer(p.img); data.montagePhotos.splice(i, 1); }))));
  $("#liste-avis").replaceChildren(...data.avis.map((a, i) => el("div", { className: "entree" }, el("span", { textContent: `${a.pseudo}, ${a.note}/5 : ${a.texte}` }),
    suppr("cet avis", () => data.avis.splice(i, 1)))));
  $("#liste-nouv").replaceChildren(...(data.nouveautes ||= []).map((n, i) => el("div", { className: "entree" }, el("span", { textContent: `${n.date} : ${n.titre}` }),
    suppr(n.titre, () => data.nouveautes.splice(i, 1)))));
  $("#vote-url").value = data.vote_url || "";
  $("#liste-id").replaceChildren(...(data.idees ||= []).map((d, i) => {
    const etat = el("select", { onchange: () => { d.statut = etat.value; change(); } },
      ...[["vote", "Au vote"], ["prevu", "Prévu"], ["fait", "Fait"], ["non", "Pas retenu"]].map(([v, t]) => el("option", { value: v, textContent: t })));
    etat.value = d.statut; etat.setAttribute("aria-label", "État de " + d.titre); etat.style.width = "auto";
    return el("div", null, el("div", { className: "entree" }, el("b", { textContent: d.titre }), etat, suppr(d.titre, () => data.idees.splice(i, 1))),
      ...(d.commentaires || []).map((c, j) => el("div", { className: "entree" }, el("span", { textContent: `↳ ${c.pseudo} : ${c.texte}` }), suppr("ce commentaire", () => d.commentaires.splice(j, 1)))));
  }));
  $("#m-idee").replaceChildren(...data.idees.map(d => el("option", { value: d.id, textContent: d.titre })));
  $("#v-comp").replaceChildren(...data.compagnons.map(c => el("option", { value: c.id, textContent: c.nom })));
  lignes("#liste-bom", data.bom, [["nom", "Élément"], ["qte", "Quantité"], ["note", "Remarque"], ["lien", "https://…"]], "");
  lignes("#liste-3d", data.fichiers3d, [["nom", "Nom du bouton"], ["lien", "https://…"]], "deux");
}

let prepare = null;                                  // image tirée du zip
async function preparer() {
  prepare = null; $("#c-fiche").hidden = true; $("#c-info").textContent = "";
  const zip = $("#c-zip").files[0];
  if (!zip) return;
  try {
    const c = await lireCompagnon(zip);
    prepare = c.apercu;
    if (!$("#c-nom").value) $("#c-nom").value = c.nom;
    $("#c-langue").value = c.langue;
    URL.revokeObjectURL($("#c-apercu").src); $("#c-apercu").src = URL.createObjectURL(c.apercu); $("#c-fiche").hidden = false;
    if (c.prive) $("#c-info").textContent = "Attention : ce compagnon est marqué « privé ». Ne le publie pas sans être sûr des droits.";
  } catch (e) { $("#c-info").textContent = e.message; }
}
$("#c-zip").onchange = preparer;
$("#f-comp").onreset = () => { prepare = null; $("#c-fiche").hidden = true; $("#c-info").textContent = ""; };

$("#f-nouv").onsubmit = e => {
  e.preventDefault();
  const n = { date: new Date().toISOString().slice(0, 10), type: $("#n-type").value, titre: $("#n-titre").value.trim(), texte: $("#n-texte").value.trim() };
  if ($("#n-titre-en").value.trim()) n.titre_en = $("#n-titre-en").value.trim();
  if ($("#n-texte-en").value.trim()) n.texte_en = $("#n-texte-en").value.trim();
  (data.nouveautes ||= []).unshift(n); change(); e.target.reset(); dessiner();
};

/* Flux RSS des nouveautés, réécrit à chaque publication. */
function flux() {
  const x = t => String(t).replace(/[&<>"']/g, c => `&#${c.charCodeAt(0)};`), site = "https://raphaelgrj.github.io/IA-Compagnon/";
  const items = (data.nouveautes || []).slice(0, 30).map((n, i, t) => `<item><title>${x(n.titre)}</title><link>${site}#nouveautes</link><guid isPermaLink="false">${x(n.date + "-" + n.titre)}</guid><pubDate>${new Date(n.date + "T12:00:00Z").toUTCString()}</pubDate><description>${x(n.texte)}</description></item>`);
  return `<?xml version="1.0" encoding="UTF-8"?>\n<rss version="2.0"><channel><title>Porthole Pal, nouveautés</title><link>${site}</link><description>Annonces et notes de version</description><language>fr</language>\n${items.join("\n")}\n</channel></rss>\n`;
}

$("#f-comp").onsubmit = async e => {
  e.preventDefault();
  try {
    const nom = $("#c-nom").value.trim(), zip = $("#c-zip").files[0], img = $("#c-photo").files[0] || (prepare && new File([prepare], "apercu.png", { type: "image/png" }));
    if (!zip) throw new Error("Choisis le fichier zip du compagnon.");
    if (zip.size > 20e6) throw new Error("Ce zip dépasse 20 Mo.");
    const debut = new Uint8Array(await zip.slice(0, 2).arrayBuffer());
    if (debut[0] !== 0x50 || debut[1] !== 0x4b) throw new Error("Ce fichier n'est pas un zip.");
    const id = slug(nom) + (data.compagnons.some(c => c.id === slug(nom)) ? "-" + Date.now().toString(36) : "");
    const c = { id, nom, texte: $("#c-texte").value.trim(), langue: $("#c-langue").value, photo: "", zip: nomLibre(id, "zip"), date: new Date().toISOString().slice(0, 10) };
    if (img) c.photo = await photo(img, id);
    ajouts.set(c.zip, zip);
    data.compagnons.unshift(c); change(); e.target.reset(); prepare = null; dessiner();
  } catch (err) { alert(err.message); }
};
$("#f-photo").onsubmit = async e => {
  e.preventDefault();
  try {
    for (const f of $("#p-img").files) data.montagePhotos.push({ img: await photo(f, "montage"), legende: $("#p-leg").value.trim() });
    change(); e.target.reset(); dessiner();
  } catch (err) { alert(err.message); dessiner(); }
};
$("#f-avis").onsubmit = e => {
  e.preventDefault();
  data.avis.push({ compagnon: $("#v-comp").value, pseudo: $("#v-pseudo").value.trim(), note: +$("#v-note").value, texte: $("#v-texte").value.trim(), date: new Date().toISOString().slice(0, 10) });
  change(); e.target.reset(); dessiner();
};
$("#vote-url").oninput = e => {
  const v = e.target.value.trim();
  if (v && !/^https:\/\/script\.google\.com\/macros\/s\/[\w-]+\/exec$/.test(v)) { e.target.setCustomValidity("Adresse attendue : https://script.google.com/macros/s/…/exec"); e.target.reportValidity(); return; }
  e.target.setCustomValidity(""); data.vote_url = v; change();
};
$("#f-idee").onsubmit = e => {
  e.preventDefault();
  const d = { id: "i-" + Date.now().toString(36), titre: $("#d-titre").value.trim(), texte: $("#d-texte").value.trim(), statut: "vote", date: new Date().toISOString().slice(0, 10) };
  if ($("#d-titre-en").value.trim()) d.titre_en = $("#d-titre-en").value.trim();
  if ($("#d-texte-en").value.trim()) d.texte_en = $("#d-texte-en").value.trim();
  (data.idees ||= []).unshift(d); change(); e.target.reset(); dessiner();
};
$("#f-com").onsubmit = e => {
  e.preventDefault();
  const d = data.idees.find(x => x.id === $("#m-idee").value);
  if (!d) return;
  (d.commentaires ||= []).push({ pseudo: $("#m-pseudo").value.trim(), texte: $("#m-texte").value.trim(), date: new Date().toISOString().slice(0, 10) });
  change(); $("#m-pseudo").value = ""; $("#m-texte").value = ""; dessiner();
};
$("#plus-bom").onclick = () => { data.bom.push({ nom: "", qte: "1", note: "", lien: "" }); change(); dessiner(); };
$("#plus-3d").onclick = () => { data.fichiers3d.push({ nom: "", lien: "" }); change(); dessiner(); };

/* Un seul commit pour tout : le texte, les fichiers ajoutés et les fichiers retirés. */
$("#publier").onclick = async () => {
  if (!modifie) return;
  const b = $("#publier"), etat = $("#etat");
  b.disabled = true;
  try {
    etat.textContent = "Vérification…";
    const tete = (await gh(`/git/ref/heads/${BRANCHE}`)).object.sha;
    const actuel = await gh(`/contents/${FICHIER}?ref=${tete}`);
    if (actuel.sha !== shaLu) throw new Error("Le site a changé depuis l'ouverture de cette page. Recharge-la pour ne rien écraser.");
    const arbre = [];
    let n = 0;
    for (const [chemin, blob] of ajouts) {
      etat.textContent = `Envoi du fichier ${++n} sur ${ajouts.size}…`;
      const r = await gh("/git/blobs", { content: await enBase64(blob), encoding: "base64" });
      arbre.push({ path: chemin, mode: "100644", type: "blob", sha: r.sha });
    }
    for (const chemin of retraits) arbre.push({ path: chemin, mode: "100644", type: "blob", sha: null });
    arbre.push({ path: "feed.xml", mode: "100644", type: "blob", content: flux() });
    arbre.push({ path: FICHIER, mode: "100644", type: "blob", content: JSON.stringify(data, null, 1) });
    etat.textContent = "Publication…";
    const base = (await gh(`/git/commits/${tete}`)).tree.sha;
    const t = await gh("/git/trees", { base_tree: base, tree: arbre });
    const c = await gh("/git/commits", { message: "Site : mise à jour du contenu", tree: t.sha, parents: [tete] });
    await gh(`/git/refs/heads/${BRANCHE}`, { sha: c.sha }, "PATCH");
    shaLu = (await gh(`/contents/${FICHIER}?ref=${c.sha}`)).sha;
    ajouts.forEach((_, k) => existants.add(k)); ajouts.clear(); retraits.clear(); modifie = false;
    etat.textContent = "Publié. Le site se met à jour en une à deux minutes.";
  } catch (e) { etat.textContent = e.message; }
  b.disabled = false;
};

$("#f-cle").onsubmit = e => {
  e.preventDefault(); cle = $("#cle").value.trim();
  try { $("#retenir").checked ? localStorage.setItem(CLE, cle) : localStorage.removeItem(CLE); } catch {}
  ouvrir();
};
$("#oublier").onclick = () => { try { localStorage.removeItem(CLE); localStorage.removeItem("pp-auteur"); } catch {} cle = ""; $("#cle").value = ""; $("#err-cle").textContent = "Clé oubliée sur cet appareil."; };
addEventListener("beforeunload", e => { if (modifie) e.preventDefault(); });
try { cle = localStorage.getItem(CLE) || ""; } catch {}
if (cle) { $("#cle").value = cle; $("#retenir").checked = true; ouvrir(); }
