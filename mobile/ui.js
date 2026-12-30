// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
/* ---------- Carte (téléphone : en Wi-Fi) ---------- */
let pack = null;
function vCarte() {
  const step = (n, t, b) => `<div class="card"><h2><span class="tag">${n}</span> ${t}</h2>${b}</div>`;
  if (pack && pack.id !== D.id) pack = null;
  $("#main").innerHTML = step(1, `Préparer « ${esc(D.name)} »`, `<button class="b" id="pk">Créer le fichier pour la carte</button><div id="pr"></div>`)
    + step(2, "Sur la carte", `<p>Appui long sur l'écran, puis <b>Réglages</b> et <b>Recevoir (Wi-Fi)</b>. La carte affiche un nom de réseau et un mot de passe.</p><p class="hint">Une carte qui n'a pas encore de compagnon les affiche d'elle-même.</p>`)
    + step(3, "Sur le téléphone", `<p>Connecte-toi à ce réseau Wi-Fi. Si Android signale « pas d'accès à Internet », choisis de rester connecté.</p><p>Ouvre ensuite la page de la carte, choisis le fichier <b>.cpk</b> (dans Téléchargements) et envoie.</p><p><a class="b" style="display:inline-block;background:var(--acc);color:#fff;padding:8px 16px;border-radius:10px;text-decoration:none" href="http://192.168.4.1/" target="_blank" rel="noopener">Ouvrir la page de la carte</a></p>`)
    + `<div class="card"><h2>Carte sur le Wi-Fi de la maison</h2><p class="hint">Téléphone et carte sur le même réseau (ou la carte sur ton partage de connexion). L'adresse est dans le menu de la carte (Réglages), ligne « Maison » ; la clé est sur sa page de réception. La première fois, Chrome demande l'accès au réseau local : accepte.</p>
      <div class="row"><input id="ba" class="grow" placeholder="Adresse (ex. 192.168.1.42)"><input id="bk" class="grow" placeholder="Clé de la carte"></div>
      <div class="row"><button class="b" id="up">Mettre à jour la carte</button></div><p class="hint">Seuls les fichiers modifiés partent. Les jauges et les réglages de la carte sont gardés.</p><div id="ur"></div>
      <div class="row"><button class="b sec" id="ou">Où es-tu ? (la faire sonner)</button></div>
      <div class="row"><input id="tx" class="grow" maxlength="200" placeholder="Lui écrire (IA réglée sur la carte)"><button class="b sec" id="ts">Envoyer</button></div><div id="tr"></div></div>`
    + `<div class="card"><p class="hint">La première installation du programme sur la carte se fait une fois depuis le PC, avec le Studio et un câble USB. Ensuite, le téléphone suffit.</p></div>`;
  const show = () => { if (pack) $("#pr").innerHTML = `<div class="msg ok">${esc(pack.name)} — ${pack.images} image(s), ${(pack.size / 1048576).toFixed(1)} Mo.</div><button class="b sec" id="dl">Télécharger à nouveau</button>`; if (pack) $("#dl").onclick = () => download(pack); };
  show();
  for (const [id, k] of [["ba", "carte-adresse"], ["bk", "carte-cle"]]) { $("#" + id).value = localStorage.getItem(k) || ""; $("#" + id).onchange = e => localStorage.setItem(k, e.target.value.trim()); }
  const msg = (el, ok, t) => $(el).innerHTML = `<div class="msg ${ok ? "ok" : "warn"}">${esc(t)}</div>`;
  $("#up").onclick = async () => {
    if (!await save()) return;
    try {
      msg("#ur", false, "Lecture de la carte…");
      const got = await (await board("/fichiers")).json();
      const p = await api("/api/pack", { id: D.id, have: got.id === D.id ? got.fichiers : undefined });   // un autre : tout part
      if (got.id && got.id !== D.id && !confirm(D.sd ? `La carte affiche « ${got.id} ». Envoyer « ${D.id} » ? Sur la microSD, il s'ajoute aux autres.` : `La carte a « ${got.id} ». La remplacer par « ${D.id} » ?`)) return $("#ur").innerHTML = "";
      msg("#ur", false, `Envoi de ${p.changed ?? p.images} fichier(s)…`);
      const form = new FormData(); form.append("cpk", await (await fetch(p.data)).blob(), "maj.cpk");
      msg("#ur", true, await (await board("/sync", { method: "POST", body: form })).text());
    } catch (e) { msg("#ur", false, e.message); }
  };
  $("#ou").onclick = async () => {
    try { msg("#ur", false, "…"); msg("#ur", true, await (await board("/ou", { method: "POST" })).text()); } catch (e) { msg("#ur", false, e.message); }
  };
  $("#ts").onclick = async () => {
    const t = $("#tx").value.trim(); if (!t) return;
    try {
      msg("#tr", false, "…");
      await board("/parler", { method: "POST", body: new URLSearchParams({ texte: t }) });
      for (let i = 0; i < 40; i++) { await new Promise(r => setTimeout(r, 1000)); const r = await (await board("/reponse")).text(); if (r) { $("#tx").value = ""; return msg("#tr", true, r); } }
      msg("#tr", false, "Pas de réponse : regarde l'écran de la carte.");
    } catch (e) { msg("#tr", false, e.message); }
  };
  $("#pk").onclick = async () => { if (!await save()) return; $("#pr").innerHTML = `<div class="msg warn">Préparation des images…</div>`; try { pack = { ...await api("/api/pack", { id: D.id }), id: D.id }; download(pack); show(); } catch (e) { $("#pr").innerHTML = ""; toast(e.message, true); } };
}

