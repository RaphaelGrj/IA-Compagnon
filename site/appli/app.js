
if ("serviceWorker" in navigator) navigator.serviceWorker.register("sw.js");
let S = null, D = null, dirty = false, tab = "compagnons", selExpr = "neutre", ports = null, port = "", aid = 0, timer = 0, jobBusy = false;
const $ = (s, r = document) => r.querySelector(s), $$ = (s, r = document) => [...r.querySelectorAll(s)];
I18N.board(() => D && D.lang);
I18N.start();
$("#lg").textContent = I18N.lang === "en" ? "Français" : "English";
$("#lg").onclick = async () => { if (!dirty || await save()) I18N.set(I18N.lang === "en" ? "fr" : "en"); };
const esc = s => String(s ?? "").replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
const clone = o => JSON.parse(JSON.stringify(o));
const opts = (list, cur) => list.map(x => { const [v, l] = Array.isArray(x) ? x : [x, x]; return `<option value="${esc(v)}" ${v === cur ? "selected" : ""}>${esc(l)}</option>`; }).join("");
const api = Backend.api;
function toast(t, bad) { const e = $("#toast"); e.textContent = t; e.style.background = bad ? "var(--bad)" : "var(--ok)"; e.style.display = "block"; clearTimeout(toast.t); toast.t = setTimeout(() => e.style.display = "none", bad ? 8000 : 3000); }
async function load(keep) { S = await api("/api/state"); if (!keep || !dirty || !D || D.id !== S.active) { D = clone(S.doc); setDirty(false); } render(); }
async function act(fn, ok) { try { const r = await fn(); if (ok) toast(ok); await load(true); return r || true; } catch (e) { toast(e.message, true); } }
function setDirty(v = true) { dirty = v; $("#save").style.display = v ? "flex" : "none"; }
async function save() { if (!dirty) return true; try { await api("/api/save", { id: D.id, doc: D }); dirty = false; await load(); toast("Enregistré"); return true; } catch (e) { toast(e.message, true); return false; } }
const leave = () => !dirty || confirm("Abandonner les modifications non enregistrées ?");
$("#dosave").onclick = save; $("#undo").onclick = () => { D = clone(S.doc); setDirty(false); render(); };
document.addEventListener("keydown", e => { if ((e.ctrlKey || e.metaKey) && e.key === "s") { e.preventDefault(); save(); } });
window.addEventListener("beforeunload", e => { if (dirty) e.preventDefault(); });
const readFile = f => new Promise((ok, ko) => { const r = new FileReader(); r.onload = () => ok(r.result); r.onerror = ko; r.readAsDataURL(f); });
function download(r) { const a = document.createElement("a"), u = URL.createObjectURL(r.blob); a.href = u; a.download = r.name; document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(u), 60000); }
function picker(el, accept, multiple, onfiles) {
  const inp = document.createElement("input"); inp.type = "file"; inp.accept = accept; inp.multiple = multiple; inp.hidden = true; el.after(inp);
  const go = l => { if (l.length) onfiles([...l]); };
  el.onclick = () => inp.click(); inp.onchange = () => { go(inp.files); inp.value = ""; };
  el.ondragover = e => { e.preventDefault(); el.classList.add("over"); }; el.ondragleave = () => el.classList.remove("over");
  el.ondrop = e => { e.preventDefault(); el.classList.remove("over"); go(e.dataTransfer.files); };
}
const imgs = {};
const imgUrl = n => Backend.url(`${D.id}/${PFX()}${n}`);
const rawUrl = n => Backend.url(`${D.id}/${n}`);
const VIEWS = [["visage", "Visage (yeux)"], ["portrait", "Portrait (tête et épaules)"], ["corps", "Corps entier"]];
const getImg = n => { const seq = n.startsWith("r_"), k = D.id + "/" + (seq ? D.render + "/" + n : PFX() + n) + "/" + aid; return imgs[k] || (imgs[k] = Object.assign(new Image(), { src: seq ? Backend.url(`${D.id}/seq/${D.render}/${n}`) : imgUrl(n) })); };
// Images d'une animation : la séquence 3D en mode « Modèle 3D » (20 images/s), sinon les images fournies.
const animated = () => D.render === "rig" || D.render === "3d";
const seqOf = n => animated() && S.seq?.[n];
const framesOf = n => seqOf(n) || (D.expressions[n]?.frames.filter(has) || []);
const PFX = () => S.model.prefix[D.view];
const has = n => S.sprites.some(s => s.name === PFX() + n);
const evName = id => (S.model.events.find(e => e[0] === id) || [id, id])[1];

const OWN_NAMES = { marche_gauche: "Marche (gauche)", tourne: "Demi-tour", boude: "Boude" };
const L = n => (S.model.expressions.find(e => e[0] === n) || [0, 0, 0, OWN_NAMES[n] || n])[3];
const slug = t => t.toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "").replace(/[^a-z0-9_]+/g, "_").replace(/^[^a-z]+|_+$/g, "");
const modal = on => $("#modal").style.display = on ? "flex" : "none";
const TABS = [["compagnons", "Compagnons"], ["perso", "Personnalité"], ["images", "Images"], ["ia", "IA (prompts)"], ["expr", "Expressions"], ["react", "Réactions"], ["soins", "Menu et soins"], ["maison", "Maison"], ["essai", "Essayer"], ["cadran", "Cadran"], ["carte", "Carte"], ["partage", "Partager"], ["histo", "Historique"], ["aide", "Aide"]];
function render() {
  clearInterval(timer); modal(false);
  $("#nav").innerHTML = TABS.filter(([k]) => k !== "cadran" || isWatch()).map(([k, l]) => `<button class="${k === tab ? "on" : ""}" data-t="${k}">${l}</button>`).join("");
  $("#who").innerHTML = opts(S.profiles.map(p => [p.id, p.name + (p.private ? " 🔒" : "")]), S.active);
  const v = { compagnons: vList, perso: vPerso, images: vImages, ia: vIA, expr: vExpr, react: vReact, soins: vSoins, maison: vMaison, essai: vEssai, cadran: vCadran, carte: isWatch() ? vCarteMontre : vCarte, partage: vPartage, histo: vHisto, aide: vAide }[tab];
  $("#main").onclick = null; $("#main").oninput = null; $("#main").onchange = null; v();
}
$("#nav").onclick = e => { const t = e.target.dataset.t; if (t) { tab = t; render(); } };
async function selectCompanion(id) { if (!leave()) { render(); return; } setDirty(false); await act(() => api("/api/select", { id })); }
$("#who").onchange = e => selectCompanion(e.target.value);

