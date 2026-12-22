/* ---------- Carte (téléphone : en Wi-Fi) ---------- */
let pack = null;
function vCarte() {
  const step = (n, t, b) => `<div class="card"><h2><span class="tag">${n}</span> ${t}</h2>${b}</div>`;
  if (pack && pack.id !== D.id) pack = null;
  $("#main").innerHTML = step(1, `Préparer « ${esc(D.name)} »`, `<button class="b" id="pk">Créer le fichier pour la carte</button><div id="pr"></div>`)
    + step(2, "Sur la carte", `<p>Appui long sur l'écran, puis <b>Recevoir (Wi-Fi)</b>. La carte affiche un nom de réseau et un mot de passe.</p><p class="hint">Une carte qui n'a pas encore de compagnon les affiche d'elle-même.</p>`)
    + step(3, "Sur le téléphone", `<p>Connecte-toi à ce réseau Wi-Fi. Si Android signale « pas d'accès à Internet », choisis de rester connecté.</p><p>Ouvre ensuite la page de la carte, choisis le fichier <b>.cpk</b> (dans Téléchargements) et envoie.</p><p><a class="b" style="display:inline-block;background:var(--acc);color:#fff;padding:8px 16px;border-radius:10px;text-decoration:none" href="http://192.168.4.1/" target="_blank" rel="noopener">Ouvrir la page de la carte</a></p>`)
    + `<div class="card"><p class="hint">La première installation du programme sur la carte se fait une fois depuis le PC, avec le Studio et un câble USB. Ensuite, le téléphone suffit.</p></div>`;
  const show = () => { if (pack) $("#pr").innerHTML = `<div class="msg ok">${esc(pack.name)} — ${pack.images} image(s), ${(pack.size / 1048576).toFixed(1)} Mo.</div><button class="b sec" id="dl">Télécharger à nouveau</button>`; if (pack) $("#dl").onclick = () => download(pack); };
  show();
  $("#pk").onclick = async () => { if (!await save()) return; $("#pr").innerHTML = `<div class="msg warn">Préparation des images…</div>`; try { pack = { ...await api("/api/pack", { id: D.id }), id: D.id }; download(pack); show(); } catch (e) { $("#pr").innerHTML = ""; toast(e.message, true); } };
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

