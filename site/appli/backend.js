// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
/* Le « serveur » du Studio, dans le téléphone : mêmes routes et mêmes règles que studio/server.py, model.py,
   images.py et tools/build_device.py. Stockage IndexedDB. M = constantes exportées du Python (data.js). */
"use strict";
const Backend = (() => {
const M = window.MODEL, ID_RE = /^[a-z][a-z0-9_]{1,19}$/, NAME_RE = /^[a-z][a-z0-9_]{0,30}$/, COLOR_RE = /^#[0-9a-fA-F]{6}$/;
const EXPR = M.expressions.map(e => e[0]), EV = M.events.map(e => e[0]), GAUGES = ["confiance", "humeur", "evasion"], MOVE_IDS = M.moves.map(m => m[0]);
const BLOCK = 0x9F0000 - 512 * 1024;           // partition des images, moins 512 Ko gardés libres
const blocks = n => Math.ceil(n / 4096) * 4096;  // la carte range les fichiers par blocs de 4 Ko
const fail = m => { throw new Error(m); };

/* ---------- modèle ---------- */
const BEHAVE = [["rock", 2, 3], ["dance", 2, 3], ["slide", 2, 3], ["sulk", 6, 48], ["routine", 1, 1], ["dream", 1, 1], ["season", 1, 1], ["journal", 1, 1], ["costume", 1, 3], ["weekday", 1, 1]], DAYS_IN = [31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31];   // comme studio/model.py
const int = (v, lo, hi, d = 0) => { let n = typeof v === "number" ? Math.trunc(v) : typeof v === "boolean" ? +v : (typeof v === "string" && /^\s*[+-]?\d+\s*$/.test(v)) ? parseInt(v, 10) : NaN; return Number.isFinite(n) ? Math.max(lo, Math.min(hi, n)) : d; };
const cut = (s, n) => [...s].slice(0, n).join("");                    // comme Python : en caractères, pas en unités UTF-16
const str = v => String(v || "");
const text = (v, n) => cut(str(v).replace(/[\t\r\n]+/g, " ").trim(), n);
const frameNames = n => [n, ...Array.from({ length: (M.anims[n] ? M.anims[n].frames.length : 1) - 1 }, (_, i) => `${n}_${i + 2}`)];
const lines = (l, chatter) => (l || []).slice(0, 60).flatMap(p => {
  if (typeof p === "string") p = { text: p };
  const t = text(p.text, 120); if (!t) return [];
  const o = { text: t, level: int(p.level, 0, 100) };
  if (chatter) o.when = M.when.includes(p.when) ? p.when : "any";
  return [o];
});
const EN_FR = Object.fromEntries(Object.entries(M.fr_en).filter(([a, b]) => a !== b).map(([a, b]) => [b, a]));
function localize(c, lang) {           // mêmes règles que studio/model.py (localize)
  const table = lang === "en" ? M.fr_en : EN_FR, t = s => Object.prototype.hasOwnProperty.call(table, s) ? table[s] : s;
  const at = (o, ...keys) => keys.forEach(k => { if (o[k]) o[k] = t(o[k]); });
  at(c, "description", "system_prompt"); at(c.chat, "persona");
  c.levels.forEach(x => at(x, "note"));
  [...Object.values(c.events).flatMap(r => r.phrases), ...c.chatter, ...c.reminders].forEach(x => at(x, "text"));
  c.menu.forEach(x => at(x, "name"));
  c.care.items.forEach(x => at(x, "name", "text"));
  for (const k of ["drunk", "high"]) c.care[k] = c.care[k].map(t);
  c.jokes = c.jokes.map(t);
  c.riddles.forEach(x => at(x, "q", "a"));
  c.bond.forEach(x => { x.phrases = x.phrases.map(t); });
  return c;
}
function normalize(d) {
  if (!d || typeof d !== "object" || Array.isArray(d) || d.format !== 1) fail("ce n'est pas un compagnon de ce Studio (format inconnu)");
  const id = String(d.id ?? ""); if (!ID_RE.test(id)) fail("identifiant invalide : 2 à 20 caractères, minuscules, chiffres, _");
  const name = text(d.name, 30); if (!name) fail("le compagnon a besoin d'un nom");
  const color = (k, def) => typeof d[k] === "string" && COLOR_RE.test(d[k]) ? d[k].toLowerCase() : def, one = (l, v, def) => l.includes(v) ? v : def;
  const out = { format: 1, id, name, private: !!d.private, description: text(d.description, 300), system_prompt: cut(str(d.system_prompt), 4000),
    accent: color("accent", "#40e0ff"), background: color("background", "#000000"), talk: one(M.talk, d.talk, "normal"), view: one(Object.keys(M.prefix), d.view, "visage"),
    style: one(Object.keys(M.sizes), d.style, "3d"), sd: !!d.sd || ["rig", "3d"].includes(d.render), render: ["rig", "3d"].includes(d.render) ? d.render : "images", appearance: cut(str(d.appearance), 1500),
    gauges: Object.fromEntries(GAUGES.map(g => [g, int((d.gauges || {})[g], 0, 100, 50)])),
    size: int(d.size, 50, 200, 100) };
  const ev = d.evolution || {};
  out.evolution = { max_par_jour: int(ev.max_par_jour, 0, 100, 10) };
  for (const e of EV) { const v = Object.fromEntries(GAUGES.map(g => [g, int((ev[e] || {})[g], -100, 100)]).filter(x => x[1])); if (Object.keys(v).length) out.evolution[e] = v; }
  out.levels = (d.levels || []).slice(0, 6).map(x => ({ from: int(x.from, 0, 100), note: text(x.note, 200) })).sort((a, b) => a.from - b.from);
  const src = d.expressions || {}, custom = Object.keys(src).filter(n => !EXPR.includes(n) && NAME_RE.test(n)), ex = {};
  for (const n of [...EXPR, ...custom.slice(0, 24)]) {
    const x = src[n] || {}, full = frameNames(n);
    let frames = (x.frames || []).filter(f => typeof f === "string" && NAME_RE.test(f)).slice(0, 16);
    if (M.anims[n] && frames.every((f, i) => f === full[i])) frames = full;
    if (!frames.length) frames = full;
    const brief = (M.expressions.find(e => e[0] === n) || [0, 0, ""])[2];
    ex[n] = { frames, ms: M.anims[n] && [undefined, null, 600, 240].includes(x.ms) ? M.anims[n].ms : int(x.ms, 40, 10000, 160), effect: one(M.fx, x.effect, "respire"), brief: text(x.brief || brief, 200) };
  }
  out.expressions = ex; out.events = {};
  for (const e of EV) { const r = (d.events || {})[e] || {};
    out.events[e] = { expression: Object.hasOwn(ex, r.expression) ? r.expression : (Object.keys(r).length ? "neutre" : M.default_expr[e] || "neutre"), sound: one(M.sounds, r.sound, "none"), move: one(MOVE_IDS, r.move, M.default_move[e]), phrases: lines(!("phrases" in r) ? M.default_phrases[e] : r.phrases) }; }
  out.chatter = lines(d.chatter, true);
  out.home = normalizeHome(d.home, ex);
  out.care = normalizeCare(d.care, ex, out.private);
  out.menu = normalizeMenu(d.menu);
  out.face = normalizeFace(d.face);
  out.bond = normalizeBond(d.bond, ex);
  out.reminders = normalizeReminders(d.reminders, ex);
  out.meet = !!d.meet;
  const bh = d.behave && typeof d.behave === "object" ? d.behave : {};
  out.behave = Object.fromEntries(BEHAVE.map(([k, dflt, top]) => [k, int(bh[k], 0, top, dflt)]));
  out.dates = (Array.isArray(d.dates) ? d.dates : []).slice(0, 12).filter(x => x && typeof x === "object").map(x => { const month = int(x.month, 1, 12, 1); return { month, day: int(x.day, 1, DAYS_IN[month - 1], 1), label: text(x.label, 40) }; });
  const al = d.alarm && typeof d.alarm === "object" ? d.alarm : {};
  out.alarm = { at: /^([01]\d|2[0-3]):[0-5]\d$/.test(al.at) ? al.at : "07:00", days: int(al.days, 0, 2, 0) };
  out.jokes = (Array.isArray(d.jokes) ? d.jokes : M.default_jokes).slice(0, 30).map(x => text(x, 90)).filter(x => x).slice(0, 20);
  out.riddles = (Array.isArray(d.riddles) ? d.riddles : M.default_riddles).slice(0, 30).filter(x => x && typeof x === "object" && text(x.q, 90) && text(x.a, 60)).map(x => ({ q: text(x.q, 90), a: text(x.a, 60) })).slice(0, 20);
  const chat = d.chat && typeof d.chat === "object" ? d.chat : {};
  out.chat = { enabled: !!chat.enabled, persona: Array.from(String(chat.persona || "").replace(/[\t\r\n]+/g, " ").trim()).slice(0, 600).join("") };
  out.lang = d.lang === "en" ? "en" : "fr";
  return localize(out, out.lang);
}
function normalizeFace(f) {                   // mêmes règles que studio/model.py (normalize_face)
  f = f && typeof f === "object" ? f : {};
  const n = (v, lo, hi, d) => Number.isFinite(+v) && v !== null && v !== "" ? Math.min(hi, Math.max(lo, Math.trunc(+v))) : d;
  return { on: f.on === undefined ? true : !!f.on, style: ["pile", "ligne"].includes(f.style) ? f.style : "pile",
    x: n(f.x, 0, 466, 233), y: n(f.y, 0, 544, 272), size: n(f.size, 40, 320, 230), front: !!f.front,
    color: /^#[0-9a-fA-F]{6}$/.test(f.color) ? f.color : "#ffffff", opacity: n(f.opacity, 10, 100, 45), away: ["cote", "bas", "petit"].includes(f.away) ? f.away : "cote" };
}
function normalizeMenu(m) {                  // mêmes règles que studio/model.py (normalize_menu)
  const names = new Map(M.menu), out = [], seen = new Set();
  for (const x of (Array.isArray(m) ? m : []).slice(0, 16)) if (x && names.has(x.id) && !seen.has(x.id)) { seen.add(x.id); const label = text(x.name, 12) || names.get(x.id); out.push({ id: x.id, name: x.id === "minuteur" && label === "Minuteur" ? names.get(x.id) : label }); }
  return [...out, ...M.menu.filter(([i]) => !seen.has(i)).map(([id, name]) => ({ id, name }))];
}
function normalizeBond(b, ex) {             // mêmes règles que studio/model.py (normalize_bond)
  return M.default_bond.map((d, i) => { const x = Array.isArray(b) && b[i] && typeof b[i] === "object" ? b[i] : d;
    return { expression: Object.hasOwn(ex, x.expression) ? x.expression : "content", move: MOVE_IDS.includes(x.move) ? x.move : "immobile",
      phrases: (Array.isArray(x.phrases) ? x.phrases : d.phrases).slice(0, 20).map(t => text(t, 90)).filter(t => t).slice(0, 10) }; });
}
function normalizeReminders(r, ex) {          // mêmes règles que studio/model.py (normalize_reminders)
  return (Array.isArray(r) ? r : M.default_reminders).slice(0, 8).filter(x => x && typeof x === "object" && !Array.isArray(x)).map(x => {
    const at = /^([01]\d|2[0-3]):[0-5]\d$/.test(x.at) ? x.at : "", every = int(x.every, 0, 720, 0);
    return { on: !!x.on, at, every: at ? 0 : (every ? Math.max(10, every) : 0), day: int(x.day, 0, 7, 0), expression: Object.hasOwn(ex, x.expression) ? x.expression : "content", text: text(x.text, 90) };
  });
}
const defaultCare = priv => M.default_care.filter(x => priv || x.cat !== "fumer").map(x => ({ ...x }));
function normalizeCare(k, ex, priv) {          // mêmes règles que studio/model.py (normalize_care)
  k = k && typeof k === "object" && !Array.isArray(k) ? k : {};
  let src = Array.isArray(k.items) ? k.items : defaultCare(priv);
  if (Array.isArray(k.items) && k.v !== 5) { const have = new Set(src.filter(x => x && typeof x === "object").map(x => String(x.id))), news = [...(k.v !== 2 && k.v !== 3 && k.v !== 4 ? M.since_v2 : []), ...(k.v !== 3 && k.v !== 4 ? M.since_v3 : []), ...(k.v !== 4 ? M.since_v4 : []), ...M.since_v5]; src = src.concat(defaultCare(priv).filter(x => news.includes(x.id) && !have.has(x.id))); }
  const items = [], seen = new Set(), count = {}, cats = M.care_cats.map(c => c[0]), games = M.games.map(g => g[0]), boosts = M.boosts.map(b => b[0]);
  for (const x of src.slice(0, 96)) {
    if (!x || typeof x !== "object" || Array.isArray(x) || items.length >= 48) continue;
    const id = String(x.id ?? ""), cat = x.cat;
    if (!NAME_RE.test(id) || id.length > 24 || seen.has(id) || !cats.includes(cat) || (count[cat] || 0) >= 15) continue;
    seen.add(id); count[cat] = (count[cat] || 0) + 1;
    items.push({ id, cat, name: text(x.name, 18) || id, expression: Object.hasOwn(ex, x.expression) ? x.expression : "content",
      game: games.includes(x.game) ? x.game : (cat === "jeu" ? "attrape" : ""), boost: boosts.includes(x.boost) ? x.boost : "", text: text(x.text, 90), sound: M.sounds.includes(x.sound) ? x.sound : M.item_sounds[id] || M.cat_sounds[cat] || "none", ...Object.fromEntries(M.effects.map(e => [e, int(x[e], -100, 100)])) });
  }
  const phrases = (v, d) => (Array.isArray(v) ? v : d).slice(0, 20).map(t => text(t, 90)).filter(t => t);
  return { v: 5, items, drunk: phrases(k.drunk, M.default_drunk), high: phrases(k.high, M.default_high) };
}
const imageNames = c => [...new Set([...c.care.items.map(x => "i_" + x.id), ...M.ui_images.map(x => x[0])])].sort();
const REPL = { "\u2026": "...", "\u0153": "oe", "\u0152": "OE", "\u2019": "'", "\u2018": "'", "\u2013": "-", "\u2014": "-", "\u00a0": " ", "\u202f": " " };
const screenText = t => [...t].map(c => REPL[c] ?? c).join("").replace(/[^\x20-\xff]/g, "").replace(/ {2,}/g, " ").trim();
const rgb565 = h => { const [r, g, b] = [1, 3, 5].map(i => parseInt(h.substr(i, 2), 16)); return (r >> 3) << 11 | (g >> 2) << 5 | b >> 3; };
const SEQ_MODES = ["rig", "3d"], SEQ_MS = 50, SEQ_MAX = 60;
const seqName = (view, n, k) => `r_${M.prefix[view]}${n}_${String(k).padStart(3, "0")}`;
const CARD_MS = 75;
function cardFrames(c, n, have) {          // comme studio/model.py (card_frames) : séquences allégées pour la carte
  const [ms, names] = framesFor(c, n, have);
  if (ms !== SEQ_MS || !names.length || !names[0].startsWith("r_")) return [ms, names];
  const count = Math.max(1, Math.round(names.length * ms / CARD_MS));
  return [CARD_MS, Array.from({ length: count }, (_, i) => names[Math.floor(i * names.length / count)])];
}
function framesFor(c, n, have) {          // comme studio/model.py (frames_for)
  const x = c.expressions[n];
  if (SEQ_MODES.includes(c.render)) {
    const stem = `r_${M.prefix[c.view]}${n}_`, seq = [...have].filter(s => s.startsWith(stem) && s.length === stem.length + 3 && /^\d{3}$/.test(s.slice(-3))).sort();
    if (seq.length) return [SEQ_MS, seq];
  }
  return [x.ms, x.frames.map(f => M.prefix[c.view] + f).filter(f => have.has(f))];
}
// Comme studio/model.py (image_side) : sur microSD (3D), les images sont à la taille exacte de l'écran.
const imageSide = c => { const [side, k] = M.sizes[c.style][c.view]; return c.sd && c.style === "3d" ? Math.round(side * k) : side; };
function screenScale(c, zoom) {               // mêmes règles que studio/model.py (screen_scale)
  const base = M.sizes[c.style][c.view][1], k = zoom !== 1 ? +(base / zoom).toFixed(4) : base;
  return (c.size || 100) === 100 ? k : +(k * c.size / 100).toFixed(4);
}
function deviceFile(c, have, zoom = 1) {
  const rows = [["V", 1], ["I", c.id, screenText(c.name)], ["C", rgb565(c.accent), rgb565(c.background)], ["T", c.talk], ["W", c.view, screenScale(c, zoom), +(c.style !== "pixel")],
    ["G", ...GAUGES.map(g => c.gauges[g])], ["D", c.evolution.max_par_jour]];
  if (c.lang === "en") rows.splice(1, 0, ["LG", "en"]);
  for (const [n, x] of Object.entries(c.expressions)) { const [ms, names] = cardFrames(c, n, have); rows.push(["X", n, ms, x.effect, names.join(","), M.anims[n] ? +M.anims[n].loop : 1]); }
  for (const [e, r] of Object.entries(c.events)) { const d = c.evolution[e] || {};
    rows.push(["E", e, ...GAUGES.map(g => d[g] || 0)], ["R", e, r.expression, r.sound, r.move], ...r.phrases.map(p => ["P", e, p.level, screenText(p.text)])); }
  rows.push(...c.chatter.map(p => ["B", p.when, p.level, screenText(p.text)]));
  rows.push(["A", +c.chat.enabled, screenText(c.chat.persona)]);
  rows.push(...c.menu.map(x => ["M", x.id, screenText(x.name)]));
  for (const r of c.reminders) if (r.on && r.text && (r.at || r.every)) rows.push(["RM", r.at ? +r.at.slice(0, 2) * 60 + +r.at.slice(3) : -1, r.every, r.day, r.expression, screenText(r.text)]);
  rows.push(["MT", +c.meet]);
  rows.push(["BH", ...BEHAVE.map(([k]) => c.behave[k])]);
  rows.push(["AL", +c.alarm.at.slice(0, 2) * 60 + +c.alarm.at.slice(3), c.alarm.days]);
  for (const t of c.jokes) if (screenText(t)) rows.push(["JK", screenText(t)]);
  rows.push(...c.riddles.map(x => ["RD", screenText(x.q), screenText(x.a)]));
  for (const x of c.dates) if (screenText(x.label)) rows.push(["DT", x.month, x.day, screenText(x.label)]);
  c.bond.forEach((t, i) => rows.push(["L", i + 2, t.expression, t.move], ...t.phrases.map(p => ["LP", i + 2, screenText(p)])));
  rows.push(...c.care.items.map(x => ["Q", x.id, x.cat, ...M.effects.map(e => x[e]), x.expression, x.game, x.boost, screenText(x.name), screenText(x.text), x.sound]));
  rows.push(...c.care.drunk.map(t => ["QI", screenText(t)]));
  rows.push(...c.care.high.map(t => ["QH", screenText(t)]));
  return rows.map(r => r.join("\t") + "\n").join("");
}

/* ---------- stockage ---------- */
let dbp;
const db = () => dbp || (dbp = new Promise((ok, ko) => { const r = indexedDB.open("studio-compagnon", 1); r.onupgradeneeded = () => r.result.createObjectStore("kv"); r.onsuccess = () => ok(r.result); r.onerror = () => ko(r.error); }));
async function tx(mode, fn) { const d = await db(); return new Promise((ok, ko) => { const t = d.transaction("kv", mode); const out = fn(t.objectStore("kv")); t.oncomplete = () => ok(out && out.result !== undefined ? out.result : undefined); t.onerror = t.onabort = () => ko(new Error(t.error?.name === "QuotaExceededError" ? "plus de place sur le téléphone" : "stockage impossible")); }); }
const get = k => tx("readonly", s => s.get(k));
const range = p => IDBKeyRange.bound(p, p + "\uffff");
async function entries(prefix) { let keys, vals; await tx("readonly", s => { keys = s.getAllKeys(range(prefix)); vals = s.getAll(range(prefix)); }); return keys.result.map((k, i) => [k, vals.result[i]]); }
const ids = async () => (await entries("doc/")).map(e => e[0].slice(4));
const load = async id => { if (!ID_RE.test(id || "")) fail("identifiant de compagnon invalide"); const d = await get("doc/" + id); return d ? normalize(d) : fail("compagnon inconnu : " + id); };
const images = async id => Object.fromEntries((await entries(`img/${id}/`)).map(([k, v]) => [k.slice(id.length + 5), v]));
// Séquences fluides (marionnette ou modèle 3D) : une série par mode, comme seq2d / seq3d sur le PC.
const seqRoot = doc => `seq/${doc.id}/${doc.render}/`;
const seqImages = async doc => SEQ_MODES.includes(doc.render) ? Object.fromEntries((await entries(seqRoot(doc))).map(([k, v]) => [k.slice(seqRoot(doc).length), v])) : {};
function seqOf(doc, have) {
  const out = {};
  if (SEQ_MODES.includes(doc.render)) for (const n of Object.keys(doc.expressions)) { const [ms, names] = framesFor(doc, n, have); if (names.length && names[0].startsWith("r_")) out[n] = names; }
  return out;
}
async function backup(label) {
  const snap = await entries("doc/"); if (!snap.length) return "";
  snap.push(...await entries("img/"));
  const p = n => String(n).padStart(2, "0"), t = new Date();
  const base = `${t.getFullYear()}${p(t.getMonth() + 1)}${p(t.getDate())}-${p(t.getHours())}${p(t.getMinutes())}${p(t.getSeconds())}-${label.toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-+|-+$/g, "").slice(0, 30) || "x"}`;
  let name = base, n = 1; const old = await tx("readonly", s => s.getAllKeys(range("bk/")));
  while (old.includes("bk/" + name)) name = `${base}-${++n}`;
  await tx("readwrite", s => { s.put(snap, "bk/" + name); [...old].sort().slice(0, Math.max(0, old.length - 9)).forEach(k => s.delete(k)); });
  return name;
}

/* ---------- images ---------- */
const canvas = (w, h) => Object.assign(document.createElement("canvas"), { width: w, height: h });
async function decode(src, maxBytes, maxSide) {
  const blob = src instanceof Blob ? src : await (await fetch(src)).blob();
  if (blob.size > maxBytes) fail(`image trop lourde (${maxBytes / 1e6} Mo max)`);
  let bm; try { bm = await createImageBitmap(blob, { premultiplyAlpha: "none", colorSpaceConversion: "none" }); } catch { fail("image illisible"); }
  if (bm.width > maxSide || bm.height > maxSide) fail(`image trop grande (${maxSide} px max)`);
  const c = canvas(bm.width, bm.height).getContext("2d", { willReadFrequently: true }); c.drawImage(bm, 0, 0); bm.close();
  return c.getImageData(0, 0, c.canvas.width, c.canvas.height);
}
const toCanvas = im => { const c = canvas(im.width, im.height); c.getContext("2d").putImageData(im, 0, 0); return c; };
const toBlob = im => new Promise((ok, ko) => toCanvas(im).toBlob(b => b ? ok(b) : ko(new Error("image impossible à enregistrer")), "image/png"));
const dataUrl = blob => new Promise(ok => { const r = new FileReader(); r.onload = () => ok(r.result); r.readAsDataURL(blob); });
const blank = (w, h) => new ImageData(w, h);
function crop(im, x, y, w, h) { const o = blank(w, h); for (let j = 0; j < h; j++) { const sy = y + j; if (sy < 0 || sy >= im.height) continue; const a = Math.max(0, -x), b = Math.min(w, im.width - x); if (b > a) o.data.set(im.data.subarray((sy * im.width + x + a) * 4, (sy * im.width + x + b) * 4), (j * w + a) * 4); } return o; }
const opaque = im => { for (let i = 3; i < im.data.length; i += 4) if (im.data[i] < 255) return false; return true; };
function bbox(im, min) {
  let x0 = im.width, y0 = im.height, x1 = -1, y1 = -1;
  for (let y = 0; y < im.height; y++) for (let x = 0; x < im.width; x++) if (im.data[(y * im.width + x) * 4 + 3] > min) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; y1 = y; }
  return x1 < 0 ? null : [x0, y0, x1 + 1, y1 + 1];
}
function removeBackground(im, tol = 42, color) {
  const { width: w, height: h, data: d } = im, corners = [0, w - 1, (h - 1) * w, h * w - 1];
  const bg = color ? color.slice(0, 3) : [0, 1, 2].map(k => { const v = corners.map(i => d[i * 4 + k]).sort((a, b) => a - b); return (v[1] + v[2]) / 2; });
  const near = i => Math.abs(d[i * 4] - bg[0]) + Math.abs(d[i * 4 + 1] - bg[1]) + Math.abs(d[i * 4 + 2] - bg[2]) < tol * 3;
  const seen = new Uint8Array(w * h), stack = new Int32Array(w * h); let n = 0;
  const push = i => { if (!seen[i] && near(i)) { seen[i] = 1; stack[n++] = i; } };
  for (let x = 0; x < w; x++) { push(x); push((h - 1) * w + x); }
  for (let y = 0; y < h; y++) { push(y * w); push(y * w + w - 1); }
  while (n) { const i = stack[--n], x = i % w; if (x > 0) push(i - 1); if (x < w - 1) push(i + 1); if (i >= w) push(i - w); if (i < w * h - w) push(i + w); }
  const o = new ImageData(new Uint8ClampedArray(d), w, h);
  for (let i = 0; i < w * h; i++) if (seen[i]) o.data[i * 4 + 3] = 0;
  return o;
}
// Redimensionnement : Lanczos 3 en alpha prémultiplié (ou plus proche voisin pour le pixel art).
function resize(im, W, H, nearest) {
  const w = im.width, h = im.height, s = im.data;
  if (nearest) { const o = blank(W, H); for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) { const i = (Math.min(h - 1, ((y + .5) * h / H) | 0) * w + Math.min(w - 1, ((x + .5) * w / W) | 0)) * 4; o.data.set(s.subarray(i, i + 4), (y * W + x) * 4); } return o; }
  const sinc = x => x === 0 ? 1 : Math.sin(Math.PI * x) / (Math.PI * x);
  const weights = (n, N) => { const k = n / N, f = Math.max(1, k), r = 3 * f; return Array.from({ length: N }, (_, i) => { const c = (i + .5) * k, a = Math.max(0, Math.floor(c - r)), b = Math.min(n, Math.ceil(c + r)); const v = []; let sum = 0; for (let j = a; j < b; j++) { const x = (j + .5 - c) / f, q = Math.abs(x) < 3 ? sinc(x) * sinc(x / 3) : 0; v.push(q); sum += q; } return [a, v.map(q => q / sum)]; }); };
  const wx = weights(w, W), wy = weights(h, H), tmp = new Float32Array(W * h * 4);
  for (let y = 0; y < h; y++) for (let x = 0; x < W; x++) { const [a, v] = wx[x]; let r = 0, g = 0, b = 0, al = 0; for (let j = 0; j < v.length; j++) { const i = (y * w + a + j) * 4, q = v[j] * s[i + 3]; r += s[i] * q; g += s[i + 1] * q; b += s[i + 2] * q; al += q; } tmp.set([r, g, b, al], (y * W + x) * 4); }
  const o = blank(W, H);
  for (let y = 0; y < H; y++) { const [a, v] = wy[y]; for (let x = 0; x < W; x++) { let r = 0, g = 0, b = 0, al = 0; for (let j = 0; j < v.length; j++) { const i = ((a + j) * W + x) * 4; r += tmp[i] * v[j]; g += tmp[i + 1] * v[j]; b += tmp[i + 2] * v[j]; al += tmp[i + 3] * v[j]; }
    if (al > .5) o.data.set([r / al, g / al, b / al, al], (y * W + x) * 4); } }
  return o;
}
const fit = (im, side, nearest) => { const m = Math.max(im.width, im.height); if (m <= side) return im; const k = side / m; return resize(im, Math.max(1, Math.round(im.width * k)), Math.max(1, Math.round(im.height * k)), nearest); };
async function processImage(src, o) {
  let im = await decode(src, 12e6, 4000);
  if ((o.rmbg ?? true) && (o.color || opaque(im))) im = removeBackground(im, Math.trunc(o.tol ?? 42), o.color);
  if (o.trim ?? true) { const b = bbox(im, 8) || fail("l'image est entièrement transparente"); im = crop(im, b[0], b[1], b[2] - b[0], b[3] - b[1]); }
  return fit(im, Math.max(32, Math.min(466, Math.trunc(o.max_side ?? 400))), !!o.nearest);
}
async function record(im) { const b = bbox(im, 0) || [0, 0, 1, 1]; return { png: await toBlob(im), w: im.width, h: im.height, box: [b[2] - b[0], b[3] - b[1]] }; }

async function sliceSheet(b) {
  let im = await decode(b.image, 20e6, 6000);
  if (opaque(im)) im = removeBackground(im, Math.trunc(b.tol ?? 42), b.color);
  const { width: w, height: h, data: d } = im, N = w * h, gap = Math.max(0, Math.min(40, Math.trunc(b.gap ?? 6))), min = Math.max(16, Math.trunc(b.min ?? 24));
  const solid = new Uint8Array(N); for (let i = 0; i < N; i++) solid[i] = d[i * 4 + 3] > 16;
  const grown = new Uint8Array(solid);
  let front = []; for (let i = 0; i < N; i++) if (solid[i]) front.push(i);
  const around = (i, f) => { const x = i % w; if (x > 0) f(i - 1); if (x < w - 1) f(i + 1); if (i >= w) f(i - w); if (i < N - w) f(i + w); };
  for (let g = 0; g < gap; g++) { const next = []; for (const i of front) around(i, j => { if (!grown[j]) { grown[j] = 1; next.push(j); } }); front = next; }
  const lab = new Int32Array(N), boxes = []; let n = 0;
  for (let s = 0; s < N; s++) {
    if (!grown[s] || lab[s]) continue;
    lab[s] = ++n; const st = [s], px = []; let X0 = w, Y0 = h, X1 = 0, Y1 = 0;
    while (st.length) { const i = st.pop(), x = i % w, y = (i / w) | 0; X0 = Math.min(X0, x); X1 = Math.max(X1, x); Y0 = Math.min(Y0, y); Y1 = Math.max(Y1, y); if (solid[i]) px.push(i); around(i, j => { if (grown[j] && !lab[j]) { lab[j] = n; st.push(j); } }); }
    if (Y1 - Y0 + 1 < min || X1 - X0 + 1 < min || px.length < Math.floor(min * min / 3)) continue;
    let x0 = w, y0 = h, x1 = 0, y1 = 0; for (const i of px) { const x = i % w, y = (i / w) | 0; x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); }
    const c = blank(x1 - x0 + 1, y1 - y0 + 1); for (const i of px) c.data.set(d.subarray(i * 4, i * 4 + 4), (((i / w) | 0) - y0) * c.width * 4 + (i % w - x0) * 4);
    boxes.push({ x: x0, y: y0, c });
    if (boxes.length > 120) fail("trop de pièces trouvées : monte la distance de regroupement");
  }
  if (!boxes.length) fail("aucune pièce trouvée : baisse la tolérance ou la distance de regroupement");
  const hs = boxes.map(t => t.c.height).sort((a, b) => a - b), med = (hs[(hs.length - 1) >> 1] + hs[hs.length >> 1]) / 2, row = t => Math.round(t.y / Math.max(1, med * .8));
  boxes.sort((a, b) => row(a) - row(b) || a.x - b.x);
  return { pieces: await Promise.all(boxes.map(async t => ({ x: t.x, y: t.y, w: t.c.width, h: t.c.height, image: await dataUrl(await toBlob(t.c)) }))) };
}
// Retire le liseré de la couleur du fond sur les 2 derniers pixels du bord (comme studio/images.py).
function defringe(im, bg) {
  const { width: w, height: h, data: d } = im, n = w * h;
  let inner = new Uint8Array(n); for (let i = 0; i < n; i++) inner[i] = d[i * 4 + 3] > 8;
  for (let pass = 0; pass < 2; pass++) { const o = new Uint8Array(n); for (let y = 1; y < h - 1; y++) for (let x = 1; x < w - 1; x++) { const i = y * w + x; o[i] = inner[i] && inner[i - 1] && inner[i + 1] && inner[i - w] && inner[i + w]; } inner = o; }
  const from = new Int32Array(n).fill(-1); let front = [];
  for (let i = 0; i < n; i++) if (inner[i]) { from[i] = i; front.push(i); }
  for (let step = 0; step < 6 && front.length; step++) {
    const next = [];
    for (const i of front) { const x = i % w; for (const j of [x > 0 ? i - 1 : -1, x < w - 1 ? i + 1 : -1, i - w, i + w]) if (j >= 0 && j < n && from[j] < 0 && d[j * 4 + 3] > 8) { from[j] = from[i]; next.push(j); } }
    front = next;
  }
  for (let i = 0; i < n; i++) {
    const j = from[i]; if (j < 0 || inner[i] || d[i * 4 + 3] <= 8) continue;
    let dot = 0, len = 0; for (let k = 0; k < 3; k++) { const way = bg[k] - d[j * 4 + k]; dot += (d[i * 4 + k] - d[j * 4 + k]) * way; len += way * way; }
    if (dot / Math.max(len, 1) > .15) for (let k = 0; k < 3; k++) d[i * 4 + k] = d[j * 4 + k];
  }
  return im;
}
async function gridSheet(b) {
  const im = await decode(b.image, 20e6, 6000), cl = v => Math.max(1, Math.min(8, Math.trunc(v)));
  const cols = cl(b.cols ?? 4), rows = cl(b.rows ?? 2), count = Math.max(1, Math.min(cols * rows, Math.trunc(b.count ?? cols * rows)));
  const op = opaque(im), cw = Math.floor(im.width / cols), ch = Math.floor(im.height / rows);
  const ground = [...im.data.slice(0, 3)];
  let cells = Array.from({ length: count }, (_, i) => { let c = crop(im, i % cols * cw, Math.floor(i / cols) * ch, cw, ch); if (!op) return c; c = removeBackground(c, Math.trunc(b.tol ?? 42), b.color); return b.defringe ? defringe(c, ground) : c; });
  if (b.stabilize ?? true) cells = cells.map(c => {
    const box = bbox(c, 16); if (!box) return c;
    const ymin = box[1], ymax = box[3] - 1, from = ymax - Math.floor((ymax - ymin) / 5); let a = cw, z = -1;
    for (let y = from; y <= ymax; y++) for (let x = 0; x < cw; x++) if (c.data[(y * cw + x) * 4 + 3] > 16) { a = Math.min(a, x); z = Math.max(z, x); }
    const dx = Math.floor(cw / 2) - Math.floor((a + z) / 2), dy = ch - 1 - ymax - Math.floor(ch / 50);
    return crop(c, -dx, -dy, cw, ch);
  });
  const side = Math.max(cw, ch);
  return { pieces: await Promise.all(cells.map(async c => { let o = crop(c, -Math.floor((side - cw) / 2), -(side - ch), side, side); if (side > 1024) o = resize(o, 1024, 1024, b.nearest); return dataUrl(await toBlob(o)); })) };
}

