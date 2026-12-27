/* Porthole Pal — © 2026 RaphaelGrj - R-Bot. Tous droits réservés. */
"use strict";
const $ = s => document.querySelector(s);
const MAIL = ["r.bot.sup", "gmail.com"].join("@"), MAX = 10e6;
const EN = /[?&]en\b/.test(location.search);
const T = (fr, en) => EN ? en : fr;
if (EN) {
  document.documentElement.lang = "en"; document.title = "Send your companion, Porthole Pal";
  for (const [s, t] of [["#merci h2", "Thank you!"], ["#merci p", "Your submission is on its way. I will look at it and publish it if it fits."], ["#merci a", "See the companions"],
    ["#proposer h2", "Send your companion"], ["#proposer > p", "Export it from the Studio (Compagnons tab), then choose the zip here. Its card is prepared automatically. Nothing is published before I read it."],
    ["label[for=zip]", "Companion zip file (10 MB max)"], [".fiche .attente", "This is the picture and name that will be submitted."], ["label[for=langue]", "Companion language"], ["label[for=pseudo]", "Your nickname"],
    ["label[for=mail]", "Your email (so I can reply)"], ["label[for=texte]", "Introduce it in a few lines"], ["#envoyer", "Send my submission"], ["header .btn", "Back to the site"], ["header nav a", "Companions"],
    ["footer .liens a", "Legal notice and privacy"], ["footer span", "© 2026 RaphaelGrj - R-Bot. All rights reserved."]]) document.querySelector(s).textContent = t;
  const coches = document.querySelectorAll("label.coche");
  coches[0].lastChild.textContent = "This character is my own creation or free to use (not from a film, series, game or brand).";
  coches[1].lastChild.textContent = "I allow RaphaelGrj - R-Bot to publish it for free on this site. I remain its author and can ask for its removal.";
  const note = document.querySelector("#proposer > p.attente");
  note.firstChild.textContent = "Sending goes through FormSubmit, which emails me your files. If it fails, write to "; note.lastChild.textContent = " with the zip attached.";
  document.querySelector(".marque").href = document.querySelector("header .btn").href = "en.html";
  document.querySelector("header nav a").href = document.querySelector("#merci a").href = "en.html#compagnons";
  document.querySelector("footer .liens a").href = "en.html#legal";
}
$(".courriel").textContent = MAIL;
$("#f").action = "https://formsubmit.co/" + MAIL;
$("#suite").value = location.origin + location.pathname + "?merci=1" + (EN ? "&en" : "");
if (location.search.includes("merci")) { $("#merci").hidden = false; $("#proposer").hidden = true; }

let url = "";
$("#zip").onchange = async () => {
  const f = $("#zip").files[0];
  $("#fiche").hidden = true; $("#envoyer").disabled = true; $("#msg").textContent = "";
  if (!f) return;
  try {
    const c = await lireCompagnon(f);
    if (c.prive) throw new Error(T("Ce compagnon est marqué « privé » dans le Studio : il ne peut pas être proposé.", "This companion is marked private in the Studio: it cannot be submitted."));
    if (f.size + c.apercu.size > MAX) throw new Error(T(`Ce zip dépasse 10 Mo. Envoie-le par mail à ${MAIL}, avec un lien de partage.`, `This zip is over 10 MB. Email a sharing link to ${MAIL}.`));
    URL.revokeObjectURL(url); url = URL.createObjectURL(c.apercu);
    $("#apercu").src = url; $("#nom").textContent = c.nom; $("#champ-nom").value = c.nom; $("#fiche").hidden = false;
    $("#langue").value = c.langue === "en" ? "English" : "Français";
    const t = new DataTransfer(); t.items.add(new File([c.apercu], "apercu.png", { type: "image/png" })); $("#apercu-fichier").files = t.files;
    $("#envoyer").disabled = false;
  } catch (e) { $("#msg").textContent = e.message; }
};
