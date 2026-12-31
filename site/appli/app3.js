
/* ---------- Maison (Home Assistant) ---------- */
const haCall = id => `action: rest_command.compagnon\ndata:\n  evenement: ${id}`;
let homePack = null;
// Menu Maison en diapos : l'appartement entier puis une image par pièce ; un appui ouvre les entités de la pièce.
let slideAt = 0, slideOpen = false, haRead = null;
const pieceUrl = k => `/piece/${D.id}/${k}.png?${aid}`;
const hasPiece = k => !S.model.phone && (S.pieces || []).includes(k);
const pieceBox = (k, label) => `<div style="width:104px;text-align:center"><div class="drop" data-piece="${k}" title="Choisir une image" style="padding:4px;height:88px;display:flex;align-items:center;justify-content:center;background:#181820">${hasPiece(k) ? `<img src="${pieceUrl(k)}" style="max-width:92px;max-height:80px">` : "＋"}</div><small class="hint">${label}</small>${hasPiece(k) ? `<button class="b sec s" data-rpic="${k}">✕ image</button>` : ""}</div>`;
function slideHtml() {
  const rs = D.home.rooms, n = rs.length + 1;
  if (slideAt >= n) { slideAt = 0; slideOpen = false; }
  const r = slideAt ? rs[slideAt - 1] : null, key = r ? r.key : "ensemble", name = r ? r.name : "Maison";
  const pill = (t, y) => `<div style="position:absolute;left:50%;top:${y}px;transform:translate(-50%,-50%);border:1px solid ${D.accent};border-radius:20px;padding:3px 12px;background:#000;white-space:nowrap">${esc(t)}</div>`;
  if (slideOpen) {
    const list = r ? r.entities : D.home.entities;
    return `<div style="display:flex;flex-wrap:wrap;justify-content:center;align-content:center;gap:6px;height:100%;padding:40px;box-sizing:border-box">${list.filter(e => e.id).slice(0, 8).map(e => `<div style="width:62px;text-align:center"><div style="width:42px;height:42px;margin:0 auto;border-radius:50%;background:#1e1e28;border:2px solid ${D.accent}"></div>${esc(e.name || e.id)}</div>`).join("") || "Aucune entité"}</div>${pill("Retour", 280)}`;
  }
  return `${hasPiece(key) ? `<img src="${pieceUrl(key)}" style="position:absolute;inset:5px;width:290px;height:290px;object-fit:contain">` : `<div style="position:absolute;top:142px;width:100%;text-align:center">${esc(name)}</div>`}${pill(name, 34)}
    <div style="position:absolute;top:250px;width:100%;text-align:center">${Array.from({ length: n }, (_, i) => `<span style="display:inline-block;width:8px;height:8px;margin:0 2px;border-radius:50%;background:${i === slideAt ? D.accent : "#444"}"></span>`).join("")}</div>${pill("Fermer", 280)}`;
}
function roomsCard() {
  const h = D.home; h.rooms ||= [];
  const rooms = h.rooms.map((r, i) => `<div class="card"><div class="row" style="align-items:flex-start">${pieceBox(r.key, "son image")}<div class="grow">
      <div class="row"><input class="grow" data-p="home.rooms.${i}.name" value="${esc(r.name)}" maxlength="14" placeholder="Nom de la pièce"><button class="b sec s" data-rmove="${i}:-1">◀</button><button class="b sec s" data-rmove="${i}:1">▶</button><button class="b sec s" data-rdel="${i}">✕ Supprimer</button></div>
      ${r.entities.map((e, k) => `<div class="row"><input data-p="home.rooms.${i}.entities.${k}.name" value="${esc(e.name)}" maxlength="12" placeholder="Nom court" style="width:130px"><input class="grow" data-p="home.rooms.${i}.entities.${k}.id" value="${esc(e.id)}" maxlength="96" placeholder="light.salon" autocapitalize="off" autocomplete="off" spellcheck="false"><button class="b sec s" data-edel="${i}:${k}">✕</button></div>`).join("")}
      <div class="row"><button class="b sec s" data-eadd="${i}" ${r.entities.length >= 16 ? "disabled" : ""}>＋ Entité</button></div></div></div></div>`).join("");
  return `<div id="rooms"><div class="card"><h2>Tes pièces, une par une</h2><p class="hint">Sur la carte, le menu « Maison » montre d'abord toute la maison, puis une pièce à la fois : <b>glisse</b> pour changer, <b>touche l'image</b> pour voir ses entités. 8 pièces et 16 entités par pièce au plus. Sans pièce, le menu reste une liste de bulles.</p>
      <div class="row" style="justify-content:center"><div id="slide" style="position:relative;width:300px;height:300px;border-radius:50%;overflow:hidden;background:#000;color:#fff;font:bold 11px sans-serif;cursor:pointer;flex:none">${slideHtml()}</div>${S.model.phone ? "" : pieceBox("ensemble", "toute la maison")}</div>
      ${S.model.phone ? `<p class="hint">Les images des pièces et l'import se font depuis le Studio sur ordinateur.</p>` : `<h3>Importer depuis Home Assistant</h3><p class="hint">Reprend tes zones, leurs entités et les images de ton tableau de bord. Rien n'est modifié dans Home Assistant. Le jeton (Profil → Sécurité → Jetons de longue durée) sert uniquement à cette lecture et n'est pas enregistré.</p>
      <div class="row"><input class="grow" id="ha-url" value="${esc(h.url || "http://homeassistant.local:8123")}" placeholder="http://homeassistant.local:8123"><input class="grow" id="ha-token" type="password" placeholder="Jeton d'accès" autocomplete="off"><button class="b" id="ha-go">Lire ma maison</button></div><div id="ha-pick"></div>`}
      <div class="row"><button class="b sec" id="radd" ${h.rooms.length >= 8 ? "disabled" : ""}>＋ Pièce</button></div></div>${rooms}</div>`;
}
const roomKey = used => { let i = 0; while (used.includes("p" + i)) i++; return "p" + i; };
function haSelect(i) {                                      // tableau de bord choisi : sa page avec le plus d'images de pièces
  haRead.pick = i; haRead.view = HaImport.bestView(haRead.data.dashboards[i]?.config);
  try { localStorage.setItem("studio-ha-board", haRead.data.dashboards[i]?.url_path || ""); } catch (e) { }
}
function haChoice(redo) {
  const pick = $("#ha-pick"), list = haRead.data.dashboards, i = haRead.pick, board = list[i];
  const views = board?.config.views || [], v = haRead.view, config = board && { views: views.length ? [views[v]] : [] };
  const found = board ? HaImport.rooms(haRead.data, config) : { overview: "", rooms: [] };
  pick.innerHTML = `<div class="row"><label>Ton tableau de bord <select id="ha-dash">${opts([["-1", "— à choisir —"], ...list.map((d, k) => [String(k), d.title])], String(i))}</select></label>
      ${views.length > 1 ? `<label>Page <select id="ha-view">${opts(views.map((x, k) => [String(k), x.title || x.path || String(k + 1)]), String(v))}</select></label>` : ""}</div>
    ${!board ? "" : (HaImport.tilesOf(config).tiles.length ? "" : `<p class="hint">Cette page n'a pas d'image par pièce : les pièces viennent de tes zones.</p>`) +
      (found.rooms.map((r, k) => `<div class="row"><label><input type="checkbox" data-take="${k}" checked> <b>${esc(r.name)}</b></label><span class="hint">${r.entities.length} entité(s)${r.path ? " · avec image" : ""}</span></div>`).join("") || `<p class="hint">Aucune pièce trouvée : range tes entités dans des zones, ou ajoute les pièces à la main.</p>`) +
      `<div class="row"><button class="b" id="ha-add" ${found.rooms.length ? "" : "disabled"}>Remplacer mes pièces par celles-ci</button></div>`}`;
  $("#ha-dash").onchange = e => { e.stopPropagation(); haSelect(+e.target.value); haChoice(redo); };
  if ($("#ha-view")) $("#ha-view").onchange = e => { e.stopPropagation(); haRead.view = +e.target.value; haChoice(redo); };
  if (!board) return;
  $("#ha-add").onclick = async () => {
    const take = found.rooms.filter((r, k) => $(`[data-take="${k}"]`).checked), url = haRead.url, id = D.id;
    D.home.url = url; D.home.enabled = true;
    D.home.rooms = take.map((r, k) => ({ key: "p" + k, name: r.name, entities: r.entities }));
    setDirty();
    if (!await save()) return;
    let missed = 0;
    for (const [key, path] of [["ensemble", found.overview], ...take.map((r, k) => ["p" + k, r.path])]) {
      try { await api(path ? "/api/room/fetch" : "/api/room/image", path ? { id, key, url, path } : { id, key, data: null }); } catch (e) { missed++; }
    }
    haRead = null; slideAt = 0; slideOpen = false; aid++; await load(true);
    toast(missed ? `Pièces importées, ${missed} image(s) à ajouter à la main` : "Pièces et images importées", !!missed);
  };
}
function bindRooms(redo) {
  const rs = D.home.rooms;
  $("#slide").onclick = e => {
    const x = (e.clientX - e.currentTarget.getBoundingClientRect().left) / 300;
    if (slideOpen) slideOpen = false; else if (x < 0.2) slideAt = (slideAt + rs.length) % (rs.length + 1); else if (x > 0.8) slideAt = (slideAt + 1) % (rs.length + 1); else slideOpen = true;
    $("#slide").innerHTML = slideHtml();
  };
  $("#radd").onclick = () => { rs.push({ key: roomKey(rs.map(r => r.key)), name: "Pièce", entities: [] }); redo(); };
  $$("[data-rdel]").forEach(b => b.onclick = () => { if (!confirm("Supprimer cette pièce ?")) return; rs.splice(+b.dataset.rdel, 1); redo(); });
  $$("[data-rmove]").forEach(b => b.onclick = () => { const [i, d] = b.dataset.rmove.split(":").map(Number); if (rs[i + d]) { [rs[i], rs[i + d]] = [rs[i + d], rs[i]]; redo(); } });
  $$("[data-eadd]").forEach(b => b.onclick = () => { rs[+b.dataset.eadd].entities.push({ id: "", name: "" }); redo(); });
  $$("[data-edel]").forEach(b => b.onclick = () => { const [i, k] = b.dataset.edel.split(":").map(Number); rs[i].entities.splice(k, 1); redo(); });
  if (S.model.phone) return;
  const image = async body => { if (dirty && !await save()) return; aid++; await act(() => api("/api/room/image", body), "Image mise à jour"); };
  $$("[data-piece]").forEach(el => picker(el, "image/*", false, async ([f]) => image({ id: D.id, key: el.dataset.piece, data: await readFile(f) })));
  $$("[data-rpic]").forEach(b => b.onclick = () => image({ id: D.id, key: b.dataset.rpic, data: null }));
  $("#ha-go").onclick = async () => {
    const url = $("#ha-url").value.trim().replace(/\/+$/, ""), token = $("#ha-token").value.trim();
    if (!/^http:\/\/[A-Za-z0-9.\-]+(:\d{1,5})?$/.test(url) || !token) return toast("Indique l'adresse (http://…:8123) et le jeton", true);
    $("#ha-pick").innerHTML = `<p class="hint">Lecture…</p>`;
    try { const data = await HaImport.read(url, token); haRead = { url, data, pick: -1, view: 0 };
      let last = null; try { last = localStorage.getItem("studio-ha-board"); } catch (e) { }
      const k = data.dashboards.findIndex(d => d.url_path && d.url_path === last);
      if (k >= 0 || data.dashboards.length === 1) haSelect(Math.max(k, 0));
      haChoice(redo); }
    catch (e) { $("#ha-pick").innerHTML = ""; toast(e.message, true); }
  };
  if (haRead) haChoice(redo);
}
function vMaison() {
  const h = D.home, sel = (p, list, cur) => `<select data-p="${p}">${opts(list, cur)}</select>`;
  const on = [["menu", "Bouton du panneau Maison"], ...S.model.events.map(e => [e[0], e[1]])];
  const reactions = h.reactions.map((r, i) => `<div class="card"><div class="row"><input class="grow" data-p="home.reactions.${i}.label" value="${esc(r.label)}" maxlength="30" placeholder="Nom"><code>${esc(r.id)}</code><button class="b sec s" data-rm="reactions.${i}">✕ Supprimer</button></div>
      <div class="row"><input class="grow" data-p="home.reactions.${i}.text" value="${esc(r.text)}" maxlength="90" placeholder="Phrase affichée"></div>
      <div class="row"><label>Expression ${sel(`home.reactions.${i}.expression`, Object.keys(D.expressions).map(n => [n, L(n)]), r.expression)}</label><label>Son ${sel(`home.reactions.${i}.sound`, S.model.sounds, r.sound)}</label><label>Mouvement ${sel(`home.reactions.${i}.move`, S.model.moves, r.move)}</label></div>
      <div class="row"><button class="b sec s" data-try="${i}">▶ Essayer</button><button class="b sec s" data-copy="${i}">Copier pour Home Assistant</button></div></div>`).join("");
  const actions = h.actions.map((a, i) => `<div class="row"><input data-p="home.actions.${i}.label" value="${esc(a.label)}" maxlength="24" placeholder="Nom (ex. Lumière bureau)">${sel(`home.actions.${i}.on`, on, a.on)}<input class="grow" data-p="home.actions.${i}.webhook" value="${esc(a.webhook)}" maxlength="64" placeholder="identifiant du webhook"><button class="b sec s" data-rm="actions.${i}">✕</button></div>`).join("");
  const send = S.model.phone
    ? `<p class="hint">Carte : appui long → Réglages → Recevoir (Wi-Fi). Connecte le téléphone et envoie ce petit fichier sur sa page : les images ne sont pas renvoyées.</p><button class="b" id="hp">Créer le fichier des réglages</button> <a href="http://192.168.4.1/" target="_blank" rel="noopener">Ouvrir la page de la carte</a><div id="hr"></div>`
    : `<p class="hint">Ces réglages partent avec le compagnon (onglet Carte, en USB).</p>`;
  h.entities = h.entities || [];
  const entities = h.entities.map((e, i) => `<div class="row"><input data-p="home.entities.${i}.name" value="${esc(e.name)}" maxlength="12" placeholder="Nom court" style="width:130px"><input class="grow" data-p="home.entities.${i}.id" value="${esc(e.id)}" maxlength="96" placeholder="light.salon" autocapitalize="off" autocomplete="off" spellcheck="false"><button class="b sec s" data-rm="entities.${i}">✕</button></div>`).join("");
  $("#main").innerHTML = `<div class="card"><h2>Home Assistant</h2><label><input type="checkbox" id="hon" ${h.enabled ? "checked" : ""}> Activé pour « ${esc(D.name)} »</label><p class="hint">Désactivé, la carte refuse les messages de la maison et n'envoie rien. Les réglages ci-dessous sont gardés.</p></div>
    ${roomsCard()}
    <div class="card"><h2>Panneau « Maison » : tes entités</h2><p class="hint">Chaque entité devient une bulle dans le menu de la carte : <b>lumières, prises, ventilateurs, volets, scènes, scripts et lecteurs</b> se commandent au toucher ; les <b>capteurs</b> affichent leur valeur. Les identifiants sont dans Home Assistant : Outils de développement → États. 14 au plus. Serrures et alarmes restent en lecture seule.</p>
      ${entities}<div class="row"><button class="b sec" id="adde" ${h.entities.length >= 14 ? "disabled" : ""}>＋ Entité</button></div></div>
    <div class="card"><h2>Progression (impression 3D…)</h2><p class="hint">Un capteur qui va de 0 à 100 % : un anneau se remplit autour de l'écran, et le compagnon fête la fin. <b>Une tape sur lui</b> pendant l'impression : il donne le pourcentage, à voix haute si une voix est réglée sur la page de la carte (rubrique « Voix du compagnon »).</p>
      <div class="row"><label>Nom <input data-p="home.progress_name" value="${esc(h.progress_name || "")}" maxlength="12" placeholder="Impression" style="width:130px"></label><input class="grow" data-p="home.progress" value="${esc(h.progress || "")}" maxlength="96" placeholder="sensor.imprimante_progression" autocapitalize="off" autocomplete="off" spellcheck="false"></div>
      <p class="hint">Conseillé : le capteur d'<b>état</b> de l'imprimante. Sans lui, une impression annulée laisse l'anneau affiché. Avec lui, l'anneau disparaît, le compagnon signale l'arrêt, et il n'annonce « terminé » que quand l'imprimante le dit.</p>
      <div class="row"><label class="grow">État <input data-p="home.progress_state" value="${esc(h.progress_state || "")}" maxlength="96" placeholder="sensor.imprimante_etat" autocapitalize="off" autocomplete="off" spellcheck="false" style="width:100%"></label></div>
      <p class="hint">Facultatif : le capteur du <b>temps restant</b> (en minutes, heures ou « 1:20:00 »). Deux tapes donnent alors « 47 %, encore 1 h 20 ».</p>
      <div class="row"><label class="grow">Temps restant <input data-p="home.progress_time" value="${esc(h.progress_time || "")}" maxlength="96" placeholder="sensor.imprimante_temps_restant" autocapitalize="off" autocomplete="off" spellcheck="false" style="width:100%"></label></div></div>
    <div class="card"><h2>Point du matin</h2><p class="hint">À ta première tape entre 5 h et midi, il donne la météo (Wi-Fi), la température d'une pièce et l'impression en cours. La pièce est facultative.</p>
      <div class="row"><label>Nom <input data-p="home.room_name" value="${esc(h.room_name || "")}" maxlength="12" placeholder="Salon" style="width:130px"></label><input class="grow" data-p="home.room" value="${esc(h.room || "")}" maxlength="96" placeholder="sensor.salon_temperature" autocapitalize="off" autocomplete="off" spellcheck="false"></div></div>
    <div class="card"><h2>Liste de courses et agenda</h2><p class="hint">« Ajoute du lait à la liste » remplit une liste de tâches de Home Assistant (todo.…). L'agenda (calendar.…) lui permet d'annoncer le prochain rendez-vous, et de prévenir un quart d'heure avant.</p>
      <div class="row"><label class="grow">Liste <input data-p="home.todo" value="${esc(h.todo || "")}" maxlength="96" placeholder="todo.courses" autocapitalize="off" autocomplete="off" spellcheck="false" style="width:100%"></label></div>
      <div class="row"><label class="grow">Agenda <input data-p="home.calendar" value="${esc(h.calendar || "")}" maxlength="96" placeholder="calendar.famille" autocapitalize="off" autocomplete="off" spellcheck="false" style="width:100%"></label></div></div>
      <div class="card"><h2>Vivre avec la maison</h2><div class="row"><label class="grow">Lumière du soir <input data-p="home.night" value="${esc(h.night || "")}" maxlength="96" placeholder="light.salon" autocapitalize="off" autocomplete="off" spellcheck="false" style="width:100%"></label></div>
      <div class="row"><label class="grow">Ma présence <input data-p="home.person" value="${esc(h.person || "")}" maxlength="96" placeholder="person.moi" autocapitalize="off" autocomplete="off" spellcheck="false" style="width:100%"></label></div>
      <p class="hint">Quand la lumière s'éteint le soir, il bâille. La présence sert à t'accueillir à ton retour. L'adresse de la maison, elle, s'enregistre sur la carte (Réglages → Lieux → Chez moi) et n'en sort pas.</p></div>
    <div class="card"><h2>Surveillances</h2><p class="hint">Il vient te prévenir quand une entité reste dans un état : lave-linge terminé, garage ouvert depuis 10 min, pièce trop chaude… L'état s'écrit comme dans Home Assistant (on, off, open…).</p>
      ${(h.watch || []).map((w, i) => `<div class="row"><input class="grow" data-p="home.watch.${i}.id" value="${esc(w.id)}" maxlength="96" placeholder="cover.garage" autocapitalize="off" autocomplete="off" spellcheck="false">${sel(`home.watch.${i}.op`, [["=", "vaut"], [">", "dépasse"], ["<", "passe sous"]], w.op)}<input data-p="home.watch.${i}.value" value="${esc(w.value)}" maxlength="24" placeholder="open" style="width:90px"></div>
        <div class="row"><label>depuis (min) <input type="number" min="0" max="720" data-p="home.watch.${i}.minutes" value="${w.minutes}" style="width:74px"></label><input class="grow" data-p="home.watch.${i}.text" value="${esc(w.text)}" maxlength="90" placeholder="Le garage est resté ouvert !"><button class="b sec s" data-rm="watch.${i}">✕</button></div>`).join("")}
      <div class="row"><button class="b sec" id="addw" ${(h.watch || []).length >= 8 ? "disabled" : ""}>＋ Surveillance</button></div></div>
    <div class="card"><h2>Jeton d'accès (à saisir sur la carte)</h2><p class="hint">Pour lire et commander tes entités, la carte a besoin d'un <b>jeton d'accès longue durée</b> (Home Assistant : ton profil → Sécurité). Colle-le sur la page Wi-Fi de la carte (menu → Réglages → Recevoir). Il n'est jamais enregistré dans le Studio. Il donne les droits du compte : crée de préférence un utilisateur sans droits d'administrateur pour la carte.</p></div>
    <div class="card"><h2>La maison parle au compagnon</h2><p class="hint">Une réaction par chose à annoncer : lave-linge, sonnette, poubelles… Home Assistant l'appelle par son identifiant.</p>
      <div class="row"><input id="nr" class="grow" maxlength="30" placeholder="Nouvelle réaction (ex. Lave-linge)"><button class="b sec" id="addr">＋ Ajouter</button></div></div>${reactions}
    <div class="card"><h2>Le compagnon commande la maison</h2><p class="hint">Un geste, ou un bouton du panneau « Maison » (7 au plus), appelle un webhook : crée dans Home Assistant une automatisation « Webhook » avec le même identifiant.</p>
      <div class="row"><label class="grow">Adresse de Home Assistant <input data-p="home.url" value="${esc(h.url)}" placeholder="http://192.168.1.10:8123" style="width:100%"></label></div>${actions}<div class="row"><button class="b sec" id="adda" ${h.actions.length >= 8 ? "disabled" : ""}>＋ Action</button></div></div>
    <div class="card"><h2>Envoyer sur la carte</h2>${send}</div>`;
  bindFields();
  const redo = () => { const y = scrollY; setDirty(); vMaison(); scrollTo(0, y); };
  $("#hon").onchange = e => { h.enabled = e.target.checked; setDirty(); };
  bindRooms(redo);
  $("#addr").onclick = () => {
    const label = $("#nr").value.trim(), id = slug(label).slice(0, 31);
    if (!id || h.reactions.length >= 20 || h.reactions.some(r => r.id === id) || S.model.events.some(e => e[0] === id)) return toast("Nom vide, déjà pris, ou 20 réactions atteintes", true);
    h.reactions.push({ id, label, expression: D.expressions.alertes ? "alertes" : "neutre", sound: "chirp", move: "saute", text: label + " !" }); redo();
  };
  $("#addw").onclick = () => { (h.watch ||= []).push({ id: "", op: "=", value: "", minutes: 0, text: "" }); redo(); };
  $("#adde").onclick = () => { h.entities.push({ id: "", name: "" }); redo(); };
  $("#adda").onclick = () => { h.actions.push({ on: "menu", label: "", webhook: "" }); redo(); };
  $("#main").onclick = e => { const t = e.target.dataset;
    if (t.rm) { const [k, i] = t.rm.split("."); h[k].splice(+i, 1); redo(); }
    else if (t.copy !== undefined) navigator.clipboard.writeText(haCall(h.reactions[+t.copy].id)).then(() => toast("Copié : à coller dans une automatisation"), () => toast(haCall(h.reactions[+t.copy].id)));
    else if (t.try !== undefined) { const r = h.reactions[+t.try]; tab = "essai"; render(); show(r.expression, r.text, r.move); if ($("#snd")?.checked) beep(r.sound); } };
  if (S.model.phone) $("#hp").onclick = async () => { if (!await save()) return; try { homePack = await api("/api/pack", { id: D.id, settings: true }); download(homePack); $("#hr").innerHTML = `<div class="msg ok">${esc(homePack.name)} est dans Téléchargements.</div>`; } catch (e) { toast(e.message, true); } };
}

/* ---------- Menu et soins ---------- */
const FX_LABEL = { faim: "Faim", soif: "Soif", bonheur: "Bonheur", humeur: "Humeur", alcool: "Alcool", herbe: "Herbe" };
const slot = (name, label) => `<div class="tile" style="width:104px;text-align:center"><div class="drop" data-img="${name}" title="Choisir un PNG" style="padding:4px;height:88px;display:flex;align-items:center;justify-content:center;background:#181820">${iconUrl(name) ? `<img src="${iconUrl(name)}" style="max-width:76px;max-height:76px">` : "＋"}</div><small class="hint">${label}</small>${own(name) ? `<button class="b sec s" data-reset="${name}">d'origine</button>` : ""}</div>`;
let picked = 0;                                             // bulle choisie dans « Organisation du menu »
function menuCard() {
  const m = D.menu, spots = bubbleLayout(m.length), x = m[picked] || m[0];
  return `<div class="card"><h2>Organisation du menu</h2><p class="hint">Clique une bulle pour la choisir, puis une autre pour <b>échanger leurs places</b>. Change son nom et son logo à droite. « Parler » n'apparaît que si la conversation est activée, « Fumer » que s'il y a quelque chose à fumer.</p>
    <div class="row" style="align-items:center;flex-wrap:wrap;justify-content:center"><div id="round" style="position:relative;width:300px;height:300px;border-radius:50%;background:#000;flex:none">
    ${m.map((b, i) => `<div data-bubble="${i}" style="position:absolute;left:${spots[i][0] * 300 / 466 - 36}px;top:${spots[i][1] * 300 / 466 - 30}px;width:72px;text-align:center;cursor:pointer;color:#fff;font:bold 11px sans-serif">
      <div style="width:52px;height:52px;margin:0 auto;border-radius:50%;background:#1e1e28;border:${i === picked ? "4px solid #fff" : "2px solid " + D.accent};box-sizing:border-box;display:flex;align-items:center;justify-content:center;pointer-events:none"><img src="${iconUrl(menuIcon(b.id))}" style="max-width:34px;max-height:34px"></div><span style="pointer-events:none">${esc(b.name)}</span></div>`).join("")}</div>
    <div>${slot(menuIcon(x.id), "son logo")}<div class="row"><label>Nom <input data-p="menu.${m.indexOf(x)}.name" value="${esc(x.name)}" maxlength="12" style="width:130px"></label></div></div></div></div>`;
}
function vSoins() {
  const items = D.care.items;
  const row = (x, i) => `<div class="card"><div class="row" style="align-items:flex-start">${slot("i_" + x.id, "son image")}<div class="grow">
    <div class="row"><input class="grow" data-p="care.items.${i}.name" value="${esc(x.name)}" maxlength="18" placeholder="Nom dans le menu"><button class="b sec s" data-move="${i}:-1" title="Avancer">◀</button><button class="b sec s" data-move="${i}:1" title="Reculer">▶</button><button class="b sec s" data-rm="${i}">✕ Supprimer</button></div>
    ${x.cat === "jeu" ? `<div class="row"><label>Jeu <select data-p="care.items.${i}.game">${opts(S.model.games, x.game)}</select></label></div>`
      : `<div class="row"><input class="grow" data-p="care.items.${i}.text" value="${esc(x.text)}" maxlength="90" placeholder="Ce qu'il dit"></div>
         <div class="row"><label>Sur lui : animation <select data-p="care.items.${i}.expression">${opts(Object.keys(D.expressions).map(n => [n, L(n)]), x.expression)}</select></label><label>puis pendant 90 s <select data-p="care.items.${i}.boost">${opts(S.model.boosts, x.boost)}</select></label></div>
         <div class="row">Jauges : ${S.model.effects.map(k => `<label>${FX_LABEL[k]} <input type="number" min="-100" max="100" data-p="care.items.${i}.${k}" value="${x[k]}" style="width:62px"></label>`).join("")}</div>`}</div></div></div>`;
  const text = (id, key, title, hint) => `<div class="card"><h2>${title}</h2><p class="hint">${hint}</p><textarea id="${id}" rows="8">${esc(D.care[key].join("\n"))}</textarea></div>`;
  $("#main").innerHTML = `<div class="card"><h2>Menu caché</h2><p class="hint">Aucun bouton à l'écran : un appui long ouvre le menu. 15 choix au plus par liste (8 bulles par page sur l'écran), ◀ ▶ changent leur place. Essaie-le dans l'onglet « Essayer ».<br>Chaque objet a sa case image : clique dessus pour mettre ton PNG (fond transparent conseillé).<br>Faim et soif : + les augmente, − les calme. Alcool : éméché à partir de 60. Herbe : il plane dès 30 (yeux rouges, somnolent, fous rires). Les deux redescendent seuls.</p></div>
    ${menuCard()}
    ${S.model.care_cats.map(([cat, label]) => `<div class="card"><div class="row"><h2 style="margin:0;flex:1">${label}</h2><button class="b sec" data-add="${cat}" ${items.filter(x => x.cat === cat).length >= 15 || items.length >= 48 ? "disabled" : ""}>＋ Ajouter</button></div>${cat === "fumer" && !D.private ? `<p class="hint">Vide par défaut sur un compagnon partagé : présenter le cannabis sous un jour favorable est puni en France, à garder pour un usage privé.</p>` : ""}${items.map((x, i) => x.cat === cat ? row(x, i) : "").join("")}</div>`).join("")}
    <div class="card"><h2>Images du menu et des jauges</h2><div class="row" style="flex-wrap:wrap">${S.model.ui_images.map(([n, l]) => slot(n, l.replace("Menu : ", "").replace("Jauge : ", "Jauge "))).join("")}</div></div>
    ${text("dk", "drunk", "Quand il a trop bu", "Une phrase par ligne, dans le style du personnage (90 caractères au plus).")}
    ${text("hi", "high", "Quand il plane", "Ses blagues et ses idées bizarres, une par ligne.")}`;
  bindFields();
  const redo = () => { const y = scrollY; setDirty(); vSoins(); scrollTo(0, y); };
  for (const [id, key] of [["dk", "drunk"], ["hi", "high"]]) $("#" + id).oninput = e => { e.stopPropagation(); D.care[key] = e.target.value.split("\n"); setDirty(); };
  const after = async fn => { const y = scrollY; await act(fn, "Image mise à jour"); aid++; render(); scrollTo(0, y); };
  $$("[data-img]").forEach(el => picker(el, "image/*", false, async ([f]) => { const image = await readFile(f); after(() => api("/api/sprites", { id: D.id, files: [{ name: el.dataset.img, image }], trim: true, rmbg: true, max_side: 160 })); }));
  $("#main").onclick = e => { const t = e.target.dataset;
    if (t.bubble !== undefined) { const i = +t.bubble, y = scrollY;
      if (i !== picked && D.menu[picked]) { [D.menu[picked], D.menu[i]] = [D.menu[i], D.menu[picked]]; picked = -1; setDirty(); } else picked = i;
      vSoins(); scrollTo(0, y); return; }
    if (t.move) { const [i, d] = t.move.split(":").map(Number); let j = i + d; while (items[j] && items[j].cat !== items[i].cat) j += d;
      if (items[j]) { [items[i], items[j]] = [items[j], items[i]]; redo(); } return; }
    if (t.reset) after(() => api("/api/sprite/delete", { id: D.id, name: t.reset }));
    else if (t.rm !== undefined) { items.splice(+t.rm, 1); redo(); }
    else if (t.add) { let k = 1; while (items.some(x => x.id === t.add + "_" + k)) k++;
      items.push({ id: t.add + "_" + k, cat: t.add, name: "Nouveau", expression: { manger: "mange", boire: "boit", fumer: "fume" }[t.add] || "content", game: t.add === "jeu" ? "attrape" : "", boost: "", text: "", faim: t.add === "manger" ? -20 : 0, soif: t.add === "boire" ? -20 : 0, bonheur: 5, humeur: 0, alcool: 0, herbe: t.add === "fumer" ? 30 : 0 }); redo(); } };
}

/* ---------- Démarrage (identique à firmware/src/splash.h) ---------- */
const SPLASH_MS = 2800;
const SPLASH_IMG = {};
function splashImg(n) { if (!SPLASH_IMG[n]) { SPLASH_IMG[n] = new Image(); SPLASH_IMG[n].src = S.model.icons[n]; } return SPLASH_IMG[n]; }
function splashDraw(cv, ms) {
  const c = cv.getContext("2d"), side = cv.width, mid = side / 2, R = 40, GAP = 16, name = splashImg("splash_name"), copy = splashImg("splash_copy"), nw = 271, nh = 35, cw = 242;   // tailles : tools/make_splash.py
  const step = (a, b) => Math.max(0, Math.min(1, (ms - a) / (b - a)));
  const end = (side - (2 * R + GAP + nw)) / 2 + R, t = step(0, 380), pop = 1 + 2.7 * (t - 1) ** 3 + 1.7 * (t - 1) ** 2;
  const s = step(550, 1350), p = s < .5 ? 4 * s ** 3 : 1 - (-2 * s + 2) ** 3 / 2, cx = mid + (end - mid) * p;
  c.fillStyle = "#000"; c.fillRect(0, 0, side, side);
  if (p > 0) { c.save(); c.beginPath(); c.rect(Math.round(cx), 0, side, side); c.clip(); c.drawImage(name, Math.round(end + R + GAP - (1 - p) * (nw + GAP + R)), mid - Math.floor(nh / 2) + 3); c.restore(); }
  for (const [k, col] of [[1, "#ff7a1f"], [.59, "#fff"], [.47, "#262932"]]) { c.fillStyle = col; c.beginPath(); c.arc(cx, mid, Math.max(0, R * k * pop), 0, 2 * Math.PI); c.fill(); }
  c.globalAlpha = 170 / 255 * step(1350, 1800); c.drawImage(copy, Math.floor((side - cw) / 2), side - 82); c.globalAlpha = 1;
}

/* ---------- Essayer ---------- */
let sim = null, actx = null;
const SND = { bip: [["triangle", 900, 900, 0, 90]], chirp: [["triangle", 900, 1500, 0, 120], ["triangle", 1300, 1800, 130, 100]], grogne: [["sawtooth", 180, 110, 0, 320]], ronron: [["sawtooth", 70, 70, 0, 1400]],
  alarme: [["triangle", 880, 660, 0, 160], ["triangle", 880, 660, 220, 160], ["triangle", 880, 660, 440, 160]], melodie: [["triangle", 523, 523, 0, 180], ["triangle", 659, 659, 200, 180], ["triangle", 784, 784, 400, 320]],
  ton1: [["triangle", 392, 392, 0, 260]], ton2: [["triangle", 523, 523, 0, 260]], ton3: [["triangle", 659, 659, 0, 260]], ton4: [["triangle", 784, 784, 0, 260]] };
function beep(name) { try { actx ||= new AudioContext(); for (const [w, a, b, at, d] of SND[name] || []) { const o = actx.createOscillator(), g = actx.createGain(), t = actx.currentTime + at / 1000; o.type = w; o.frequency.setValueAtTime(a, t); o.frequency.linearRampToValueAtTime(b, t + d / 1000); g.gain.setValueAtTime(.08, t); g.gain.exponentialRampToValueAtTime(.001, t + d / 1000); o.connect(g).connect(actx.destination); o.start(t); o.stop(t + d / 1000); } } catch (e) {} }
function newSim() { sim = { id: D.id, g: { ...D.gauges }, gain: 0, expr: "neutre", text: "", until: 0, last: {}, n: { faim: 20, soif: 20, bonheur: 70, alcool: 0, herbe: 0, drunk: false, high: false, boost: "", boostLeft: 0, seconds: 0 }, menu: false, page: "root", part: 0, item: "", game: null, next: 0, asleep: false, hour: new Date().getHours(), sky: "", adjust: "bright", lit: {}, progress: 0, job: "printing", left: 80, timer: { minutes: 10, running: false, ringing: false, end: 0, rang: 0, ring: 0, turned: 0 }, level: 1, flipped: false, morning: false, day: 0, memo: { seen: 0, mealDay: -1, playDay: -1, meal: "", game: "" }, finger: { x: 233, at: -1e9, held: false }, focus: { running: false, rest: false, round: 1, end: 0 }, napUntil: 0, sulking: false, danceUntil: 0, slide: { x: 0, until: 0 }, slidePx: 0, nag: false, nagAt: 0, car: { known: false, far: 0 }, home: { known: false, far: 0 }, notes: [], log: { meals: 0, drinks: 0, games: 0, strokes: 0, focus: 0, naps: 0 }, told: -1, season: 0, party: 0, tilt: { x: 0, y: 0 }, alarm: 0, lamp: 0, riddle: null, walked: 0, mode: "", modeAt: 0, counter: 0, rec: null, voice: false, seek: null, find: 0, findRing: 0 }; }
const pct = v => Math.max(0, Math.min(100, v)), DRUNK = ["ivre", "spirales", "ivre", "mi_clos"];
const drunkExpr = ms => DRUNK[Math.floor(ms / 4000) % 4];
function needsTick(sec) {
  const n = sim.n;
  for (let i = 0; i < sec; i++) { const s = ++n.seconds;
    if (s % 240 === 0) n.faim = pct(n.faim + 1); if (s % 180 === 0) n.soif = pct(n.soif + 1); if (s % 600 === 0) n.bonheur = pct(n.bonheur - 1);
    if (s % 300 === 0 && (n.faim >= 80 || n.soif >= 80)) { sim.g.humeur = pct(sim.g.humeur - 2); n.bonheur = pct(n.bonheur - 2); }
    if (s % 20 === 0) n.alcool = pct(n.alcool - 1); if (s % 15 === 0) n.herbe = pct(n.herbe - 1);
    if (n.boostLeft > 0 && --n.boostLeft === 0) n.boost = ""; }
  if (n.alcool < 30) n.drunk = false; if (n.herbe < 10) n.high = false;
}
const HIGH = ["plane", "rire", "plane", "mi_clos", "rire"], BOOST_EXPR = { rire: "rire", dodo: "mi_clos", energie: "content", calin: "fermes_souriants", etourdi: "spirales" };
const highExpr = ms => HIGH[Math.floor(ms / 3500) % 5];
function restExpr(ms) { const n = sim.n; if (n.high && n.herbe >= n.alcool) return highExpr(ms); if (n.drunk) return drunkExpr(ms); if (n.high) return highExpr(ms); return BOOST_EXPR[n.boost] || ""; }
const oneOf = (l, d) => { l = l.filter(x => x.trim()); return l.length ? l[Math.floor(Math.random() * l.length)] : d; };
const stateLine = () => { const n = sim.n; return n.high && n.herbe >= n.alcool ? oneOf(D.care.high, "Hé hé...") : n.drunk ? oneOf(D.care.drunk, "Hips !") : oneOf(D.care.high, "Hé hé..."); };
function give(x) {
  sim.menu = false; sim.sulking = false; sim.napUntil = 0;
  const counted = { manger: "meals", boire: "drinks", jeu: "games" }[x.cat]; if (counted) sim.log[counted]++;
  if (x.cat === "jeu") { memoryNote(x); if (x.game === "perroquet") return startRecord("parrot"); if (x.game === "chaudfroid") return announce(toggleSeek(), "content", "immobile", "chirp", 6000); return gameStart(x.game, performance.now()); }
  const n = sim.n, was = n.drunk || n.high;
  if (x.cat === "manger" && n.faim < 8 && !n.high) return show("neutre", "Non merci, je n'ai plus faim.");
  if (x.cat === "boire" && x.alcool <= 0 && n.soif < 8) return show("neutre", "Non merci, je n'ai pas soif.");
  for (const k of ["faim", "soif", "bonheur", "alcool", "herbe"]) n[k] = pct(n[k] + x[k]);
  sim.g.humeur = pct(sim.g.humeur + x.humeur); if (n.alcool >= 60) n.drunk = true; if (n.herbe >= 30) n.high = true;
  if (x.boost) { n.boost = x.boost; n.boostLeft = 90; }
  memoryNote(x);
  const fresh = (n.drunk || n.high) && !was;
  show(x.expression, fresh ? stateLine() : x.text); sim.item = x.id; sim.until = performance.now() + 5000; sim.next = performance.now() + 9000;
  if ($("#snd")?.checked) beep(fresh ? "melodie" : "ronron"); gauges();
}
const SPOTS = [[-110, -40], [110, -40], [-70, 90], [70, 90], [0, -110], [0, 30]];
function catchSpot(g, ms) { let i = Math.floor(Math.random() * 6); if (SPOTS[i][0] === g.x && SPOTS[i][1] === g.y) i = (i + 1) % 6; [g.x, g.y] = SPOTS[i]; g.until = ms + 2500; }
function gameStart(kind, ms) {
  const g = sim.game = { kind, round: 0, score: 0, x: 0, y: 0, look: 0, until: 0, text: "", over: false };
  sim.until = 0; if ($("#snd")?.checked) beep("chirp");
  if (kind === "boule") { g.text = "Pose ta question, puis secoue-moi."; g.until = ms + 20000; }
  else if (kind === "simon") { g.text = "Regarde bien..."; g.showing = true; g.seq = [rnd(4)]; g.flash = 0; g.until = ms + 1200; }
  else if (kind === "labyrinthe") { g.text = "Penche-moi jusqu'à l'étoile"; g.until = ms + 60000; g.bx = MAZE[0].sx; g.by = MAZE[0].sy; } else if (kind === "attrape") { g.text = "Attrape-moi !"; catchSpot(g, ms); } else if (kind === "devine") { g.text = "Gauche ou droite ?"; g.until = ms + 10000; } else if (kind === "chifumi") { g.text = "Choisis, ou secoue-moi !"; g.until = ms + 20000; } else if (kind === "de" || kind === "piece") { g.text = kind === "de" ? "Secoue-moi : le dé !" : "Secoue-moi : pile ou face !"; g.until = ms + 20000; } else { g.text = "Tape pour me faire danser"; g.until = ms + 20000; }
}
const RPS_NAMES = ["Pierre", "Feuille", "Ciseaux"], rnd = n => Math.floor(Math.random() * n);
function rpsPlay(g, mine, ms) {
  const his = rnd(3); g.look = his + 1; g.until = ms + 2500; g.text = `Moi : ${RPS_NAMES[his]} !`;
  if (mine < 0) return;
  if (mine === his) g.text += " Égalité.";
  else if ((mine - his + 3) % 3 === 1) { g.score++; g.text += [" Ça ne compte pas !", " Tu triches !", " Revanche !"][rnd(3)]; }
  else g.text += [" Trop facile !", " Je lis en toi.", " Gagné !"][rnd(3)];
}
function gameShake(ms) {
  const g = sim.game; if (!g || g.over) return;
  if (g.kind === "chifumi") { if (!g.look) rpsPlay(g, -1, ms); }
  else if (g.kind === "de") { g.over = true; g.text = `Le dé : ${1 + rnd(6)} !`; }
  else if (g.kind === "piece") { g.over = true; g.text = rnd(2) ? "Face !" : "Pile !"; }
  else if (g.kind === "boule") { g.over = true; g.text = BALL[rnd(BALL.length)]; }
}
const BALL = ["Oui !", "Non.", "Sans aucun doute.", "Redemande plus tard.", "Même pas en rêve.", "Mes capteurs disent oui.", "Hmm... non.", "Fonce !"];
const PADS = [["#145a28", "#3cf06e"], ["#641414", "#ff463c"], ["#645500", "#ffdc28"], ["#0f2864", "#3c82ff"]];
const tone = k => { if ($("#snd")?.checked) beep("ton" + k); };
function simonTap(g, px, py, ms) {                              // même règle que sur la carte
  if (g.showing) return;
  const pad = (px > 233 ? 1 : 0) + (py > 233 ? 2 : 0);
  g.look = pad + 1; g.flash = ms + 250; g.until = ms + 8000; tone(pad + 1);
  if (g.seq[g.round] !== pad) { g.over = true; g.text = `Raté ! Suite de ${g.score}.`; return; }
  if (++g.round < g.seq.length) return;
  g.score = g.round;
  if (g.score >= 12) { g.over = true; g.text = "12 sur 12 ! Tu es une machine."; return; }
  g.seq.push(rnd(4)); g.showing = true; g.round = 0; g.text = "Bien !"; g.until = ms + 900;
}
function simonUpdate(g, ms) {
  if (g.showing) {
    if (ms < g.until) return;
    if (g.look) { g.look = 0; g.until = ms + 220; }
    else if (g.round < g.seq.length) { g.text = "Regarde bien..."; g.look = g.seq[g.round++] + 1; tone(g.look); g.until = ms + 500; }
    else { g.showing = false; g.round = 0; g.text = "À toi !"; g.until = ms + 8000; }
    return;
  }
  if (g.look && ms >= g.flash) g.look = 0;
  if (ms >= g.until) { g.over = true; g.text = `Trop tard ! Suite de ${g.score}.`; }
}
function gameEnd(g) { g.over = true; g.x = g.y = g.look = 0; g.text = g.kind === "danse" ? "Quelle danse !" : "Fini : " + g.score + (g.kind === "labyrinthe" ? " sur 3 !" : " sur 5 !"); }
function gameTap(px, py, ms) {
  const g = sim.game; if (!g || g.over) return;
  if (g.kind === "chifumi") { if (!g.look) [0, 1, 2].some(i => (px - 137 - i * 96) ** 2 + (py - 356) ** 2 <= 2304 && (rpsPlay(g, i, ms), true)); }
  else if (g.kind === "de" || g.kind === "piece" || g.kind === "boule") gameShake(ms);
  else if (g.kind === "simon") simonTap(g, px, py, ms);
  else if (g.kind === "attrape") { if ((px - 233 - g.x) ** 2 + (py - 233 - g.y) ** 2 > 6400) return; g.score++; g.text = "Aïe, trouvé !"; if (++g.round >= 5) gameEnd(g); else catchSpot(g, ms); }
  else if (g.kind === "devine" && !g.look) { g.look = Math.random() < .5 ? -1 : 1; const won = (px < 233 ? -1 : 1) === g.look; if (won) g.score++; g.text = won ? "Gagné !" : "Raté !"; g.until = ms + 1400; }
  else if (g.kind === "danse") { show("content", "", ["saute", "tourne", "salut", "secoue"][Math.floor(Math.random() * 4)]); sim.until = ms + 1600; g.score++; g.text = ""; if ($("#snd")?.checked) beep("bip"); }
}
function gameUpdate(ms) {
  const g = sim.game; if (!g) return;
  if (!g.over && g.kind === "simon") simonUpdate(g, ms);
  else if (!g.over && ms >= g.until) {
    if (g.kind === "attrape") { g.text = "Raté !"; if (++g.round >= 5) gameEnd(g); else catchSpot(g, ms); }
    else if (g.kind === "devine" && g.look) { g.look = 0; g.text = "Gauche ou droite ?"; g.until = ms + 10000; if (++g.round >= 5) gameEnd(g); }
    else if (g.kind === "chifumi" && g.look) { g.look = 0; g.text = "Choisis, ou secoue-moi !"; g.until = ms + 20000; if (++g.round >= 5) gameEnd(g); }
    else if (g.kind === "de" || g.kind === "piece" || g.kind === "boule") { g.over = true; g.text = "Une autre fois."; }
    else gameEnd(g);
  }
  if (g.over) { if (!["de", "piece", "boule"].includes(g.kind)) { const p = g.kind === "danse" ? Math.min(g.score, 15) : g.score * 4, n = sim.n; n.bonheur = pct(n.bonheur + p); sim.g.humeur = pct(sim.g.humeur + Math.floor(p / 2)); n.faim = pct(n.faim + 3); n.soif = pct(n.soif + 5); }
    sim.game = null; show("content", g.text); if ($("#snd")?.checked) beep("melodie"); gauges(); }
}
/* ---------- Labyrinthe, fêtes, mots, journal ---------- */
// Labyrinthe : mêmes niveaux et mêmes règles que MAZE et mazeMove dans firmware/src/core.cpp.
const MAZE = [{ sx: 233, sy: 350, gx: 233, gy: 115, walls: [[143, 225, 180, 16]] }, { sx: 233, sy: 385, gx: 233, gy: 92, walls: [[63, 165, 240, 16], [163, 290, 240, 16]] }, { sx: 233, sy: 390, gx: 233, gy: 185, walls: [[140, 140, 16, 190], [310, 140, 16, 190], [156, 290, 104, 16]] }];
function mazeHit(l, x, y) {
  if ((x - 233) ** 2 + (y - 233) ** 2 > 208 ** 2) return true;
  return l.walls.some(([wx, wy, w, h]) => { const dx = x - Math.max(wx, Math.min(wx + w, x)), dy = y - Math.max(wy, Math.min(wy + h, y)); return dx * dx + dy * dy < 256; });
}
function mazeMove(dx, dy, ms) {
  const g = sim.game; if (!g || g.over || g.kind !== "labyrinthe") return;
  const l = MAZE[g.round];
  dx = Math.max(-12, Math.min(12, dx)); dy = Math.max(-12, Math.min(12, dy));
  if (!mazeHit(l, g.bx + dx, g.by)) g.bx += dx;
  if (!mazeHit(l, g.bx, g.by + dy)) g.by += dy;
  if ((g.bx - l.gx) ** 2 + (g.by - l.gy) ** 2 > 900) return;
  g.score++; g.text = "Bravo !";
  if (++g.round >= 3) { g.round = 2; return gameEnd(g); }
  g.bx = MAZE[g.round].sx; g.by = MAZE[g.round].sy;
}
function drawStar(c, x, y, r) {
  c.fillStyle = "#fac828"; c.beginPath();
  for (let i = 0; i < 10; i++) { const a = -Math.PI / 2 + i * Math.PI / 5, k = i % 2 ? r * .45 : r; c.lineTo(x + Math.cos(a) * k, y + Math.sin(a) * k); }
  c.closePath(); c.fill();
}
function drawMaze(c) {
  const g = sim.game, l = MAZE[g.round];
  c.fillStyle = D.accent; for (const [x, y, w, h] of l.walls) { c.beginPath(); c.roundRect(x, y, w, h, 8); c.fill(); }
  c.strokeStyle = D.accent; c.lineWidth = 2; c.beginPath(); c.arc(233, 233, 226, 0, 7); c.stroke();
  drawStar(c, l.gx, l.gy, 22);
  c.strokeStyle = "#fff"; c.beginPath(); c.arc(g.bx, g.by, 18, 0, 7); c.stroke();
  c.font = "bold 22px Helvetica,Arial"; c.textAlign = "center"; c.fillStyle = "#fff"; c.fillText(g.text, 233, 56);
}
// Fêtes, confettis, enveloppe : comme drawSeason, drawConfetti et drawEnvelope sur la carte.
function drawSeason(c, season, ms) {
  const dot = (x, y, r, color) => { c.fillStyle = color; c.beginPath(); c.arc(x, y, r, 0, 7); c.fill(); };
  if (season === 1) {
    const B = ["#e63c3c", "#3cc85a", "#fac828", "#4682e6"];
    for (let i = 0; i <= 16; i++) { const a = 3.55 + i * 2.32 / 16; dot(233 + Math.cos(a) * 222, 233 + Math.sin(a) * 222, 6, B[(i + Math.floor(ms / 600)) % 4]); }
    for (let i = 0; i < 14; i++) dot(40 + (i * 149) % 390 + Math.sin(ms / 600 + i) * 8, 40 + (Math.floor(ms / 30) + i * 97) % 390, 2 + i % 2, "#c8d2e6");
  } else if (season === 2) {
    for (let i = 0; i < 3; i++) {
      const x = 90 + i * 140 + Math.sin(ms / 900 + i * 2) * 30, y = 70 + Math.cos(ms / 700 + i) * 14, f = Math.sin(ms / 90) * 8;
      dot(x, y, 6, "#965ac8"); c.beginPath(); c.moveTo(x - 4, y); c.lineTo(x - 24, y - f); c.lineTo(x - 12, y + 6); c.moveTo(x + 4, y); c.lineTo(x + 24, y - f); c.lineTo(x + 12, y + 6); c.fill();
    }
  }
}
function drawConfetti(c, ms) {
  const C = ["#e63c3c", "#3cc85a", "#fac828", "#4682e6", "#dc5ac8"];
  for (let i = 0; i < 40; i++) { c.fillStyle = C[i % 5]; c.fillRect(30 + (i * 83) % 400 + Math.sin(ms / 300 + i) * 10, 20 + (Math.floor(ms / (6 + i % 5)) + i * 53) % 420, 7, 10); }
}
function drawEnvelope(c, x, y) {
  c.strokeStyle = D.accent; c.lineWidth = 2; c.beginPath(); c.roundRect(x - 20, y - 13, 40, 26, 3); c.moveTo(x - 19, y - 11); c.lineTo(x, y + 3); c.lineTo(x + 19, y - 11); c.stroke();
}
// Petits mots, journal, dates, départ et retour.
function noteKeep(text) { const t = String(text).trim().slice(0, 140); if (!t || sim.notes.length >= 5) return false; sim.notes.push(t); return true; }
function journalLine(l) {
  const n = (v, one, many) => v > 0 ? `${v} ${v > 1 ? many : one}` : "";
  const out = [n(l.meals, "repas", "repas"), n(l.drinks, "boisson", "boissons"), n(l.games, "partie", "parties"), n(l.strokes, "caresse", "caresses"), n(l.focus, "tour de concentration", "tours de concentration"), n(l.naps, "sieste", "siestes")].filter(x => x).join(", ");
  return out ? `Aujourd'hui : ${out}. ${l.strokes > 2 || l.games > 1 ? "Belle journée !" : "Pas mal du tout."}` : "Journée calme. Trop calme... tu m'as manqué.";
}
function dateLine() {                                            // comme dateLine sur la carte
  const now = new Date(), day = Date.UTC(now.getFullYear(), now.getMonth(), now.getDate());
  let best = 8, which = null;
  for (const d of D.dates) { if (!d.label) continue; let at = Date.UTC(now.getFullYear(), d.month - 1, d.day); if (at < day) at = Date.UTC(now.getFullYear() + 1, d.month - 1, d.day);
    const n = Math.round((at - day) / 86400000); if (n < best) { best = n; which = d; } }
  if (!which) return { line: "", today: false };
  return { today: best === 0, line: best === 0 ? `C'est aujourd'hui : ${which.label} ! Youpi !` : best === 1 ? `Demain : ${which.label} !` : `Plus que ${best} jours : ${which.label}.` };
}
const SEASON_LINES = [[], ["Ça sent le sapin !", "Tu as été sage ? Moi, presque.", "Il neige dans mon écran !", "J'ai demandé un écran plus grand."], ["Bouh ! Tu as eu peur ?", "Des bonbons ou je boude !", "J'ai vu une araignée dans les pixels.", "Ce soir, je hante ton écran."]];
function setHome() { sim.home = { known: true, far: 0 }; return "C'est noté : ici, c'est chez nous."; }
const careList = cat => D.care.items.filter(x => x.cat === cat);
// Disposition des bulles : même calcul que bubbleLayout dans firmware/src/core.cpp.
const ROWS = [[], [1], [2], [1, 2], [2, 2], [2, 3], [3, 3], [2, 3, 2], [3, 2, 3], [3, 3, 3], [3, 4, 3]];
function bubbleLayout(n) {
  const rows = ROWS[Math.max(0, Math.min(10, n))];
  return rows.flatMap((k, r) => { const gap = n === 10 ? 112 : n === 8 ? (k === 2 ? 130 : 118) : k === 3 ? 126 : n <= 4 ? 156 : 140;
    return Array.from({ length: k }, (_, i) => [233 + Math.trunc((2 * i - (k - 1)) * gap / 2), 222 + Math.trunc((2 * r - (rows.length - 1)) * (rows.length === 3 ? 112 : 124) / 2)]); });
}
const menuIcon = id => id === "jeu" ? "m_activites" : id === "minuteur" ? "m_outils" : "m_" + id;
const panel = () => D.home.enabled ? [...(D.home.entities || []).filter(e => e.id), ...D.home.actions.filter(a => a.on === "menu" && a.webhook).slice(0, 7)] : [];
const domain = id => id.split(".")[0];
const commands = id => ["light", "switch", "input_boolean", "fan", "cover", "media_player", "scene", "script", "button", "input_button"].includes(domain(id));
const jobNow = () => D.home.progress_state ? sim.job : "";             // comme jobState sur la carte
const printing = () => D.home.enabled && D.home.progress && (jobNow() === "printing" || jobNow() === "paused" || (!jobNow() && sim.progress > 0 && sim.progress < 100)) ? sim.progress : -1;
const progressLine = () => `${D.home.progress_name || "Impression"} : ${jobNow() === "paused" ? "en pause à " : ""}${sim.progress} %${D.home.progress_time && sim.left > 0 ? ", encore " + durationText(sim.left) : ""}`;
// Minuteur : mêmes calculs que Countdown dans firmware/src/core.cpp.
const durationText = m => m < 60 ? m + " min" : Math.floor(m / 60) + " h" + (m % 60 ? " " + String(m % 60).padStart(2, "0") : "");
const clockText = s => s >= 3600 ? `${Math.floor(s / 3600)}:${String(Math.floor(s / 60) % 60).padStart(2, "0")}:${String(s % 60).padStart(2, "0")}` : `${Math.floor(s / 60)}:${String(s % 60).padStart(2, "0")}`;
const timerLeft = () => sim.timer.running ? Math.max(0, Math.ceil((sim.timer.end - performance.now()) / 1000)) : 0;
const timerAdd = d => sim.timer.minutes = Math.max(1, Math.min(180, sim.timer.minutes + d));
function timerTurn(x0, y0, x1, y1) {                          // tour du doigt sur le bord : 6° = 1 minute
  let d = (Math.atan2(y1 - 233, x1 - 233) - Math.atan2(y0 - 233, x0 - 233)) * 57.29578;
  while (d > 180) d -= 360; while (d < -180) d += 360;
  sim.timer.turned += d; const n = Math.trunc(sim.timer.turned / 6); if (n) { sim.timer.turned -= n * 6; timerAdd(n); }
}
function timerTick(ms) {
  const t = sim.timer;
  if (t.running && ms >= t.end) { t.running = false; t.ringing = true; t.rang = ms; t.ring = 0; sim.menu = false; sim.game = null; }
  if (!t.ringing) return;
  if (ms - t.rang > 60000) t.ringing = false;
  else if (ms - t.ring > 4000) { t.ring = ms; show("grands_ouverts", "C'est l'heure ! Touche-moi.", "saute"); if ($("#snd")?.checked) beep("alarme"); }
}
function drawArc(c, part, r, width, color) {
  c.lineWidth = 1; c.strokeStyle = "#32323c"; c.beginPath(); c.arc(233, 233, 229, 0, 7); c.stroke();
  c.lineWidth = width; c.strokeStyle = color; c.beginPath(); c.arc(233, 233, r, -Math.PI / 2, -Math.PI / 2 + part * 2 * Math.PI); c.stroke();
}
function drawTimer(c) {
  if (sim.focus.running) { const left = focusLeft();
    drawArc(c, left / ((sim.focus.rest ? 5 : 25) * 60), 227, 10, "#aa78ff"); c.textAlign = "center"; c.font = "bold 22px Helvetica,Arial";
    c.fillStyle = D.accent; c.fillText(sim.focus.rest ? "Pause" : "Concentration", 233, 102); c.fillStyle = "#fff"; c.fillText(clockText(left), 233, 176); c.fillStyle = "#888"; c.fillText(`tour ${sim.focus.round}/4`, 233, 211); return; }
  const t = sim.timer, s = t.running ? timerLeft() : t.minutes * 60;
  drawArc(c, t.running ? s / (t.minutes * 60) : ((t.minutes - 1) % 60 + 1) / 60, 227, 10, D.accent);
  c.textAlign = "center"; c.font = "bold 22px Helvetica,Arial"; c.fillStyle = D.accent;
  if (t.running) c.fillText("Minuteur", 233, 102);
  else { c.strokeStyle = D.accent; c.lineWidth = 2; c.beginPath(); c.roundRect(143, 79, 180, 34, 17); c.stroke(); c.fillStyle = "#fff"; c.fillText("Concentration", 233, 104); }
  c.fillStyle = "#fff"; c.fillText(t.running ? clockText(s) : durationText(t.minutes), 233, 176);
  if (!t.running) { c.fillStyle = "#888"; c.fillText("glisse sur le bord", 233, 211); }
}
// Complicité : une habitude parmi les niveaux débloqués.
function habit() {
  const t = D.bond[Math.floor(Math.random() * (sim.level - 1))], list = t.phrases.filter(p => p.trim());
  if (list.length) show(t.expression, list[Math.floor(Math.random() * list.length)], t.move);
}
// Commandes à la voix : même lecture que parseCommand dans firmware/src/core.cpp.
const plainWords = s => " " + s.toLowerCase().replace(/œ/g, "oe").normalize("NFD").replace(/[\u0300-\u036f]/g, "").replace(/[^a-z0-9]+/g, " ").trim() + " ";
const has1 = (t, words) => words.split(" ").some(w => t.includes(" " + w + " "));
const NUMS = "zero un deux trois quatre cinq six sept huit neuf dix onze douze treize quatorze quinze seize".split(" ");
const numberWord = w => /^\d{1,4}$/.test(w) ? +w : w === "une" ? 1 : NUMS.includes(w) ? NUMS.indexOf(w) : { vingt: 20, trente: 30, quarante: 40, cinquante: 50, soixante: 60 }[w] ?? -1;
function spokenMinutes(text) {
  const w = text.match(/\d+|[a-z]+/g) || [];
  let total = 0, value = -1, hours = false, found = false;
  w.forEach((x, i) => {
    const n = numberWord(x);
    if (n >= 0) { if (value >= 20 && value % 10 === 0 && n < 20) value += n; else if (value === 10 && n >= 7 && n <= 9) value += n; else value = n; }
    else if (x === "et" && value >= 20) return;
    else if (["heure", "heures", "h"].includes(x)) {
      if (i >= 2 && w[i - 1] === "d" && w[i - 2] === "quart") { total += 15; found = true; }
      else if (i >= 1 && ["demi", "demie"].includes(w[i - 1])) { total += 30; found = true; }
      else if (value >= 0) { total += value * 60; found = hours = true; }
      value = -1;
    } else if (["minute", "minutes", "min", "mn"].includes(x)) { if (value >= 0) { total += value; found = true; hours = false; } value = -1; }
    else if ((x === "demie" || x === "demi") && hours) { total += 30; hours = false; }
    else if (x !== "et") value = -1;
  });
  if (hours && value > 0 && value < 60) total += value;
  return found ? total : 0;
}
function haSetService(id, on) {
  const d = id.split(".")[0];
  if (["light", "switch", "input_boolean", "fan", "media_player"].includes(d)) return d + (on ? "/turn_on" : "/turn_off");
  if (d === "cover") return on ? "cover/open_cover" : "cover/close_cover";
  if (on && (d === "scene" || d === "script")) return d + "/turn_on";
  if (on && (d === "button" || d === "input_button")) return d + "/press";
  return "";
}
function shopItem(said) {                                      // « ajoute du lait à la liste » : les accents restent
  const words = said.split(/[ ,.!?]+/).filter(x => x), plain = words.map(w => plainWords(w).trim());
  const verbs = "ajoute ajouter rajoute rajouter mets mettre note noter".split(" "), skip = "du des de la un une le les".split(" ");
  const verb = plain.findIndex((w, i) => i < 4 && verbs.includes(w));
  let list = -1;
  for (let i = verb + 1; verb >= 0 && i + 1 < words.length && list < 0; i++)
    if (["a", "sur", "dans"].includes(plain[i]) && (plain[i + 1] === "liste" || (["la", "ma"].includes(plain[i + 1]) && plain[i + 2] === "liste"))) list = i;
  if (list < 0) return "";
  let from = verb + 1;
  while (from < list && skip.includes(plain[from])) from++;
  const out = words.slice(from, list).map((w, i) => i ? w : w.replace(/^[ldLD]['’]/, "")).filter(x => x).join(" ");
  return new TextEncoder().encode(out).length > 60 ? "" : out;
}
// Ce qui suit les n premiers mots (comme afterWords sur la carte).
function afterWords(said, n) {
  const out = [];
  said.split(" ").filter(w => w && w !== ":" && w !== ",").forEach((w, i) => { if (i >= n && !(!out.length && (w === "que" || w === "pour"))) out.push(w); });
  const s = out.join(" ");
  return new TextEncoder().encode(s).length > 140 ? "" : s;
}
function parseCommand(said, entities) {
  const c = { kind: "", minutes: 0, entity: -1, item: "" }, t = plainWords(said);
  const stop = has1(t, "arrete annule stop coupe eteins eteint");
  if ((c.item = shopItem(said))) { c.kind = "shop"; return c; }
  if (t.startsWith(" laisse un mot ") || t.startsWith(" laisse un message ")) { c.item = afterWords(said, 3); c.kind = c.item ? "note" : ""; return c; }
  if (t.includes(" message vocal ") || t.includes(" enregistre un message ")) { c.kind = "message"; return c; }
  if (has1(t, "message messages") && has1(t, "lis ai as mes")) { c.kind = "notes"; return c; }
  if (t.includes(" raconte ta journee ") || t.includes(" comment s est passee ta journee ") || t.includes(" ta journee c etait comment ")) { c.kind = "day"; return c; }
  if (t.includes(" c est chez moi ") || t.includes(" ici c est la maison ")) { c.kind = "home"; return c; }
  if (t.includes(" ou es tu ") || t.includes(" tu es ou ") || t.includes(" fais toi entendre ")) { c.kind = "find"; return c; }
  if (t.includes(" boule magique ")) { c.kind = "ball"; return c; }
  if (t.includes(" niveau a bulle ")) { c.kind = "level"; return c; }
  if (has1(t, "respiration respirer respire")) { c.kind = "breath"; return c; }
  if (has1(t, "compteur") && !has1(t, "allume eteins eteint ouvre ferme active desactive coupe")) { c.kind = "counter"; return c; }
  if (has1(t, "blague blagues")) { c.kind = "joke"; return c; }
  if (has1(t, "devinette enigme")) { c.kind = "riddle"; return c; }
  if (t.includes(" pile ou face ")) { c.kind = "coin"; return c; }
  if (has1(t, "lance jette tire") && (t.includes(" un de ") || t.includes(" le de ")) && t.endsWith(" de ")) { c.kind = "die"; return c; }
  if (t.includes(" combien de pas ") || t.includes(" nombre de pas ")) { c.kind = "steps"; return c; }
  if (t.includes(" combien de jours ")) { c.kind = "countdown"; return c; }
  if (has1(t, "veilleuse")) { c.kind = "lamp"; c.minutes = stop ? 1 : 0; return c; }
  if ((has1(t, "reveil") || t.includes(" reveille moi ")) && !t.includes(" dans ")) { const at = spokenMinutes(t); c.kind = stop ? "alarmstop" : "alarm"; c.minutes = stop || at >= 1440 ? 0 : at; return c; }
  if (has1(t, "concentration pomodoro") || t.includes(" on travaille ") || t.includes(" on bosse ")) { c.kind = stop ? "focusstop" : "focus"; return c; }
  if ((has1(t, "voiture") && t.includes(" ou est ")) || t.includes(" ou je suis gare ") || t.includes(" ou suis je gare ")) { c.kind = "car"; return c; }
  if (t.includes(" je suis gare ") || t.includes(" j ai gare ") || t.includes(" voiture garee ici ")) { c.kind = "park"; return c; }
  if ((has1(t, "rdv agenda") || t.includes(" rendez vous ")) && has1(t, "prochain quand quel quoi ai agenda")) { c.kind = "agenda"; return c; }
  let timer = has1(t, "minuteur minuterie chrono chronometre timer") || t.includes(" compte a rebours ");
  const minutes = spokenMinutes(t);
  if (!timer && minutes && t.includes(" dans ") && has1(t, "previens rappelle sonne reveille")) timer = true;
  if (timer) {
    c.kind = stop ? "stop" : "timer"; c.minutes = Math.min(180, minutes);
    if (c.kind === "timer" && !c.minutes) { const n = numberWord(t.trim().split(" ").pop()); if (n > 0) c.minutes = Math.min(180, n); }
    return c;
  }
  if (has1(t, "impression imprimante") && (t.includes(" ou en ") || has1(t, "combien avancement reste temps pourcentage avance quand"))) { c.kind = "print"; return c; }
  const w = t.trim().split(" ");
  if (has1(t, "pas ne n jamais")) return c;
  let on = -1;
  for (let i = 0; i < w.length && i < 4 && on < 0; i++) {
    if (w[i] === "je" || w[i] === "j") return c;
    if ("allume allumer ouvre ouvrir active activer lance lancer".split(" ").includes(w[i])) on = 1;
    if ("eteins eteint eteindre ferme fermer desactive desactiver coupe couper arrete".split(" ").includes(w[i])) on = 0;
  }
  if (on < 0) return c;
  let best = 0, lights = 0, light = -1;
  entities.forEach((e, i) => {
    const name = plainWords(e.name || "");
    if (name.length > 2 && name.length > best && t.includes(name) && haSetService(e.id, on === 1)) { best = name.length; c.entity = i; }
    if (e.id.startsWith("light.")) { lights++; light = i; }
  });
  if (c.entity < 0 && lights === 1 && has1(t, "lumiere lampe")) c.entity = light;
  if (c.entity >= 0) c.kind = on ? "on" : "off";
  return c;
}