/* ---------- zip ---------- */
const CRC = Uint32Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; k++) n = n & 1 ? 0xEDB88320 ^ (n >>> 1) : n >>> 1; return n >>> 0; });
const crc32 = u => { let c = ~0; for (let i = 0; i < u.length; i++) c = CRC[(c ^ u[i]) & 255] ^ (c >>> 8); return ~c >>> 0; };
const pipe = async (u, stream) => new Uint8Array(await new Response(new Blob([u]).stream().pipeThrough(stream)).arrayBuffer());
const enc = s => new TextEncoder().encode(s);
async function zip(files) {
  const parts = [], central = []; let off = 0;
  for (const [name, raw] of files) {
    const n = enc(name), comp = await pipe(raw, new CompressionStream("deflate-raw")), crc = crc32(raw);
    const h = new DataView(new ArrayBuffer(30)); h.setUint32(0, 0x04034b50, true); h.setUint16(4, 20, true); h.setUint16(6, 0x800, true); h.setUint16(8, 8, true); h.setUint16(12, 0x21, true); h.setUint32(14, crc, true); h.setUint32(18, comp.length, true); h.setUint32(22, raw.length, true); h.setUint16(26, n.length, true);
    const c = new DataView(new ArrayBuffer(46)); c.setUint32(0, 0x02014b50, true); c.setUint16(4, 20, true); new Uint8Array(c.buffer).set(new Uint8Array(h.buffer, 4, 26), 6); c.setUint32(42, off, true);
    parts.push(h, n, comp); central.push(c, n); off += 30 + n.length + comp.length;
  }
  const size = central.reduce((t, x) => t + x.byteLength, 0), e = new DataView(new ArrayBuffer(22));
  e.setUint32(0, 0x06054b50, true); e.setUint16(8, files.length, true); e.setUint16(10, files.length, true); e.setUint32(12, size, true); e.setUint32(16, off, true);
  return new Blob([...parts, ...central, e], { type: "application/zip" });
}
async function unzip(u, maxFiles = 1500, maxTotal = 150e6) {
  const bad = () => fail("ce fichier n'est pas une archive .zip valide"), v = new DataView(u.buffer, u.byteOffset, u.byteLength);
  let e = u.length - 22; while (e >= 0 && v.getUint32(e, true) !== 0x06054b50) e--; if (e < 0) bad();
  const count = v.getUint16(e + 10, true); let p = v.getUint32(e + 16, true), total = 0; const out = new Map();
  if (count > maxFiles) fail("archive trop volumineuse");
  for (let i = 0; i < count; i++) {
    if (p + 46 > u.length || v.getUint32(p, true) !== 0x02014b50) bad();
    const method = v.getUint16(p + 10, true), csize = v.getUint32(p + 20, true), size = v.getUint32(p + 24, true), nl = v.getUint16(p + 28, true), skip = nl + v.getUint16(p + 30, true) + v.getUint16(p + 32, true), lo = v.getUint32(p + 42, true);
    const name = new TextDecoder().decode(u.subarray(p + 46, p + 46 + nl)); p += 46 + skip;
    if (name.endsWith("/")) continue;
    total += size; if (total > maxTotal) fail("archive trop volumineuse");
    const start = lo + 30 + v.getUint16(lo + 26, true) + v.getUint16(lo + 28, true), data = u.subarray(start, start + csize);
    if (method !== 0 && method !== 8) bad();
    const raw = method ? await pipe(data, new DecompressionStream("deflate-raw")).catch(bad) : data.slice();
    if (raw.length !== size) bad();
    out.set(name, raw);
  }
  return out;
}

