/**
 * Porthole Pal : boîte à idées et votes. © 2026 RaphaelGrj - R-Bot.
 * À coller dans un projet Google Apps Script lié à une feuille Google (voir docs/VOTES.md).
 * La ligne suivante limite l'accès à cette seule feuille.
 * @OnlyCurrentDoc
 */
const DESTINATAIRE = "r.bot.sup@gmail.com";

function feuille_(nom, entetes) {
  const classeur = SpreadsheetApp.getActiveSpreadsheet();
  let f = classeur.getSheetByName(nom);
  if (!f) { f = classeur.insertSheet(nom); f.appendRow(entetes); }
  return f;
}
function json_(o) { return ContentService.createTextOutput(JSON.stringify(o)).setMimeType(ContentService.MimeType.JSON); }
// Un texte qui commence par = + - @ serait lu comme une formule par la feuille.
function propre_(t, max) {
  const s = String(t || "").slice(0, max).trim();
  return /^[=+\-@]/.test(s) ? "'" + s : s;
}
function resultats_() {
  const lignes = feuille_("Votes", ["idee", "votant", "choix", "date"]).getDataRange().getValues().slice(1);
  const r = {};
  lignes.forEach(function (l) {
    if (!r[l[0]]) r[l[0]] = { pour: 0, contre: 0 };
    if (l[2] === "pour" || l[2] === "contre") r[l[0]][l[2]]++;
  });
  return r;
}

function doGet() { return json_({ ok: true, votes: resultats_() }); }

function doPost(e) {
  let d;
  try { d = JSON.parse(e.postData.contents); } catch (x) { return json_({ ok: false }); }
  const verrou = LockService.getScriptLock();
  verrou.waitLock(10000);
  try {
    if (d.action === "vote") {
      if (!/^[a-z0-9-]{1,48}$/.test(d.idee) || !/^[a-z0-9-]{8,48}$/.test(d.votant) || (d.choix !== "pour" && d.choix !== "contre"))
        return json_({ ok: false });
      const f = feuille_("Votes", ["idee", "votant", "choix", "date"]);
      const lignes = f.getDataRange().getValues();
      let i = 1;
      while (i < lignes.length && !(lignes[i][0] === d.idee && lignes[i][1] === d.votant)) i++;
      if (i < lignes.length) f.getRange(i + 1, 3, 1, 2).setValues([[d.choix, new Date()]]);
      else if (lignes.length < 20000) f.appendRow([d.idee, d.votant, d.choix, new Date()]);
      return json_({ ok: true, votes: resultats_() });
    }
    if (d.action === "proposition") {
      if (d.piege) return json_({ ok: true });                 // champ caché rempli par les robots
      const texte = propre_(d.texte, 1500);
      if (!texte) return json_({ ok: false });
      // Au plus 30 envois par heure, pour ne pas être inondé.
      const cache = CacheService.getScriptCache(), n = Number(cache.get("envois") || 0);
      if (n >= 30) return json_({ ok: false, raison: "trop" });
      cache.put("envois", String(n + 1), 3600);
      const titre = propre_(d.titre, 100), pseudo = propre_(d.pseudo, 40), sorte = d.sorte === "commentaire" ? "commentaire" : "idee";
      feuille_("Propositions", ["date", "sorte", "titre", "texte", "pseudo"]).appendRow([new Date(), sorte, titre, texte, pseudo]);
      MailApp.sendEmail(DESTINATAIRE, "Porthole Pal : " + (sorte === "idee" ? "nouvelle idée" : "nouveau commentaire") + " - " + titre,
        "Pseudo : " + pseudo + "\n\n" + texte);
      return json_({ ok: true });
    }
    return json_({ ok: false });
  } finally {
    verrou.releaseLock();
  }
}
