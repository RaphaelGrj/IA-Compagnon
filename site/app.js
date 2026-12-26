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

const PAGES = ["accueil", "bom", "montage", "studio", "compagnons", "contact"];
function montrer() {
  const p = PAGES.includes(location.hash.slice(1)) ? location.hash.slice(1) : "accueil";
  for (const n of PAGES) $("#" + n).hidden = n !== p;
  document.querySelectorAll("nav a").forEach(a =>
    a.getAttribute("href") === "#" + p ? a.setAttribute("aria-current", "page") : a.removeAttribute("aria-current"));
  scrollTo(0, 0);
  jouer();
}

const video = $("#anim"), bouton = $("#pause");
let voulu = !matchMedia("(prefers-reduced-motion: reduce)").matches;
function jouer() {
  if (voulu && !$("#accueil").hidden) video.play().catch(() => {}); else video.pause();
  bouton.textContent = voulu ? "Pause" : "Lire l'animation";
}
bouton.onclick = () => { voulu = !voulu; jouer(); };

const ETAPES = [
  "Pose la face avant, écran vers le bas.",
  "Glisse le bouton par l'intérieur, en biais, puis pousse sa tige dans le guide.",
  "Glisse la carte par l'avant et fixe-la avec 3 vis M2 × 5, têtes à fleur, sans forcer.",
  "Pose l'antenne GPS sur les rails du haut, face active vers l'extérieur, et branche-la.",
  "Pose la plaque isolante sur les têtes de vis. Elle est obligatoire.",
  "Couche la batterie contre la plaque, fils en diagonale sous Kapton, puis branche.",
  "Colle le haut-parleur dans son logement du couvercle.",
  "Clipse la béquille en serrant légèrement ses deux bras.",
  "Ferme, béquille en bas, sans pincer de fil, puis serre les 4 vis M2 × 10 en croix."];
$("#etapes").append(...ETAPES.map((t, i) => el("li", null,
  el("img", { src: `site/media/etape-${i + 1}.jpg`, alt: "", loading: "lazy", width: 720, height: 580 }), el("p", { textContent: t }))));

document.querySelectorAll(".courriel").forEach(e => e.textContent = MAIL);
$("#mailto").href = "mailto:" + MAIL + "?subject=" + encodeURIComponent("Porthole Pal");
$("#copier").onclick = e => navigator.clipboard.writeText(MAIL).then(() => e.target.textContent = "Adresse copiée");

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
      el("p", { className: "texte", textContent: c.texte || "" }),
      el("div", { className: "boutons" },
        c.zip ? el("a", { className: "btn", href: c.zip, download: c.id + ".zip", textContent: "Télécharger le zip" }) : null,
        el("button", { className: "btn gris", type: "button", textContent: "Laisser un avis",
          onclick: () => { avisPour = c.nom; $("#avis-nom").textContent = c.nom; $("#dlg-avis").returnValue = ""; $("#dlg-avis").showModal(); } })),
      ...(siens.length ? siens.map(a => el("div", { className: "avis" },
        el("p", null, el("b", { textContent: a.pseudo + " " }), el("span", { className: "etoiles", textContent: "★".repeat(Math.min(5, Math.max(1, a.note | 0))) })),
        el("p", { className: "texte", textContent: a.texte })))
        : [el("p", { className: "attente", textContent: "Pas encore d'avis. Essaie-le et donne le premier." })])));
}

fetch("site/contenu.json", { cache: "no-cache" }).then(r => r.json()).then(d => {
  $("#bom-lignes").append(...d.bom.map(l => el("tr", null,
    el("td", { textContent: l.nom }), el("td", { className: "q", textContent: l.qte }), el("td", { textContent: l.note }),
    el("td", null, lienSur(l.lien) ? el("a", { href: l.lien, target: "_blank", rel: "noopener", textContent: "Voir" })
      : el("span", { className: "attente", textContent: "Lien à venir" })))));
  $("#fichiers3d").append(...d.fichiers3d.map(f => lienSur(f.lien)
    ? el("a", { className: "btn", href: f.lien, target: "_blank", rel: "noopener", textContent: f.nom })
    : el("span", { className: "attente", textContent: f.nom + " : bientôt" })));
  if (d.montagePhotos.length) {
    $("#bloc-photos").hidden = false;
    $("#photos").append(...d.montagePhotos.map(p => el("figure", null,
      el("a", { href: p.img, target: "_blank" }, el("img", { src: p.img, alt: p.legende || "Photo du montage", loading: "lazy" })),
      el("figcaption", { textContent: p.legende || "" }))));
  }
  $("#liste-compagnons").append(...d.compagnons.map(c => compagnon(c, d.avis)));
}).catch(() => {
  $("#liste-compagnons").append(el("p", { textContent: "Le contenu n'a pas pu être chargé. Recharge la page." }));
});

addEventListener("hashchange", montrer);
montrer();