/* ---------- profils ---------- */
async function freeId(wanted) {
  let base = wanted.toLowerCase().replace(/[^\x00-\x7f]/g, "").replace(/[^a-z0-9]+/g, "_").replace(/^_+|_+$/g, "").slice(0, 17);
  if (!ID_RE.test(base)) base = "compagnon";
  const have = await ids(); let c = base, n = 1; while (have.includes(c)) c = `${base}_${++n}`;
  return c;
}
const setActive = id => tx("readwrite", s => s.put(id, "active"));
async function active() { const cur = await get("active"), all = await ids(); return all.includes(cur) ? cur : all.includes("generic") ? "generic" : all[0] || ""; }
async function store(doc, imgs, replace) {
  await tx("readwrite", s => { if (replace) s.delete(range(`img/${doc.id}/`)); s.put(doc, "doc/" + doc.id); for (const [n, r] of Object.entries(imgs)) s.put(r, `img/${doc.id}/${n}`); });
}
async function exportZip(id) {
  const doc = await load(id), files = [["companion.json", enc(JSON.stringify(doc, null, 1))]];
  for (const [n, r] of Object.entries(await images(id))) files.push([`sprites/${n}.png`, new Uint8Array(await r.png.arrayBuffer())]);
  const pup = await get("pup/" + id);
  if (pup) {
    files.push(["marionnette/marionnette.json", enc(JSON.stringify(pup.data))]);
    for (const [n, blob] of Object.entries(pup.images)) files.push([`marionnette/${n}.png`, new Uint8Array(await blob.arrayBuffer())]);
  }
  files.push(["LISEZMOI.txt", enc(`Compagnon « ${doc.name} ».\nStudio Compagnon > Compagnons > Importer une archive.\nStudio Compagnon © 2026 RaphaelGrj - R-Bot. Tes images restent à toi.\n${doc.private ? "PRIVÉ : usage personnel, ne pas publier.\n" : ""}`)]);
  return zip(files);
}
async function importZip(bytes, mode) {
  if (bytes.length > 60e6) fail("fichier trop lourd (60 Mo max)");
  const files = await unzip(bytes), pngs = [], pupImages = {};
  let pupData = null;
  for (const [n, raw] of files) { if (n === "companion.json" || n === "LISEZMOI.txt") continue;
    if (n === "marionnette/marionnette.json") { try { if (raw.length > 200000) throw 0; pupData = JSON.parse(new TextDecoder("utf-8", { fatal: true }).decode(raw)); } catch { fail("marionnette illisible"); } continue; }
    const p = /^marionnette\/([a-z0-9_]{1,40})\.png$/.exec(n);
    if (p && PUPPET_IMAGE.test(p[1])) { if (raw.length > 4e6 || raw[0] !== 0x89 || raw[1] !== 0x50 || Object.keys(pupImages).length >= 40) fail("image de marionnette invalide"); pupImages[p[1]] = new Blob([raw], { type: "image/png" }); continue; } const m = /^sprites\/([a-z][a-z0-9_]{0,30})\.png$/.exec(n) || fail(`archive refusée : fichier inattendu « ${n.slice(0, 60)} »`); pngs.push([m[1], raw]); }
  if (!files.has("companion.json")) fail("ce n'est pas une archive de compagnon (companion.json manquant)");
  let parsed; try { parsed = JSON.parse(new TextDecoder("utf-8", { fatal: true }).decode(files.get("companion.json"))); } catch { fail("companion.json illisible"); }
  const doc = normalize(parsed), imgs = {};
  for (const [n, raw] of pngs) {
    try { if (raw[0] !== 0x89 || raw[1] !== 0x50) throw 0; const im = await decode(new Blob([raw], { type: "image/png" }), 12e6, 1000), b = bbox(im, 0) || [0, 0, 1, 1]; imgs[n] = { png: new Blob([raw], { type: "image/png" }), w: im.width, h: im.height, box: [b[2] - b[0], b[3] - b[1]] }; }
    catch { fail("image invalide ou trop grande (1000 px max) : " + n); }
  }
  let id = doc.id; const have = await ids();
  if (have.includes(id)) {
    if (mode === "ask") return { conflict: true, id, name: doc.name };
    if (mode === "new") { id = await freeId(id); const names = new Set(await Promise.all(have.map(async i => (await load(i)).name))); const base = cut(doc.name, 25); for (let k = 2; names.has(doc.name); k++) doc.name = `${base} (${k})`; }
    else if (mode !== "replace") fail("choix d'import inconnu");
  }
  await backup("avant-import-" + id);
  doc.id = id; await store(doc, imgs, true);
  if (pupData) await tx("readwrite", s => s.put({ data: pupData, images: pupImages }, "pup/" + id));
  await setActive(id);
  return { id };
}

