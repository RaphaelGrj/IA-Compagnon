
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
/* ---------- Vivant et utile ---------- */
// Vivant et utile : mêmes phrases et mêmes réactions que sur la carte (ici, on les déclenche à la main).
const hhmm = m => String(Math.floor(m / 60)).padStart(2, "0") + ":" + String(m % 60).padStart(2, "0");
const alarmAt = () => opt.alarm?.at ?? +D.alarm.at.slice(0, 2) * 60 + +D.alarm.at.slice(3), alarmDays = () => opt.alarm?.days ?? +D.alarm.days;
const setAlarm = (at, days) => { opt.alarm = { at: ((at % 1440) + 1440) % 1440, days }; sim.since = performance.now(); };
const alarmText = () => !alarmDays() ? "Réveil coupé" : `Réveil à ${Math.floor(alarmAt() / 60)} h ${String(alarmAt() % 60).padStart(2, "0")}, ${alarmDays() === 2 ? "en semaine" : "tous les jours"}`;
function telling(text, expr) { sim.menu = false; show(expr, text); sim.until = performance.now() + 4000 + text.length * 80; if ($("#snd")?.checked) beep("chirp"); }
const joke = () => D.jokes.length ? D.jokes[rnd(D.jokes.length)] : "Je n'ai plus de blague en stock.";
function riddle() { if (!D.riddles.length) return "Je n'ai pas de devinette."; const r = D.riddles[rnd(D.riddles.length)]; sim.riddle = { at: performance.now() + 7000, answer: r.a }; return r.q; }
function countdownLine(within = 400) {                        // comme countdownLine sur la carte
  const now = new Date(), day = Date.UTC(now.getFullYear(), now.getMonth(), now.getDate());
  let best = within + 1, label = "";
  for (const d of D.dates) { if (!d.label) continue; let at = Date.UTC(now.getFullYear(), d.month - 1, d.day); if (at < day) at = Date.UTC(now.getFullYear() + 1, d.month - 1, d.day);
    const n = Math.round((at - day) / 86400000); if (n < best) { best = n; label = d.label; } }
  return !label ? "" : best ? `J-${best} : ${label}` : `C'est aujourd'hui : ${label} !`;
}
const countLine = () => countdownLine() || "Aucune date enregistrée.";
const stepsLine = () => sim.walked ? `${sim.walked} pas aujourd'hui.` : "Aucun pas pour l'instant aujourd'hui.";
function walk(n) {
  const before = sim.walked; sim.walked += n;
  const m = [[10000, "10000 pas ! Champion !"], [5000, "5000 pas, quelle balade !"], [1000, "Déjà 1000 pas, bravo !"]].find(([k]) => before < k && sim.walked >= k);
  if (m && !sim.asleep) announce(m[1], "content", "saute", "melodie", 8000); else announce(stepsLine(), "content", "marche", "bip", 4000);
}
function weekdayMood() {
  const wd = new Date().getDay(), delta = wd === 1 ? -5 : wd === 5 ? 8 : wd === 0 || wd === 6 ? 5 : 0;
  let line = (wd === 1 ? ["Lundi... ne me parle pas trop.", "Encore un lundi. Courage à nous."] : wd === 5 ? ["C'est vendredi ! Je me sens léger.", "Vendredi ! Le meilleur jour."] : wd === 0 || wd === 6 ? ["C'est le week-end, on traîne ?", "Pas de réveil, pas de stress."] : ["Une journée de plus ensemble.", "Au boulot, je te surveille."])[rnd(2)];
  const soon = countdownLine(30); if (soon) line += " " + soon + ".";
  sim.g.humeur = pct(sim.g.humeur + delta); gauges();
  announce(line, delta < 0 ? "fronces" : delta > 0 ? "content" : "neutre", delta > 0 ? "saute" : "immobile", "bip", 7000);
}
function lamp(on) { sim.menu = false; sim.lamp = on ? performance.now() + 30 * 60000 : 0; }
function ringAlarm() { sim.menu = false; sim.game = null; sim.lamp = 0; sim.napUntil = 0; sim.sulking = false; sim.riddle = null; sim.alarm = performance.now(); sim.ring = 0; }
function stopAlarm() { sim.alarm = 0; sim.asleep = sim.flipped = false; if (!morning()) show("content", "Bonjour ! Bien dormi ?", "salut"); }
function alarmTick(ms) {
  if (!sim.alarm) return;
  if (ms - sim.alarm > 5 * 60000) sim.alarm = 0;
  else if (ms - sim.ring > 4000) { sim.ring = ms; show("grands_ouverts", "Debout ! Secoue-moi ou touche-moi.", "saute"); if ($("#snd")?.checked) beep("alarme"); }
}
function drawLamp(c) {
  c.fillStyle = "#000"; c.fillRect(0, 0, 466, 466);
  for (let i = 0; i < 8; i++) { c.fillStyle = `rgb(${90 + i * 22},${45 + i * 18},${10 + i * 9})`; c.beginPath(); c.arc(233, 233, 225 - i * 24, 0, 7); c.fill(); }
}
const focusLeft = () => sim.focus.running ? Math.max(0, Math.ceil((sim.focus.end - performance.now()) / 1000)) : 0;
const focusLine = () => `${sim.focus.rest ? "Pause" : "Concentration"}, tour ${sim.focus.round}/4 : encore ${clockText(focusLeft())}`;
function startFocus() { sim.timer.running = sim.timer.ringing = false; sim.focus = { running: true, rest: false, round: 1, end: performance.now() + 25 * 60000 }; sim.danceUntil = 0; }
function announce(text, expr, move, sound, ms) {               // ce qu'il annonce de lui-même
  sim.menu = false; sim.napUntil = 0; sim.game = null;
  show(expr, text, move); sim.until = performance.now() + ms; if ($("#snd")?.checked) beep(sound);
}
function focusTick(ms) {
  const f = sim.focus;
  if (!f.running || ms < f.end) return;
  if (f.rest) { f.rest = false; f.round++; f.end = ms + 25 * 60000; announce(`On reprend ! Tour ${f.round}/4.`, "concentres", "salut", "chirp", 6000); }
  else if (f.round >= 4) { f.running = false; sim.log.focus++; announce("Quatre tours ! Beau travail.", "fermes_souriants", "tourne", "melodie", 10000); }
  else { sim.log.focus++; f.rest = true; f.end = ms + 5 * 60000; announce("Pause ! 5 minutes, étire-toi.", "content", "saute", "melodie", 8000); }
}
const carText = () => !sim.car.known ? "Tu ne m'as pas dit où tu étais garé." : sim.car.far < 15 ? "La voiture est juste là !" : `Voiture à ${sim.car.far} m, derrière toi.`;
function parkHere() { sim.car = { known: true, far: 0 }; return "C'est noté : la voiture est ici."; }
function appointmentText() {                                    // exemple : dans dix minutes
  const d = new Date(Date.now() + 600000);
  return `Rendez-vous aujourd'hui à ${d.getHours()} h ${String(d.getMinutes()).padStart(2, "0")} : Dentiste (exemple)`;
}
const ACTIVITIES = {
  matin: [["mi_clos", "immobile", "Haaa... *bâille*"], ["fermes", "saute", "Un, deux... je m'étire."], ["content", "marche", ""], ["boit", "immobile", "Petit café imaginaire."]],
  jour: [["concentres", "assis", "Je lis un truc passionnant."], ["content", "marche", ""], ["cherchent", "toque", "Toc toc. Il y a quelqu'un ?"], ["fermes_souriants", "tourne", "La la la..."]],
  soir: [["fermes", "assis", "Je repense à ma journée."], ["mi_clos", "couche", "Je m'installe..."], ["content", "salut", ""], ["concentres", "assis", "Encore une page."]],
  nuit: [["mi_clos", "couche", "Il est tard..."], ["endormi", "couche", ""], ["mi_clos", "immobile", "*bâille*"]] };
