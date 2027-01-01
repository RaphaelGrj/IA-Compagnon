
/* ---------- Menu caché ---------- */
function openPage(p) { sim.page = p; sim.since = performance.now(); }
function bubbles() {                                           // [nom, image, action, objet, signe]
  if (sim.page === "root") return D.menu.filter(m => !(sim.asleep && !["dormir", "jauges", "reglages", "maison"].includes(m.id)) && !(m.id === "fumer" && !careList("fumer").length))
    .map(m => m.id === "dormir" && sim.asleep ? ["Réveiller", "m_lumiere", "dormir"] : m.id === "minuteur" && (sim.timer.running || sim.focus.running) ? [clockText(sim.timer.running ? timerLeft() : focusLeft()), "m_minuteur", m.id] : [m.name, menuIcon(m.id), m.id]);
  if (sim.page === "outils") return [["Minuteur", "m_minuteur", "compte"], ["Réveil", "m_reveil", "reveil"], ["Veilleuse", "m_veilleuse", "veilleuse"], ...(D.jokes.length ? [["Blague", "m_blague", "blague"]] : []), ...(D.riddles.length ? [["Devinette", "m_devinette", "devinette"]] : []), ["Dé", "m_de", "de"], ["Pile ou face", "m_piece", "piece"], ["Pas", "m_pas", "pas"], ...(D.dates.length ? [["Dates", "m_dates", "dates"]] : []), ["Niveau", "m_niveau", "niveau"], ["Respirer", "m_respirer", "respirer"], ["Compteur", "m_compteur", "compteur"], ["QR codes", "", "qr", null, "QR"], ["Message", "m_message", "message"], ["Téléphone", "m_telephone", "telephone"]].reduce((all, b, i, a) => { if (a.length <= 8) return a; const per = 7; if (sim.part * per >= a.length) sim.part = 0; return i ? all : [...a.slice(sim.part * per, (sim.part + 1) * per), [`Suite ${sim.part + 1}/${Math.ceil(a.length / per)}`, "", "suite", null, "»"]]; }, []);
  if (sim.page === "reveil") { const d = alarmDays(); return [["-1 h", "", "h-", null, "−"], ["+1 h", "", "h+", null, "+"], ["-5 min", "", "m-", null, "−"], [["Coupé", "Chaque jour", "En semaine"][d], "m_reveil", "jours", null, "", d > 0], ["+5 min", "", "m+", null, "+"]]; }
  if (sim.page === "telephone") return [[tel.on ? "Activé" : "Coupé", "m_telephone", "tel"], [tel.text ? "Texte visible" : "Texte caché", "", "teltxt", null, "T", tel.text], ...(tel.on ? [["Le faire sonner", "", "telsonne", null, "!"], ["Musique", "", "telmusique", null, "M", tel.playing], ["Actions", "", "telactions", null, "A"]] : []), ["Alerte oubli", "", "teloubli2", null, "?", tel.forget], ["GPS du tél.", "", "telgps", null, "G", tel.gps], ["Oublier", "", "teloubli", null, "x"]];
  if (sim.page === "musique") return [["Précédent", "", "carte", null, "«"], [tel.playing ? "Pause" : "Lecture", "", "mu", null, tel.playing ? "||" : ">", tel.playing], ["Suivant", "", "carte", null, "»"], ["Volume -", "", "carte", null, "−"], ["Volume +", "", "carte", null, "+"]];
  if (sim.page === "telactions") return [["Lampe", "", "carte", null, "L"], ["Silencieux", "", "carte", null, "S"], ["Photo", "", "carte", null, "P"]];
  if (sim.page === "repondre") return REPLIES.map((r, i) => [r, "", "rep:" + i, null, String(i + 1)]);
  if (sim.page === "lieux") return [["Garer ici", "", "garer", null, "P"], ["Chez moi", "m_maison", "chezmoi"]];
  if (sim.page === "diag" || sim.page === "apropos") return [];
  if (sim.page === "minuteur") return sim.timer.running ? [["Arrêter", "m_minuteur", "arreter"]] : sim.focus.running ? [["Arrêter", "m_minuteur", "finir"]] : [["", "", "moins", null, "−"], ["Lancer", "m_minuteur", "lancer"], ["", "", "plus", null, "+"]];
  if (sim.page === "reglages") return [["Lumière " + opt.bright, "m_lumiere", "lumiere"], ["Son " + VOLUMES[opt.volume], "m_son", "son"], ["Veille " + sleepName(), "m_veille", "veille"], ["Zen " + (opt.zen ? "oui" : "non"), "m_dormir", "zen"], [TALKS[opt.talk], "m_bavardage", "bavardage"], ["Wi-Fi", "m_wifi", "info"], ["Recevoir", "m_recevoir", "info"], [DRESS[costumeChoice()], "m_costume", "costume"], ["Lieux", "m_lieux", "lieux"], ["Capteurs", "m_capteurs", "diag"], ["À propos", "m_apropos", "apropos"]];
  if (sim.page === "maison") {
    const all = panel().map((e, i) => e.webhook ? [e.label || e.webhook, "m_maison", "action"] : [e.name || e.id.split(".")[1], domain(e.id) === "light" ? "m_lumiere" : domain(e.id) === "media_player" ? "m_son" : "m_maison", "entite", e, commands(e.id) ? "" : fakeValue(e.id), commands(e.id) && !!sim.lit[e.id]]);
    const per = all.length > 8 ? 7 : 8; if (sim.part * per >= all.length) sim.part = 0;
    return [...all.slice(sim.part * per, (sim.part + 1) * per), ...(all.length > 8 ? [[`Suite ${sim.part + 1}/${Math.ceil(all.length / per)}`, "", "suite", null, "»"]] : [])];
  }
  if (sim.page === "regler") return [["", "", "moins", null, "−"], ["", "", "plus", null, "+"]];
  const list = careList(sim.page), per = list.length > 8 ? 7 : 8; if (sim.part * per >= list.length) sim.part = 0;
  return [...list.slice(sim.part * per, (sim.part + 1) * per).map(x => [x.name, "i_" + x.id, "objet", x]), ...(list.length > 8 ? [[`Suite ${sim.part + 1}/${Math.ceil(list.length / per)}`, "", "suite", null, "»"]] : [])];
}
const spotsFor = n => sim.page === "reveil" ? [[90, 190], [376, 190], [110, 316], [233, 316], [356, 316]] : sim.page === "lieux" ? [[150, 318], [316, 318]] : sim.page === "regler" ? [[90, 250], [376, 250]] : sim.page === "minuteur" ? (n === 1 ? [[233, 318]] : [[100, 250], [233, 318], [366, 250]]) : bubbleLayout(n);
function drawBubble(c, [x, y], [label, icon, , , mark, lit], room, grow) {
  const r = 44 * (0.5 + 0.5 * grow);
  c.fillStyle = "#1e1e28"; c.beginPath(); c.arc(x, y, r, 0, 7); c.fill(); if (lit) { c.globalAlpha = .5; c.fillStyle = D.accent; c.fill(); c.globalAlpha = 1; } c.strokeStyle = lit ? "#fff" : D.accent; c.lineWidth = 2; c.stroke();
  c.fillStyle = "#fff"; c.textAlign = "center";
  if (mark) { c.font = "32px Helvetica,Arial"; c.fillText(mark, x, y + 12); }
  else if (icon && iconUrl(icon)) drawIcon(c, icon, x, y, 58 * grow + 1);
  else { c.font = "bold 22px Helvetica,Arial"; c.fillText(label.slice(0, 1), x, y + 8); }
  c.font = "bold 17px Helvetica,Arial"; let t = label;
  while (t.length > 3 && c.measureText(t).width > room) t = t.replace(/\.$/, "").slice(0, -1) + ".";
  c.fillText(t, x, y + 60);
}
function drawMenu(c) {
  c.fillStyle = "#000"; c.fillRect(0, 0, 466, 466); c.textAlign = "center"; c.strokeStyle = D.accent; c.lineWidth = 2;
  const pill = l => { c.strokeStyle = D.accent; c.beginPath(); c.roundRect(183, 419, 100, 34, 17); c.stroke(); c.fillStyle = "#fff"; c.font = "bold 17px Helvetica,Arial"; c.fillText(l, 233, 442); };
  if (sim.page === "jauges") {
    c.font = "bold 22px Helvetica,Arial"; c.fillStyle = D.accent; c.fillText(String(sim.hour).padStart(2, "0") + ":00  " + sim.sky, 233, 46);
    [["Bonheur", sim.n.bonheur, v => v < 25, "g_bonheur"], ["Humeur", sim.g.humeur, v => v < 25, "g_humeur"], ["Faim", sim.n.faim, v => v > 75, "g_faim"], ["Soif", sim.n.soif, v => v > 75, "g_soif"]].forEach(([l, v, bad, icon], i) => {
      const y = 90 + i * 78; c.fillStyle = "#fff"; c.fillText(l + " " + v + " %", 233, y + 6); c.beginPath(); c.roundRect(93, y + 12, 280, 24, 12); c.stroke(); drawIcon(c, icon, 62, y + 24, 40);
      if (v > 2) { c.fillStyle = bad(v) ? "#e6463c" : D.accent; c.beginPath(); c.roundRect(97, y + 16, 272 * v / 100, 16, 8); c.fill(); } });
    if (sim.n.high) { c.fillStyle = "#6ed25a"; c.fillText(sim.n.drunk ? "Ivre et il plane !" : "Il plane !", 233, 420); }
    else if (sim.n.alcool > 0) { c.fillStyle = "#f0aa14"; c.fillText(sim.n.drunk ? "Il a trop bu !" : "Il a bu un coup", 233, 420); }
    if (!sim.n.high && !(sim.n.alcool > 0)) { c.fillStyle = "#888"; c.fillText(`Complicité ${sim.level}/5`, 233, 420); }
    return;
  }
  if (sim.page === "minuteur") drawTimer(c);
  const list = bubbles(), spots = spotsFor(list.length), grow = Math.min(1, (performance.now() - (sim.since || 0)) / 180), room = list.length >= 8 ? 112 : list.length <= 4 ? 150 : 122;
  list.forEach((b, i) => drawBubble(c, spots[i], b, room, grow));
  c.textAlign = "center"; c.font = "bold 22px Helvetica,Arial";
  if (sim.page === "reglages") { c.fillStyle = "#888"; c.fillText("Maison : sur la carte", 233, 52); }
  if (sim.page === "telephone") { c.fillStyle = tel.on ? "#fff" : "#888"; c.fillText(tel.on ? "Téléphone relié (essai)" : "Bluetooth coupé", 233, 52); }
  if (["musique", "telactions", "repondre"].includes(sim.page)) { c.fillStyle = sim.page === "musique" ? "#fff" : D.accent; c.fillText(sim.page === "musique" ? tel.track || "Musique" : sim.page === "repondre" ? "Répondre" : "Sur le téléphone", 233, 60); }
  if (sim.page === "lieux") { const [a, b] = (sim.car.known ? carText() : "Aucune place enregistrée").split(", ");
    c.fillStyle = D.accent; c.fillText("Voiture", 233, 96); c.fillStyle = "#fff"; c.fillText(a, 233, 136); if (b) c.fillText(b, 233, 168);
    c.fillStyle = "#888"; c.fillText(!sim.home.known ? "Maison non enregistrée" : `Maison à ${sim.home.far} m`, 233, 216); }
  if (sim.page === "diag") {
    c.fillStyle = D.accent; c.fillText("Capteurs", 233, 58); c.fillStyle = "#fff"; c.fillText("Penche x +0.00  y +0.00  z +1.00", 233, 106);
    c.strokeStyle = D.accent; c.beginPath(); c.arc(233, 205, 62, 0, 7); c.stroke(); c.beginPath(); c.arc(233, 205, 10, 0, 7); c.fill();
    c.fillText("Micro 0.012", 233, 292); c.fillStyle = D.accent; c.fillRect(133, 304, 8, 8); c.fillStyle = "#fff";
    c.fillText("GPS : sur la carte", 233, 332); c.fillText("Batterie : sur la carte", 233, 362); c.fillStyle = "#888"; c.fillText("(valeurs d'exemple)", 233, 392); }
  if (sim.page === "apropos") {
    c.fillStyle = D.accent; c.fillText("Studio Compagnon", 233, 166); c.fillStyle = "#fff"; c.fillText("© 2026", 233, 221); c.fillText("RaphaelGrj - R-Bot", 233, 256);
    c.fillStyle = "#888"; c.fillText("Tous droits réservés", 233, 311); }
  if (sim.page === "maison" && !list.length) {
    c.fillStyle = "#fff"; c.fillText(D.home.enabled ? "Aucune entité" : "Maison désactivée", 233, 196);
    c.fillStyle = "#888"; c.fillText("Dans le Studio,", 233, 246); c.fillText(D.home.enabled ? "onglet Maison, + Entité" : "onglet Maison, Activé", 233, 278); }
  if (sim.page === "reveil") { c.fillStyle = D.accent; c.fillText("Réveil", 233, 86); c.fillStyle = alarmDays() ? "#fff" : "#888"; c.fillText(hhmm(alarmAt()), 233, 204); }
  if (sim.page === "regler") {
    const w = sim.adjust, levels = w === "bright" ? 10 : w === "volume" ? 6 : SLEEPS.length, level = w === "bright" ? opt.bright - 1 : opt[w];
    c.fillStyle = D.accent; c.fillText({ bright: "Luminosité", volume: "Son", sleep: "Mise en veille" }[w], 233, 100);
    c.fillStyle = "#fff"; c.fillText(w === "bright" ? opt.bright * 10 + " %" : w === "volume" ? VOLUMES[opt.volume] : sleepName(), 233, 258);
    if (w === "sleep") { c.fillStyle = "#888"; c.fillText(SLEEPS[opt.sleep] ? "sans le toucher" : "écran toujours allumé", 233, 290); }
    for (let i = 0; i < levels; i++) { c.beginPath(); c.arc(233 + (2 * i - (levels - 1)) * 11, 340, 8, 0, 7); if (i <= level) { c.fillStyle = D.accent; c.fill(); } else c.stroke(); }
  }
  pill(sim.page === "root" ? "Fermer" : "Retour");
}
function menuTap(x, y) {
  if (sim.page === "jauges") return openPage("root");
  if (y > 408 && Math.abs(x - 233) < 75) { if (sim.page === "root" || sim.page === "repondre") sim.menu = false; else openPage(["musique", "telactions"].includes(sim.page) ? "telephone" : ["regler", "lieux", "diag", "apropos"].includes(sim.page) ? "reglages" : ["minuteur", "reveil", "telephone"].includes(sim.page) ? "outils" : "root"); return; }
  if (sim.page === "minuteur" && !sim.timer.running && !sim.focus.running && Math.abs(y - 96) < 26 && Math.abs(x - 233) < 100) return alive("focus");
  const list = bubbles(), k = spotsFor(list.length).findIndex(([a, b]) => (x - a) ** 2 + (y - b - 8) ** 2 <= 3600);
  if (k < 0) return;
  const [, , act, item] = list[k];
  if (act === "objet") give(item);
  else if (act === "costume") { opt.costume = (costumeChoice() + 1) % 4; sim.since = performance.now(); }
  else if (act === "lieux") openPage("lieux");
  else if (act === "telephone") openPage("telephone");
  else if (act === "tel") { tel.on = !tel.on; if (!tel.on) tel.queue = []; sim.since = performance.now(); }
  else if (act === "teltxt") { tel.text = !tel.text; sim.since = performance.now(); }
  else if (act === "telsonne" || act === "teloubli" || act === "carte") toast("Sur la carte uniquement");
  else if (act === "telmusique") openPage("musique");
  else if (act === "telactions") openPage("telactions");
  else if (act === "teloubli2") { tel.forget = !tel.forget; sim.since = performance.now(); }
  else if (act === "telgps") { tel.gps = !tel.gps; sim.since = performance.now(); }
  else if (act === "mu") { phoneMusic(); sim.since = performance.now(); }
  else if (act.startsWith("rep:")) { sim.menu = false; show("content", "Envoyé : " + REPLIES[+act.slice(4)]); if ($("#snd")?.checked) beep("chirp"); }
  else if (act === "diag") openPage("diag");
  else if (act === "apropos") openPage("apropos");
  else if (act === "chezmoi") { sim.menu = false; show("content", setHome()); beep("chirp"); }
  else if (act === "garer") { parkHere(); beep("chirp"); }
  else if (act === "finir") { sim.focus.running = false; sim.since = performance.now(); }
  else if (act === "suite") { sim.part++; sim.since = performance.now(); }
  else if (act === "dormir") { sim.menu = false; sim.asleep = !sim.asleep; sim.napUntil = 0; sim.sulking = false; sim.focus.running = false; if (sim.asleep) { sim.game = null; sim.riddle = null; sim.lamp = 0; show("endormi", "Bonne nuit... ne me dérange pas."); if ($("#snd")?.checked) beep("ronron"); } else { sim.until = 0; fire("reveil"); } }
  else if (act === "lumiere" || act === "son" || act === "veille") { sim.adjust = { lumiere: "bright", son: "volume", veille: "sleep" }[act]; openPage("regler"); }
  else if (act === "minuteur") { sim.part = 0; openPage(sim.timer.running || sim.focus.running ? "minuteur" : "outils"); }
  else if (["niveau", "respirer", "compteur"].includes(act)) { if (act === "niveau" && !sim.tilt.x && !sim.tilt.y) sim.tilt = { x: 6, y: -4 }; setMode(act); }
  else if (act === "message") startRecord("message");
  else if (act === "qr") { sim.menu = false; toast("Les QR codes s'affichent sur la carte (Réglages → Recevoir pour les saisir)."); }
  else if (act === "compte") openPage("minuteur");
  else if (act === "reveil") openPage("reveil");
  else if (["h-", "h+", "m-", "m+"].includes(act)) { setAlarm(alarmAt() + (act[0] === "h" ? 60 : 5) * (act[1] === "+" ? 1 : -1), alarmDays() || 1); beep("bip"); }
  else if (act === "jours") { setAlarm(alarmAt(), (alarmDays() + 1) % 3); beep("bip"); }
  else if (act === "veilleuse") lamp(true);
  else if (act === "blague") telling(joke(), "content");
  else if (act === "devinette") telling(riddle(), "concentres");
  else if (act === "de" || act === "piece") { sim.menu = false; sim.sulking = false; gameStart(act, performance.now()); }
  else if (act === "pas") telling(stepsLine(), "content");
  else if (act === "dates") telling(countLine(), "content");
  else if (act === "lancer") { startTimer(); sim.menu = false; show("concentres", `C'est parti : ${durationText(sim.timer.minutes)} !`); if ($("#snd")?.checked) beep("chirp"); }
  else if (act === "arreter") { sim.timer.running = false; sim.since = performance.now(); }
  else if (sim.page === "minuteur" && (act === "moins" || act === "plus")) timerAdd(act === "plus" ? 1 : -1);
  else if (act === "moins" || act === "plus") { const d = act === "plus" ? 1 : -1, w = sim.adjust;
    opt[w] = w === "bright" ? Math.max(1, Math.min(10, opt[w] + d)) : Math.max(0, Math.min(w === "volume" ? 5 : SLEEPS.length - 1, opt[w] + d)); if (w === "volume") beep("bip"); }
  else if (act === "zen") { opt.zen = !opt.zen; sim.life = null; sim.offer = 0; }
  else if (act === "bavardage") opt.talk = (opt.talk + 1) % 3;
  else if (act === "info") toast("Sur la carte uniquement");
  else if (act === "parler") { sim.menu = false; show("alertes", "J'écoute..."); $("#dit")?.focus(); }
  else if (act === "jauges" || act === "reglages") openPage(act);
  else if (act === "maison") { sim.part = 0; openPage("maison"); }
  else if (act === "entite") { if (commands(item.id)) { sim.lit[item.id] = !sim.lit[item.id]; beep("bip"); } }
  else if (act === "action") toast("Sur la carte : appelle le webhook");
  else { sim.page = act; sim.part = 0; sim.since = performance.now(); }
}
// Heure et météo, comme sur la carte.
const periodEvent = h => h >= 6 && h < 11 ? "bonjour" : h >= 12 && h < 14 ? "midi" : h >= 18 && h < 22 ? "bonsoir" : "";
function drawSky(c, sky, ms) {
  if (sky === "pluie" || sky === "orage" || sky === "neige") {
    const snow = sky === "neige"; c.strokeStyle = "#4682dc"; c.lineWidth = 2;
    for (let i = 0; i < 26; i++) { const x = 40 + (i * 149) % 390, y = 30 + Math.floor(ms / (snow ? 26 : 5) + i * 97) % 400;
      c.beginPath(); if (snow) { c.fillStyle = "#c8d2e6"; c.arc(x + Math.sin(ms / 600 + i) * 8, y, 2 + i % 2, 0, 7); c.fill(); } else { c.moveTo(x, y); c.lineTo(x - 3, y + 13); c.stroke(); } }
    if (sky === "orage" && ms % 5000 < 140) { c.strokeStyle = "#ffe000"; c.beginPath(); c.moveTo(350, 40); c.lineTo(325, 90); c.lineTo(345, 90); c.lineTo(318, 145); c.stroke(); }
  } else if (sky === "soleil") { c.fillStyle = c.strokeStyle = "#fac828"; c.lineWidth = 2; c.beginPath(); c.arc(360, 92, 22, 0, 7); c.fill();
    for (let i = 0; i < 8; i++) { const a = ms / 4000 + i * .785; c.beginPath(); c.moveTo(360 + Math.cos(a) * 29, 92 + Math.sin(a) * 29); c.lineTo(360 + Math.cos(a) * 40, 92 + Math.sin(a) * 40); c.stroke(); } }
  else if (sky === "nuages") { const x = 340 + Math.sin(ms / 5000) * 18; c.fillStyle = "#6e7382"; for (const [a, b, r] of [[0, 92, 20], [24, 84, 26], [48, 94, 18]]) { c.beginPath(); c.arc(x + a, b, r, 0, 7); c.fill(); } c.fillRect(x, 92, 48, 21); }
}
function drawRing(c, percent, label, color) {
  c.lineWidth = 1; c.strokeStyle = "#32323c"; c.beginPath(); c.arc(233, 233, 229, 0, 7); c.stroke();
  c.lineWidth = 7; c.strokeStyle = color; c.beginPath(); c.arc(233, 233, 228.5, -Math.PI / 2, -Math.PI / 2 + percent / 100 * 2 * Math.PI); c.stroke();
  c.fillStyle = "#fff"; c.textAlign = "center"; c.font = "bold 20px Helvetica,Arial"; c.fillText(`${label} ${percent} %`, 233, 34);
}
function drawSleep(c, ms) { c.fillStyle = D.accent; c.font = "bold 30px Helvetica,Arial"; c.textAlign = "left";
  for (let i = 0; i < 3; i++) { const p = Math.floor(ms / 25 + i * 33) % 100; c.fillText(i === 2 ? "Z" : "z", 300 + i * 22 + p / 6, 150 - i * 26 - p / 5); } }