/* ---------- carte : même format que tools/build_device.py, puis un seul fichier à envoyer ---------- */
// Palette de 256 couleurs par découpage médian sur les couleurs en RGB565.
function quantize(d, n) {
  const hist = new Map();
  for (let i = 0; i < n; i++) if (d[i * 4 + 3] >= 8) { const k = (d[i * 4] >> 3) << 11 | (d[i * 4 + 1] >> 2) << 5 | d[i * 4 + 2] >> 3; hist.set(k, (hist.get(k) || 0) + 1); }
  const ch = [k => (k >> 11) * 2, k => (k >> 5) & 63, k => (k & 31) * 2], stats = box => { let best = 0, range = -1; ch.forEach((f, c) => { let lo = 99, hi = -1; for (const [k] of box) { const v = f(k); if (v < lo) lo = v; if (v > hi) hi = v; } if (hi - lo > range) { range = hi - lo; best = c; } }); return { box, c: best, range, count: box.reduce((t, x) => t + x[1], 0) }; };
  const boxes = [stats([...hist])];
  while (boxes.length < 256) {
    let pick = -1, score = 0; boxes.forEach((b, i) => { if (b.box.length > 1 && b.range * Math.sqrt(b.count) > score) { score = b.range * Math.sqrt(b.count); pick = i; } }); if (pick < 0) break;
    const b = boxes[pick], f = ch[b.c]; b.box.sort((p, q) => f(p[0]) - f(q[0])); let acc = 0, i = 0; while (i < b.box.length - 1 && acc < b.count / 2) acc += b.box[i++][1];
    boxes.splice(pick, 1, stats(b.box.slice(0, i)), stats(b.box.slice(i)));
  }
  const pal = new Uint16Array(256), index = new Map();
  boxes.forEach((b, i) => { let r = 0, g = 0, bl = 0; for (const [k, c] of b.box) { r += (k >> 11) * c; g += ((k >> 5) & 63) * c; bl += (k & 31) * c; index.set(k, i); } if (b.count) pal[i] = Math.round(r / b.count) << 11 | Math.round(g / b.count) << 5 | Math.round(bl / b.count); });
  return { pal, index };
}
function packSprite(im) {
  const cw = im.width, ch = im.height, b = bbox(im, 0) || [0, 0, 1, 1], part = crop(im, b[0], b[1], b[2] - b[0], b[3] - b[1]), d = part.data, n = part.width * part.height;
  const { pal, index } = quantize(d, n), out = new Uint8Array(12 + 512 + n + Math.ceil(n / 2)), v = new DataView(out.buffer);
  [cw, ch, b[0], b[1], part.width, part.height].forEach((x, i) => v.setUint16(i * 2, x, true));
  pal.forEach((c, i) => v.setUint16(12 + i * 2, c, true));
  for (let i = 0; i < n; i++) {
    out[524 + i] = index.get((d[i * 4] >> 3) << 11 | (d[i * 4 + 1] >> 2) << 5 | d[i * 4 + 2] >> 3) || 0;
    out[524 + n + (i >> 1)] |= Math.floor((d[i * 4 + 3] + 8) / 17) << ((i & 1) * 4);
  }
  return out;
}
function cpk(files) {
  const parts = [enc("CPK1")];
  for (const [name, data] of files) { const len = new DataView(new ArrayBuffer(4)); len.setUint32(0, data.length, true); parts.push(new Uint8Array([name.length]), enc(name), len, data); }
  parts.push(new Uint8Array([0]));
  return new Blob(parts, { type: "application/octet-stream" });
}
function normalizeHome(h, ex) {          // même règles que studio/model.py (normalize_home)
  h = h && typeof h === "object" ? h : {};
  const text = (v, n) => Array.from(String(v || "").replace(/[\t\r\n]+/g, " ").trim()).slice(0, n).join("");
  const url = String(h.url || "").trim().replace(/\/+$/, "").slice(0, 80), seen = new Set(EV);
  const out = { enabled: !!h.enabled, url: /^http:\/\/[A-Za-z0-9.\-]+(:\d{1,5})?$/.test(url) ? url : "", reactions: [], actions: [] };
  for (const r of (h.reactions || []).slice(0, 20)) {
    const id = String(r.id || "");
    if (!/^[a-z][a-z0-9_]{0,30}$/.test(id) || seen.has(id)) continue;
    seen.add(id);
    out.reactions.push({ id, label: text(r.label, 30) || id, expression: Object.hasOwn(ex, r.expression) ? r.expression : "neutre",
      sound: M.sounds.includes(r.sound) ? r.sound : "none", move: MOVE_IDS.includes(r.move) ? r.move : "immobile", text: text(r.text, 90) });
  }
  for (const a of (h.actions || []).slice(0, 8)) {
    const hook = String(a.webhook || "").trim();
    out.actions.push({ on: a.on === "menu" || EV.includes(a.on) ? a.on : "menu", label: text(a.label, 24), webhook: /^[A-Za-z0-9_-]{1,64}$/.test(hook) ? hook : "" });
  }
  const ENTITY = /^[a-z_]{1,30}\.[a-z0-9_]{1,64}$/, ent = v => { const i = String(v || "").trim().toLowerCase(); return ENTITY.test(i) ? i : ""; };
  out.entities = (Array.isArray(h.entities) ? h.entities : []).slice(0, 14).filter(e => e && typeof e === "object").map(e => ({ id: ent(e.id), name: text(e.name, 12) }));
  out.progress = ent(h.progress);
  out.progress_name = text(h.progress_name, 12);
  out.progress_state = ent(h.progress_state);
  out.progress_time = ent(h.progress_time);
  out.room = ent(h.room);
  out.room_name = text(h.room_name, 12);
  out.todo = ent(h.todo);
  out.calendar = ent(h.calendar);
  const keys = new Set(); let total = 0; out.rooms = [];
  for (const r of (Array.isArray(h.rooms) ? h.rooms : []).slice(0, 8)) {
    if (!r || typeof r !== "object" || Array.isArray(r)) continue;
    let key = String(r.key || "");
    if (!/^p[0-9]{1,3}$/.test(key) || keys.has(key)) { let i = 0; while (keys.has("p" + i)) i++; key = "p" + i; }
    keys.add(key);
    const items = (Array.isArray(r.entities) ? r.entities : []).slice(0, Math.min(16, 64 - total)).filter(e => e && typeof e === "object").map(e => ({ id: ent(e.id), name: text(e.name, 12) }));
    total += items.length;
    out.rooms.push({ key, name: text(r.name, 14), entities: items });
  }
  out.night = ent(h.night);
  out.person = ent(h.person);
  out.watch = (Array.isArray(h.watch) ? h.watch : []).slice(0, 8).filter(w => w && typeof w === "object" && !Array.isArray(w)).map(w => ({ id: ent(w.id), op: ["=", ">", "<"].includes(w.op) ? w.op : "=",
    value: text(w.value, 24), minutes: Math.max(0, Math.min(720, Math.round(+w.minutes) || 0)), text: text(w.text, 90) }));
  return out;
}
function homeFile(c) {
  const h = c.home, rows = [["H", +h.enabled, h.url], ...h.reactions.map(r => ["HR", r.id, r.expression, r.sound, r.move, screenText(r.text)]),
    ...h.actions.filter(a => a.webhook).map(a => ["HA", a.on, a.webhook, screenText(a.label) || a.webhook])];
  for (const e of h.entities) if (e.id) rows.push(["HE", e.id, screenText(e.name) || e.id.split(".")[1].slice(0, 12)]);
  for (const r of h.rooms) {
    rows.push(["HZ", r.key, screenText(r.name) || r.key]);
    for (const e of r.entities) if (e.id) rows.push(["ZE", e.id, screenText(e.name) || e.id.split(".")[1].slice(0, 12)]);
  }
  if (h.progress) { const more = [h.progress_state, h.progress_time]; while (more.length && !more[more.length - 1]) more.pop();
    rows.push(["HP", h.progress, screenText(h.progress_name) || (c.lang === "en" ? "Print" : "Impression"), ...more]); }
  if (h.room) rows.push(["HT", h.room, screenText(h.room_name) || (c.lang === "en" ? "Room" : "Pièce")]);
  if (h.todo) rows.push(["HL", h.todo]);
  if (h.calendar) rows.push(["HC", h.calendar]);
  if (h.night) rows.push(["HN", h.night]);
  if (h.person) rows.push(["HO", h.person]);
  rows.push(...h.watch.filter(w => w.id && w.value && w.text).map(w => ["HW", w.id, w.op, w.value, w.minutes, screenText(w.text)]));
  return rows.map(r => r.join("\t") + "\n").join("");
}
async function devicePack(id, settings, have) {
  const c = await load(id);
  if (settings) return { name: `maison-${c.id}.cpk`, blob: cpk([["/h.txt", enc(homeFile(c))]]), images: 0, size: 0 };
  const imgs = await images(id), base = M.sizes[c.style][c.view][0], side = imageSide(c);
  const all = { ...imgs, ...await seqImages(c) }, have_ = new Set(Object.keys(all));
  const used = [...new Set(Object.keys(c.expressions).flatMap(n => cardFrames(c, n, have_)[1]))].sort();
  const files = [];
  let extra = 0;
  for (const n of imageNames(c)) {      // objets, menu, jauges : l'image du compagnon, sinon celle de départ
    const src = imgs[n] ? imgs[n].png : M.icons[n];
    if (src) { files.push(["/s/" + n + ".spr", packSprite(fit(await decode(src, 12e6, 1000), 128))]); extra++; }
  }
  // Si ça dépasse, les images du personnage sont un peu réduites (et agrandies à l'écran).
  const room = c.sd ? Infinity : BLOCK - 32768 - files.reduce((t, f) => t + blocks(f[1].length), 0);
  let zoom = 1;
  for (;;) {
    const body = []; let size = 0;
    for (const n of used) {
      const src = await decode(all[n].png, 12e6, 1000);
      const big = Math.max(src.width, src.height), target = side > base ? (big >= base ? side : Math.round(big * side / base)) : Math.max(1, Math.round(Math.min(base, big) * zoom));
      const k = target / big, out = big === target ? src : resize(src, Math.max(1, Math.round(src.width * k)), Math.max(1, Math.round(src.height * k)), c.style === "pixel");
      const data = packSprite(out);
      body.push(["/s/" + n + ".spr", data]); size += blocks(data.length);
    }
    if (size <= room) { files.unshift(...body); break; }
    zoom *= Math.sqrt(Math.max(room, 0) / size) * 0.995;
    if (zoom < 0.7) fail(`trop d'images pour la carte, même réduites. Retires-en (maximum ${(BLOCK / 1048576).toFixed(1)} Mo).`);
  }
  files.push(["/h.txt", enc(homeFile(c))]);
  files.push(["/c.txt", enc(deviceFile(c, have_, zoom * side / base))]);    // en dernier : un envoi coupé ne laisse pas un compagnon à moitié
  if (c.sd) files.unshift(["/sd.txt", enc(c.id.slice(0, 16))]);   // en premier : la carte range tout dans son dossier de la microSD
  if (have && ("/sd.txt" in have) !== c.sd) have = null;   // le rangement change : tout repart
  const total = files.reduce((t, f) => t + f[1].length, 0);
  if (have) {                          // mise à jour : seulement ce que la carte n'a pas, et la liste de ce qu'il faut garder
    const head = files.filter(([n]) => n === "/sd.txt"), changed = files.filter(([n, d]) => n !== "/sd.txt" && have[n] !== crc32(d));
    const keep = enc(c.id + "\n" + files.map(f => f[0]).join("\n"));
    return { name: `maj-${c.id}.cpk`, blob: cpk([...head, ["/sync.txt", keep], ...changed]), images: changed.filter(f => f[0].startsWith("/s/")).length, size: changed.reduce((t, f) => t + f[1].length, 0), changed: head.length + changed.length };
  }
  return { name: `compagnon-${c.id}.cpk`, blob: cpk(files), images: used.length + extra, size: total };
}