/* ---------- Appareil : Porthole Pal (rond 466×466) ou Porthole Watch (240×280) ---------- */
let device = "pal";
try { if (localStorage.getItem("device") === "watch") device = "watch"; } catch {}
const isWatch = () => device === "watch";
// Sur la montre, la scène carrée de 466 garde ses coordonnées, avec une bande en haut et en bas : 466×544 = 240×280.
const BAND = 39;
$("#dev").value = device;
$("#dev").onchange = e => { device = e.target.value; if (!isWatch() && tab === "cadran") tab = "essai"; try { localStorage.setItem("device", device); } catch {} if (S) render(); };
function watchFrame(cv) {
  const c = cv.getContext("2d"), busy = tab === "essai" && sim && (sim.menu || sim.mode || sim.asleep || sim.game);
  c.save();
  if (!D.face.on || busy) { c.fillStyle = "#fff"; c.font = "bold 24px Helvetica,Arial"; c.textAlign = "center"; c.fillText(new Date().toTimeString().slice(0, 5), 233, -9); }
  c.fillStyle = "#fff"; c.strokeStyle = "#fff"; c.lineWidth = 2; c.strokeRect(338, -28, 34, 18); c.fillRect(373, -23, 4, 8); c.fillRect(341, -25, 22, 12);
  c.restore();
}
// Le compagnon se pousse cinq secondes pour laisser voir l'heure.
let asideAt = -1e9;
const showTime = () => asideAt = performance.now();
const asideNow = ms => { const t = ms - asideAt, k = t < 0 || t > 5700 ? 0 : t < 350 ? t / 350 : t < 5350 ? 1 : (5700 - t) / 350; return k * k * (3 - 2 * k); };
function moveAside(c, k) {
  if (!k) return;
  if (D.face.away === "cote") c.translate(190 * k, 0);
  else if (D.face.away === "bas") c.translate(0, 250 * k);
  else { c.translate(400 * .6 * k, 455 * .6 * k); c.scale(1 - .6 * k, 1 - .6 * k); }
}
function drawClock(c, k) {
  const f = D.face, now = new Date().toTimeString(), h = now.slice(0, 2), m = now.slice(3, 5), y = f.y - BAND;
  c.save(); c.globalAlpha = f.opacity / 100 + (1 - f.opacity / 100) * k; c.fillStyle = f.color; c.textAlign = "center"; c.textBaseline = "middle";
  c.font = `bold ${f.size}px Helvetica,Arial`;
  if (f.style === "pile") { c.fillText(h, f.x, y - f.size * .4); c.fillText(m, f.x, y + f.size * .4); } else c.fillText(h + ":" + m, f.x, y);
  c.restore();
}
const FACES = { derriere: { on: true, style: "pile", x: 233, y: 272, size: 230, front: false, opacity: 45 }, haut: { on: true, style: "ligne", x: 233, y: 105, size: 140, front: false, opacity: 100 } };
function vCadran() {
  const f = D.face, range = (k, l, min, max) => `<div class="row"><label class="grow">${l} <input type="range" data-face="${k}" min="${min}" max="${max}" value="${f[k]}" style="width:100%"></label></div>`;
  $("#main").innerHTML = `<div class="split"><div class="card"><canvas id="cv" width="466" height="466"></canvas><p class="hint" style="text-align:center">Glisse sur l'écran pour placer l'heure.</p><div class="row" style="justify-content:center"><button class="b s" id="voir">▶ Montrer l'heure</button></div></div>
    <div><div class="card"><h2>Cadran</h2><div class="row"><button class="b sec s" data-preset="derriere">Grande, derrière</button><button class="b sec s" data-preset="haut">En haut</button></div>
      <div class="row"><label><input type="checkbox" data-face="on" ${f.on ? "checked" : ""}> Afficher l'heure en grand</label><label><input type="checkbox" data-face="front" ${f.front ? "checked" : ""}> Devant le personnage</label></div>
      <div class="row"><label>Disposition <select data-face="style">${opts([["pile", "Heures au-dessus des minutes"], ["ligne", "Sur une ligne"]], f.style)}</select></label><label>Couleur <input type="color" data-face="color" value="${f.color}"></label></div>
      ${range("size", "Taille", 40, 320)}${range("opacity", "Opacité", 10, 100)}${range("x", "Gauche ↔ droite", 0, 466)}${range("y", "Haut ↕ bas", 0, 544)}
      <div class="row"><label>Quand on demande l'heure <select data-face="away">${opts([["cote", "il se pousse sur le côté"], ["bas", "il se baisse"], ["petit", "il se fait petit dans un coin"]], f.away)}</select></label></div></div></div></div>`;
  const cv = $("#cv"), c = cv.getContext("2d");
  animate(cv, () => screenFrame(c, "neutre", "", performance.now()));
  $("#voir").onclick = showTime;
  $("#main").oninput = $("#main").onchange = e => { const k = e.target.dataset.face; if (!k) return; D.face[k] = e.target.type === "checkbox" ? e.target.checked : e.target.type === "range" ? +e.target.value : e.target.value; setDirty(); };
  $("#main").onclick = e => { const p = e.target.dataset.preset; if (p) { Object.assign(D.face, FACES[p]); setDirty(); render(); } };
  const place = e => { const r = cv.getBoundingClientRect(); D.face.x = Math.max(0, Math.min(466, Math.round((e.clientX - r.left) * 466 / r.width))); D.face.y = Math.max(0, Math.min(544, Math.round((e.clientY - r.top) * 544 / r.height)));
    for (const k of ["x", "y"]) $(`[data-face="${k}"]`).value = D.face[k]; setDirty(); };
  cv.onpointerdown = e => { cv.setPointerCapture(e.pointerId); place(e); };
  cv.onpointermove = e => { if (e.buttons) place(e); };
}
function vCarteMontre() {
  const pio = !!S.tools.pio, step = (n, t, b) => `<div class="card"><h2><span class="tag">${n}</span> ${t}</h2>${b}</div>`;
  $("#main").innerHTML = step(1, "Brancher la montre en USB-C", `<p class="hint">Carte Waveshare ESP32-S3-Touch-LCD-1.69. Premier essai : pas de son, pas de microSD, pas encore de mise à jour par Wi-Fi.</p><div class="row"><select id="bp" style="min-width:280px"></select><button class="b sec" id="bpr">Chercher les ports</button></div><p class="hint">Elle n'apparaît pas ? Câble de données ; sinon maintiens BOOT, appuie sur RESET, relâche RESET puis BOOT.</p>${pio ? "" : `<div class="msg warn">PlatformIO n'est pas installé : passe d'abord l'appareil sur « Porthole Pal » pour l'installer (onglet Carte).</div>`}`)
    + step(2, `Envoyer « ${esc(D.name)} » sur la montre`, `<div class="row"><button class="b" data-j="watch_upload" ${pio ? "" : "disabled"}>Envoyer programme + compagnon</button><button class="b sec" data-j="watch_data" ${pio ? "" : "disabled"}>Seulement le compagnon (rapide)</button><button class="b sec" data-j="watch_compile" ${pio ? "" : "disabled"}>Seulement compiler</button></div><p class="hint">Les images sont réduites à la taille de l'écran de la montre. Le cadran se règle dans l'onglet Cadran : renvoie le compagnon après un changement.</p>`)
    + step(3, "Sur la montre", `<div class="row"><button class="b sec" data-c="t">Mettre à l'heure</button><button class="b sec" data-c="i">Qui est sur la montre ?</button></div><div id="rep"></div><p class="hint">Une tape : il se pousse et laisse voir l'heure. Deux tapes : il réagit. Glisser : caresse. Appui long : menu. Bouton PWR tenu 3 secondes : éteindre.</p>`)
    + cableBox()
    + `<div class="card"><h2>Journal</h2><div class="row"><button class="b sec s" data-j="serial" ${pio ? "" : "disabled"}>Lire le journal (15 s)</button></div><div class="log" id="log">En attente…</div></div>`;
  const sel = $("#bp");
  const fill = () => { if (!port || !ports.some(p => p.port === port)) port = (ports.find(p => p.esp) || ports[0] || {}).port || ""; sel.innerHTML = ports.length ? opts(ports.map(p => [p.port, `${p.port} — ${p.desc}${p.esp ? " (carte probable)" : ""}`]), port) : `<option value="">(aucun port)</option>`; };
  const scan = async () => { try { ports = (await api("/api/ports", {})).ports; fill(); } catch (e) { toast(e.message, true); } };
  sel.onchange = () => port = sel.value; $("#bpr").onclick = scan; ports ? fill() : scan(); cableInit();
  const cmd = async c => { if (!port) return toast("Branche la montre puis « Chercher les ports »", true); try { const r = await api("/api/board", { port, cmd: c }); $("#rep").innerHTML = r.reply ? `<div class="msg ok">${esc(r.reply)}</div>` : `<div class="msg warn">Pas de réponse : compagnon pas encore envoyé, ou port occupé.</div>`; } catch (e) { toast(e.message, true); } };
  $("#main").onclick = async e => { const { j, c } = e.target.dataset; if (c) return cmd(c); if (!j) return;
    if (j !== "watch_compile" && !port) return toast("Branche la montre puis « Chercher les ports »", true);
    if (j !== "serial" && !await save()) return;
    if ((j === "watch_upload" || j === "watch_data") && !confirm("Envoyer sur la montre ?\nNe débranche pas pendant l'envoi.")) return;
    const ok = await runJob(j, j === "watch_compile" ? undefined : port);
    if (ok && (j === "watch_upload" || j === "watch_data")) setTimeout(() => cmd("t"), 6000); };
}