// Appel de la carte depuis l'appli (https vers une adresse privée : permission « réseau local » de Chrome).
async function board(path, opt = {}) {
  const host = $("#ba").value.trim().replace(/^https?:\/\//, "").replace(/\/.*$/, ""), key = $("#bk").value.trim();
  if (!/^(10\.|192\.168\.|172\.(1[6-9]|2\d|3[01])\.)[\d.]+$|\.local$/.test(host) || !key) throw new Error("Renseigne l'adresse locale de la carte et sa clé.");
  let r;
  try { r = await fetch(`http://${host}${path}?cle=${encodeURIComponent(key)}`, { ...opt, targetAddressSpace: "local" }); }
  catch (e) { throw new Error("Carte injoignable. Même réseau Wi-Fi ? Accès au réseau local autorisé dans Chrome ?"); }
  if (!r.ok) throw new Error(r.status === 403 ? "Clé refusée." : await r.text() || "Erreur " + r.status);
  return r;
}

/* ---------- Partager, Aide ---------- */
function vPartage() {
  $("#main").innerHTML = `<div class="card"><h2>Exporter « ${esc(D.name)} »</h2><p class="hint">Archive complète (personnalité, répliques, expressions, images), réimportable ici et dans le Studio PC.${D.private ? " Ce compagnon est privé : garde l'archive pour toi." : ""}</p><button class="b" id="ex">Télécharger le .zip</button></div>`;
  $("#ex").onclick = async () => { if (await save()) try { download(await api("/api/export", { id: D.id })); } catch (e) { toast(e.message, true); } };
}
function vAide() {
  $("#main").innerHTML = `<div class="card"><h2>Par où commencer</h2><ol><li>Choisis un compagnon (en haut), crée-le ou importe un .zip venu du PC.</li><li>Onglet IA : copie les prompts et génère les images.</li><li>Onglet Images : « Importer une planche ».</li><li>Onglets Réactions et Essayer : règle le ton.</li><li>Onglet Carte : envoie en Wi-Fi.</li></ol></div>
    <div class="card"><h2>Tes données</h2><p class="hint">Les compagnons restent dans ce téléphone, pour ce navigateur. Effacer les données du site les supprime : exporte régulièrement en .zip.</p></div>`;
}