function activity() {
  const h = sim.hour, list = ACTIVITIES[h >= 6 && h < 11 ? "matin" : h >= 22 || h < 6 ? "nuit" : h >= 18 ? "soir" : "jour"];
  const [e, move, line] = list[Math.floor(Math.random() * list.length)];
  show(e, line, move); sim.until = performance.now() + 6000;
}
function dreamLine() {
  const m = sim.memo, v = ["J'ai rêvé que l'écran était carré. Un cauchemar.", "J'ai rêvé que je sortais... et que je revenais pour la batterie."];
  if (m.meal) v.push(`J'ai rêvé d'un plat géant : ${m.meal}. Il me poursuivait.`, `Dans mon rêve, il pleuvait : ${m.meal}. Partout !`);
  if (m.game) v.push(`J'ai rêvé que je gagnais à « ${m.game} » mille fois de suite.`);
  return v[Math.floor(Math.random() * v.length)];
}
function wakeNap() { sim.napUntil = 0; show("fronces", "Hmpf ! Je dormais si bien...", "secoue"); if ($("#snd")?.checked) beep("grogne"); }
function makeUp() { sim.sulking = false; announce("Bon... ça va. Mais ne recommence pas.", "fermes_souriants", "approche", "ronron", 5000); }
function alive(id) {                                            // boutons d'essai « Vivant et utile »
  const ms = performance.now();
  if (sim.mode === "niveau" && (id === "pencheg" || id === "penched")) sim.tilt = { x: Math.max(-12, Math.min(12, sim.tilt.x + (id === "pencheg" ? -3 : 3))), y: sim.tilt.y };
  else if (id === "chaud") seekMove(-30);
  else if (id === "froid") seekMove(30);
  else if (id === "ou") ringMe();
  else if (id === "bercer") { if (!+D.behave.rock) return toast("« Le bercer » est coupé dans Personnalité", true); if (sim.asleep) return; sim.log.naps++; sim.sulking = false; show("mi_clos", "Mmh... continue à me bercer...", "couche"); sim.napUntil = ms + 45000; if ($("#snd")?.checked) beep("ronron"); }
  else if (id === "musique" && !+D.behave.dance) toast("« La danse » est coupée dans Personnalité", true);
  else if (id === "musique") { if (sim.asleep || sim.sulking || sim.napUntil > ms) return; show("content", "Oh, de la musique !"); sim.until = ms + 3000; sim.danceUntil = ms + 12000; }
  else if (id === "pencheg" || id === "penched") sim.slide = { x: (id === "pencheg" ? -1 : 1) * [0, 60, 90, 90][D.behave.slide], until: ms + 2500 };
  else if (id === "oubli") { if (!D.behave.sulk) return toast("La bouderie est coupée dans Personnalité", true); if (sim.asleep) return; sim.sulking = true; sim.napUntil = 0; show("fronces", "Tu m'as oublié..."); }
  else if (id === "reve" && !D.behave.dream) toast("Les rêves sont coupés dans Personnalité", true);
  else if (id === "reve") show("grands_ouverts", dreamLine(), "salut");
  else if (id === "occupation" && !D.behave.routine) toast("Les occupations sont coupées dans Personnalité", true);
  else if (id === "occupation") activity();
  else if (id === "mot") { noteKeep(["Pense au pain !", "Bisous, à ce soir.", "Le chat a mangé."][sim.nagAt++ % 3]) ? announce("", "content", "immobile", "bip", 800) : toast("Déjà 5 mots en attente", true); }
  else if (id === "journal") { if (!D.behave.journal) return toast("Le journal est coupé dans Personnalité", true); announce(journalLine(sim.log), "fermes_souriants", "assis", "bip", 9000); }
  else if (id === "fete") { const d = dateLine(); if (!d.line) return toast("Ajoute une date (dans les 7 jours) dans l'onglet Personnalité", true); if (d.today) sim.party = ms + 15000; announce(d.line, "content", "saute", "melodie", 12000); }
  else if (id === "saison") { if (!D.behave.season) return toast("Les fêtes de saison sont coupées dans Personnalité", true); sim.season = (sim.season + 1) % 3; toast(["Hors saison", "Décembre", "Fin octobre"][sim.season]); if (sim.season) announce(SEASON_LINES[sim.season][sim.nagAt++ % 4], "content", "salut", "bip", 6000); }
  else if (id === "chezmoi") announce(setHome(), "content", "salut", "chirp", 5000);
  else if (id === "partir") { if (!sim.home.known) setHome(); sim.home.far = 900; announce("Bonne route !", "content", "salut", "bip", 4000); }
  else if (id === "rentrer") { if (!sim.home.far) return toast("Il faut d'abord partir", true); sim.home.far = 0; announce(sim.notes.length ? "Te voilà rentré ! J'ai un mot pour toi, tape deux fois." : "Te voilà ! Bienvenue à la maison.", "content", "saute", "melodie", 12000); }
  else if (id === "lumiere") { if (!D.home.enabled || !D.home.night) return toast("Règle la « Lumière du soir » dans l'onglet Maison", true); if (!sim.asleep) announce("Tu éteins ? Alors bonne nuit...", "mi_clos", "couche", "ronron", 8000); }
  else if (id === "rappel") {
    const all = D.reminders.filter(r => r.text), on = all.filter(r => r.on), list = on.length ? on : all;
    if (!list.length) return toast("Ajoute un rappel dans l'onglet Personnalité", true);
    const r = list[sim.nagAt++ % list.length]; sim.nag = true; announce(r.text, r.expression, "toque", "chirp", 30000); }
  else if (id === "focus") { startFocus(); announce("On s'y met : 25 minutes, puis une pause.", "concentres", "immobile", "chirp", 5000); }
  else if (id === "etape") { if (sim.focus.running) sim.focus.end = ms; else toast("Lance d'abord la concentration", true); }
  else if (id.startsWith("watch")) { const w = D.home.watch[+id.slice(5)]; if (w) announce(w.text || "(phrase à écrire)", "alertes", "salut", "melodie", 9000); }
  else if (id === "rdv") announce("Bientôt ! " + appointmentText(), "alertes", "toque", "melodie", 9000);
  else if (id === "garer") announce(parkHere(), "content", "salut", "chirp", 4000);
  else if (id === "marcher") { if (sim.car.known) sim.car.far += 100; announce(carText(), "cherchent", "marche", "bip", 5000); }
  else if (id === "copain") announce("Oh ! Salut Copain !", "content", "salut", "chirp", 8000);
  else if (id === "sonne") ringAlarm();
  else if (id === "notif") phoneNotify();
  else if (id === "appel") phoneCall();
  else if (id === "musique_tel") phoneMusic();
  else if (id === "itin") phoneNav();
  else if (id === "rdv_tel") phoneEvent();
  else if (id === "oubli_tel") phoneForgot();
  else if (id === "pas500") walk(500);
  else if (id === "lundi") weekdayMood();
}
// Le téléphone : mêmes règles que sur la carte (handlePhone).
const tel = { on: true, text: false, queue: [], call: 0, caller: "", quiet: false, rang: 0, forget: true, gps: false, playing: false, track: "", told: "", replyUntil: 0, navStep: 0 };
const REPLIES = ["J'arrive", "Je te rappelle", "Ok !", "Pas maintenant"];
const NAV_DEMO = [["left", "350 m", "Rue des Lilas"], ["right", "1.2 km", "Avenue de la Gare"], ["roundabout", "200 m", "2e sortie"], ["", "4.5 km", "Continuer tout droit"], ["uturn", "80 m", "Faites demi-tour"], ["finish", "50 m", "Vous êtes arrivé"]];
function phoneMusic() {
  if (!tel.on) return toast("Active d'abord le téléphone (Outils)", true);
  tel.playing = !tel.playing; tel.track = "Chanson d'essai - Un artiste"; tel.told = ""; if (!tel.playing) sim.danceUntil = 0;
}
function phoneNav() {
  if (!tel.on) return toast("Active d'abord le téléphone (Outils)", true);
  if (sim.asleep) return toast("Il dort : le téléphone s'en charge");
  if (sim.mode === "guidage") tel.navStep++; else { tel.navStep = 0; setMode("guidage"); sim.until = 0; }
  if (tel.navStep >= NAV_DEMO.length) { sim.mode = ""; tel.navStep = 0; }
}
function phoneEvent() { if (!tel.on) return toast("Active d'abord le téléphone (Outils)", true); announce("Dans 10 min : Dentiste", "alertes", "toque", "melodie", 15000); }
function phoneForgot() { if (!tel.on || !tel.forget) return toast("L'alerte d'oubli est coupée", true); tel.playing = false; announce("Tu oublies ton téléphone ?", "alertes", "salut", "melodie", 12000); }
function drawArrow(c, a, x, y) {
  const rect = (l, t, w, h) => c.fillRect(l, t, w, h), tri = (p, q, r) => { c.beginPath(); c.moveTo(...p); c.lineTo(...q); c.lineTo(...r); c.fill(); };
  const dx = a.includes("left") ? -1 : a.includes("right") ? 1 : 0;
  c.fillStyle = c.strokeStyle = D.accent;
  if (a.includes("finish")) { rect(x - 30, y - 55, 8, 110); tri([x - 22, y - 55], [x + 45, y - 32], [x - 22, y - 8]); }
  else if (a.includes("round")) { c.lineWidth = 12; c.beginPath(); c.arc(x, y + 8, 36, 0, 7); c.stroke(); tri([x, y - 66], [x - 24, y - 30], [x + 24, y - 30]); }
  else if (a.includes("uturn")) { c.lineWidth = 16; c.beginPath(); c.arc(x, y - 10, 32, Math.PI, 2 * Math.PI); c.stroke(); rect(x + 24, y - 10, 16, 60); rect(x - 40, y - 10, 16, 30); tri([x - 56, y + 18], [x - 8, y + 18], [x - 32, y + 50]); }
  else if (dx) { rect(x - 9 - dx * 22, y - 20, 18, 75); rect(dx > 0 ? x - 31 : x - 14, y - 27, 45, 18); tri([x + dx * 14, y - 50], [x + dx * 14, y + 14], [x + dx * 56, y - 18]); }
  else { rect(x - 9, y - 14, 18, 68); tri([x - 36, y - 12], [x + 36, y - 12], [x, y - 58]); }
}
const PHONE_DEMO = [["WhatsApp", "Camille", "On mange ensemble ce midi ?", true], ["Snapchat", "Alex", "t'envoie un Snap"], ["SMS", "Maman", "Appelle-moi quand tu peux", true], ["Gmail", "La mairie", "Votre rendez-vous de lundi"]];
function phoneNotify() {
  if (!tel.on) return toast("Active d'abord le téléphone (Outils)", true);
  if (sim.asleep) return toast("Il dort : le téléphone s'en charge");
  tel.queue.push(PHONE_DEMO[Math.floor(Math.random() * PHONE_DEMO.length)]); if (tel.queue.length > 5) tel.queue.shift();
}
function phoneCall() {
  if (!tel.on) return toast("Active d'abord le téléphone (Outils)", true);
  if (sim.asleep) return toast("Il dort : le téléphone s'en charge");
  setMode("appel"); tel.call = performance.now(); tel.caller = "Camille"; tel.quiet = false; tel.rang = 0; sim.until = 0; sim.rec = "";
}
function phoneTick(ms) {
  if (sim.mode === "appel") {
    if (!tel.quiet && ms - tel.rang > 2000) { tel.rang = ms; if ($("#snd")?.checked) beep("melodie"); }
    if (ms - tel.call > 45000) sim.mode = "";
    return;
  }
  if (sim.asleep) { tel.queue = []; return; }
  if (tel.playing && D.behave.dance !== false && !sim.sulking && !(sim.focus.running && !sim.focus.rest)) sim.danceUntil = ms + 1000;
  // une notification attend qu'il ait fini ce qu'il fait
  const busy = sim.menu || sim.mode || sim.game || sim.rec || sim.lamp || sim.alarm || sim.timer.ringing || sim.find || (sim.focus.running && !sim.focus.rest) || sim.until > ms;
  if (busy) return;
  if (!tel.queue.length) { if (tel.playing && tel.track !== tel.told) { tel.told = tel.track; show("content", "En écoute : " + tel.track); } return; }
  const [app, who, body, reply] = tel.queue.shift();
  const line = `${app} : ${who}${tel.text ? " - " + body : ""}${tel.queue.length ? ` (+${tel.queue.length})` : ""}`;
  announce(line, "alertes", "approche", "chirp", 4000 + line.length * 70);
  if (reply) tel.replyUntil = sim.until + 4000;
}
// Niveau, respiration, compteur : mêmes écrans que sur la carte.
function setMode(m) { sim.menu = false; sim.game = null; sim.lamp = 0; sim.riddle = null; sim.napUntil = 0; sim.sulking = false; sim.mode = m; sim.modeAt = performance.now(); if ($("#snd")?.checked) beep("chirp"); }
function breathAt(ms) { const t = ms % 10000, inhale = t < 4000, u = inhale ? t / 4000 : 1 - (t - 4000) / 6000; return { inhale, size: u * u * (3 - 2 * u) }; }
function modeTap(x, y, moved) {
  if (sim.mode === "appel") {                                          // deux pastilles : rien par accident
    if (!moved && Math.abs(x - 233) < 90 && Math.abs(y - 366) < 28) tel.quiet = true;
    else if (!moved && Math.abs(x - 233) < 90 && Math.abs(y - 426) < 28) { sim.mode = ""; toast("Appel refusé sur le téléphone"); }
    return;
  }
  if (y > 408 && Math.abs(x - 233) < 75) { sim.mode = ""; return; }
  if (sim.mode === "compteur") {
    if (y < 80 && Math.abs(x - 233) < 80) sim.counter = 0;
    else sim.counter = moved ? Math.max(0, sim.counter - 1) : Math.min(9999, sim.counter + 1);
    if ($("#snd")?.checked) beep("bip");
  } else if (sim.mode === "niveau") { sim.tilt = { x: 0, y: 0 }; if ($("#snd")?.checked) beep("bip"); }
  else if (sim.mode !== "guidage") sim.mode = "";                    // guidage : seul « Fermer » le quitte
}
function drawMode(c, ms) {
  const pill = (l, y) => { c.strokeStyle = D.accent; c.lineWidth = 2; c.beginPath(); c.roundRect(183, y - 17, 100, 34, 17); c.stroke(); c.fillStyle = "#fff"; c.font = "bold 17px Helvetica,Arial"; c.fillText(l, 233, y + 6); };
  const ring = (r, w, color) => { c.strokeStyle = color; c.lineWidth = w; c.beginPath(); c.arc(233, 233, r, 0, 7); c.stroke(); };
  const text = (t, y, color) => { c.fillStyle = color; c.font = "bold 24px Helvetica,Arial"; c.fillText(t, 233, y); };
  if (sim.mode === "guidage") {
    const [a, dist, instr] = NAV_DEMO[tel.navStep];
    stage = { on: true, x: 0, y: 62, zoom: .3, woozy: 0 };
    screenFrame(c, "concentres", "", ms, "immobile", 0, false);
    drawArrow(c, a, 233, 112);
    c.textAlign = "center"; text(dist, 210, "#fff"); text(instr, 372, "#fff"); text("Arrivée 18:40", 398, "#888"); pill("Fermer", 436);
    return;
  }
  if (sim.mode === "appel") {
    stage = { on: true, x: 0, y: -15, zoom: .4, woozy: 0 };
    screenFrame(c, "grands_ouverts", "", ms, "saute", ms - tel.call, false);
    c.textAlign = "center"; text("Appel", 56, D.accent); text(tel.caller, 310, "#fff"); pill("Silence", 366);
    c.fillStyle = "#e6463c"; c.beginPath(); c.roundRect(183, 409, 100, 34, 17); c.fill(); c.fillStyle = "#fff"; c.font = "bold 17px Helvetica,Arial"; c.fillText("Refuser", 233, 432);
    return;
  }
  if (sim.mode === "niveau") {
    const { x, y } = sim.tilt, flat = Math.abs(x) < 1 && Math.abs(y) < 1, color = flat ? "#3cdc64" : D.accent;
    const clamp = v => Math.max(-120, Math.min(120, v));
    stage = { on: true, x: clamp(-x * 9), y: clamp(-y * 9), zoom: .24, woozy: 0 };
    screenFrame(c, flat ? "content" : "concentres", "", ms, "immobile", 0, false);
    c.textAlign = "center"; ring(138, 2, "#444"); ring(62, 3, color);
    text(flat ? "À plat !" : "Niveau", 60, color); text(`${Math.abs(x).toFixed(1)}°   ${Math.abs(y).toFixed(1)}°`, 390, "#fff");
  } else if (sim.mode === "respirer") {
    const t = ms - sim.modeAt;
    if (t >= 120000) { sim.mode = ""; show("fermes_souriants", "Voilà. On se sent mieux, non ?"); if ($("#snd")?.checked) beep("melodie"); return; }
    const b = breathAt(t);
    stage = { on: true, x: 0, y: 0, zoom: .36, woozy: 0 };
    screenFrame(c, "fermes_souriants", "", ms, "immobile", 0, false);
    c.textAlign = "center"; ring(88 + 90 * b.size, 5, D.accent);
    text(b.inhale ? "Inspire..." : "Expire...", 80, "#fff"); text(clockText(Math.ceil((120000 - t) / 1000)), 392, "#888");
  } else {
    c.fillStyle = "#000"; c.fillRect(0, 0, 466, 466); c.textAlign = "center"; ring(229, 2, D.accent); pill("Zéro", 56);
    c.fillStyle = "#fff"; c.font = "bold 84px Helvetica,Arial"; c.fillText(sim.counter, 233, 262);
    text("tape : +1", 320, "#888"); text("glisse : -1", 350, "#888");
  }
  c.textAlign = "center"; pill("Fermer", 436);
}
// Perroquet et message vocal : la carte enregistre vraiment ; ici on joue seulement la scène.
function startRecord(kind) {
  sim.menu = false; sim.mode = ""; sim.game = null;
  const line = kind === "message" ? "Parle, je garde ton message..." : "Parle, je répète !";
  show("alertes", line); sim.rec = { kind, at: performance.now() + 3000 };
  return line;
}
function recordTick(ms) {
  const r = sim.rec; if (!r || ms < r.at) return;
  sim.rec = null;
  if (r.kind === "parrot") { show("rire", "Coco ! (sur la carte, il répète ta voix)", "saute"); if ($("#snd")?.checked) beep("chirp"); }
  else { sim.voice = true; show("content", "C'est gardé. Deux tapes et je le répète."); if ($("#snd")?.checked) beep("bip"); }
}
// Chaud-froid : même règle que Seek::feed sur la carte (ici, des boutons font bouger le chercheur).
function seekFeed(s, d) {
  if (s.found) return "";
  if (!s.armed) { if (d > 20) { s.armed = true; s.last = d; return "C'est parti, cherche !"; } return "Trop près : éloigne-toi d'abord."; }
  if (d < 10) { s.found = true; return "Trouvé ! Bravo !"; }
  if (d > s.last - 4 && d < s.last + 4) return "";
  const closer = d < s.last; s.last = d;
  if (d < 25) return closer ? "Brûlant !" : "Tu étais tout près...";
  if (d > 150) return closer ? "Glacial, mais ça va mieux." : "Glacial !";
  return closer ? "Tu chauffes !" : "Tu refroidis...";
}
function toggleSeek() {
  if (sim.seek) { sim.seek = null; return "J'arrête la partie de chaud-froid."; }
  sim.seek = { dist: 0, last: 0, armed: false, found: false };
  return "Cachette notée ! Éloigne-toi puis fais-moi chercher.";
}
function seekMove(delta) {
  const s = sim.seek; if (!s) return toast("Lance d'abord « Chaud-froid » (menu Jouer)", true);
  s.dist = Math.max(0, s.dist + delta);
  const hint = seekFeed(s, s.dist);
  if (hint && s.armed) announce(hint, s.found ? "content" : "alertes", s.found ? "saute" : "immobile", s.found ? "melodie" : "chirp", 7000);
  else toast(hint || "Rien de neuf");
  if (s.found) sim.seek = null;
}
function ringMe() { sim.menu = false; sim.mode = ""; sim.game = null; sim.lamp = 0; sim.napUntil = 0; sim.find = performance.now() + 30000; sim.findRing = 0; }
function found() { sim.find = 0; show(sim.asleep ? "endormi" : "content", "Ah, te voilà !", "saute"); }
function findTick(ms) {
  if (!sim.find) return;
  if (ms >= sim.find) sim.find = 0;
  else if (ms - sim.findRing > 1500) { sim.findRing = ms; show("grands_ouverts", "Je suis là !", "saute"); if ($("#snd")?.checked) beep("alarme"); }
}
function startTimer() { sim.timer.running = true; sim.timer.ringing = false; sim.timer.end = performance.now() + sim.timer.minutes * 60000; }
function runCommand(c) {
  if (c.kind === "joke") return joke();
  if (c.kind === "riddle") return riddle();
  if (c.kind === "die") return `Le dé : ${1 + rnd(6)} !`;
  if (c.kind === "coin") return rnd(2) ? "Face !" : "Pile !";
  if (c.kind === "steps") return stepsLine();
  if (c.kind === "level") { setMode("niveau"); return "Pose-moi à plat."; }
  if (c.kind === "breath") { setMode("respirer"); return "Respire avec moi."; }
  if (c.kind === "counter") { setMode("compteur"); return "Tape pour compter."; }
  if (c.kind === "message") return startRecord("message");
  if (c.kind === "find") { ringMe(); return "Je suis là !"; }
  if (c.kind === "ball") { sim.mode = ""; gameStart("boule", performance.now()); return "Pose ta question, puis secoue-moi."; }
  if (c.kind === "countdown") return countLine();
  if (c.kind === "alarm") { if (!c.minutes) return alarmText() + "."; setAlarm(c.minutes, alarmDays() === 2 ? 2 : 1); return alarmText() + "."; }
  if (c.kind === "alarmstop") { setAlarm(alarmAt(), 0); return "Réveil coupé."; }
  if (c.kind === "lamp") { lamp(!c.minutes); return c.minutes ? "Veilleuse éteinte." : "Veilleuse allumée pour 30 minutes."; }
  if (c.kind === "timer") { if (!c.minutes) return "Combien de minutes ?"; sim.timer.minutes = c.minutes; startTimer(); return `C'est parti : ${durationText(c.minutes)} !`; }
  if (c.kind === "stop") { const was = sim.timer.running || sim.timer.ringing; sim.timer.running = sim.timer.ringing = false; return was ? "Minuteur arrêté." : "Aucun minuteur en cours."; }
  if (c.kind === "print") return printing() >= 0 ? progressLine() : "Rien en cours d'impression.";
  if (c.kind === "focus") { startFocus(); return "On s'y met : 25 minutes, puis une pause."; }
  if (c.kind === "focusstop") { const was = sim.focus.running; sim.focus.running = false; return was ? "Concentration terminée." : "On ne travaillait pas."; }
  if (c.kind === "park") return parkHere();
  if (c.kind === "home") return setHome();
  if (c.kind === "day") return journalLine(sim.log);
  if (c.kind === "note") return noteKeep(c.item) ? "C'est noté, je le garde." : "J'ai déjà trop de mots en attente.";
  if (c.kind === "notes") return sim.notes.shift() || "Aucun message.";
  if (c.kind === "car") return carText();
  if (c.kind === "agenda") return D.home.enabled && D.home.calendar ? appointmentText() + "." : "L'agenda n'est pas réglé.";
  if (c.kind === "shop") return D.home.enabled && D.home.todo ? `J'ajoute à la liste : ${c.item}.` : "La liste de courses n'est pas réglée.";
  const e = (D.home.entities || []).filter(e => e.id)[c.entity];
  if (!D.home.enabled || !e) return "La maison n'est pas réglée.";
  sim.lit[e.id] = c.kind === "on";
  return (c.kind === "on" ? "J'allume ou j'ouvre : " : "J'éteins ou je ferme : ") + e.name + ".";
}
function tell(said) {                                          // ce qu'on lui dit ou tape
  if (!said.trim()) return;
  if (sim.asleep) return show("endormi", "Chut... je dors. Appui long pour me réveiller.");
  const c = parseCommand(said, (D.home.entities || []).filter(e => e.id));
  if (!c.kind) return show("alertes", D.chat.enabled ? "(sur la carte, l'IA répond ici)" : "Je n'ai pas compris.");
  sim.menu = false; sim.game = null; sim.napUntil = 0; sim.sulking = false;
  show("content", runCommand(c)); sim.until = performance.now() + 5000; if ($("#snd")?.checked) beep("bip");
}
// Souvenirs : mêmes phrases que memoryLine et missedLine sur la carte (ici, les jours se simulent).
function memoryNote(x) { const m = sim.memo; if (x.cat === "manger" || x.cat === "boire") { m.mealDay = sim.day; m.meal = x.name; } else if (x.cat === "jeu") { m.playDay = sim.day; m.game = x.name; } }
const ago = d => d === 1 ? "Hier" : `Il y a ${d} jours`;
function memoryLine() {
  const m = sim.memo, v = [], meal = m.mealDay < 0 ? 0 : sim.day - m.mealDay, play = m.playDay < 0 ? 0 : sim.day - m.playDay;
  if (meal >= 1 && meal <= 7) v.push(`${ago(meal)}, au menu : ${m.meal}. J'y pense encore.`);
  if (play === 1) v.push(`Hier on a joué : ${m.game}. Revanche ?`);
  if (play >= 2) v.push(`Ça fait ${play} jours qu'on n'a pas joué...`);
  return v.length ? v[Math.floor(Math.random() * v.length)] : "";
}
function reunion() {
  const days = sim.day - sim.memo.seen;
  sim.memo.seen = sim.day;
  if (sim.asleep || days < 2) return false;
  show("content", `Te revoilà ! ${days} jours sans toi.`, "approche"); sim.until = performance.now() + 6000; if ($("#snd")?.checked) beep("chirp");
  return true;
}
// Point du matin : même texte que morningLine sur la carte.
function morning() {
  if (sim.morning || sim.asleep || sim.hour < 5 || sim.hour >= 12) return false;
  const h = D.home;
  let out = sim.sky ? ` Dehors 7°, ${sim.sky}.` : "";
  if (h.enabled && h.room) out += ` ${h.room_name || "Pièce"} : 19.5°.`;
  if (printing() >= 0) out += ` ${progressLine()}.`;
  if (h.enabled && h.calendar) out += ` ${appointmentText()}.`;
  if (!out) return false;
  sim.morning = true; show("content", "Bonjour !" + out, "salut"); sim.until = performance.now() + 9000; if ($("#snd")?.checked) beep("chirp");
  return true;
}
const fakeValue = id => /temp/.test(id) ? "21.5°" : /humid|batt|progress/.test(id) ? "47%" : "12";     // valeurs d'exemple
const VOLUMES = ["muet", "très bas", "bas", "moyen", "fort", "très fort"], SLEEPS = [0, 1, 2, 3, 5, 10, 15, 30, 60], TALKS = ["discret", "normal", "bavard"];
const opt = { bright: 6, volume: 3, sleep: 3, talk: 1, zen: false, costume: null, alarm: null };      // réglages de la carte, simulés ici
const costumeChoice = () => opt.costume ?? +D.behave.costume, DRESS = ["Au naturel", "De saison", "Noël", "Halloween"];
const sleepName = () => SLEEPS[opt.sleep] ? SLEEPS[opt.sleep] + " min" : "jamais";