function say(list, key) { const ok = list.map((p, i) => i).filter(i => list[i].text && list[i].level <= sim.g.confiance); if (!ok.length) return ""; let i = ok[Math.floor(Math.random() * ok.length)]; if (ok.length > 1 && i === sim.last[key]) i = ok[(ok.indexOf(i) + 1) % ok.length]; sim.last[key] = i; return list[i].text; }
// Il a proposé quelque chose et on a tapé deux fois : c'est oui (comme acceptOffer dans main.cpp).
function acceptOffer() {
  const k = sim.offer; sim.offer = 0; sim.until = 0;
  if (k === 2) telling(joke(), "content");
  else if (k === 3) telling(riddle(), "concentres");
  else if (k === 4 || k === 5) { sim.part = 0; sim.menu = true; openPage(k === 4 ? "manger" : "boire"); }
  else { const games = careList("jeu").filter(x => !["perroquet", "cherche"].includes(x.game)); if (games.length) give(games[rnd(games.length)]); }
}
function show(expr, text, move = "immobile") { sim.item = ""; sim.expr = expr; sim.text = text; sim.move = move; sim.from = performance.now(); sim.until = performance.now() + 2500 + text.length * 60; }
function fire(id) {
  const r = D.events[id], v = D.evolution[id] || {};
  for (const [k] of G) { let d = v[k] || 0; if (k === "confiance" && d > 0) { d = Math.max(0, Math.min(d, D.evolution.max_par_jour - sim.gain)); sim.gain += d; } sim.g[k] = Math.max(0, Math.min(100, sim.g[k] + d)); }
  show(r.expression, say(r.phrases, id), r.move); if ($("#snd")?.checked) beep(r.sound); gauges();
}
function gauges() { const e = $("#gg"); if (e) e.innerHTML = G.map(([k, l]) => `<div class="row"><span style="width:120px">${l}</span><input type="range" min="0" max="100" value="${sim.g[k]}" data-g="${k}"><b>${sim.g[k]}</b></div>`).join(""); }
function vEssai() {
  if (!sim || sim.id !== D.id) { newSim(); sim.boot = performance.now(); }
  $("#main").innerHTML = `<div class="split"><div class="card"><canvas id="cv" width="466" height="466"></canvas><p class="hint" style="text-align:center">Double clic = double tape · cinq clics = tapes répétées · glisse = caresse · <b>reste appuyé</b> = menu caché</p><div class="row" style="justify-content:center"><button class="b sec s" id="boot">▶ Démarrage</button></div></div>
    <div><div class="card"><h2>Événements</h2><div class="row">${S.model.events.map(([id, l]) => `<button class="b sec s" data-ev="${id}">${l}</button>`).join("")}<button class="b s" data-ev="bavarde">Bavardage</button><button class="b s" data-ev="retourner">Retourner la carte à l'endroit</button></div><div class="row"><label>Complicité <select id="niveau">${opts([[1, "niveau 1"], [2, "niveau 2"], [3, "niveau 3"], [4, "niveau 4"], [5, "niveau 5"]], sim.level)}</select></label>${D.home.progress && D.home.progress_time ? `<label>Reste (min) <input type="number" id="reste" min="0" max="6000" value="${sim.left}" style="width:74px"></label>` : ""}<label><input type="checkbox" id="snd" checked> sons</label><label>Heure <input type="number" id="heure" min="0" max="23" value="${sim.hour}" style="width:62px"></label><label>Météo <select id="ciel">${opts([["", "inconnue"], ["soleil", "soleil"], ["nuages", "nuages"], ["pluie", "pluie"], ["orage", "orage"], ["neige", "neige"]], sim.sky)}</select></label>${D.home.progress ? `<label>${esc(D.home.progress_name || "Impression")} <input type="range" id="prog" min="0" max="100" value="${sim.progress}" style="width:110px"></label>` : ""}${D.home.progress && D.home.progress_state ? `<label>État <select id="job">${opts([["printing", "en cours"], ["paused", "en pause"], ["complete", "terminée"], ["cancelled", "annulée"]], sim.job)}</select></label>` : ""}</div></div>
    <div class="card"><h2>Vivant et utile</h2><div class="row">${[["bercer", "Le bercer"], ["musique", "Musique"], ["pencheg", "Pencher à gauche"], ["penched", "Pencher à droite"], ["oubli", "L'oublier 6 h"], ["reve", "Un rêve"], ["occupation", "Une occupation"], ["rappel", "Un rappel"], ["focus", "Concentration"], ["etape", "Finir l'étape"], ["garer", "Garer la voiture"], ["marcher", "Marcher 100 m"], ["rdv", "Rendez-vous"], ["copain", "Un autre compagnon"], ["mot", "Laisser un mot"], ["journal", "Journal du soir"], ["fete", "Une date"], ["saison", "Saison"], ["chezmoi", "Ici c'est chez moi"], ["partir", "Quitter la maison"], ["rentrer", "Rentrer"], ["lumiere", "Lumière éteinte le soir"], ["sonne", "Le réveil sonne"], ["pas500", "Marcher 500 pas"], ["lundi", "Humeur du jour"], ["ou", "Où es-tu ?"], ["notif", "Recevoir un message"], ["appel", "Recevoir un appel"], ["musique_tel", "Musique du téléphone"], ["itin", "Guidage"], ["rdv_tel", "Rendez-vous du téléphone"], ["oubli_tel", "S'éloigner du téléphone"], ["froid", "Chercheur : +30 m"], ["chaud", "Chercheur : -30 m"]].map(([id, l]) => `<button class="b sec s" data-ev="vif:${id}">${l}</button>`).join("")}${(D.home.watch || []).map((w, i) => `<button class="b sec s" data-ev="vif:watch${i}">Surveillance : ${esc(w.id || "?")}</button>`).join("")}</div><p class="hint">Sur la carte, tout cela se déclenche tout seul. Quand il boude, glisse sur lui pour vous réconcilier.</p></div>
    <div class="card"><h2>Parle-lui</h2><div class="row"><input class="grow" id="dit" maxlength="200" placeholder="Minuteur 12 minutes · ajoute du lait à la liste · on travaille"><button class="b s" id="direok">Dire</button></div><p class="hint">Sur la carte, ces phrases sont comprises sans IA : à la voix (bulle « Parler », une fois la transcription réglée) ou tapées depuis le téléphone.</p><div class="row"><button class="b sec s" data-ev="lendemain">Passer au lendemain</button><button class="b sec s" data-ev="souvenir">Se souvenir</button><span class="hint" id="jour"></span></div></div>
    <div class="card"><h2>Jauges (essai, non enregistrées)</h2><div id="gg"></div><div class="row"><button class="b sec s" id="rz">Remettre à zéro</button><button class="b sec s" id="hr1">Avancer d'1 heure</button></div></div></div></div>`;
  gauges();
  $("#boot").onclick = () => sim.boot = performance.now();
  $("#main").onclick = e => { const id = e.target.dataset.ev; if (!id) return; if (id.startsWith("vif:")) return alive(id.slice(4)); if (id === "secoue" && sim.alarm) return stopAlarm(); if (id === "secoue" && ["chifumi", "de", "piece", "boule"].includes(sim.game?.kind)) return gameShake(performance.now()); if (id === "secoue" && sim.find) return found(); if (sim.napUntil > performance.now() && ["secoue", "tape_douce", "caresse"].includes(id)) return wakeNap(); if (id === "bavarde") { const h = new Date().getHours(), now = h < 6 ? "nuit" : h < 12 ? "matin" : h < 18 ? "apresmidi" : h < 22 ? "soir" : "nuit"; if (sim.level > 1 && Math.random() < 1 / 3) habit(); else { const m = Math.random() < .25 ? memoryLine() : ""; show("neutre", m || say(D.chatter.filter(p => p.when === "any" || p.when === now), "chat")); } }
    else if (id === "lendemain") { sim.day++; sim.morning = false; $("#jour").textContent = `Jour ${sim.day + 1}`; }
    else if (id === "souvenir") show("neutre", memoryLine() || "(rien à raconter : donne-lui à manger, puis passe au lendemain)");
    else if (id === "retourner") { if (sim.flipped) { sim.flipped = sim.asleep = false; sim.until = 0; fire("reveil"); } }
    else if (id === "face_contre_table") { const slept = sim.asleep; fire(id); if (!slept) { sim.asleep = sim.flipped = true; sim.menu = false; sim.game = null; } }
    else fire(id); };
  $("#niveau").onchange = e => { const up = +e.target.value > sim.level; sim.level = +e.target.value; if (up) show("content", `On se connaît mieux ! Complicité ${sim.level}/5`, "saute"); };
  if ($("#reste")) $("#reste").onchange = e => sim.left = +e.target.value || 0;
  if ($("#prog")) $("#prog").onchange = e => { const before = sim.progress; sim.progress = +e.target.value;
    if (D.home.enabled && !D.home.progress_state && !sim.asleep && before > 0 && before < 100 && sim.progress === 100) show("content", (D.home.progress_name || "Impression") + " : terminé !", "saute"); };
  if ($("#job")) $("#job").onchange = e => { const before = sim.job; sim.job = e.target.value;
    if (!D.home.enabled || sim.asleep || !["printing", "paused"].includes(before)) return;
    const name = D.home.progress_name || "Impression";
    if (sim.job === "complete") show("content", name + " : terminé !", "saute");
    if (sim.job === "cancelled") show("tristes", `${name} : arrêtée à ${sim.progress} %`); };
  $("#heure").onchange = e => { sim.morning = false; sim.hour = Math.max(0, Math.min(23, +e.target.value || 0)); const p = periodEvent(sim.hour); if (p && !sim.asleep) fire(p); };
  $("#ciel").onchange = e => { sim.sky = e.target.value; const ev = { soleil: "soleil", pluie: "pluie", orage: "orage", neige: "neige" }[sim.sky]; if (ev && !sim.asleep) fire(ev); };
  $("#main").oninput = e => { const g = e.target.dataset.g; if (g) { sim.g[g] = +e.target.value; e.target.nextElementSibling.textContent = e.target.value; } };
  $("#rz").onclick = () => { newSim(); gauges(); };
  $("#hr1").onclick = () => { needsTick(3600); gauges(); };
  $("#direok").onclick = () => { if (isWatch() && /heure|what time/i.test($("#dit").value)) showTime(); else tell($("#dit").value); $("#dit").value = ""; };
  $("#dit").onkeydown = e => { if (e.key === "Enter") $("#direok").click(); };
  const cv = $("#cv"), c = cv.getContext("2d"); let start = null, timerLong = 0, last = performance.now();
  const tapper = { n: 0, last: 0 };                       // même règle que Taps sur la carte
  const feedTap = ms => { tapper.n = tapper.n && tapper.n < 5 && ms - tapper.last <= 500 ? tapper.n + 1 : 1; tapper.last = ms; return tapper.n; };
  const at = e => { const r = cv.getBoundingClientRect(); return [(e.clientX - r.left) * 466 / r.width, (e.clientY - r.top) * cv.height / r.height - (isWatch() ? BAND : 0)]; };
  cv.style.touchAction = "none"; cv.oncontextmenu = e => e.preventDefault();
  let dial = null;                                          // minuteur : le doigt tourne sur le bord
  cv.onpointerdown = e => { if (sim.find) return found(); if (sim.alarm) return stopAlarm(); if (sim.lamp && !sim.menu) return lamp(false); start = [e.clientX, e.clientY]; const p = at(e); sim.finger = { x: p[0], y: p[1], at: performance.now(), held: true }; dial = sim.menu && sim.page === "minuteur" && !sim.timer.running && Math.hypot(p[0] - 233, p[1] - 233) > 150 && !spotsFor(3).some(([a, b]) => (p[0] - a) ** 2 + (p[1] - b - 8) ** 2 <= 3600) ? { p, on: false } : null; clearTimeout(timerLong); timerLong = setTimeout(() => { start = null; openPage("root"); if (sim.mode) sim.mode = ""; else if (sim.game) sim.game = null; else sim.menu = !sim.menu; }, 1200); };
  cv.onpointermove = e => { if (sim.finger.held) { const p = at(e); if (sim.game?.kind === "labyrinthe" && !sim.menu) { mazeMove(p[0] - sim.finger.x, p[1] - sim.finger.y, performance.now()); clearTimeout(timerLong); } sim.finger.x = p[0]; sim.finger.y = p[1]; } if (start && Math.hypot(e.clientX - start[0], e.clientY - start[1]) > 40) clearTimeout(timerLong);
    if (start && dial) { const p = at(e); if (!dial.on && Math.hypot(p[0] - dial.p[0], p[1] - dial.p[1]) > 15) { dial.on = true; sim.timer.turned = 0; clearTimeout(timerLong); } if (dial.on) { timerTurn(...dial.p, ...p); dial.p = p; } } };
  cv.onpointercancel = () => sim.finger.held = false;
  cv.onpointerup = e => { sim.finger.held = false; sim.finger.at = performance.now(); clearTimeout(timerLong); if (!start) return; const far = Math.hypot(e.clientX - start[0], e.clientY - start[1]) > 40; start = null; const [px, py] = at(e);
    if (dial?.on) return;
    if (sim.timer.ringing) { sim.timer.ringing = false; sim.until = 0; return; }
    if (sim.menu) return menuTap(px, py);
    if (sim.mode) return modeTap(px, py, far);
    if (sim.rec) return;
    if (sim.game) { tapper.n = 0; return gameTap(px, py, performance.now()); }
    const sleeping = () => show("endormi", "Chut... je dors. Appui long pour me réveiller.");
    if (far) { tapper.n = 0;                                 // la caresse
      if (sim.napUntil > performance.now()) return wakeNap();
      if (sim.asleep) return sleeping();
      if (sim.sulking) return makeUp();
      if (reunion()) return;
      sim.log.strokes++; return fire("caresse"); }
    const n = feedTap(performance.now());                    // une tape seule ne le dérange pas
    if (n === 5 && !sim.asleep && !sim.sulking) return fire("tapes_repetees");
    if (n !== 2) return;
    if (tel.replyUntil > performance.now() && !sim.asleep && tel.on) { tel.replyUntil = 0; sim.until = 0; sim.menu = true; openPage("repondre"); return; }
    if (sim.napUntil > performance.now()) return wakeNap();
    if (sim.sulking && !sim.asleep) { show("fronces", "Hmpf."); if ($("#snd")?.checked) beep("grogne"); return; }
    if (sim.offer && sim.offerUntil > performance.now() && !sim.asleep) return acceptOffer();
    if (sim.nag) { sim.nag = false; show("content", "C'est noté, bravo !", "saute"); if ($("#snd")?.checked) beep("chirp"); return; }
    if (!sim.asleep && sim.voice) { sim.voice = false; show("content", "Un message pour toi !", "approche"); if ($("#snd")?.checked) beep("melodie"); return; }
    if (!sim.asleep && sim.notes.length) { show("content", "Un mot pour toi : " + sim.notes.shift(), "approche"); if ($("#snd")?.checked) beep("chirp"); return; }
    if (sim.timer.running || sim.focus.running || printing() >= 0) { show(sim.asleep ? "endormi" : "content", [sim.focus.running ? focusLine() : "", sim.timer.running ? "Minuteur : encore " + clockText(timerLeft()) : "", printing() >= 0 ? progressLine() : ""].filter(x => x).join(". ")); if (!sim.asleep && $("#snd")?.checked) beep("bip"); return; }
    if (!sim.asleep && D.behave.journal && sim.hour >= 21 && sim.told !== sim.day) { sim.told = sim.day; show("fermes_souriants", journalLine(sim.log), "assis"); sim.until = performance.now() + 9000; return; }
    if (morning()) return;
    if (sim.asleep) return sleeping();
    if (!reunion()) fire("tape_douce"); };
  animate(cv, () => { const ms = performance.now();
    const sec = Math.floor((ms - last) / 1000); if (sec > 0) { needsTick(sec); last += sec * 1000; }
    timerTick(ms); focusTick(ms); phoneTick(ms); alarmTick(ms); recordTick(ms); findTick(ms);
    if (sim.riddle && ms >= sim.riddle.at && !sim.menu && !sim.game) { const a = sim.riddle.answer; sim.riddle = null; telling("Réponse : " + a, "content"); sim.move = "saute"; }
    if (sim.boot && ms - sim.boot < SPLASH_MS) return splashDraw(cv, ms - sim.boot);
    if (sim.lamp && ms >= sim.lamp) sim.lamp = 0;
    if (sim.lamp && !sim.menu && !sim.timer.ringing && !sim.alarm) return drawLamp(c);
    if (sim.napUntil && ms > sim.napUntil) { sim.napUntil = 0; show("grands_ouverts", dreamLine()); }
    if (sim.menu) return drawMenu(c);
    if (sim.mode) return drawMode(c, ms);
    gameUpdate(ms);
    const talking = ms < sim.until, g = sim.game;
    const n = sim.n;
    const napping = sim.napUntil > ms, dancing = sim.danceUntil > ms && !opt.zen, working = sim.focus.running && !sim.focus.rest;
    if ((n.drunk || n.high) && !sim.asleep && !napping && !sim.sulking && !working && !g && !talking && ms > sim.next) { sim.next = ms + 6000 + Math.random() * 6000; show(restExpr(ms), stateLine()); return; }
    const free = !opt.zen && D.behave.routine && !sim.asleep && !napping && !working && !dancing && !sim.sulking && !g && !n.drunk && !n.high;
    let living = null;
    if (free) {
      const games = careList("jeu").filter(x => !["perroquet", "cherche"].includes(x.game));
      const have = (games.length ? 1 : 0) + (D.jokes?.length ? 2 : 0) + (D.riddles?.length ? 4 : 0);
      living = lifeStep(sim.life ||= newLife(), Math.floor(ms), sim.hour, restLevel(sim.hour, n), needKind(n), opt.talk, have, Math.floor(Math.random() * 4294967296));
      if (living.arrive && !talking) { show(living.expression, living.line, living.move);
        if (living.offer) { sim.offer = living.offer; sim.offerUntil = ms + 20000; sim.until = ms + 12000; } }
    }
    let e = sim.asleep ? "endormi" : ms < sim.until ? sim.expr : restExpr(ms) || living?.expression || "neutre";
    if (e === "neutre" && !talking && (sim.hour >= 23 || sim.hour < 6) && ms % 40000 < 2000) e = "mi_clos";
    if (e === "neutre" && !talking && needy(n) && ms % 45000 < 3000) e = "tristes";
    const maze = g?.kind === "labyrinthe" && !g.over;
    stage = sim.asleep ? null : { on: !!g, x: maze ? g.bx - 233 : g ? g.x : 0, y: maze ? g.by - 233 : g ? g.y : 0, zoom: maze ? .22 : g && g.kind === "attrape" ? .55 : .85, rest: restLevel(sim.hour, n), woozy: g ? 0 : e === "rire" ? 3 : n.high && n.herbe >= n.alcool ? 2 : n.drunk ? 1 : n.high ? 2 : 0 };
    if (living && stage) stage.w = { x: D.view === "portrait" ? living.x * .15 : D.view === "visage" ? 0 : living.x, walking: living.walking && D.view === "corps", left: living.left, act: living.pose };
    sim.slidePx += ((ms < sim.slide.until ? sim.slide.x : 0) - sim.slidePx) * .12;
    if (!sim.asleep && !g) {
      if (napping) e = "endormi";
      else if (!talking && sim.sulking) e = seqOf("boude") ? "boude" : Math.floor(ms / 4000) % 2 ? "fronces" : "regard_droite";
      else if (!talking && dancing) e = "content";
      else if (!talking && working) e = "concentres";
      if (sim.sulking) stage = { on: true, x: 100, y: 40, zoom: .7, woozy: 0 };
      else if (!napping && Math.abs(sim.slidePx) > 2) stage = { ...stage, px: sim.slidePx };
    }
    if (g) e = g.kind === "devine" ? (g.look ? (g.look < 0 ? "regard_gauche" : "regard_droite") : "concentres") : g.kind === "simon" ? "concentres" : g.kind === "chifumi" ? (g.look ? "content" : "concentres") : talking ? sim.expr : "content";
    if (g?.kind === "chifumi" && stage) { stage.y = -38; stage.zoom = .66; }
    if (g?.kind === "simon" && stage) { stage.y = -20; stage.zoom = .42; }
    if (!sim.asleep && !g && (sim.finger.held || ms - sim.finger.at < 700) && (e === "neutre" || (talking && !sim.text && !sim.item && sim.move === "immobile")) && Math.abs(sim.finger.x - 233) > 55) e = sim.finger.x < 233 ? "regard_gauche" : "regard_droite";
    const hop = !sim.asleep && !talking && !g && n.boost === "energie" && ms % 10000 < 900;
    const step = dancing && !napping && !sim.asleep && !g ? ["saute", "tourne", "salut", "secoue"][Math.floor(ms / 2000) % 4] : "";
    const choice = costumeChoice(), dress = choice === 1 ? (D.behave.season ? sim.season : 0) : choice ? choice - 1 : 0, costume = dress === 1 ? "noel" : "halloween";
    if (e === "neutre" && !g && !sim.asleep && dress && D.expressions[costume]?.frames.some(has)) e = costume;
    screenFrame(c, e, maze || ["chifumi", "simon"].includes(g?.kind) ? "" : g ? g.text : talking ? sim.text : "", ms, step || (hop ? "saute" : talking ? sim.move : "immobile"), step ? ms % 2000 : hop ? ms % 10000 : ms - (sim.from || 0), !!step || hop || !!g || (talking && !(sim.expr === "neutre" && sim.move === "immobile")));
    if (!sim.asleep && !g && D.behave.season) drawSeason(c, sim.season, ms);
    if (sim.party > ms) drawConfetti(c, ms);
    if (maze) drawMaze(c);
    if (g?.kind === "chifumi") { c.textAlign = "center"; c.font = "bold 22px Helvetica,Arial"; c.fillStyle = "#fff"; c.fillText(g.text, 233, 62); if (!g.look) RPS_NAMES.forEach((n, i) => drawBubble(c, [137 + i * 96, 356], [n, "", "", null, n[0]], 96, 1)); }
    if (g?.kind === "simon") {                                // quatre zones en couronne
      [182, 272, 92, 2].forEach((from, i) => { c.fillStyle = PADS[i][g.look === i + 1 ? 1 : 0]; c.beginPath(); c.arc(233, 233, 230, from * Math.PI / 180, (from + 86) * Math.PI / 180); c.arc(233, 233, 150, (from + 86) * Math.PI / 180, from * Math.PI / 180, true); c.fill(); });
      c.textAlign = "center"; c.font = "bold 22px Helvetica,Arial"; c.fillStyle = "#fff"; c.fillText(g.text, 233, 346); }
    if (!sim.asleep && !g && (sim.notes.length || sim.voice)) drawEnvelope(c, 233, 62);
    stage = null;
    if (sim.asleep || napping) drawSleep(c, ms); else if (!g) { drawSky(c, sim.sky, ms); drawAmbiance(c, e, ms); }
    if (!g && sim.timer.running) { drawArc(c, timerLeft() / (sim.timer.minutes * 60), 228.5, 7, D.accent); c.textAlign = "center"; c.font = "bold 22px Helvetica,Arial"; c.fillStyle = "#fff"; c.fillText(clockText(timerLeft()), 233, 40); }
    else if (!g && sim.focus.running) { drawArc(c, focusLeft() / ((sim.focus.rest ? 5 : 25) * 60), 228.5, 7, "#aa78ff"); c.textAlign = "center"; c.font = "bold 22px Helvetica,Arial"; c.fillStyle = "#fff"; c.fillText(clockText(focusLeft()), 233, 40); }
    else if (!g && printing() >= 0 && printing() < 100) drawRing(c, sim.progress, D.home.progress_name || "Impression", jobNow() === "paused" ? "#f0aa14" : D.accent);
    if (talking && sim.item) { const lift = Math.abs(Math.sin(ms / 380)) * 30; drawIcon(c, "i_" + sim.item, 345 - lift / 2, 290 - lift, 112); }
    if (sim.alarm) { c.fillStyle = `rgba(0,0,0,${.7 * Math.max(0, 1 - (ms - sim.alarm) / 60000)})`; c.fillRect(0, 0, 466, 466); } });
}

document.addEventListener("click", e => { const id = e.target.dataset?.hear; if (id) beep(D.care.items.find(i => i.id === id)?.sound); });   // « Écouter » un objet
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

function vHisto() {
  $("#main").innerHTML = `<div class="card"><h2>Sauvegardes</h2><p class="hint">Créées avant chaque changement (40 gardées). Restaurer remet <b>tous</b> les compagnons dans l'état de ce moment.</p><button class="b sec" id="bk">Sauvegarder maintenant</button>
    <table>${S.backups.map(b => `<tr><td>${esc(b)}</td><td style="text-align:right"><button class="b sec s" data-r="${esc(b)}">Restaurer</button></td></tr>`).join("") || "<tr><td class='hint'>Aucune pour l'instant.</td></tr>"}</table></div>`;
  $("#bk").onclick = () => act(() => api("/api/backup", {}), "Sauvegarde créée");
  $("#main").onclick = async e => { const r = e.target.dataset.r; if (r && confirm("Restaurer " + r + " ?")) { setDirty(false); aid++; await act(() => api("/api/restore", { name: r }), "Restauré"); } };
}
load().catch(e => $("#main").textContent = "Erreur : " + e.message);