/* ---------- état et routes ---------- */
const urls = new Map();   // "id/nom" -> [blob, url]
async function state() {
  const profiles = [];
  for (const id of await ids()) {
    const d = await load(id), imgs = await images(id), need = Object.entries(M.views[d.view]).filter(x => x[1] === 1).map(x => x[0]);
    profiles.push({ id, name: d.name, description: d.description, private: d.private, accent: d.accent, sprites: Object.keys(imgs).length,
      done: need.filter(n => d.expressions[n].frames.some(f => imgs[M.prefix[d.view] + f])).length, need: need.length });
  }
  const id = await active(), doc = id ? await load(id) : null, imgs = id ? await images(id) : {};
  const seqs = doc ? await seqImages(doc) : {}, shown = { ...imgs };
  for (const [n, r] of Object.entries(seqs)) shown[`seq/${doc.render}/${n}`] = r;
  for (const [k, [, u]] of urls) if (!k.startsWith(id + "/") || !shown[k.slice(id.length + 1)]) { URL.revokeObjectURL(u); urls.delete(k); }
  for (const [n, r] of Object.entries(shown)) { const k = id + "/" + n, old = urls.get(k); if (!old || old[0].size !== r.png.size || old[2] !== r.t) { if (old) URL.revokeObjectURL(old[1]); urls.set(k, [r.png, URL.createObjectURL(r.png), r.t]); } }
  let budget = null;
  if (doc) { const side = M.sizes[doc.style][doc.view][0]; let used = 32768;
    const all = { ...imgs, ...seqs }, have_ = new Set(Object.keys(all));
    for (const n of Object.keys(doc.expressions)) for (const f of cardFrames(doc, n, have_)[1]) { const r = all[f]; if (r) { const k = Math.min(1, side / Math.max(r.w, r.h)); used += blocks(Math.trunc(r.box[0] * k * r.box[1] * k * 1.5) + 526); } }
    for (const n of imageNames(doc)) { if (imgs[n]) { const r = imgs[n], k = Math.min(1, 128 / Math.max(r.w, r.h)); used += blocks(Math.trunc(r.box[0] * k * r.box[1] * k * 1.5) + 526); } else if (M.icons[n]) used += blocks(128 * 128 * 1.5 + 526); }
    budget = { total: Math.trunc(BLOCK), used, sd: !!doc.sd }; }
  const backups = (await tx("readonly", s => s.getAllKeys(range("bk/")))).map(k => k.slice(3)).sort().reverse();
  return { profiles, active: id, doc, sprites: Object.keys(imgs).sort().map(n => ({ name: n, w: imgs[n].w, h: imgs[n].h })), budget, seq: doc ? seqOf(doc, new Set(Object.keys(seqs))) : {}, model: M, tools: {}, backups };
}
const spriteName = n => typeof n === "string" && NAME_RE.test(n) ? n : fail("nom d'image invalide : minuscules, chiffres et _, commence par une lettre");
// Enregistre des animations fluides : {animation: [[origine, Blob]]}, à la place des précédentes.
async function writeSequences(doc, anims) {
  if (!SEQ_MODES.includes(doc.render)) fail("choisis d'abord « Animation 2D (rig) » ou « Animation 3D » dans l'onglet Images");
  const side = imageSide(doc), ready = [];
  for (const [n, items] of Object.entries(anims)) {
    if (!items.length || items.length > SEQ_MAX) fail(`« ${n} » : de 1 à ${SEQ_MAX} images`);
    for (const [k, [origin, blob]] of items.entries()) {
      let im; try { const head = new Uint8Array(await blob.slice(0, 2).arrayBuffer()); if (head[0] !== 0x89 || head[1] !== 0x50) throw 0; im = await decode(blob, 2e6, 1000); } catch { fail("image invalide ou trop grande (1000 px max) : " + origin); }
      if (Math.max(im.width, im.height) > side) { const z = side / Math.max(im.width, im.height); im = resize(im, Math.max(1, Math.round(im.width * z)), Math.max(1, Math.round(im.height * z)), doc.style === "pixel"); }
      ready.push([seqName(doc.view, n, k), { ...await record(im), t: Date.now() }]);
    }
  }
  const have = new Set(Object.keys(await seqImages(doc))), old = Object.keys(anims).flatMap(n => framesFor(doc, n, have)[1].filter(f => have.has(f)));
  await tx("readwrite", s => { for (const f of old) s.delete(seqRoot(doc) + f); for (const [f, r] of ready) s.put(r, seqRoot(doc) + f); });
  return { animations: Object.keys(anims).length, images: ready.length };
}
async function seqImport(b) {          // archive de tools/rendu_3d.py : un dossier par animation
  const doc = await load(b.id), bytes = new Uint8Array(await (await fetch(b.zip)).arrayBuffer());
  if (bytes.length > 150e6) fail("fichier trop lourd (150 Mo max)");
  const found = {}; let ignored = 0;
  for (const [name, raw] of await unzip(bytes, 2500, 300e6)) {
    const m = /(?:^|\/)([a-z][a-z0-9_]{0,30})\/(\d{1,5})\.png$/.exec(name);
    if (m && Object.hasOwn(doc.expressions, m[1]) && seqName(doc.view, m[1], 0).length <= 35) (found[m[1]] ||= []).push([+m[2], name.slice(0, 60), new Blob([raw], { type: "image/png" })]);
    else ignored++;
  }
  if (!Object.keys(found).length) fail("aucune animation reconnue dans cette archive (dossiers attendus : neutre/, marche/, parle/...)");
  for (const [n, l] of Object.entries(found)) { if (l.length > SEQ_MAX) fail(`« ${n} » : ${l.length} images, ${SEQ_MAX} au maximum`); found[n] = l.sort((a, b) => a[0] - b[0]).map(x => [x[1], x[2]]); }
  return { ...await writeSequences(doc, found), ignored };
}
const PUPPET_IMAGE = /^(face|droite|gauche|dos|diag_d|diag_g)(__[a-z0-9_]{1,30})?$/;
async function puppetSave(b) {
  const doc = await load(b.id), text_ = JSON.stringify(b.data || {});
  if (text_.length > 200000) fail("marionnette trop grande");
  const images_ = {};
  for (const [name, url] of Object.entries(b.images || {})) {
    if (!PUPPET_IMAGE.test(name) || Object.keys(images_).length >= 40) fail("nom d'image invalide");
    images_[name] = await (await fetch(url)).blob();
    if (images_[name].size > 4e6) fail("image trop lourde");
  }
  await tx("readwrite", s => s.put({ data: JSON.parse(text_), images: images_ }, "pup/" + doc.id));
}
async function puppetGet(b) {
  const doc = await load(b.id), p = await get("pup/" + doc.id), images_ = {};
  for (const [n, blob] of Object.entries(p?.images || {})) images_[n] = await dataUrl(blob);
  return { data: p?.data || null, images: images_ };
}
const POST = {
  "/api/seq/import": seqImport,
  "/api/seq/save": async b => {
    const doc = await load(b.id), anims = {};
    for (const [n, list] of Object.entries(b.anims || {})) {
      if (!Object.hasOwn(doc.expressions, n) || seqName(doc.view, n, 0).length > 35) fail("animation inconnue : " + n.slice(0, 30));
      anims[n] = await Promise.all(list.slice(0, SEQ_MAX + 1).map(async (u, k) => [`${n} ${k}`, await (await fetch(u)).blob()]));
    }
    return writeSequences(doc, anims);
  },
  "/api/seq/delete": async b => { const doc = await load(b.id); if (SEQ_MODES.includes(doc.render)) await tx("readwrite", s => s.delete(range(seqRoot(doc)))); },
  "/api/puppet/get": puppetGet, "/api/puppet/save": puppetSave,
  "/api/new": async b => {
    const name = String(b.name ?? "").trim(); if (!name) fail("donne un nom au compagnon");
    const id = await freeId(name), src = b.source ? await load(b.source) : null, imgs = b.source ? await images(b.source) : {};
    await backup("avant-nouveau-" + id);
    const doc = src || normalize({ format: 1, id, name });
    Object.assign(doc, { id, name: cut(name, 30), private: !!(b.private ?? (src ? doc.private : false)) });
    if (b.lang === "fr" || b.lang === "en") doc.lang = b.lang;
    await store(normalize(doc), imgs, true);
    if (b.source) {
      const pup = await get("pup/" + b.source), seqs = await entries(`seq/${b.source}/`);
      await tx("readwrite", s => { if (pup) s.put(pup, "pup/" + id); for (const [k, v] of seqs) s.put(v, `seq/${id}/` + k.slice(b.source.length + 5)); });
    }
    await setActive(id); return { id };
  },
  "/api/select": async b => { await load(b.id); await setActive(b.id); },
  "/api/delete": async b => { await load(b.id); if ((await ids()).length < 2) fail("garde au moins un compagnon"); await backup("avant-suppression-" + b.id); await tx("readwrite", s => { s.delete("doc/" + b.id); s.delete("pup/" + b.id); s.delete(range(`img/${b.id}/`)); s.delete(range(`seq/${b.id}/`)); }); },
  "/api/save": async b => { const cur = await load(b.id), doc = normalize({ ...b.doc, format: 1, id: cur.id }); await backup("modif-" + cur.id); await tx("readwrite", s => s.put(doc, "doc/" + cur.id)); },
  "/api/export": async b => { await load(b.id); const t = new Date(); return { name: `compagnon-${b.id}-${t.getFullYear()}${String(t.getMonth() + 1).padStart(2, "0")}${String(t.getDate()).padStart(2, "0")}.zip`, blob: await exportZip(b.id) }; },
  "/api/import": async b => importZip(new Uint8Array(await (await fetch(b.zip)).arrayBuffer()), b.mode || "ask"),
  "/api/sprites": async b => {
    await load(b.id); if (!b.files?.length || b.files.length > 120) fail("entre 1 et 120 images");
    const done = {}; for (const f of b.files) done[spriteName(f.name)] = { ...await record(await processImage(f.image, b)), t: Date.now() };
    await backup("images-" + b.id);
    await tx("readwrite", s => { for (const [n, r] of Object.entries(done)) s.put(r, `img/${b.id}/${n}`); });
    return { done: Object.keys(done) };
  },
  "/api/sprite/preview": async b => { const im = await processImage(b.image, b); return { image: await dataUrl(await toBlob(im)), size: [im.width, im.height] }; },
  "/api/sprite/delete": async b => { await load(b.id); const k = `img/${b.id}/${spriteName(b.name)}`; if (!await get(k)) fail("image inconnue"); await backup("suppression-" + b.name); await tx("readwrite", s => s.delete(k)); },
  "/api/slice": sliceSheet, "/api/grid": gridSheet,
  "/api/backup": async () => ({ name: await backup("manuel") }),
  "/api/restore": async b => { const snap = await get("bk/" + b.name); if (!snap) fail("sauvegarde introuvable"); await backup("avant-restauration"); await tx("readwrite", s => { s.delete(range("doc/")); s.delete(range("img/")); for (const [k, v] of snap) s.put(v, k); }); },
  "/api/pack": b => devicePack(b.id, b.settings, b.have),
};
// Première ouverture : on installe le compagnon public livré avec l'appli.
let ready;
const init = () => ready || (ready = (async () => { navigator.storage?.persist?.(); if (!(await ids()).length) await importZip(new Uint8Array(await (await fetch("https://raphaelgrj.github.io/IA-Compagnon/site/appli/generic.zip?v=d206f91896")).arrayBuffer()), "replace"); })().catch(e => { ready = null; throw e; }));
let queue = Promise.resolve();          // une opération à la fois, comme le verrou du serveur
function api(path, body) {
  const run = async () => { await init(); if (body === undefined) return path === "/api/state" ? state() : fail("indisponible sur le téléphone");
    const fn = POST[path] || fail("indisponible sur le téléphone"); return { ok: true, ...await fn(body) }; };
  return queue = queue.then(run, run);
}
return { api, url: k => urls.get(k)?.[1] || "data:,", normalize, deviceFile, packSprite };
})();
