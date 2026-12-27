/* Porthole Pal — © 2026 RaphaelGrj - R-Bot. Tous droits réservés. */
"use strict";
const $ = s => document.querySelector(s);
/* Tout texte passe par textContent : rien de ce qui est saisi n'est interprété comme du HTML. */
function el(tag, props, ...kids) {
  const e = Object.assign(document.createElement(tag), props || {});
  e.append(...kids.filter(k => k != null));
  return e;
}
const lienSur = u => /^https:\/\//i.test(u || "") ? u : "";
const MAIL = ["r.bot.sup", "gmail.com"].join("@");
/* La même page en anglais (en.html) : les textes venant d'ici suivent la langue de la page. */
const EN = document.documentElement.lang === "en";
const T = (fr, en) => EN ? en : fr;
const champ = (o, k) => (EN && o[k + "_en"]) || o[k] || "";

const PAGES = ["accueil", "bom", "montage", "studio", "compagnons", "idees", "nouveautes", "aide", "legal"];
function montrer() {
  const h = location.hash === "#contact" ? "aide" : location.hash.slice(1);
  const p = PAGES.includes(h) ? h : "accueil";
  for (const n of PAGES) $("#" + n).hidden = n !== p;
  document.querySelectorAll("nav a").forEach(a =>
    a.getAttribute("href") === "#" + p ? a.setAttribute("aria-current", "page") : a.removeAttribute("aria-current"));
  scrollTo(0, 0);
  if (p === "accueil") { affichee = -1; animer(); }
}

/* Animation liée au défilement : une suite d'images dessinées sur un canvas. */
const IMAGES = 140;
const recit = $("#recit"), toile = $("#anim"), dessin = toile.getContext("2d"), moments = [...document.querySelectorAll(".moment")];
const calme = matchMedia("(prefers-reduced-motion: reduce)");
const images = [];
let affichee = -1, attendu = false, charge = false;
function image(n) {
  if (!images[n]) {
    images[n] = new Image();
    images[n].onload = () => { affichee = -1; demander(); };
    images[n].src = `site/media/recit/${String(n).padStart(3, "0")}.webp`;
  }
  return images[n];
}
function peindre() {
  attendu = false;
  if ($("#accueil").hidden) return;
  const haut = parseFloat(getComputedStyle(recit.firstElementChild).top) || 0;
  const course = recit.offsetHeight - recit.firstElementChild.offsetHeight;
  const p = calme.matches || course <= 0 ? 0 : Math.min(1, Math.max(0, (haut - recit.getBoundingClientRect().top) / course));
  const voulu = Math.round(p * (IMAGES - 1));
  let n = voulu;                                   // image la plus proche déjà chargée
  for (let e = 0; e < IMAGES; e++) {
    const c = [voulu - e, voulu + e].find(i => images[i] && images[i].complete && images[i].naturalWidth);
    if (c !== undefined) { n = c; break; }
  }
  image(voulu);
  if (n !== affichee && images[n] && images[n].complete && images[n].naturalWidth) { dessin.drawImage(images[n], 0, 0); affichee = n; }
  const m = p < 0.16 ? 0 : p < 0.64 ? 1 : 2;
  moments.forEach((e, i) => e.classList.toggle("actif", i === m));
}
function demander() { if (!attendu) { attendu = true; requestAnimationFrame(peindre); } }
function mesurer() {
  const t = $("header");
  document.documentElement.style.setProperty("--tete", (getComputedStyle(t).position === "sticky" ? t.offsetHeight : 0) + "px");
  demander();
}
function animer() {
  image(0);
  if (!charge && !calme.matches) { charge = true; for (let i = 1; i < IMAGES; i++) image(i); }
  mesurer();
}
addEventListener("scroll", demander, { passive: true });
addEventListener("resize", mesurer);
calme.addEventListener("change", animer);

/* Lien de gestion : affiché seulement dans le navigateur où l'auteur s'est déjà connecté. */
try { $("#gerer").hidden = !localStorage.getItem("pp-auteur"); } catch {}

