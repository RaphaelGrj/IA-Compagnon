// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Icônes d'origine de l'appli téléphone, dessinées à l'ouverture (mêmes dessins que studio/icons/*.png, sur une grille 96 x 96).
window.MODEL.icons = (() => {
  const W = "#f4f4f4", BUN = "#e0a046", GREEN = "#55b045", MEAT = "#8a4520", RED = "#d8423a", YEL = "#f5c02c", BLUE = "#48a6ee", CY = "#40d8f0", PINK = "#f590b4", GREY = "#c8c8c8";
  let g;
  const fill = c => { g.fillStyle = c; g.fill(); };
  const rr = (x, y, a, b, r, c) => { g.beginPath(); g.roundRect(x, y, a - x, b - y, r); fill(c); };
  const el = (x, y, a, b, c) => { g.beginPath(); g.ellipse((x + a) / 2, (y + b) / 2, (a - x) / 2, (b - y) / 2, 0, 0, 2 * Math.PI); fill(c); };
  const path = pts => { g.beginPath(); pts.forEach((p, i) => i ? g.lineTo(...p) : g.moveTo(...p)); };
  const pg = (pts, c) => { path(pts); g.closePath(); fill(c); };
  const ln = (pts, c, w) => { path(pts); g.strokeStyle = c; g.lineWidth = w; g.lineJoin = "round"; g.stroke(); };
  const arc = (x, y, a, b, from, to, c, w) => { g.beginPath(); g.ellipse((x + a) / 2, (y + b) / 2, (a - x - w) / 2, (b - y - w) / 2, 0, from * Math.PI / 180, (to <= from ? to + 360 : to) * Math.PI / 180); g.strokeStyle = c; g.lineWidth = w; g.stroke(); };
  const dome = (x, y, a, b, c) => { g.beginPath(); g.moveTo((x + a) / 2, (y + b) / 2); g.ellipse((x + a) / 2, (y + b) / 2, (a - x) / 2, (b - y) / 2, 0, Math.PI, 2 * Math.PI); g.closePath(); fill(c); };
  const glass = (c, top = W) => { pg([[26, 22], [70, 22], [64, 88], [32, 88]], c); arc(26, 14, 70, 30, 0, 360, top, 4); ln([[26, 22], [32, 88], [64, 88], [70, 22]], W, 4); };
  const star = (cx, cy, r) => Array.from({ length: 10 }, (_, i) => { const a = -Math.PI / 2 + i * Math.PI / 5, k = i % 2 ? r * .45 : r; return [cx + Math.cos(a) * k, cy + Math.sin(a) * k]; });
  const couverts = () => { for (const x of [20, 30, 40]) rr(x, 8, x + 5, 36, 2, W); rr(20, 32, 45, 46, 6, W); rr(29, 40, 37, 90, 4, W); el(58, 6, 80, 52, W); rr(65, 40, 73, 90, 4, W); };
  const joint = () => { pg([[10, 74], [16, 86], [76, 46], [66, 32]], W); pg([[10, 74], [16, 86], [30, 77], [22, 66]], "#d0a060"); el(64, 30, 80, 48, "#f07020"); for (const [a, b] of [[74, 24], [68, 12], [80, 8]]) el(a, b, a + 12, b + 10, "#b8c4b8"); };
  const draw = {
    i_hamburger() { dome(10, 10, 86, 75, BUN); rr(8, 44, 88, 54, 5, GREEN); rr(12, 53, 84, 66, 6, MEAT); pg([[12, 52], [84, 52], [66, 62], [52, 54]], YEL); rr(10, 67, 86, 82, 7, BUN); for (const [x, y] of [[32, 24], [48, 19], [62, 27], [44, 32]]) el(x, y, x + 6, y + 4, W); },
    i_tacos() { for (const [x, c] of [[22, GREEN], [34, RED], [48, GREEN], [60, RED], [70, GREEN]]) el(x, 26, x + 20, 50, c); dome(6, 30, 90, 114, YEL); rr(6, 68, 90, 74, 3, BUN); },
    i_pizza() { pg([[14, 20], [82, 20], [48, 90]], YEL); rr(10, 10, 86, 24, 7, BUN); for (const [x, y] of [[28, 30], [54, 34], [40, 54]]) el(x, y, x + 14, y + 14, RED); },
    i_frites() { for (let x = 26; x < 70; x += 9) rr(x, 10 + (x % 3) * 5, x + 7, 60, 2, YEL); pg([[18, 42], [78, 42], [68, 90], [28, 90]], RED); el(38, 56, 58, 76, W); },
    i_glace() { pg([[28, 46], [68, 46], [48, 92]], BUN); el(22, 22, 56, 56, PINK); el(42, 22, 76, 56, "#f7e3b0"); el(32, 6, 66, 40, "#8a5530"); },
    i_gateau() { rr(14, 46, 82, 86, 6, PINK); rr(14, 62, 82, 70, 2, W); rr(14, 40, 82, 52, 6, W); rr(45, 20, 51, 40, 2, BLUE); el(42, 8, 54, 22, YEL); },
    i_pomme() { el(14, 24, 58, 86, RED); el(38, 24, 82, 86, RED); ln([[48, 32], [50, 12]], MEAT, 5); el(52, 10, 74, 24, GREEN); },
    i_repas() { el(6, 34, 90, 86, W); el(16, 40, 80, 78, "#dcdcdc"); el(24, 40, 52, 64, MEAT); el(48, 46, 74, 68, GREEN); el(34, 56, 56, 72, YEL); },
    i_snack() { rr(20, 14, 76, 86, 10, "#e8913a"); rr(20, 38, 76, 62, 2, W); el(38, 40, 58, 60, RED); },
    i_eau() { glass(BLUE); },
    i_jus() { glass("#f59a22"); ln([[52, 60], [70, 6]], GREEN, 5); },
    i_soda() { rr(26, 14, 70, 88, 9, RED); rr(30, 8, 66, 18, 4, GREY); rr(26, 40, 70, 58, 0, W); el(40, 42, 56, 57, BLUE); },
    i_cafe() { arc(58, 42, 88, 70, 270, 90, W, 7); rr(18, 36, 70, 86, 12, W); el(22, 32, 66, 46, MEAT); for (const x of [30, 46]) ln([[x, 26], [x + 5, 18], [x, 10]], "#b0b0b0", 4); },
    i_biere() { arc(56, 36, 88, 76, 270, 90, W, 7); rr(20, 30, 68, 88, 7, YEL); for (const x of [16, 30, 44, 56]) el(x, 16, x + 20, 38, W); for (const x of [32, 46]) ln([[x, 46], [x, 76]], "#ffe07a", 4); },
    i_joint: joint,
    i_attrape() { for (const [r, c] of [[42, RED], [30, W], [18, RED], [7, W]]) el(48 - r, 48 - r, 48 + r, 48 + r, c); },
    i_devine() { pg([[6, 48], [34, 22], [34, 74]], CY); pg([[90, 48], [62, 22], [62, 74]], YEL); },
    i_danse() { ln([[38, 70], [38, 20], [76, 12], [76, 62]], CY, 7); el(18, 60, 42, 80, CY); el(56, 52, 80, 72, CY); },
    i_labyrinthe() { arc(8, 8, 88, 88, 30, 330, CY, 7); arc(24, 24, 72, 72, 210, 150, CY, 7); pg(star(48, 48, 13), YEL); },
    m_lieux() { el(22, 8, 74, 60, RED); pg([[25, 46], [71, 46], [48, 90]], RED); el(37, 23, 59, 45, W); },
    m_capteurs() { arc(8, 8, 88, 88, 0, 360, CY, 6); arc(26, 26, 70, 70, 0, 360, CY, 5); ln([[48, 48], [76, 24]], GREEN, 7); el(41, 41, 55, 55, W); },
    m_costume() { pg([[18, 70], [52, 10], [78, 70]], RED); ln([[52, 12], [78, 30]], RED, 10); el(70, 24, 90, 44, W); rr(12, 66, 84, 84, 9, W); },
    m_outils() { arc(32, 12, 64, 44, 180, 0, GREY, 7); rr(10, 30, 86, 82, 10, RED); rr(10, 48, 86, 56, 0, "#902820"); rr(40, 44, 56, 62, 3, YEL); },
    m_reveil() { el(12, 8, 40, 34, YEL); el(56, 8, 84, 34, YEL); ln([[30, 76], [22, 90]], W, 7); ln([[66, 76], [74, 90]], W, 7); el(18, 18, 78, 80, RED); el(27, 27, 69, 71, W); ln([[48, 34], [48, 50], [60, 56]], "#303040", 5); },
    m_veilleuse() { el(12, 12, 80, 80, YEL); el(32, 4, 92, 64, "#1e1e28"); pg(star(72, 66, 14), W); },
    m_blague() { el(10, 10, 86, 72, YEL); pg([[24, 60], [16, 88], [44, 70]], YEL); el(30, 28, 40, 40, "#303040"); el(56, 28, 66, 40, "#303040"); arc(28, 28, 68, 62, 20, 160, "#303040", 6); },
    m_devinette() { arc(24, 8, 72, 56, 180, 90, CY, 13); ln([[48, 50], [48, 66]], CY, 13); el(40, 76, 56, 92, CY); },
    m_de() { rr(12, 12, 84, 84, 14, W); for (const [a, b] of [[30, 30], [66, 30], [48, 48], [30, 66], [66, 66]]) el(a - 7, b - 7, a + 7, b + 7, "#303040"); },
    m_piece() { el(8, 8, 88, 88, YEL); arc(18, 18, 78, 78, 0, 360, "#c89010", 5); pg(star(48, 49, 22), "#c89010"); },
    m_pas() { el(20, 22, 44, 64, CY); el(24, 68, 40, 84, CY); el(52, 10, 76, 52, W); el(56, 56, 72, 72, W); },
    m_dates() { rr(12, 16, 84, 86, 10, W); rr(12, 16, 84, 36, 8, RED); rr(28, 8, 36, 24, 3, GREY); rr(60, 8, 68, 24, 3, GREY); el(30, 46, 50, 66, PINK); el(46, 46, 66, 66, PINK); pg([[31, 59], [65, 59], [48, 79]], PINK); },
    i_chifumi() { ln([[34, 50], [26, 14]], "#f0c090", 14); ln([[50, 48], [62, 12]], "#f0c090", 14); rr(24, 42, 72, 84, 18, "#f0c090"); el(52, 46, 70, 66, "#d8a070"); },
    i_simon() { el(8, 8, 88, 88, W); pg([[48, 48], [13, 48], [16, 30], [30, 16], [48, 13]], "#3cf06e"); pg([[48, 48], [48, 13], [66, 16], [80, 30], [83, 48]], RED); pg([[48, 48], [13, 48], [16, 66], [30, 80], [48, 83]], YEL); pg([[48, 48], [83, 48], [80, 66], [66, 80], [48, 83]], "#3c82ff"); el(36, 36, 60, 60, "#282832"); },
    i_boule() { el(14, 8, 82, 76, "#8c5ae6"); el(28, 20, 46, 36, "#cdb4ff"); pg(star(58, 48, 12), W); pg([[30, 70], [66, 70], [76, 88], [20, 88]], GREY); },
    i_perroquet() { el(18, 10, 78, 86, "#32c850"); el(30, 24, 56, 52, W); el(38, 32, 48, 44, "#282832"); pg([[58, 34], [88, 40], [84, 62], [72, 54], [60, 58]], YEL); pg([[30, 14], [44, 2], [52, 14]], RED); },
    i_chaudfroid() { rr(36, 8, 60, 68, 12, W); el(26, 56, 70, 92, W); el(32, 62, 64, 88, RED); rr(43, 34, 53, 72, 4, RED); ln([[70, 20], [88, 20]], "#3c82ff", 8); ln([[70, 40], [84, 40]], CY, 8); },
    m_niveau() { rr(6, 32, 90, 64, 14, GREY); rr(26, 40, 70, 56, 8, "#3cf06e"); el(40, 41, 56, 55, W); ln([[37, 40], [37, 56]], "#282832", 3); ln([[59, 40], [59, 56]], "#282832", 3); },
    m_respirer() { el(8, 8, 88, 88, "#285a8c"); el(20, 20, 76, 76, "#3c82c8"); el(32, 32, 64, 64, CY); el(42, 42, 54, 54, W); },
    m_compteur() { el(14, 26, 82, 92, GREY); rr(26, 44, 70, 66, 6, W); ln([[36, 50], [36, 60]], "#282832", 5); ln([[48, 50], [48, 60]], "#282832", 5); ln([[60, 50], [60, 60]], "#282832", 5); rr(38, 6, 58, 30, 6, CY); },
    m_message() { rr(34, 6, 62, 58, 14, GREY); ln([[22, 40], [26, 62], [48, 72], [70, 62], [74, 40]], W, 7); ln([[48, 72], [48, 90]], W, 7); el(58, 56, 74, 72, PINK); el(70, 56, 86, 72, PINK); pg([[59, 68], [85, 68], [72, 86]], PINK); },
    m_telephone() { rr(28, 8, 68, 88, 9, GREY); rr(33, 18, 63, 76, 3, "#282832"); el(44, 80, 52, 87, W); ln([[41, 36], [55, 58], [48, 66], [48, 30], [55, 38], [41, 58]], CY, 4); },
    m_apropos() { el(12, 12, 84, 84, CY); el(42, 24, 54, 36, W); rr(42, 42, 54, 72, 5, W); },
    m_parler() { rr(8, 16, 88, 70, 22, CY); pg([[28, 66], [22, 88], [48, 68]], CY); },
    m_activites() { pg(star(48, 50, 44), YEL); },
    m_manger: couverts,
    m_boire() { glass(BLUE); },
    m_fumer: joint,
    m_jauges() { for (const [x, h, c] of [[12, 34, GREEN], [38, 56, YEL], [64, 76, CY]]) rr(x, 88 - h, x + 20, 88, 5, c); },
    m_reglages() { for (let k = 0; k < 8; k++) { const x = 48 + Math.cos(k * Math.PI / 4) * 32, y = 48 + Math.sin(k * Math.PI / 4) * 32; el(x - 10, y - 10, x + 10, y + 10, GREY); } el(20, 20, 76, 76, GREY); g.globalCompositeOperation = "destination-out"; el(36, 36, 60, 60, "#000"); },
    m_dormir() { el(16, 16, 80, 80, YEL); g.globalCompositeOperation = "destination-out"; el(34, 6, 92, 64, "#000"); },
    m_lumiere() { for (let k = 0; k < 8; k++) { const a = k * Math.PI / 4; ln([[48 + Math.cos(a) * 30, 48 + Math.sin(a) * 30], [48 + Math.cos(a) * 42, 48 + Math.sin(a) * 42]], YEL, 6); } el(28, 28, 68, 68, YEL); },
    m_son() { pg([[12, 36], [28, 36], [50, 16], [50, 80], [28, 60], [12, 60]], W); arc(44, 30, 70, 66, 300, 60, CY, 6); arc(40, 16, 88, 80, 300, 60, CY, 6); },
    m_veille() { for (const [x, y, s, w] of [[14, 46, 34, 8], [46, 26, 24, 6], [68, 10, 16, 5]]) ln([[x, y], [x + s, y], [x, y + s], [x + s, y + s]], CY, w); },
    m_bavardage() { draw.m_parler(); },
    m_minuteur() { el(14, 18, 82, 86, CY); el(22, 26, 74, 78, "#222"); rr(42, 6, 54, 20, 3, W); ln([[48, 52], [48, 34]], W, 7); ln([[48, 52], [62, 60]], W, 7); },
    m_maison() { pg([[48, 8], [90, 46], [6, 46]], CY); rr(18, 42, 78, 86, 5, W); rr(39, 58, 57, 86, 3, BUN); },
    m_wifi() { for (const [r, w] of [[44, 8], [28, 8]]) arc(48 - r, 70 - r, 48 + r, 70 + r, 225, 315, CY, w); el(40, 62, 56, 78, CY); },
    m_recevoir() { ln([[48, 10], [48, 58]], GREEN, 10); pg([[26, 42], [70, 42], [48, 68]], GREEN); ln([[14, 66], [14, 84], [82, 84], [82, 66]], W, 8); },
    g_bonheur() { el(10, 18, 52, 60, RED); el(44, 18, 86, 60, RED); pg([[13, 48], [83, 48], [48, 86]], RED); },
    g_humeur() { el(10, 10, 86, 86, YEL); el(30, 32, 40, 44, "#222"); el(56, 32, 66, 44, "#222"); arc(28, 36, 68, 70, 20, 160, "#222", 6); },
    g_faim: couverts,
    g_soif() { el(22, 36, 74, 90, BLUE); pg([[25, 52], [48, 6], [71, 52]], BLUE); },
  };
  return Object.fromEntries(Object.entries(draw).map(([n, f]) => { const c = document.createElement("canvas"); c.width = c.height = 96; g = c.getContext("2d"); f(); return [n, c.toDataURL("image/png")]; }));
})();