/* ---------- Compagnons ---------- */
function vList() {
  $("#main").innerHTML = `<div class="card"><h2>Tes compagnons</h2><div class="grid" style="grid-template-columns:repeat(auto-fill,minmax(250px,1fr))">${S.profiles.map(p => `<div class="tile ${p.id === S.active ? "on" : ""}" data-id="${p.id}" style="text-align:left">
      <b><span class="dot" style="background:${p.accent}"></span>${esc(p.name)}</b> ${p.private ? `<span class="tag">🔒 privé</span>` : `<span class="tag">public</span>`}
      <p class="hint" style="min-height:40px;margin:6px 0">${esc(p.description)}</p>
      <div class="bar"><i style="width:${Math.round(100 * p.done / p.need)}%"></i></div><small class="hint">${p.done}/${p.need} images essentielles · ${p.sprites} au total</small>
      <div class="row"><button class="b s" data-a="open">Ouvrir</button><button class="b sec s" data-a="dup">Dupliquer</button><button class="b sec s" data-a="zip">Exporter</button><button class="b bad s" data-a="del">Supprimer</button></div></div>`).join("")}</div></div>
    <div class="card"><h2>Nouveau compagnon</h2><div class="row"><input id="nn" placeholder="Son nom" maxlength="30"><label>à partir de <select id="ns">${opts([["", "une page blanche"], ...S.profiles.map(p => [p.id, "une copie de " + p.name])], "")}</select></label><label><input type="checkbox" id="np" checked> privé</label><button class="b" id="nb">Créer</button></div>
      <p class="hint">Les compagnons existants ne sont pas modifiés. « Privé » : jamais inclus dans la version publique du Studio.</p></div>
    <div class="card"><h2>Importer une archive (.zip)</h2><div class="drop" id="imp">Glisse ici un compagnon exporté, ou clique</div><div id="conflict"></div></div>`;
  $("#main").onclick = async e => { const a = e.target.dataset.a, id = e.target.closest("[data-id]")?.dataset.id; if (!id) return;
    if (a === "dup") { if (!leave()) return; const n = prompt("Nom de la copie", S.profiles.find(p => p.id === id).name + " bis"); if (n) { setDirty(false); await act(() => api("/api/new", { name: n, source: id }), "Copie créée"); } }
    else if (a === "zip") { if (await save()) try { download(await api("/api/export", { id })); } catch (x) { toast(x.message, true); } }
    else if (a === "del") { if (confirm("Supprimer « " + S.profiles.find(p => p.id === id).name + " » ?\nUne sauvegarde est faite avant (onglet Historique).")) { if (id === D.id) setDirty(false); await act(() => api("/api/delete", { id }), "Supprimé"); } }
    else { if (id !== S.active) await selectCompanion(id); tab = "perso"; render(); } };
  $("#nb").onclick = async () => { const name = $("#nn").value.trim(); if (!name) return toast("Donne-lui un nom", true); if (!leave()) return; setDirty(false);
    if (await act(() => api("/api/new", { name, source: $("#ns").value, private: $("#np").checked, lang: I18N.lang }), "Compagnon créé")) { tab = "perso"; render(); } };
  picker($("#imp"), ".zip", false, ([f]) => importZip(f));
}
async function importZip(file, mode, data) {
  if (!leave()) return;
  try { const zip = data || await readFile(file), r = await api("/api/import", { zip, mode });
    if (r.conflict) { $("#conflict").innerHTML = `<div class="msg warn">« ${esc(r.name)} » (identifiant ${esc(r.id)}) existe déjà.<div class="row"><button class="b" id="im-new">Garder les deux</button><button class="b bad" id="im-rep">Remplacer l'existant</button><button class="b sec" id="im-x">Annuler</button></div></div>`;
      $("#im-new").onclick = () => importZip(null, "new", zip); $("#im-rep").onclick = () => importZip(null, "replace", zip); $("#im-x").onclick = () => $("#conflict").innerHTML = ""; return; }
    setDirty(false); aid++; await load(); toast("Compagnon importé");
  } catch (e) { toast(e.message, true); }
}