const ETAPES = EN ? [
  "Lay the front shell face down.",
  "Slide the button in from inside, at an angle, then push its stem into the guide.",
  "Slide the board in from the front and fix it from the back with 3 M2 × 5 screws, two at the bottom and one in the middle of the top bar, heads flush, without forcing.",
  "Slide the GPS antenna onto the two top tabs, active side outwards, without forcing, and connect it.",
  "Put the insulating plate on the tabs, over the screw heads. It is mandatory.",
  "Lay the battery against the plate, wires through a diagonal guide, under Kapton tape, then connect.",
  "Glue the speaker into its slot in the back cover.",
  "Clip the stand in by gently squeezing its two arms.",
  "Close it, stand at the bottom, without pinching a wire, then tighten the 4 M2 × 10 screws crosswise."] : [
  "Pose la face avant, écran vers le bas.",
  "Glisse le bouton par l'intérieur, en biais, puis pousse sa tige dans le guide.",
  "Glisse la carte par l'avant et fixe-la depuis l'arrière avec 3 vis M2 × 5, deux en bas et une au milieu de la barre du haut, têtes à fleur, sans forcer.",
  "Glisse l'antenne GPS sur les deux languettes du haut, face active vers l'extérieur, sans forcer, et branche-la.",
  "Pose la plaque isolante sur les pattes, par-dessus les têtes de vis. Elle est obligatoire.",
  "Couche la batterie contre la plaque, fils dans un guide en diagonale, sous Kapton, puis branche.",
  "Colle le haut-parleur dans son logement du couvercle.",
  "Clipse la béquille en serrant légèrement ses deux bras.",
  "Ferme, béquille en bas, sans pincer de fil, puis serre les 4 vis M2 × 10 en croix."];
$("#etapes").append(...ETAPES.map((t, i) => el("li", null,
  el("img", { src: `site/media/etape-${i + 1}.jpg`, alt: "", loading: "lazy", width: 720, height: 580 }), el("p", { textContent: t }))));

document.querySelectorAll(".courriel").forEach(e => e.textContent = MAIL);
$("#mailto").href = "mailto:" + MAIL + "?subject=" + encodeURIComponent("Porthole Pal");
$("#copier").onclick = e => navigator.clipboard.writeText(MAIL).then(() => e.target.textContent = T("Adresse copiée", "Address copied"));

let avisPour = "";
$("#dlg-avis").addEventListener("close", () => {
  if ($("#dlg-avis").returnValue !== "envoyer") return;
  const corps = `Compagnon : ${avisPour}\nPseudo : ${$("#a-pseudo").value}\nNote : ${$("#a-note").value}/5\n\n${$("#a-texte").value}`;
  location.href = `mailto:${MAIL}?subject=${encodeURIComponent("Avis Porthole Pal : " + avisPour)}&body=${encodeURIComponent(corps)}`;
  $("#form-avis").reset();
});

function compagnon(c, avis) {
  const siens = avis.filter(a => a.compagnon === c.id);
  return el("article", { className: "compagnon" },
    c.photo ? el("img", { className: "portrait", src: c.photo, alt: c.nom, loading: "lazy" }) : el("div"),
    el("div", null,
      el("h3", { textContent: c.nom }),
      c.langue ? el("p", { className: "attente", textContent: T("Langue : ", "Language: ") + (c.langue === "en" ? "English" : "Français") }) : null,
      el("p", { className: "texte", textContent: champ(c, "texte") }),
      el("div", { className: "boutons" },
        c.zip ? el("a", { className: "btn", href: c.zip, download: c.id + ".zip", textContent: T("Télécharger le zip", "Download the zip") }) : null,
        el("button", { className: "btn gris", type: "button", textContent: T("Laisser un avis", "Leave a review"),
          onclick: () => { avisPour = c.nom; $("#avis-nom").textContent = c.nom; $("#dlg-avis").returnValue = ""; $("#dlg-avis").showModal(); } })),
      ...(siens.length ? siens.map(a => el("div", { className: "avis" },
        el("p", null, el("b", { textContent: a.pseudo + " " }), el("span", { className: "etoiles", textContent: "★".repeat(Math.min(5, Math.max(1, a.note | 0))) })),
        el("p", { className: "texte", textContent: a.texte })))
        : [el("p", { className: "attente", textContent: T("Pas encore d'avis. Essaie-le et donne le premier.", "No review yet. Try it and write the first one.") })])));
}

/* Boîte à idées. Le vote passe par un petit service (tools/service-votes.gs) ; sans lui, les propositions partent par mail. */
let service = "", votes = {}, ideeVisee = null;
const stock = (k, v) => { try { if (v === undefined) return localStorage.getItem(k); localStorage.setItem(k, v); } catch {} return null; };
function votant() {
  let v = stock("pp-votant");
  if (!v) { v = crypto.randomUUID(); stock("pp-votant", v); }
  return v;
}
/* Envoi en texte simple : Apps Script ne répond pas aux requêtes préliminaires du navigateur. */
const envoyer = corps => fetch(service, { method: "POST", body: JSON.stringify(corps) }).then(r => r.json());
const ETATS = { vote: T("Au vote", "Open for voting"), prevu: T("Prévu", "Planned"), fait: T("Fait", "Done"), non: T("Pas retenu", "Not planned") };

function carteIdee(i) {
  const n = votes[i.id] || { pour: 0, contre: 0 }, total = n.pour + n.contre, mien = stock("pp-vote-" + i.id), ouvert = i.statut === "vote";
  const bouton = (choix, texte) => el("button", { className: "btn petit" + (mien === choix ? "" : " gris"), type: "button", disabled: !service,
    textContent: texte + (service ? " (" + n[choix] + ")" : ""), ariaPressed: String(mien === choix),
    onclick: e => {
      e.target.disabled = true;
      envoyer({ action: "vote", idee: i.id, choix, votant: votant() }).then(r => {
        if (!r.ok) throw new Error();
        votes = r.votes; stock("pp-vote-" + i.id, choix); dessinerIdees();
      }).catch(() => { e.target.disabled = false; $("#vote-etat").textContent = T("Le vote n'est pas passé. Réessaie dans un moment.", "Your vote did not go through. Try again in a moment."); });
    } });
  return el("article", { className: "idee" },
    el("p", { className: "attente", textContent: ETATS[i.statut] || ETATS.vote }),
    el("h3", { textContent: champ(i, "titre") }),
    el("p", { className: "texte", textContent: champ(i, "texte") }),
    service && total ? el("progress", { max: total, value: n.pour, ariaLabel: T("Part des votes pour", "Share of votes in favour") }) : null,
    el("div", { className: "boutons" }, ouvert ? bouton("pour", T("Pour", "For")) : null, ouvert ? bouton("contre", T("Contre", "Against")) : null,
      el("button", { className: "btn gris petit", type: "button", textContent: T("Commenter", "Comment"), onclick: () => ouvrirIdee(i) })),
    ...(i.commentaires || []).map(c => el("div", { className: "avis" }, el("p", null, el("b", { textContent: c.pseudo })), el("p", { className: "texte", textContent: c.texte }))));
}

let listeIdees = [];
function dessinerIdees() {
  const rang = { vote: 0, prevu: 1, fait: 2, non: 3 };
  $("#liste-idees").replaceChildren(...(listeIdees.length
    ? [...listeIdees].sort((a, b) => (rang[a.statut] || 0) - (rang[b.statut] || 0)).map(carteIdee)
    : [el("p", { className: "attente", textContent: T("Aucune idée au vote pour le moment. Propose la première.", "No idea to vote on yet. Suggest the first one.") })]));
}