/* ---------- Fiche de personnage (JSON écrit par une IA) ---------- */
function applyFiche(doc, f) {                       // ne touche qu'aux textes : les images et les réglages restent
  const ok = v => typeof v === "string" && v.trim() && v.trim() !== "...", list = v => Array.isArray(v) ? v : [];
  const texts = v => list(v).filter(ok), lines = v => list(v).filter(x => x && ok(x.text));
  let n = 0;
  if (!f || typeof f !== "object" || !(f.events || f.system_prompt || f.chatter)) throw new Error("Ce n'est pas une fiche de personnage");
  for (const k of ["name", "description", "appearance", "system_prompt"]) if (ok(f[k])) doc[k] = f[k];
  if (/^#[0-9a-f]{6}$/i.test(f.accent || "")) doc.accent = f.accent;
  if (f.lang === "fr" || f.lang === "en") doc.lang = f.lang;
  if (ok(f.chat?.persona)) doc.chat = { enabled: true, persona: f.chat.persona };
  if (list(f.levels).some(l => ok(l?.note))) doc.levels = f.levels.filter(l => l && ok(l.note)).map(l => ({ from: +l.from || 0, note: l.note }));
  for (const [id, r] of Object.entries(doc.events)) {
    const x = f.events?.[id], ph = lines(x?.phrases); if (!ph.length) continue;
    if (!r.phrases.length) {                        // événement encore vierge : on prend aussi la mine, le son et le geste
      if (doc.expressions[x.expression]) r.expression = x.expression;
      if (S.model.sounds.some(o => [].concat(o)[0] === x.sound)) r.sound = x.sound;
      if (S.model.moves.some(o => [].concat(o)[0] === x.move)) r.move = x.move;
    }
    r.phrases = ph.map(q => ({ text: q.text, level: +q.level || 0 })); n += ph.length;
  }
  if (lines(f.chatter).length) { doc.chatter = lines(f.chatter).map(q => ({ text: q.text, level: +q.level || 0, when: q.when || "any" })); n += doc.chatter.length; }
  list(f.bond).forEach((b, i) => { const t = texts(b?.phrases); if (doc.bond[i] && t.length) { doc.bond[i].phrases = t; n += t.length; } });
  list(f.reminders).forEach((r, i) => { if (doc.reminders[i] && ok(r?.text)) { doc.reminders[i].text = r.text; n++; } });
  if (texts(f.jokes).length) { doc.jokes = texts(f.jokes); n += doc.jokes.length; }
  const rid = list(f.riddles).filter(x => x && ok(x.q) && ok(x.a)); if (rid.length) { doc.riddles = rid.map(x => ({ q: x.q, a: x.a })); n += rid.length; }
  for (const x of list(f.care?.items)) {
    if (!x || !ok(x.name)) continue;
    const it = doc.care.items.find(i => i.id === x.id);
    if (!it) doc.care.items.push({ ...x }); else { it.name = x.name; if (ok(x.text)) it.text = x.text; }
    if (ok(x.text)) n++;
  }
  for (const k of ["drunk", "high"]) if (texts(f.care?.[k]).length) { doc.care[k] = texts(f.care[k]); n += doc.care[k].length; }
  return n;
}
function ficheDialog() {
  $("#side").innerHTML = `<div class="card"><h2>Importer une fiche</h2><p class="hint">Colle ici la réponse de l'IA (le texte JSON), ou choisis le fichier. Les textes sont remplacés, les images ne changent pas.</p>
    <textarea id="fiche" rows="12" style="width:100%" placeholder='{ "format": 1, "name": "..." }'></textarea>
    <div class="row"><button class="b sec" id="fi-file">Choisir un fichier</button></div>
    <div class="row"><button class="b" id="fi-go">Remplir le Studio</button><button class="b sec" id="fi-x">Annuler</button></div></div>`;
  modal(true);
  $("#fi-x").onclick = () => modal(false);
  $("#fi-file").onclick = () => pickFile(async f => { $("#fiche").value = await f.text(); }, false, ".json,.txt");
  $("#fi-go").onclick = () => {
    const raw = $("#fiche").value, a = raw.indexOf("{"), b = raw.lastIndexOf("}");
    let f; try { f = JSON.parse(raw.slice(a, b + 1)); } catch (e) { return toast("Texte JSON incomplet ou abîmé : redemande la réponse entière à l'IA", true); }
    if (!confirm("Remplacer les textes actuels par ceux de la fiche ?")) return;
    const next = structuredClone(D);
    try { const n = applyFiche(next, f); D = next; modal(false); setDirty(); vPerso(); toast(`${n} textes remplis : vérifie puis Enregistrer`); } catch (e) { toast(e.message, true); }
  };
}
/* ---------- Personnalité ---------- */
function bindFields() {
  $("#main").oninput = $("#main").onchange = e => { const p = e.target.dataset.p; if (!p) return; const ks = p.split("."), last = ks.pop(); let o = D; for (const k of ks) o = o[k] ??= {};
    o[last] = e.target.type === "checkbox" ? e.target.checked : (e.target.type === "number" ? +e.target.value : e.target.value); setDirty(); };
}
const G = [["confiance", "Confiance"], ["humeur", "Humeur"], ["evasion", "Envie d'évasion"]];
function vPerso() {
  while (D.levels.length < 3) D.levels.push({ from: [0, 50, 80][D.levels.length], note: "" });
  $("#main").innerHTML = `<div class="split"><div><div class="card"><h2>Remplir avec une IA</h2><div class="row"><button class="b" id="fiche-btn">📥 Importer une fiche (JSON)</button></div><p class="hint">Demande la fiche du personnage à une IA avec le prompt de l'onglet IA, puis colle sa réponse : descriptions, caractère et répliques se remplissent.</p></div>
    <div class="card"><h2>Identité</h2>
      <div class="row"><label>Nom <input data-p="name" value="${esc(D.name)}" maxlength="30"></label><label><input type="checkbox" data-p="private" ${D.private ? "checked" : ""}> privé (usage personnel)</label></div>
      <div class="row"><label>Langue du compagnon <select data-p="lang">${opts([["fr", "Français"], ["en", "English"]], D.lang)}</select></label></div>
      <p class="hint">La langue de la carte suit celle du compagnon : menus, jeux et phrases de départ. Ce que tu as écrit toi-même reste tel quel.</p>
      <div class="row"><input class="grow" data-p="description" value="${esc(D.description)}" placeholder="En une phrase" maxlength="300"></div></div>
    <div class="card"><h2>Caractère (pour l'intelligence artificielle)</h2><textarea rows="9" data-p="system_prompt" placeholder="Tu es … coincé dans un petit écran rond …">${esc(D.system_prompt)}</textarea>
      <div class="row"><button class="b sec" id="cp">Copier le texte</button></div><p class="hint">Pour une IA sur ton ordinateur ou ton téléphone.</p></div>
    <div class="card"><h2>Conversation sur la carte</h2><label><input type="checkbox" data-p="chat.enabled" ${D.chat.enabled ? "checked" : ""}> Activée</label><textarea rows="4" data-p="chat.persona" maxlength="600" placeholder="En quelques phrases : son caractère, sa façon de parler, ce qu'il sait de sa situation">${esc(D.chat.persona)}</textarea>
      <p class="hint">Ce texte, avec son nom, quelques phrases de bavardage et son humeur, le garde dans son personnage. Le choix de l'IA et les clés se font sur la page de la carte.</p></div>
    <div class="card"><h2>Évolution avec le temps</h2><table>${D.levels.map((l, i) => `<tr><td style="width:150px">À partir de <input type="number" min="0" max="100" data-p="levels.${i}.from" value="${l.from}" style="width:70px"></td><td><input style="width:100%" data-p="levels.${i}.note" value="${esc(l.note)}" placeholder="Comment il se comporte à ce stade" maxlength="200"></td></tr>`).join("")}</table>
      <p class="hint">Chaque réplique peut exiger un niveau de confiance (onglet Réactions) : de nouvelles phrases apparaissent à mesure qu'il te connaît.</p></div>
    <div class="card"><h2>Complicité (ce qu'il débloque avec toi)</h2><p class="hint">La complicité monte quand on s'occupe de lui (tape, caresse, repas, jeu), 10 points par jour au plus, et ne redescend jamais : niveau 2 à 20 points, 3 à 60, 4 à 120, 5 à 240. De temps en temps, il prend alors l'une de ces habitudes : une phrase et un geste.</p>
      ${D.bond.map((t, i) => `<h3 style="margin:10px 0 4px">Niveau ${i + 2}</h3><div class="row"><label>Expression <select data-p="bond.${i}.expression">${opts(Object.keys(D.expressions).map(n => [n, L(n)]), t.expression)}</select></label><label>Geste <select data-p="bond.${i}.move">${opts(S.model.moves, t.move)}</select></label></div><textarea rows="3" data-bond="${i}" placeholder="Une phrase par ligne">${esc(t.phrases.join("\n"))}</textarea>`).join("")}</div>
      <div class="card"><h2>Rappels</h2><p class="hint">Il mime, sonne et attend deux tapes pour confirmer (il insiste trois fois). Soit à heure fixe, soit toutes les X minutes entre 8 h et 22 h. La carte doit être à l'heure.</p>
      ${D.reminders.map((r, i) => `<div class="row"><label><input type="checkbox" data-p="reminders.${i}.on" ${r.on ? "checked" : ""}> Actif</label><input class="grow" data-p="reminders.${i}.text" value="${esc(r.text)}" maxlength="90" placeholder="Phrase du rappel"><button class="b sec s" data-rem="${i}">✕</button></div>
        <div class="row"><label>Heure <input type="time" data-p="reminders.${i}.at" value="${esc(r.at)}"></label><label>ou toutes les (min) <input type="number" min="0" max="720" data-p="reminders.${i}.every" value="${r.every}" style="width:74px"></label><label>Jour <select data-p="reminders.${i}.day">${opts(["tous les jours", "lundi", "mardi", "mercredi", "jeudi", "vendredi", "samedi", "dimanche"].map((n, k) => [k, n]), +r.day)}</select></label><label>Mime ${`<select data-p="reminders.${i}.expression">${opts(Object.keys(D.expressions).map(n => [n, L(n)]), r.expression)}</select>`}</label></div>`).join("")}
      <div class="row"><button class="b sec s" id="addrem" ${D.reminders.length >= 8 ? "disabled" : ""}>＋ Rappel</button></div></div>
      <div class="card"><h2>Comportements</h2><p class="hint">Coupe ce qui te gêne, et règle la sensibilité de ce qui vient des capteurs.</p>
      ${[["rock", "Le bercer l'endort"], ["dance", "Il danse sur la musique"], ["slide", "Il glisse quand on penche"]].map(([k, l]) => `<div class="row"><span style="width:190px">${l}</span><select data-p="behave.${k}">${opts([[0, "coupé"], [1, "peu sensible"], [2, "normal"], [3, "très sensible"]], +D.behave[k])}</select></div>`).join("")}
      <div class="row"><span style="width:190px">Il boude après (heures)</span><input type="number" min="0" max="48" data-p="behave.sulk" value="${D.behave.sulk}" style="width:74px"><span class="hint">0 : jamais</span></div>
      <div class="row">${[["routine", "Petites occupations"], ["dream", "Rêves au réveil"], ["journal", "Journal du soir"], ["season", "Fêtes de saison"], ["weekday", "Humeur selon le jour"]].map(([k, l]) => `<label><input type="checkbox" data-b="${k}" ${D.behave[k] ? "checked" : ""}> ${l}</label>`).join("")}</div>
      <div class="row"><span style="width:190px">Déguisement</span><select data-p="behave.costume">${opts([[0, "jamais"], [1, "pendant la saison"], [2, "toujours Noël"], [3, "toujours Halloween"]], +D.behave.costume)}</select><span class="hint">aussi sur la carte : Réglages → Costume</span></div>
      <p class="hint">Fêtes : neige et guirlande en décembre, chauves-souris fin octobre. Pour le déguiser, fournis les images « Noël » et « Halloween » (onglet IA : les prompts sont prêts).</p></div>
      <div class="card"><h2>Réveil</h2><div class="row"><label>Heure <input type="time" data-p="alarm.at" value="${esc(D.alarm.at)}"></label><label>Sonne <select data-p="alarm.days">${opts([[0, "coupé"], [1, "tous les jours"], [2, "en semaine"]], +D.alarm.days)}</select></label></div>
      <p class="hint">La lumière monte pendant une minute et le son avec elle. On l'arrête en le touchant ou en le secouant. Réglable aussi sur la carte (Outils → Réveil) ou à la voix : « réveille-moi à 7 h 30 ». La carte doit rester allumée et à l'heure.</p></div>
      <div class="card"><h2>Blagues et devinettes</h2><p class="hint">Il en lance de temps en temps, ou quand on le demande (Outils). Une par ligne.</p>
      <textarea rows="6" id="blagues" placeholder="Une blague par ligne">${esc(D.jokes.join("\n"))}</textarea>
      <textarea rows="6" id="devinettes" placeholder="Question | Réponse">${esc(D.riddles.map(x => x.q + " | " + x.a).join("\n"))}</textarea></div>
      <div class="card"><h2>Dates qui comptent</h2><p class="hint">Anniversaires, vacances… Il compte les jours à partir d'une semaine avant, et fait la fête le jour venu.</p>
      ${D.dates.map((x, i) => `<div class="row"><input type="number" min="1" max="31" data-p="dates.${i}.day" value="${x.day}" style="width:64px"><select data-p="dates.${i}.month">${opts(["janvier", "février", "mars", "avril", "mai", "juin", "juillet", "août", "septembre", "octobre", "novembre", "décembre"].map((n, k) => [k + 1, n]), +x.month)}</select><input class="grow" data-p="dates.${i}.label" value="${esc(x.label)}" maxlength="40" placeholder="Anniversaire de mariage"><button class="b sec s" data-date="${i}">✕</button></div>`).join("")}
      <div class="row"><button class="b sec s" id="adddate" ${D.dates.length >= 12 ? "disabled" : ""}>＋ Date</button></div></div>
      <div class="card"><h2>Rencontres</h2><label><input type="checkbox" data-p="meet" ${D.meet ? "checked" : ""}> Saluer un autre compagnon proche</label><p class="hint">Il faut deux cartes sur le même Wi-Fi. La carte annonce alors le nom de son compagnon aux appareils voisins.</p></div></div>
    <div><div class="card"><h2>Tempérament</h2>${G.map(([k, l]) => `<div class="row"><span style="width:130px">${l} au départ</span><input type="number" min="0" max="100" data-p="gauges.${k}" value="${D.gauges[k]}" style="width:80px"></div>`).join("")}
      <div class="row"><span style="width:130px">Confiance max/jour</span><input type="number" min="0" max="100" data-p="evolution.max_par_jour" value="${D.evolution.max_par_jour}" style="width:80px"></div>
      <div class="row"><span style="width:130px">Bavardage</span><select data-p="talk">${opts(S.model.talk, D.talk)}</select></div><p class="hint">Réglable aussi sur la carte (appui long).</p></div>
      <div class="card"><h2>Couleurs</h2><div class="row"><label>Visage de secours <input type="color" data-p="accent" value="${D.accent}"></label></div><div class="row"><label>Fond <input type="color" data-p="background" value="${D.background}"></label></div></div></div></div>`;
  bindFields();
  $("#fiche-btn").onclick = ficheDialog;
  $("#adddate").onclick = () => { D.dates.push({ month: new Date().getMonth() + 1, day: new Date().getDate(), label: "" }); setDirty(); vPerso(); };
  $$("[data-date]").forEach(b => b.onclick = () => { D.dates.splice(+b.dataset.date, 1); setDirty(); vPerso(); });
  $$("[data-b]").forEach(b => b.onchange = () => { D.behave[b.dataset.b] = b.checked ? 1 : 0; setDirty(); });
  $("#blagues").onchange = e => { D.jokes = e.target.value.split("\n").map(x => x.trim()).filter(x => x).slice(0, 20); setDirty(); };
  $("#devinettes").onchange = e => { D.riddles = e.target.value.split("\n").map(x => x.split("|")).filter(x => x.length > 1 && x[0].trim() && x[1].trim()).map(x => ({ q: x[0].trim(), a: x.slice(1).join("|").trim() })).slice(0, 20); setDirty(); };
  $("#addrem").onclick = () => { D.reminders.push({ on: true, at: "", every: 60, day: 0, expression: "content", text: "" }); setDirty(); vPerso(); };
  $$("[data-rem]").forEach(b => b.onclick = () => { D.reminders.splice(+b.dataset.rem, 1); setDirty(); vPerso(); });
  $$("[data-bond]").forEach(el => el.oninput = e => { e.stopPropagation(); D.bond[+el.dataset.bond].phrases = el.value.split("\n"); setDirty(); });
  $("#cp").onclick = async () => { try { await navigator.clipboard.writeText(D.system_prompt); toast("Copié"); } catch (e) { toast("Sélectionne le texte et copie-le", true); } };
}

/* ---------- Images ---------- */
const PRI = { 1: ["#e0524f", "essentiel"], 2: ["#e3a13b", "important"], 3: ["#9aa", "optionnel"] };
let shown = "vie";
const PHRASE = "Coucou ! Je suis bien vivant.";
function vImages() {
  const groups = [[1, "Indispensables"], [2, "Recommandées"], [3, "Bonus"], [0, "Tes expressions perso"]];
  const imp = S.model.views[D.view];
  const ess = Object.keys(imp).filter(n => imp[n] === 1), done = ess.filter(n => D.expressions[n].frames.some(has)).length;
  const all = Object.keys(D.expressions).filter(n => imp[n] || !S.model.expressions.some(e => e[0] === n)), got = all.filter(n => has(D.expressions[n].frames[0])).length;
  const slot = n => { const x = D.expressions[n], have = x.frames.filter(has).length, info = S.model.anims[n];
    return `<div class="slot ${n === shown ? "on" : ""}" data-s="${n}"><div class="row" style="margin:0"><b>${have === x.frames.length ? "✅ " : ""}${esc(L(n))}</b><span class="tag">${have}/${x.frames.length}</span>
      <span style="flex:1"></span><button class="b s" data-a="see">Voir</button><button class="b sec s" data-a="sheet">Importer une planche</button><button class="b sec s" data-a="ia">Prompts</button></div>
      <div class="strip">${x.frames.map((f, i) => `<div class="fr" data-drop="${i}" title="${esc(info?.frames[i]?.[0] || x.brief)}"><div class="thumb ${has(f) ? "" : "miss"}">${has(f) ? `<img src="${imgUrl(f)}">` : "＋"}</div><small>${i + 1}. ${esc(info?.frames[i]?.[0] || "")}</small>${has(f) ? `<button class="x" data-del="${f}" title="Supprimer">✕</button>` : ""}</div>`).join("")}</div></div>`; };
  $("#main").innerHTML = `<div class="split"><div>
    <div class="card"><h2>Mode d'affichage</h2><div class="row">${VIEWS.map(([v, l]) => `<button class="b ${v === D.view ? "" : "sec"}" data-view="${v}">${l}</button>`).join("")}</div>
      <p class="hint">${{ visage: "Seul le visage (ou les yeux) occupe l'écran.", portrait: "Buste posé au bas de l'écran : il se balance, s'approche, salue, toque à la vitre.", corps: "Personnage entier : il marche d'un côté à l'autre, s'assoit, saute, tombe." }[D.view]} Chaque mode garde ses propres images ; c'est le mode choisi qui est envoyé sur la carte.</p></div>
    <div class="card"><h2>Animation</h2><div class="row">${[["images", "Image par image"], ["rig", "Animation 2D (rig)"], ["3d", "Animation 3D"]].map(([v, l]) => `<button class="b ${v === (D.render || "images") ? "" : "sec"}" data-render="${v}">${l}</button>`).join("")}</div>
      <p class="hint">${{ images: "Les images que tu fournis ou fais générer, quelques-unes par animation.", rig: "Quelques vues du personnage, découpées en parties : le Studio l'anime tout seul, à 20 images par seconde. Les autres animations gardent leurs images. Il faut la microSD.", "3d": "Un personnage 3D avec squelette, rendu dans Blender avec le script « tools/rendu_3d.py » : importe ensuite animations3d.zip. Les autres animations gardent leurs images. Il faut la microSD." }[D.render || "images"]}</p>
      ${!animated() ? "" : `<p class="hint">${Object.keys(S.seq || {}).length} animation(s) fluides · ${Object.values(S.seq || {}).reduce((t, f) => t + f.length, 0)} images</p><div>${Object.entries(S.seq || {}).map(([n, f]) => `<span class="tag">${esc(L(n))} ${f.length}</span> `).join("")}</div>
      <div class="row">${D.render === "rig" ? `<button class="b" id="puppet">🎭 Atelier marionnette</button><button class="b sec" id="sheets">Importer les planches</button>` : `<button class="b" id="seqimp">Importer les séquences 3D (.zip)</button>`}<button class="b sec" id="seqdel" ${Object.keys(S.seq || {}).length ? "" : "disabled"}>Effacer les séquences</button></div>`}</div>
    <div class="card"><h2>Où ranger les images</h2><div class="row"><button class="b ${D.sd ? "sec" : ""}" data-store="0" ${animated() ? "disabled" : ""}>Mémoire de la carte</button><button class="b ${D.sd ? "" : "sec"}" data-store="1">Carte microSD</button></div>
      <p class="hint">${D.sd ? S.model.phone ? "Les images partent sur la microSD, sans être réduites. La carte doit d'abord avoir reçu le nouveau programme depuis le Studio PC, avec une microSD (format FAT32) en place. Ensuite, envoie en Wi-Fi depuis l'onglet Carte." : "Les images partent sur la microSD, sans être réduites. Glisse une microSD (format FAT32) dans la carte, puis onglet Carte : « Envoyer programme + compagnon » la première fois. La microSD reste dans la carte pendant l'envoi." : "Les images sont dans la mémoire de la carte : rien à ajouter, mais la place est limitée."}</p>${D.sd ? `<p class="hint">Sur la microSD, chaque personnage envoyé s'ajoute aux autres : on en change sur la carte, menu Réglages → Personnage.</p>` : ""}</div>
    <div class="card"><h2>Images à fournir</h2><div class="bar"><i style="width:${Math.round(100 * done / ess.length)}%"></i></div>
      <p class="hint">${done}/${ess.length} animations indispensables · ${all.reduce((t, n) => t + D.expressions[n].frames.filter(has).length, 0)}/${all.reduce((t, n) => t + D.expressions[n].frames.length, 0)} images au total · ${S.budget.sd ? "microSD" : "carte"} : ${(S.budget.used / 1048576).toFixed(1)} Mo${S.budget.sd ? "" : ` sur ${(S.budget.total / 1048576).toFixed(1)} Mo`}${!S.budget.sd && S.budget.used > S.budget.total ? " (ça dépasse : les images du personnage seront un peu réduites à l'envoi, tes fichiers ne changent pas)" : ""}.<br>
      ${{ visage: "Même taille et même cadrage pour toutes.", portrait: "Toutes dans un cadre de même taille (ex. 1000 × 1000), buste coupé au bord du bas.", corps: "Toutes dans un cadre de même taille (ex. 1000 × 1000), les pieds au bord du bas, le personnage au centre." }[D.view]} Fond transparent ou uni. Une seule image suffit pour commencer une animation ; la série complète la rend fluide.</p>
      <div class="row"><button class="b sec" id="copy">Copier la liste</button><button class="b sec" id="bulk">Importer plusieurs fichiers</button><button class="b sec" id="slice">✂️ Découper une planche</button></div></div>
    ${groups.map(([g, t]) => { const list = all.filter(n => (imp[n] || 0) === g); return list.length ? `<div class="card"><h2>${t}</h2><div class="slots">${list.map(slot).join("")}</div></div>` : ""; }).join("")}</div>
    <div class="card live"><h2>Rendu à l'écran</h2><canvas id="cv" width="466" height="466"></canvas>
      <div class="row" style="justify-content:center"><button class="b s" data-v="vie">Au repos</button><button class="b sec s" data-v="parle_">Il parle</button><button class="b sec s" data-v="tour">Tout faire défiler</button></div><div class="row" style="justify-content:center">${D.view === "visage" ? "" : `<label>Essayer un mouvement <select id="mv">${opts([["", "—"], ...S.model.moves], "")}</select></label>`}</div><p class="hint" id="cap" style="text-align:center"></p>
      <div class="row" style="justify-content:center"><label>Taille du personnage <input type="range" id="csize" min="50" max="200" step="5" value="${D.size || 100}"> <b id="csizev">${D.size || 100} %</b></label><button class="b sec s" id="csize0">100 %</button></div></div></div>`;
  const size = n => { D.size = n; $("#csize").value = n; $("#csizev").textContent = n + " %"; setDirty(); };
  $("#csize").oninput = e => size(+e.target.value); $("#csize").onchange = () => save(); $("#csize0").onclick = async () => { size(100); await save(); };
  $$("[data-drop]").forEach(z => {
    const n = z.closest("[data-s]").dataset.s, i = +z.dataset.drop;
    z.ondragover = e => { e.preventDefault(); z.classList.add("over"); }; z.ondragleave = () => z.classList.remove("over");
    z.ondrop = e => { e.preventDefault(); z.classList.remove("over"); if (e.dataTransfer.files[0]) slotImport(n, i, e.dataTransfer.files[0]); };
  });
  $("#main").onclick = async e => {
    const render_ = e.target.dataset.render; if (render_) { if (render_ !== (D.render || "images")) { D.render = render_; if (render_ !== "images") D.sd = true; shown = "vie"; aid++; setDirty(); await save(); } return; }
    if (e.target.id === "puppet" || e.target.id === "sheets") { if (await save()) await openPuppet(e.target.id === "sheets"); return; }
    if (e.target.id === "seqimp") return pickFile(async f => { if (await save()) await act(async () => { const r = await api("/api/seq/import", { id: D.id, zip: await readFile(f) }); aid++; toast(`${r.animations} animation(s), ${r.images} images importées`); }); }, false, ".zip");
    if (e.target.id === "seqdel") { if (confirm("Effacer les séquences ? Tes images ne sont pas touchées.")) await act(() => api("/api/seq/delete", { id: D.id }), "Séquences effacées"); return; }
    const store = e.target.dataset.store; if (store) { if (!!+store !== !!D.sd) { D.sd = !!+store; setDirty(); await save(); } return; }
    const view = e.target.dataset.view; if (view) { if (view !== D.view) { D.view = view; shown = "vie"; setDirty(); await save(); } return; }
    const v = e.target.dataset.v; if (v) { shown = v; $$("[data-s]").forEach(x => x.classList.remove("on")); return; }
    const del = e.target.dataset.del; if (del) { if (confirm("Supprimer cette image ?")) await act(() => api("/api/sprite/delete", { id: D.id, name: PFX() + del }), "Image supprimée"); return; }
    const card = e.target.closest("[data-s]"); if (!card) return; const n = card.dataset.s, a = e.target.dataset.a, zone = e.target.closest("[data-drop]");
    if (a === "see") { shown = n; $$("[data-s]").forEach(k => k.classList.toggle("on", k === card)); $("#cv").scrollIntoView({ block: "nearest", behavior: "smooth" }); }
    else if (a === "sheet") pickFile(async f => gridDialog(await readFile(f), n));
    else if (a === "ia") { iaAnim = n; tab = "ia"; render(); }
    else if (zone) pickFile(f => slotImport(n, +zone.dataset.drop, f));
  };
  $("#copy").onclick = () => navigator.clipboard.writeText(`Images à fournir (fond uni, même cadrage) :\n` + all.map(n => `\n## ${L(n)}\n` + D.expressions[n].frames.map((f, i) => `- ${f}.png : ${S.model.anims[n]?.frames[i]?.[0] || D.expressions[n].brief}`).join("\n")).join("\n")).then(() => toast("Liste copiée"), () => toast("Copie impossible", true));
  $("#bulk").onclick = () => pickFile(async fl => { const by = Object.fromEntries(Object.keys(D.expressions).map(n => [slug(L(n)), D.expressions[n].frames[0]])), items = [];
    for (const f of fl) { const k = slug(f.name.replace(/\.[^.]+$/, "")); items.push({ src: await readFile(f), name: by[k] || k.replace(/_1$/, "") }); } assignDialog(items, { rmbg: true, trim: TRIM() }); }, true);
  $("#slice").onclick = () => pickFile(async f => sliceDialog(await readFile(f)));
  const c = $("#cv").getContext("2d"), tour = all; clearInterval(timer);
  let mv = "", mvAt = 0; if ($("#mv")) $("#mv").onchange = e => { mv = e.target.value; mvAt = performance.now(); shown = "vie"; };
  animate($("#cv"), () => { const ms = performance.now(); let ex = "neutre", txt = "", cap = "Au repos, comme sur la carte";
    if (shown === "parle_") { txt = PHRASE; cap = "Quand il parle"; }
    else if (shown === "tour") { ex = tour[Math.floor(ms / 2200) % tour.length]; cap = L(ex) + (has(D.expressions[ex].frames[0]) ? "" : " (image pas encore fournie)"); }
    else if (shown !== "vie" && D.expressions[shown]) { ex = shown; cap = L(ex); }
    const moving = mv && ms - mvAt < 3500; screenFrame(c, ex, txt, ms, moving ? mv : "immobile", ms - mvAt, moving || ex !== "neutre"); $("#cap").textContent = cap; });
}
function pickFile(then, multiple, accept = "image/*") { const i = document.createElement("input"); i.type = "file"; i.accept = accept; i.multiple = !!multiple; i.hidden = true; i.id = "pick"; $("#pick")?.remove(); document.body.append(i); i.onchange = () => { if (i.files.length) then(multiple ? [...i.files] : i.files[0]); }; i.click(); }
async function slotImport(n, i, file) {
  importDialog(await readFile(file), D.expressions[n].frames[i], `${L(n)} ${i + 1}`, async () => { shown = n; });
}
// Planche régulière : découpée en cases, stabilisée, puis rangée dans les images de l'animation, dans l'ordre.
async function gridDialog(src, n) {
  const x = D.expressions[n], cnt = x.frames.length; let pieces = [], t = 0;
  const g = gridOf(cnt);
  $("#side").innerHTML = `<div class="card"><h2>Planche « ${esc(L(n))} »</h2><div class="row"><label>Colonnes <input type="number" id="gc" min="1" max="8" value="${g[0]}" style="width:60px"></label><label>Lignes <input type="number" id="gr" min="1" max="8" value="${g[1]}" style="width:60px"></label></div>
    <div class="row"><label><input type="checkbox" id="gs" checked> Stabiliser (évite les tremblements)</label></div><div class="row"><label>Tolérance du fond <input type="range" id="gt" min="0" max="140" value="42"></label></div>
    <div class="row" id="gp" style="background:#111;border-radius:8px;padding:6px"></div><div class="pre"><img id="ga" style="max-height:200px"></div>
    <div class="row"><button class="b" id="ggo" disabled>Enregistrer les images</button><button class="b sec" id="gx">Annuler</button></div></div>`;
  modal(true);
  const run = async () => { try { pieces = (await api("/api/grid", { image: src, cols: +$("#gc").value, rows: +$("#gr").value, count: cnt, stabilize: $("#gs").checked, tol: +$("#gt").value, nearest: D.style === "pixel" })).pieces;
      $("#gp").innerHTML = pieces.map(p => `<img src="${p}" style="height:56px">`).join(""); $("#ggo").disabled = false; } catch (e) { toast(e.message, true); } };
  $$("#gc,#gr,#gs,#gt").forEach(el => el.oninput = () => { clearTimeout(t); t = setTimeout(run, 250); });
  let k = 0; const anim = setInterval(() => { if (!$("#ga")) return clearInterval(anim); if (pieces.length) $("#ga").src = pieces[k++ % pieces.length]; }, x.ms);
  $("#gx").onclick = () => modal(false);
  $("#ggo").onclick = () => sendImages(pieces.map((p, i) => ({ name: x.frames[i], image: p })), { rmbg: false, trim: false }, pieces.length + " images enregistrées", async () => { shown = n; });
  run();
}
const gridOf = n => n <= 3 ? [n, 1] : n === 4 ? [2, 2] : n <= 6 ? [3, 2] : n <= 8 ? [4, 2] : [4, Math.ceil(n / 4)];