function ouvrirIdee(i) {
  ideeVisee = i;
  $("#idee-titre-dlg").textContent = i ? T("Ton avis sur : ", "Your view on: ") + champ(i, "titre") : T("Proposer une idée", "Suggest an idea");
  $("#i-bloc-titre").hidden = !!i; $("#i-titre").required = !i;
  $("#i-info").textContent = service ? T("Ton message m'est envoyé ; il n'apparaît ici qu'après relecture.", "Your message is sent to me; it only shows here after review.")
    : T("Le bouton ouvre ta messagerie avec le message tout prêt.", "The button opens your mail app with the message ready.");
  $("#i-envoyer").disabled = false;
  $("#dlg-idee").showModal();
}
$("#proposer-idee").onclick = () => ouvrirIdee(null);
$("#i-fermer").onclick = () => $("#dlg-idee").close();
$("#form-idee").addEventListener("submit", e => {
  e.preventDefault();
  const sorte = ideeVisee ? "commentaire" : "idee", titre = ideeVisee ? ideeVisee.titre : $("#i-titre").value.trim();
  const pseudo = $("#i-pseudo").value.trim(), texte = $("#i-texte").value.trim();
  if (!service) {
    location.href = `mailto:${MAIL}?subject=${encodeURIComponent((ideeVisee ? "Commentaire : " : "Idée : ") + titre)}&body=${encodeURIComponent("Pseudo : " + pseudo + "\n\n" + texte)}`;
    return;
  }
  $("#i-envoyer").disabled = true;
  envoyer({ action: "proposition", sorte, titre, texte, pseudo, piege: $("#i-piege").value }).then(r => {
    if (!r.ok) throw new Error();
    $("#i-info").textContent = T("Merci, c'est bien envoyé.", "Thank you, it has been sent.");
    $("#i-titre").value = ""; $("#i-texte").value = "";
  }).catch(() => { $("#i-envoyer").disabled = false; $("#i-info").textContent = T("L'envoi a échoué. Réessaie, ou écris-moi par mail.", "Sending failed. Try again, or email me."); });
});

function idees(d) {
  listeIdees = d.idees || [];
  service = /^https:\/\/script\.google\.com\/macros\/s\/[\w-]+\/exec$/.test(d.vote_url || "") ? d.vote_url : "";
  dessinerIdees();
  if (service) fetch(service).then(r => r.json()).then(r => { votes = r.votes || {}; dessinerIdees(); })
    .catch(() => { $("#vote-etat").textContent = T("Les votes ne répondent pas pour le moment.", "Voting is not responding right now."); });
  else if (listeIdees.length) $("#vote-etat").textContent = T("Le vote ouvrira bientôt.", "Voting opens soon.");
}

fetch("site/contenu.json", { cache: "no-cache" }).then(r => r.json()).then(d => {
  $("#bom-lignes").append(...d.bom.map(l => el("tr", null,
    el("td", { textContent: champ(l, "nom") }), el("td", { className: "q", textContent: l.qte }), el("td", { textContent: champ(l, "note") }),
    el("td", null, lienSur(l.lien) ? el("a", { href: l.lien, target: "_blank", rel: "noopener", textContent: T("Voir", "View") })
      : el("span", { className: "attente", textContent: T("Lien à venir", "Link coming") })))));
  $("#fichiers3d").append(...d.fichiers3d.map(f => lienSur(f.lien)
    ? el("a", { className: "btn", href: f.lien, target: "_blank", rel: "noopener", textContent: f.nom })
    : el("span", { className: "attente", textContent: f.nom + T(" : bientôt", ": soon") })));
  if (d.montagePhotos.length) {
    $("#bloc-photos").hidden = false;
    $("#photos").append(...d.montagePhotos.map(p => el("figure", null,
      el("a", { href: p.img, target: "_blank" }, el("img", { src: p.img, alt: p.legende || "Photo du montage", loading: "lazy" })),
      el("figcaption", { textContent: champ(p, "legende") }))));
  }
  $("#liste-compagnons").append(...d.compagnons.map(c => compagnon(c, d.avis)));
  idees(d);
  const jour = x => new Date(x + "T12:00:00").toLocaleDateString(T("fr-FR", "en-GB"), { day: "numeric", month: "long", year: "numeric" });
  $("#liste-nouveautes").append(...(d.nouveautes || []).map(n => el("article", { className: "nouveaute" },
    el("p", { className: "attente", textContent: jour(n.date) + " · " + (n.type === "version" ? T("Version", "Release") : T("Annonce", "News")) }),
    el("h3", { textContent: champ(n, "titre") }), el("p", { className: "texte", textContent: champ(n, "texte") }))));
}).catch(() => {
  $("#liste-compagnons").append(el("p", { textContent: T("Le contenu n'a pas pu être chargé. Recharge la page.", "The content could not be loaded. Reload the page.") }));
});

addEventListener("hashchange", montrer);
montrer();
