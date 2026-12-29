/* Atelier marionnette : à partir de quatre vues du personnage (face, droite, gauche, dos) et des mêmes images avec
   d'autres expressions, on entoure les parties, on place les articulations, et le Studio fabrique les animations (20 images/s).
   Elles sont rangées comme les séquences 3D. © RaphaelGrj - R-Bot. */
const Marionnette = (() => {
  const FPS = 20, K = 2;   // calques travaillés en double taille, pour des rotations propres
  // [identifiant, nom, a une articulation, devant le corps par défaut]
  const LIMBS = [["head", "Tête", true, true], ["arm_l", "Bras à gauche de l'image", true, false], ["arm_r", "Bras à droite de l'image", true, false],
    ["leg_l", "Jambe à gauche de l'image", true, false], ["leg_r", "Jambe à droite de l'image", true, false], ["extra", "Antenne, oreille ou queue", true, false]];
  const SIDE = [["head", "Tête", true, true], ["arm_near", "Bras devant", true, true], ["arm_far", "Bras derrière (facultatif)", true, false],
    ["leg_near", "Jambe devant", true, false], ["leg_far", "Jambe derrière (facultatif)", true, false], ["extra", "Antenne, oreille ou queue", true, false]];
  const PARTS = { face: [...LIMBS, ["eye1", "Œil 1", false, true], ["eye2", "Œil 2", false, true], ["mouth", "Bouche", false, true]],
    droite: [...SIDE, ["eye1", "Œil", false, true], ["mouth", "Bouche", false, true]], gauche: [...SIDE, ["eye1", "Œil", false, true], ["mouth", "Bouche", false, true]],
    dos: LIMBS, diag_d: [], diag_g: [] };
  const VIEWS_ = [["face", "De face"], ["droite", "Vers la droite"], ["gauche", "Vers la gauche"], ["dos", "De dos"], ["diag_d", "3/4 droite (facultatif)"], ["diag_g", "3/4 gauche (facultatif)"]];
  // expressions qu'on peut fournir pour une vue (les mêmes images, seul le visage change)
  const FACES_OF = { face: ["clignement", "parle", "content", "grands_ouverts", "fronces", "tristes", "fermes_souriants", "fermes", "mi_clos", "endormi", "spirales", "alertes", "concentres", "regard_gauche", "regard_droite"], droite: ["clignement"], gauche: ["clignement"] };
  // [animation, nom, durée en secondes, vue]
  const MOVES = [["neutre", "Au repos", 3, "face"], ["salut", "Fait coucou", 3, "face"], ["content", "Content", 1.6, "face"], ["parle", "Parle", 1.2, "face"], ["saute", "Saute", 1.2, "face"],
    ["marche", "Marche vers la droite", 1, "droite"], ["marche_gauche", "Marche vers la gauche", 1, "gauche"], ["tourne", "Demi-tour", 2.4, "dos"], ["boude", "Boude, de dos", 3, "dos"]];
  const FACE_PARTS = ["eye1", "eye2", "mouth"];
  let data, srcs, variants, view, part, drag, move, timerId, rigs, pid, coarse, tol = 20, redo = Promise.resolve(), past = [], last = null;   // past : états d'avant, pour « Annuler » ; tol : force du détourage, comme la « Tolérance » du Studio

  const cv = (w, h) => Object.assign(document.createElement("canvas"), { width: w, height: h || w });
  const image = src => new Promise((ok, ko) => { const i = new Image(); i.onload = () => ok(i); i.onerror = () => ko(new Error("image illisible")); i.src = src; });
  const closed = p => p && p.pts.length >= 3 && p.closed;
  const ready = (v, id) => closed(data[v].parts[id]) && (!PARTS[v].find(x => x[0] === id)?.[2] || data[v].parts[id].pivot);

  /* ---------- image de départ ---------- */
  function bbox(c) {
    const { width: w, height: h } = c, a = c.getContext("2d").getImageData(0, 0, w, h).data;
    let x0 = w, y0 = h, x1 = 0, y1 = 0;
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) if (a[(y * w + x) * 4 + 3] > 40) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
    return x1 >= x0 ? [x0, y0, x1 + 1, y1 + 1] : null;
  }
  // Fond uni (les quatre coins opaques) : on l'efface en partant des bords, puis on retire son liseré.
  function cutBackground(c) {
    const g = c.getContext("2d"), { width: w, height: h } = c, d = g.getImageData(0, 0, w, h), a = d.data, n = w * h;
    const corners = [0, w - 1, (h - 1) * w, n - 1];
    if (!corners.every(i => a[i * 4 + 3] > 250)) return;
    const ref = [a[0], a[1], a[2]], near = i => Math.abs(a[i * 4] - ref[0]) + Math.abs(a[i * 4 + 1] - ref[1]) + Math.abs(a[i * 4 + 2] - ref[2]) < tol * 3;
    const seen = new Uint8Array(n), stack = [];
    for (let x = 0; x < w; x++) stack.push(x, (h - 1) * w + x);
    for (let y = 0; y < h; y++) stack.push(y * w, y * w + w - 1);
    while (stack.length) {
      const i = stack.pop(); if (seen[i] || !near(i)) continue; seen[i] = 1; a[i * 4 + 3] = 0;
      const x = i % w; if (x > 0) stack.push(i - 1); if (x < w - 1) stack.push(i + 1); if (i >= w) stack.push(i - w); if (i < w * (h - 1)) stack.push(i + w);
    }
    let inner = new Uint8Array(n); for (let i = 0; i < n; i++) inner[i] = a[i * 4 + 3] > 8;
    for (let pass = 0; pass < 2; pass++) { const o = new Uint8Array(n); for (let y = 1; y < h - 1; y++) for (let x = 1; x < w - 1; x++) { const i = y * w + x; o[i] = inner[i] && inner[i - 1] && inner[i + 1] && inner[i - w] && inner[i + w]; } inner = o; }
    const from = new Int32Array(n).fill(-1); let front = [];
    for (let i = 0; i < n; i++) if (inner[i]) { from[i] = i; front.push(i); }
    for (let step = 0; step < 6 && front.length; step++) {
      const next_ = [];
      for (const i of front) { const x = i % w; for (const j of [x > 0 ? i - 1 : -1, x < w - 1 ? i + 1 : -1, i - w, i + w]) if (j >= 0 && j < n && from[j] < 0 && a[j * 4 + 3] > 8) { from[j] = from[i]; next_.push(j); } }
      front = next_;
    }
    for (let i = 0; i < n; i++) {
      const j = from[i]; if (j < 0 || inner[i] || a[i * 4 + 3] <= 8) continue;
      let dot = 0, len = 0; for (let k = 0; k < 3; k++) { const way = ref[k] - a[j * 4 + k]; dot += (a[i * 4 + k] - a[j * 4 + k]) * way; len += way * way; }
      if (dot / Math.max(len, 1) > .15) for (let k = 0; k < 3; k++) a[i * 4 + k] = a[j * 4 + k];
    }
    g.putImageData(d, 0, 0);
  }
  // Comme imageSide (index.html), recopié ici : ce fichier est chargé à part et peut être plus récent que la page gardée en cache.
  const hdSide = () => { const [side, k] = S.model.sizes[D.style][D.view]; return D.sd && D.style === "3d" ? Math.round(side * k) : side; };
  // La vue de face fixe la taille de l'atelier : les autres images la suivent.
  const outSide = () => srcs.face ? srcs.face.width : hdSide();
  async function fromSprite(name) {
    const im = await image(rawUrl(name)), side = outSide(), c = cv(side);
    const k = Math.min(side / im.naturalWidth, side / im.naturalHeight), w = im.naturalWidth * k, h = im.naturalHeight * k;
    c.getContext("2d").drawImage(im, (side - w) / 2, side - h, w, h);
    return c;
  }
  // Image importée : fond retiré, puis même taille et mêmes pieds que la vue de face.
  // « like » : cadrage d'une image de base, repris tel quel pour ses variantes d'expression.
  async function fromFile(url, v, like) {
    const im = await image(url), k0 = Math.min(1, 1200 / Math.max(im.naturalWidth, im.naturalHeight));
    const raw = cv(Math.round(im.naturalWidth * k0), Math.round(im.naturalHeight * k0));
    raw.getContext("2d").drawImage(im, 0, 0, raw.width, raw.height);
    cutBackground(raw);
    const b = bbox(raw); if (!b) throw new Error("l'image est vide");
    let t = like && like.rw === raw.width && like.rh === raw.height ? like : null;
    const side = t ? t.side : v === "face" ? hdSide() : outSide();
    if (!t) {
      const other = v !== "face" && srcs.face, ob = other && bbox(other);
      const height = ob ? ob[3] - ob[1] : side * .82, foot = ob ? ob[3] : side - 3;
      const k = Math.min(height / (b[3] - b[1]), side * .94 / (b[2] - b[0]));
      t = { side, rw: raw.width, rh: raw.height, k, x: (side - (b[2] - b[0]) * k) / 2 - b[0] * k, y: foot - b[3] * k };
    }
    const c = cv(side); c.getContext("2d").drawImage(raw, t.x, t.y, raw.width * t.k, raw.height * t.k);
    c.framing = t; c.source = url;          // gardée pour pouvoir refaire le détourage
    return c;
  }
  function mirrored(c) { const o = cv(c.width, c.height), g = o.getContext("2d"); g.translate(c.width, 0); g.scale(-1, 1); g.drawImage(c, 0, 0); o.source = c.source; o.framing = c.framing; o.flipped = !c.flipped; return o; }
  // Décalage qui superpose le mieux la tête d'une variante sur celle de l'image de base.
  function align(base, other, m, n) {
    const pick = [];
    for (let y = 0; y < n; y += 2) for (let x = 0; x < n; x += 2) if (m[(y * n + x) * 4 + 3] > 127) pick.push(x, y);
    let best = 1e18, at = [0, 0];
    for (let dy = -16; dy <= 16; dy++) for (let dx = -16; dx <= 16; dx++) {
      let sum = Math.hypot(dx, dy) * pick.length * .3;
      for (let i = 0; i < pick.length && sum < best; i += 2) {
        const x = pick[i], y = pick[i + 1], u = x + dx, v = y + dy, a = (y * n + x) * 4, b = (v * n + u) * 4;
        if (u < 0 || v < 0 || u >= n || v >= n) { sum += 600; continue; }
        sum += Math.abs(base[a + 3] - other[b + 3]) + (Math.abs(base[a] - other[b]) + Math.abs(base[a + 1] - other[b + 1]) + Math.abs(base[a + 2] - other[b + 2])) / 3;
      }
      if (sum < best) { best = sum; at = [dx, dy]; }
    }
    return at;
  }

  /* ---------- découpe ---------- */
  function path(g, pts, k) { g.beginPath(); pts.forEach(([x, y], i) => g[i ? "lineTo" : "moveTo"](x * k, y * k)); g.closePath(); }
  function mask(n, pts, grow) {
    const c = cv(n), g = c.getContext("2d"); path(g, pts, 1); g.fillStyle = g.strokeStyle = "#000"; g.fill();
    if (grow) { g.lineWidth = grow * 2; g.lineJoin = "round"; g.stroke(); }
    return g.getImageData(0, 0, n, n).data;
  }
  // Remplit les pixels inconnus avec les couleurs voisines (pyramide « push-pull »).
  function fillColors(rgb, known, n) {
    const levels = [{ n, c: new Float32Array(n * n * 3), w: new Float32Array(n * n) }];
    for (let i = 0; i < n * n; i++) if (known[i]) { levels[0].w[i] = 1; for (let k = 0; k < 3; k++) levels[0].c[i * 3 + k] = rgb[i * 4 + k]; }
    while (levels[levels.length - 1].n > 1) {
      const f = levels[levels.length - 1], m = Math.ceil(f.n / 2), c = new Float32Array(m * m * 3), w = new Float32Array(m * m);
      for (let y = 0; y < f.n; y++) for (let x = 0; x < f.n; x++) { const i = y * f.n + x, j = (y >> 1) * m + (x >> 1); w[j] += f.w[i]; for (let k = 0; k < 3; k++) c[j * 3 + k] += f.c[i * 3 + k] * f.w[i]; }
      for (let j = 0; j < m * m; j++) if (w[j] > 0) { for (let k = 0; k < 3; k++) c[j * 3 + k] /= w[j]; w[j] = Math.min(1, w[j]); }
      levels.push({ n: m, c, w });
    }
    for (let l = levels.length - 2; l >= 0; l--) {
      const f = levels[l], s = levels[l + 1];
      for (let y = 0; y < f.n; y++) for (let x = 0; x < f.n; x++) {
        const i = y * f.n + x; if (f.w[i] >= 1) continue;
        const u = Math.max(0, Math.min(s.n - 1, x / 2 - .25)), v = Math.max(0, Math.min(s.n - 1, y / 2 - .25)), x0 = Math.floor(u), y0 = Math.floor(v), x1 = Math.min(s.n - 1, x0 + 1), y1 = Math.min(s.n - 1, y0 + 1), a = u - x0, b = v - y0;
        for (let k = 0; k < 3; k++) {
          const top = s.c[(y0 * s.n + x0) * 3 + k] * (1 - a) + s.c[(y0 * s.n + x1) * 3 + k] * a, bot = s.c[(y1 * s.n + x0) * 3 + k] * (1 - a) + s.c[(y1 * s.n + x1) * 3 + k] * a;
          f.c[i * 3 + k] = f.c[i * 3 + k] * f.w[i] + (top * (1 - b) + bot * b) * (1 - f.w[i]);
        }
        f.w[i] = 1;
      }
    }
    return levels[0].c;
  }
  function erode(m, n, r) {
    let cur = m;
    for (let p = 0; p < r; p++) { const o = new Uint8Array(n * n); for (let y = 1; y < n - 1; y++) for (let x = 1; x < n - 1; x++) { const i = y * n + x; o[i] = cur[i] && cur[i - 1] && cur[i + 1] && cur[i - n] && cur[i + n] ? 1 : 0; } cur = o; }
    return cur;
  }
  function layer(n, px) {
    const small = cv(n); small.getContext("2d").putImageData(new ImageData(px, n, n), 0, 0);
    const c = cv(n * K), g = c.getContext("2d"); g.imageSmoothingQuality = "high"; g.drawImage(small, 0, 0, n * K, n * K);
    return c;
  }
  function info(pts) {
    const xs = pts.map(p => p[0]), ys = pts.map(p => p[1]), x0 = Math.min(...xs), x1 = Math.max(...xs), y0 = Math.min(...ys), y1 = Math.max(...ys);
    return { x0, x1, y0, y1, cx: (x0 + x1) / 2, cy: (y0 + y1) / 2, w: x1 - x0, h: y1 - y0 };
  }
  // Calques d'une vue : le corps (rebouché là où les parties le cachaient) et chaque partie.
  function build(v) {
    let src = srcs[v]; if (!src) return null;
    // la vue « vers la gauche » est travaillée en miroir (comme si elle regardait à droite), puis retournée à la fin
    const flip = v === "gauche", n = src.width;
    let parts = data[v].parts;
    if (flip) { src = mirrored(src); parts = Object.fromEntries(Object.entries(parts).map(([k, p]) => [k, { ...p, pts: p.pts.map(([x, y]) => [n - x, y]), pivot: p.pivot && [n - p.pivot[0], p.pivot[1]] }])); }
    const px = src.getContext("2d").getImageData(0, 0, n, n).data;
    const limbs = PARTS[v].filter(p => !FACE_PARTS.includes(p[0]) && ready(v, p[0])), faceIds = FACE_PARTS.filter(id => ready(v, id));
    const union = new Uint8Array(n * n), masks = {};
    for (const [id] of limbs) { masks[id] = mask(n, parts[id].pts, 1); const hard = mask(n, parts[id].pts, 0); for (let i = 0; i < n * n; i++) if (hard[i * 4 + 3] > 127) union[i] = 1; }
    const body = new Uint8Array(n * n); for (let i = 0; i < n * n; i++) body[i] = px[i * 4 + 3] > 128 && !union[i] ? 1 : 0;
    // zones à reboucher : entre deux bords du corps (ligne et colonne), et autour des articulations
    const rows = new Uint8Array(n * n), cols = new Uint8Array(n * n);
    for (let y = 0; y < n; y++) { let a = -1, b = -1; for (let x = 0; x < n; x++) if (body[y * n + x]) { if (a < 0) a = x; b = x; } for (let x = Math.max(a, 0); x <= b; x++) rows[y * n + x] = 1; }
    for (let x = 0; x < n; x++) { let a = -1, b = -1; for (let y = 0; y < n; y++) if (body[y * n + x]) { if (a < 0) a = y; b = y; } for (let y = Math.max(a, 0); y <= b; y++) cols[y * n + x] = 1; }
    const fill = new Uint8Array(n * n);
    for (let i = 0; i < n * n; i++) fill[i] = union[i] && px[i * 4 + 3] > 128 && rows[i] && cols[i] ? 1 : 0;
    for (const [id] of limbs) {
      const [jx, jy] = parts[id].pivot, b = info(parts[id].pts), r = Math.max(6, .35 * Math.min(b.w, b.h));
      for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) { const i = y * n + x; if (masks[id][i * 4 + 3] > 127 && px[i * 4 + 3] > 128 && (x - jx) ** 2 + (y - jy) ** 2 < r * r) fill[i] = 1; }
    }
    // sous le bas de la tête, le corps continue de quelques pixels : pas de jour quand elle penche
    if (masks.head) for (let x = 0; x < n; x++) for (let y = 1; y < n; y++) if (body[y * n + x] && masks.head[((y - 1) * n + x) * 4 + 3] > 127)
      for (let u = y - 1; u >= Math.max(0, y - 8); u--) if (masks.head[(u * n + x) * 4 + 3] > 127 && px[(u * n + x) * 4 + 3] > 128) fill[u * n + x] = 1;
    const solid = new Uint8Array(n * n); for (let i = 0; i < n * n; i++) solid[i] = body[i] && px[i * 4 + 3] > 250 ? 1 : 0;
    const under = fillColors(px, erode(solid, n, 2), n);
    const make = f => { const o = new Uint8ClampedArray(n * n * 4); for (let i = 0; i < n * n; i++) f(i, o); return o; };
    const bodyPx = make((i, o) => {
      if (fill[i]) { for (let k = 0; k < 3; k++) o[i * 4 + k] = under[i * 3 + k]; o[i * 4 + 3] = 255; }
      else { for (let k = 0; k < 3; k++) o[i * 4 + k] = px[i * 4 + k]; o[i * 4 + 3] = union[i] ? 0 : px[i * 4 + 3]; }
    });
    const cut = m => make((i, o) => { for (let k = 0; k < 3; k++) o[i * 4 + k] = px[i * 4 + k]; o[i * 4 + 3] = px[i * 4 + 3] * m[i * 4 + 3] / 255; });
    const partPx = {}; for (const [id] of limbs) partPx[id] = cut(masks[id]);
    // yeux et bouche : on les retire de leur support, rebouché avec la couleur autour, pour les redessiner ensuite
    const faceLayers = {};
    for (const id of faceIds) {
      const m = mask(n, parts[id].pts, 0), hole = new Uint8Array(n * n);
      for (let i = 0; i < n * n; i++) hole[i] = m[i * 4 + 3] > 0 ? 1 : 0;
      const known = new Uint8Array(n * n); for (let i = 0; i < n * n; i++) known[i] = !hole[i] && px[i * 4 + 3] > 250 ? 1 : 0;
      const b = info(parts[id].pts), pad = Math.ceil(Math.max(b.w, b.h) / 2) + 2;
      for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) if (x < b.x0 - pad || x > b.x1 + pad || y < b.y0 - pad || y > b.y1 + pad) known[y * n + x] = 0;
      const around = fillColors(px, known, n);
      const host = partPx.head && masks.head[(Math.round(b.cy) * n + Math.round(b.cx)) * 4 + 3] > 127 ? "head" : "body", target = host === "head" ? partPx.head : bodyPx;
      for (let i = 0; i < n * n; i++) if (hole[i]) for (let k = 0; k < 3; k++) target[i * 4 + k] = around[i * 3 + k];
      faceLayers[id] = { c: layer(n, cut(mask(n, parts[id].pts, 0))), ...b, host };
    }
    // têtes avec d'autres expressions : même découpe, recalée sur l'image de base
    const heads = {};
    if (masks.head) for (const [expr, c0] of Object.entries(variants[v] || {})) {
      const o = (flip ? mirrored(c0) : c0).getContext("2d").getImageData(0, 0, n, n).data, m = masks.head, [dx, dy] = align(px, o, m, n);
      heads[expr] = layer(n, make((i, out) => { const x = i % n + dx, y = Math.floor(i / n) + dy; if (x < 0 || y < 0 || x >= n || y >= n) return; const j = (y * n + x) * 4; for (let k = 0; k < 3; k++) out[i * 4 + k] = o[j + k]; out[i * 4 + 3] = o[j + 3] * m[i * 4 + 3] / 255; }));
    }
    const rig = { n, flip, heads, body: layer(n, bodyPx), parts: {}, faces: faceLayers, box: info((bb => [[bb[0], bb[1]], [bb[2], bb[3]]])(bbox(src) || [0, 0, n, n])) };
    for (const [id] of limbs) {
      const b = info(parts[id].pts);
      rig.parts[id] = { box: b, c: layer(n, partPx[id]), pivot: parts[id].pivot, front: parts[id].front ?? PARTS[v].find(p => p[0] === id)[3], cx: b.cx, cy: b.cy };
    }
    if (v === "droite" || v === "gauche") for (const [far, near] of [["arm_far", "arm_near"], ["leg_far", "leg_near"]]) if (!rig.parts[far] && rig.parts[near]) {
      const c = cv(n * K), g = c.getContext("2d"); g.drawImage(rig.parts[near].c, 0, 0); g.globalCompositeOperation = "source-atop"; g.fillStyle = "rgba(0,0,20,.32)"; g.fillRect(0, 0, c.width, c.height);
      rig.parts[far] = { ...rig.parts[near], c, front: false };
    }
    return rig;
  }

  /* ---------- mouvements ---------- */
  const ease = x => { x = Math.min(Math.max(x, 0), 1); return x * x * (3 - 2 * x); };
  const blink = (t, at) => { const d = Math.abs(t - at); return d > .12 ? 1 : Math.max(.1, d / .12); };
  // Angle qui amène un bras, quelle que soit sa position de départ, vers le haut et l'extérieur.
  function raise(rig, id, goal) {
    const p = rig.parts[id]; if (!p) return 0;
    const rest = Math.atan2(-(p.cy - p.pivot[1]), p.cx - p.pivot[0]) * 180 / Math.PI;
    const right = p.cx >= rig.box.cx, to = goal ?? (right ? 40 : 140);
    return ((to - rest + 540) % 360) - 180;
  }
  function poseAt(rig, v, name, t) {
    const H = rig.box.h, s = a => Math.sin(a), TAU = 2 * Math.PI, P = { x: 0, y: 0, by: 0, tilt: 0, sq: 1, lean: 0, head: 0, extra: 0, arm: {}, leg: {}, lift: {}, lid: 1, mouth: 1, expr: null };
    const side = v === "droite" || v === "gauche", arms = side ? ["arm_near", "arm_far"] : ["arm_l", "arm_r"], legs = side ? ["leg_near", "leg_far"] : ["leg_l", "leg_r"];
    const blinkAt = at => { const b = blink(t, at); if (rig.heads.clignement) P.expr = b < .5 ? "clignement" : null; else P.lid = b; };
    const face = (...list) => { P.expr = list.find(e => rig.heads[e]) || P.expr; };
    const both = (a, b) => { P.arm[arms[0]] = a; P.arm[arms[1]] = b; };
    if (name === "neutre") {
      const p = TAU * t / 3, b = (1 - Math.cos(p)) / 2;
      P.by = .009 * H * b; P.head = 1.6 * s(p); P.extra = 5 * s(2 * p + 1); both(-3.5 * b, 3.5 * b); blinkAt(2.1);
    } else if (name === "salut") {
      const id = rig.parts.arm_r ? "arm_r" : "arm_l", other = arms.find(a => a !== id);
      const up = ease(t / .45) * (1 - ease((t - 2.3) / .55)), k = ease((t - .45) / .2) * (1 - ease((t - 2.1) / .2));
      const out = rig.parts[id] && rig.parts[id].cx < rig.box.cx ? -1 : 1;
      P.arm[id] = raise(rig, id) * up + 16 * s(TAU * 2.2 * (t - .45)) * k; P.arm[other] = 6 * up * out;
      P.by = .006 * H * (1 - Math.cos(TAU * t / 1.5)); P.head = -5 * up * out; P.x = -.008 * H * up * out; P.extra = 10 * s(TAU * 2.2 * t) * up; blinkAt(2.65);
      if (up > .5) face("content", "fermes_souriants");
    } else if (name === "parle") {
      const p = TAU * t / 1.2;
      if (rig.heads.parle) P.expr = Math.floor(t / .15) % 2 ? "parle" : null; else P.mouth = 1 + .9 * Math.abs(s(p * 2)) * (.6 + .4 * s(p)); P.head = 2.5 * s(p); P.by = .006 * H * Math.abs(s(p)); both(-6 * Math.abs(s(p)), 6 * Math.abs(s(p))); P.extra = 4 * s(2 * p);
    } else if (name === "content") {
      const p = TAU * t / 1.6;
      P.y = -.035 * H * Math.abs(s(p)); P.head = 6 * s(p); P.tilt = 2 * s(p); both(-18 * Math.abs(s(p)), 18 * Math.abs(s(p))); P.extra = 12 * s(2 * p); if (rig.heads.content) face("content"); else P.lid = .35;
    } else if (name === "saute") {
      const crouch = s(Math.PI * Math.min(t / .3, 1)), u = Math.min(Math.max((t - .25) / .6, 0), 1), air = s(Math.PI * u), land = s(Math.PI * Math.min(Math.max((t - .85) / .3, 0), 1));
      P.sq = 1 - .08 * Math.max(t < .3 ? crouch : 0, land); P.y = -Math.min(.14 * H, rig.box.y0 * .9) * air;
      for (const id of arms) P.arm[id] = raise(rig, id) * .75 * air;
      for (const id of legs) P.lift[id] = .025 * H * air;
      P.head = -2 * air; P.extra = -14 * air + 10 * land; if (air > .2) face("content", "grands_ouverts");
    } else if (name === "marche" || name === "marche_gauche") {
      const p = TAU * t;
      if (side) {
        if (rig.heads.clignement) blinkAt(.5);
        legs.forEach((id, i) => { const q = p + i * Math.PI; P.leg[id] = 24 * s(q); P.lift[id] = .03 * H * Math.max(0, Math.cos(q)); });
        arms.forEach((id, i) => { P.arm[id] = -20 * s(p + i * Math.PI); });
        P.by = .014 * H * (1 - Math.abs(Math.cos(p))); P.lean = -3; P.head = 1.5 * s(2 * p); P.extra = 7 * s(2 * p);
      } else {
        legs.forEach((id, i) => { P.lift[id] = .045 * H * Math.max(0, s(p + i * Math.PI)); });
        both(8 * s(p), 8 * s(p)); P.tilt = 3 * s(p); P.by = -.012 * H * Math.abs(s(p)); P.extra = 8 * s(2 * p);
      }
    }
    else if (name === "boude") {
      const p = TAU * t / 3, huff = s(Math.PI * Math.min(Math.max((t - 1.6) / .4, 0), 1));
      P.by = .01 * H * (1 - Math.cos(p)) / 2 - .02 * H * huff; P.head = 4 * s(p) - 3 * huff; P.extra = 5 * s(p); both(-4 * huff, 4 * huff);
    } else {                                     // une expression : il respire avec ce visage
      const slow = name === "endormi" || name === "tristes", p = TAU * t / 2.4, b = (1 - Math.cos(p)) / 2;
      P.expr = name; P.by = (slow ? .016 : .009) * H * b; P.head = 1.5 * s(p); P.extra = 4 * s(p); both(-3 * b, 3 * b);
      if (name === "fronces") { P.x = .006 * H * s(TAU * 5 * t) * (t < .6 ? 1 : 0); both(-10, 10); }
      if (name === "tristes") { P.by += .012 * H; P.head = -4 + s(p); }
      if (name === "endormi") { P.head = 7 + 2 * s(p); P.extra = -8; }
      if (name === "grands_ouverts" || name === "alertes") { P.y = -.04 * H * s(Math.PI * Math.min(t / .35, 1)); P.extra = 14 * s(TAU * 3 * t) * Math.max(0, 1 - t); }
      if (name === "spirales") { P.tilt = 4 * s(p); P.head = 8 * s(p + 1); }
      if (name === "fermes_souriants") { P.head = 5 * s(p); P.tilt = 1.5 * s(p); }
    }
    return P;
  }
  /* ---------- effets ajoutés par-dessus certaines expressions ---------- */
  // Positions notées autour des yeux d'une tête de 125 px de large, puis mises à l'échelle de la tête découpée.
  function effect(g, rig, name, u) {
    const h = rig.parts.head?.box; if (!h) return;
    const eyes = [rig.faces.eye1, rig.faces.eye2].filter(Boolean).sort((a, b) => a.cx - b.cx), two = eyes.length === 2;
    const s = h.w / 125, ex = two ? (eyes[0].cx + eyes[1].cx) / 2 : h.cx, ey = two ? (eyes[0].cy + eyes[1].cy) / 2 : h.y0 + h.h * .52;
    const d = two ? eyes[1].cx - eyes[0].cx : 40 * s, el = [ex - d / 2, ey], er = [ex + d / 2, ey];
    const X = x => ex + (x - 142) * s, Y = y => ey + (y - 115) * s, TAU = 2 * Math.PI, w = TAU * u, frac = v => v - Math.floor(v);
    const rgba = (c, a) => `rgba(${c},${Math.max(0, Math.min(1, a))})`;
    const dot = (x, y, r, color) => { g.fillStyle = color; g.beginPath(); g.arc(x, y, r, 0, TAU); g.fill(); };
    const poly = (pts, color) => { g.fillStyle = color; g.beginPath(); pts.forEach(([x, y], i) => g[i ? "lineTo" : "moveTo"](x, y)); g.closePath(); g.fill(); };
    const line = (pts, color, width) => { g.strokeStyle = color; g.lineWidth = width; g.lineCap = g.lineJoin = "round"; g.beginPath(); pts.forEach(([x, y], i) => g[i ? "lineTo" : "moveTo"](x, y)); g.stroke(); };
    const drop = (x, y, r, a) => { const c = rgba("120,205,255", a); poly([[x, y - 2.2 * r], [x - .92 * r, y - .4 * r], [x + .92 * r, y - .4 * r]], c); dot(x, y, r, c); dot(x - .28 * r, y - .15 * r, .25 * r, rgba("255,255,255", a)); };
    g.save();
    if (name === "content") for (const [x, side] of [[el[0], -1], [er[0], 1]]) {
      const cx = x + side * .15 * d, cy = ey + .47 * d, r = .42 * d, a = .62 + .27 * Math.sin(w);
      g.save(); g.translate(cx, cy); g.scale(1, .62); const gr = g.createRadialGradient(0, 0, 0, 0, 0, r);
      gr.addColorStop(0, rgba("255,90,110", a)); gr.addColorStop(.55, rgba("255,90,110", a * .75)); gr.addColorStop(1, rgba("255,90,110", 0)); dot(0, 0, r, gr); g.restore();
    } else if (name === "fronces") {
      for (const [side, x0] of [[-1, 80], [1, 205]]) for (let i = 0; i < 3; i++) {
        const q = frac(u * 2 + i / 3), r = 5 + 8 * q, c = rgba("240,244,250", Math.pow(1 - q, .35));
        for (const [dx, dy, k] of [[0, 0, 1], [.8, -.3, .7], [.3, -.8, .65]]) dot(X(x0 + side * (6 + 36 * q) + dx * r * side), Y(112 - 30 * q + dy * r), r * k * s, c);
      }
      const k = 1 + .18 * Math.sin(w * 3);
      for (const [sx, sy] of [[-1, -1], [1, -1], [-1, 1], [1, 1]]) line([[196 + sx * 3 * k, 78 + sy * 11 * k], [196 + sx * 4 * k, 78 + sy * 4 * k], [196 + sx * 11 * k, 78 + sy * 3 * k]].map(([x, y]) => [X(x), Y(y)]), "#ff463c", 3.5 * s);
    } else if (name === "tristes") {
      for (const [[x], off, side] of [[el, 0, -1], [er, .5, 1]]) { const q = frac(u * 2 + off); drop(x + side * 4 * q * s, ey + (13 + 34 * q * q) * s, (4 + 1.5 * q) * s, 3 * (1 - q)); }
    } else if (name === "alertes") {
      const q = frac(u * 2); drop(X(196), Y(86 + 20 * q * q), 8 * s, 4 * (1 - q));
    } else if (name === "endormi") {
      for (let i = 0; i < 3; i++) {
        const q = frac(u + i / 3), x = X(195 + 34 * q + 5 * Math.sin(q * 7)), y = Y(92 - 68 * q), z = (5 + 8 * q) * s;
        line([[x - z, y - z], [x + z, y - z], [x - z, y + z], [x + z, y + z]], rgba("190,215,255", Math.sin(Math.PI * q)), Math.max(1.5, z * .34));
      }
    } else if (name === "fermes_souriants") {
      [70, 215, 92, 196].forEach((x, i) => {
        const q = frac(u + i * .27), r = (6 + 6 * q) * s, cx = X(x + 7 * Math.sin(q * 6 + i)), cy = Y(150 - 105 * q);
        poly(Array.from({ length: 40 }, (_, j) => { const t = j / 40 * TAU; return [cx + r * Math.sin(t) ** 3, cy - r * (13 * Math.cos(t) - 5 * Math.cos(2 * t) - 2 * Math.cos(3 * t) - Math.cos(4 * t)) / 16]; }), rgba("255,92,130", Math.sin(Math.PI * q)));
      });
    } else if (name === "spirales") {
      for (let i = 0; i < 4; i++) {
        const a = w * 2 + i * Math.PI / 2, depth = Math.sin(a), cx = X(142 + 66 * Math.cos(a)), cy = Y(66 + 14 * depth), r = (8 + 3 * depth) * s;
        poly(Array.from({ length: 10 }, (_, j) => { const rr = j % 2 ? r * .45 : r, t = j * Math.PI / 5; return [cx + rr * Math.sin(t), cy - rr * Math.cos(t)]; }), "#ffd646");
      }
    } else if (name === "grands_ouverts") {
      let k = Math.min(1, frac(u * 2) / .17); k += .25 * Math.sin(Math.PI * k);
      for (const [x, ang] of [[70, -.35], [214, .35]]) {
        const l = 16 * k, sn = Math.sin(ang), cs = Math.cos(ang);
        line([[X(x + sn * l), Y(62 - cs * l)], [X(x - sn * l * .25), Y(62 + cs * l * .25)]], "#ffd646", 8 * s * Math.max(k, .3));
        dot(X(x - 10 * sn), Y(62 + 15 * k), 4.5 * k * s, "#ffd646");
      }
    }
    g.restore();
  }
  function renderFrame(rig, P, out) {
    const n = rig.n, big = out || cv(n * K), g = big.getContext("2d"), B = rig.box;
    g.setTransform(1, 0, 0, 1, 0, 0); g.clearRect(0, 0, big.width, big.height); g.imageSmoothingQuality = "high";
    g.setTransform(K, 0, 0, K, 0, 0); g.translate(P.x, P.y);
    const turn = (deg, x, y) => { g.translate(x, y); g.rotate(-deg * Math.PI / 180); g.translate(-x, -y); };
    const put = c => g.drawImage(c, 0, 0, n, n);
    const limb = (id, deg, lift) => { const p = rig.parts[id]; if (!p) return; g.save(); if (lift) g.translate(0, -lift); turn(deg || 0, ...p.pivot); put(p.c); g.restore(); };
    const upper = draw => { g.save(); g.translate(0, P.by); turn(P.tilt + P.lean, B.cx, B.y1); g.translate(B.cx, B.y1); g.scale(2 - P.sq, P.sq); g.translate(-B.cx, -B.y1); draw(); g.restore(); };
    const faces = host => {
      for (const [id, f] of Object.entries(rig.faces)) {
        if (f.host !== host) continue;
        const k = id === "mouth" ? P.mouth : P.lid;
        g.save(); g.translate(f.cx, f.cy); g.scale(1, k); g.translate(-f.cx, -f.cy); put(f.c); g.restore();
      }
    };
    const ids = Object.keys(rig.parts), isArm = id => id.startsWith("arm"), isLeg = id => id.startsWith("leg");
    const order = ids.sort((a, b) => (a.endsWith("far") ? 0 : 1) - (b.endsWith("far") ? 0 : 1));
    for (const id of order) if (isLeg(id) && !rig.parts[id].front) limb(id, P.leg[id], P.lift[id]);
    upper(() => { for (const id of order) if (isArm(id) && !rig.parts[id].front) limb(id, P.arm[id]); });
    for (const id of order) if (isLeg(id) && rig.parts[id].front) limb(id, P.leg[id], P.lift[id]);
    upper(() => {
      put(rig.body); faces("body");
      const h = rig.parts.head;
      g.save(); if (h) turn(P.head, ...h.pivot);
      const e = rig.parts.extra;
      if (e && !e.front) limb("extra", P.extra);
      if (h) { const alt = P.expr && rig.heads[P.expr]; put(alt || h.c); if (!alt) faces("head"); }
      if (e && e.front) limb("extra", P.extra);
      if (P.fx) effect(g, rig, ...P.fx);
      g.restore();
      for (const id of order) if (isArm(id) && rig.parts[id].front) limb(id, P.arm[id]);
    });
    return big;
  }
  // Demi-tour : face, droite, dos, gauche, face ; l'image se resserre à chaque changement de vue.
  function turnViews() {
    const right = rigs.droite ? ["droite"] : rigs.gauche ? ["gauche", true] : null, left = rigs.gauche ? ["gauche"] : rigs.droite ? ["droite", true] : null;
    return [["face"], rigs.diag_d && ["diag_d"], right, ["dos"], left, rigs.diag_g && ["diag_g"], ["face"]].filter(Boolean);
  }
  function drawMove(name, t, c) {
    const move_ = MOVES.find(m => m[0] === name), v0 = move_?.[3] || "face", dur = move_?.[2] || 2.4, g = c.getContext("2d");
    let v = v0, mirror = false, squeeze = 1, P;
    if (name === "tourne") {
      const list = turnViews(), step = dur / (list.length - 1), x = t / step + .5, i = Math.min(list.length - 1, Math.floor(x));
      [v, mirror = false] = list[i];
      const near = Math.abs(x - Math.round(x)) * step;                       // temps jusqu'au prochain changement
      if (Math.round(x) >= 1 && Math.round(x) < list.length && near < .1) squeeze = .7 + 3 * near;
      P = poseAt(rigs[v], v, "boude", 0);
    } else {
      P = poseAt(rigs[v], v, name, t);
      if (v === "face" && data.fx !== false) P.fx = [name, (t / dur) % 1];
    }
    const rig = rigs[v], big = renderFrame(rig, P, drawMove.buf?.width === rig.n * K ? drawMove.buf : (drawMove.buf = cv(rig.n * K)));
    g.imageSmoothingQuality = "high"; g.save(); g.translate(c.width / 2, 0); g.scale((mirror !== rig.flip ? -1 : 1) * squeeze, 1); g.drawImage(big, -c.width / 2, 0, c.width, c.height); g.restore();
  }
  function frameURL(name, t) { const n = rigs.face.n, c = cv(n); drawMove(name, t, c); return c.toDataURL("image/png"); }
  // Ce qu'il manque pour une animation (vide : elle peut être créée).
  function missing(name) {
    if (!rigs.face) return "entoure d'abord la vue de face";
    const legs = v => rigs[v] && Object.keys(rigs[v].parts).some(p => p.startsWith("leg"));
    if (name === "marche") return legs("droite") ? "" : "entoure les jambes de la vue droite";
    if (name === "marche_gauche") return legs("gauche") ? "" : "entoure les jambes de la vue gauche";
    if (name === "tourne" || name === "boude") return rigs.dos ? "" : "ajoute la vue de dos";
    return "";
  }
  // Toutes les animations possibles : les mouvements, puis une par expression fournie de face.
  const animations = () => [...MOVES.filter(m => !missing(m[0])), ...(rigs.face ? Object.keys(rigs.face.heads).filter(e => !["clignement", "parle"].includes(e) && !MOVES.some(m => m[0] === e)).map(e => [e, L(e), 2.4, "face"]) : [])];

  /* ---------- découpe assistée par repères (face, dos, profils) ---------- */
  const MARKS = [["neck", "Cou"], ["sh_l", "Épaule G"], ["hand_l", "Main G"], ["sh_r", "Épaule D"], ["hand_r", "Main D"], ["hips", "Entre les jambes"], ["ant", "Base antenne"]];
  const SIDE_MARKS = [["neck", "Cou"], ["sh", "Épaule"], ["hand", "Main"], ["hips", "Haut des jambes"], ["ant", "Base antenne"]];
  const isSide = v => v === "droite" || v === "gauche", canCut = v => v === "face" || v === "dos" || isSide(v), marksOf = v => isSide(v) ? SIDE_MARKS : MARKS;
  const solidOf = c => { const a = c.getContext("2d").getImageData(0, 0, c.width, c.height).data, m = new Uint8Array(c.width * c.height); for (let i = 0; i < m.length; i++) m[i] = a[i * 4 + 3] > 128 ? 1 : 0; return m; };
  // Ce qui est plus fin qu'un disque de rayon r (antenne, oreille fine, queue).
  function thin(A, n, r) {
    const disk = []; for (let y = -r; y <= r; y++) for (let x = -r; x <= r; x++) if (x * x + y * y <= r * r) disk.push([x, y]);
    const at_ = (m, x, y) => x >= 0 && y >= 0 && x < n && y < n && m[y * n + x];
    const core = new Uint8Array(n * n), open = new Uint8Array(n * n);
    for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) if (A[y * n + x] && disk.every(([u, v]) => at_(A, x + u, y + v))) core[y * n + x] = 1;
    for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) if (core[y * n + x]) for (const [u, v] of disk) if (at_(A, x + u, y + v)) open[(y + v) * n + x + u] = 1;
    return A.map((a, i) => a && !open[i] ? 1 : 0);
  }
  function biggest(m, n) {
    const seen = new Uint8Array(n * n); let best = [];
    for (let i = 0; i < n * n; i++) {
      if (!m[i] || seen[i]) continue;
      const list = [i]; seen[i] = 1;
      for (let k = 0; k < list.length; k++) { const j = list[k], x = j % n; for (const q_ of [x > 0 ? j - 1 : -1, x < n - 1 ? j + 1 : -1, j - n, j + n]) if (q_ >= 0 && q_ < n * n && m[q_] && !seen[q_]) { seen[q_] = 1; list.push(q_); } }
      if (list.length > best.length) best = list;
    }
    return best;
  }
  // Contour de la plus grosse tache, simplifié en une cinquantaine de points au plus.
  function outline(m, n) {
    const list = biggest(m, n); if (list.length < 20) return null;
    const on = new Uint8Array(n * n); for (const i of list) on[i] = 1;
    const at_ = (x, y) => x >= 0 && y >= 0 && x < n && y < n && on[y * n + x];
    const D8 = [[1, 0], [1, 1], [0, 1], [-1, 1], [-1, 0], [-1, -1], [0, -1], [1, -1]];
    const start = Math.min(...list); let x = start % n, y = Math.floor(start / n), d = 6; const pts = [];
    for (let k = 0; k < n * 8; k++) {
      pts.push([x + .5, y + .5]);
      let found = false;
      for (let t = 0; t < 8; t++) { const e = (d + 6 + t) % 8, u = x + D8[e][0], v = y + D8[e][1]; if (at_(u, v)) { x = u; y = v; d = e; found = true; break; } }
      if (!found || (x === start % n && y === Math.floor(start / n))) break;
    }
    const rdp = (a, eps) => {
      if (a.length < 3) return a;
      const [p0, p1] = [a[0], a[a.length - 1]], L2 = Math.hypot(p1[0] - p0[0], p1[1] - p0[1]) || 1; let far = 0, at2 = 0;
      for (let i = 1; i < a.length - 1; i++) { const dd = Math.abs((p1[0] - p0[0]) * (p0[1] - a[i][1]) - (p0[0] - a[i][0]) * (p1[1] - p0[1])) / L2; if (dd > far) { far = dd; at2 = i; } }
      return far > eps ? [...rdp(a.slice(0, at2 + 1), eps).slice(0, -1), ...rdp(a.slice(at2), eps)] : [p0, p1];
    };
    const half = Math.floor(pts.length / 2); let eps = 1.2, out;
    do { out = [...rdp(pts.slice(0, half + 1), eps).slice(0, -1), ...rdp([...pts.slice(half), pts[0]], eps).slice(0, -1)]; eps += .5; } while (out.length > 50);
    return out;
  }
  // Bords des trous (transparents) d'une ligne, entre le premier et le dernier pixel du personnage.
  function holes(A, n, y) {
    const out = []; let a = -1, b = -1;
    for (let x = 0; x < n; x++) if (A[y * n + x]) { if (a < 0) a = x; b = x; }
    for (let x = a, s0 = -1; a >= 0 && x <= b; x++) { if (!A[y * n + x]) { if (s0 < 0) s0 = x; } else if (s0 >= 0) { out.push([s0, x]); s0 = -1; } }
    return out;
  }
  function findMarks(c) {
    const n = c.width, A = solidOf(c), [x0, y0, x1, y1] = bbox(c), w = x1 - x0, cx = (x0 + x1) / 2;
    const width = y => { let k = 0; for (let x = 0; x < n; x++) k += A[y * n + x]; return k; };
    let top = y0; while (top < y1 && width(top) < w * .35) top++;
    const H = y1 - top;
    let neck = Math.round(top + H * .5), least = 1e9;
    for (let y = Math.round(top + H * .4); y < top + H * .65; y++) if (width(y) < least) { least = width(y); neck = y; }
    const px = c.getContext("2d").getImageData(0, 0, n, n).data, edge = y => { let sum = 0, k = 0; for (let x = Math.round(cx - w * .25); x < cx + w * .25; x++) { const a = ((y - 3) * n + x) * 4, b = ((y + 3) * n + x) * 4; if (px[a + 3] > 128 && px[b + 3] > 128) { sum += Math.abs(px[a] - px[b]) + Math.abs(px[a + 1] - px[b + 1]) + Math.abs(px[a + 2] - px[b + 2]); k++; } } return k ? sum / k : 0; };
    let strong = 70;
    for (let y = neck, from_ = neck; y < from_ + H * .12; y++) if (edge(y) > strong) { strong = edge(y); neck = y + 1; }
    let hips = y1 - 3; const mid = Math.round(cx);
    while (hips > neck && !A[hips * n + mid]) hips--;              // sous les pieds
    const low = hips; while (hips > neck && A[hips * n + mid]) hips--;
    let crotch = Math.round(y1 - H * .16);
    for (let y = y1 - 2; y > top + H * .6; y--) if (!A[y * n + mid] && holes(A, n, y).some(([a, b]) => a <= mid && b > mid)) crotch = y;
    const marks = { neck: [mid, neck], hips: [mid, crotch], ant: [mid, top] };
    for (const [side, sign] of [["l", -1], ["r", 1]]) {
      const rows = [];
      for (let y = neck; y < Math.min(y1, crotch + H * .1); y++) { const h = holes(A, n, y).filter(([a, b]) => ((a + b) / 2 - cx) * sign > w * .15); if (h.length) { const [a, b] = sign < 0 ? h[h.length - 1] : h[0]; rows.push([(a + b) / 2, y]); } }
      marks["sh_" + side] = rows.length ? [rows[0][0] + sign * 3, neck + 2] : [cx + sign * w * .28, neck + 2];
      marks["hand_" + side] = rows.length ? rows[rows.length - 1].slice() : [cx + sign * w * .33, crotch];
    }
    const t = thin(A, n, Math.max(5, Math.round((bbox(c)[3] - bbox(c)[1]) * .042))), tip = biggest(t.map((v, i) => v && Math.floor(i / n) < neck - H * .2 ? 1 : 0), n);
    if (tip.length > 20) { const low_ = Math.max(...tip.map(i => Math.floor(i / n))), xs = tip.filter(i => Math.floor(i / n) >= low_ - 1).map(i => i % n); marks.ant = [xs.reduce((a, b) => a + b, 0) / xs.length, low_]; }
    marks.top = top;
    return marks;
  }
  function sideMarks(c, v) {
    const m = findMarks(c), [x0, y0, x1, y1] = bbox(c), n = c.width, A = solidOf(c), w = x1 - x0, H = y1 - m.top, cx = (x0 + x1) / 2, back = v === "droite" ? -1 : 1;
    let hips = Math.round(y1 - H * .16), mid = cx;
    for (let y = y1 - 2; y > m.top + H * .7; y--) { const h = holes(A, n, y).filter(([a, b]) => b - a > 1); if (h.length) { hips = y; mid = (h[0][0] + h[0][1]) / 2; } }
    const row = []; for (let x = 0; x < n; x++) if (A[Math.round(m.neck[1]) * n + x]) row.push(x);
    const neckX = row.length ? (row[0] + row[row.length - 1]) / 2 : cx;
    const px = c.getContext("2d").getImageData(0, 0, n, n).data, top_ = Math.round(m.neck[1] + H * .08), end = Math.round(hips - H * .04);
    const edge = (x, y) => { const i = y * n + x; if (!A[i - 2] || !A[i + 2]) return 0; let d = 0; for (let k = 0; k < 3; k++) d += Math.abs(px[(i - 1) * 4 + k] - px[(i + 1) * 4 + k]); return Math.min(d, 150); };
    let best = -1, armX = neckX + back * w * .08, half = w * .15;
    for (let x = Math.round(cx - w * .34); x <= cx + w * .34; x++) for (let h = Math.round(w * .11); h <= w * .22; h++) {
      let l = 0, r = 0;
      for (let y = top_; y < end; y++) { l += Math.max(edge(x - h - 1, y), edge(x - h, y), edge(x - h + 1, y)); r += Math.max(edge(x + h - 1, y), edge(x + h, y), edge(x + h + 1, y)); }
      const score = (Math.min(l, r) + (l + r) * .1) * (1 - Math.abs(x - cx - back * w * .12) / w);   // de profil, le bras est plutôt vers l'arrière
      if (score > best) { best = score; armX = x; half = h; }
    }
    return { neck: [neckX, m.neck[1]], sh: [armX, m.neck[1] + H * .07], hand: [armX, hips - H * .05], hips: [mid, hips], ant: m.ant, top: m.top, half };
  }
  // Le bras de profil : on part de la ligne épaule-main et de ce qui est loin d'elle, et les deux s'étendent
  // de proche en proche, les couleurs semblables d'abord, jusqu'à se rencontrer sur les bords du bras.
  function armRegion(c, A, S_, H_, width, from_) {
    const n = c.width, px = c.getContext("2d").getImageData(0, 0, n, n).data, owner = new Uint8Array(n * n), queue = Array.from({ length: 766 }, () => []);
    const dist = (x, y) => { const dx = H_[0] - S_[0], dy = H_[1] - S_[1], t = Math.max(0, Math.min(1, ((x - S_[0]) * dx + (y - S_[1]) * dy) / (dx * dx + dy * dy || 1))); return Math.hypot(x - S_[0] - t * dx, y - S_[1] - t * dy); };
    const seeds = [];
    for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) {
      const i = y * n + x; if (!A[i]) continue;
      const d = dist(x, y); if (d < width * .45 && y >= from_) owner[i] = 1; else if (d > width * 1.3 || y < from_) owner[i] = 2; else continue;
      seeds.push(i);
    }
    const push = i => { for (const j of [i - 1, i + 1, i - n, i + n]) if (j >= 0 && j < n * n && A[j] && !owner[j]) queue[Math.abs(px[i * 4] - px[j * 4]) + Math.abs(px[i * 4 + 1] - px[j * 4 + 1]) + Math.abs(px[i * 4 + 2] - px[j * 4 + 2])].push(i, j); };
    seeds.forEach(push);
    for (let level = 0; level < 766; level++) {
      const q_ = queue[level];
      while (q_.length) {                       // toujours la couleur la plus proche en premier
        const j = q_.pop(), i = q_.pop(); if (owner[j]) continue;
        owner[j] = owner[i]; push(j);
        const lower = queue.findIndex((l, v) => v < level && l.length > 0);
        if (lower >= 0) { level = lower - 1; break; }
      }
    }
    return Uint8Array.from(owner, o => o === 1 ? 1 : 0);
  }
  function sideParts(c, K_) {
    const n = c.width, A = solidOf(c), [x0, , x1] = bbox(c), w = x1 - x0, label = new Array(n * n).fill("");
    const t = thin(A, n, Math.max(5, Math.round((bbox(c)[3] - bbox(c)[1]) * .042)));
    const tip = biggest(t.map((v, i) => v && Math.floor(i / n) <= K_.ant[1] + 1 && Math.abs(i % n - K_.ant[0]) < w * .5 ? 1 : 0), n);
    if (tip.length > 20) for (const i of tip) label[i] = "extra";
    const arm = biggest(armRegion(c, A, K_.sh, K_.hand, K_.half || w * .15, K_.neck[1]), n);
    for (const i of arm) label[i] = "arm_near";
    for (let i = 0; i < n * n; i++) if (A[i] && !label[i]) { const y = Math.floor(i / n); label[i] = y < K_.neck[1] ? "head" : y >= K_.hips[1] ? "leg" : "body"; }
    // deux jambes séparées : la plus grosse passe devant ; une seule : l'autre est faite à partir d'elle
    const legs = Uint8Array.from(label, l => l === "leg" ? 1 : 0), first = biggest(legs, n);
    for (const i of first) { legs[i] = 0; label[i] = "leg_near"; }
    const second = biggest(legs, n); if (second.length > first.length * .3) for (const i of second) label[i] = "leg_far";
    return { label, ids: ["head", "arm_near", "leg_near", "leg_far", "extra"] };
  }
  // Des repères aux contours : chaque pixel du personnage revient à une partie.
  function partsFromMarks(c, K_, v) {
    if (isSide(v)) { const { label, ids } = sideParts(c, K_); return partsFromLabels(c, K_, label, ids); }
    const n = c.width, A = solidOf(c), [x0, , x1] = bbox(c), w = x1 - x0, label = new Array(n * n).fill("");
    const t = thin(A, n, Math.max(5, Math.round((bbox(c)[3] - bbox(c)[1]) * .042)));
    const tip = biggest(t.map((v, i) => v && Math.floor(i / n) <= K_.ant[1] + 1 && Math.abs(i % n - K_.ant[0]) < w * .35 ? 1 : 0), n);
    if (tip.length > 20) for (const i of tip) label[i] = "extra";
    for (const [side, sign] of [["l", -1], ["r", 1]]) {
      const S_ = K_["sh_" + side], H_ = K_["hand_" + side];
      for (let y = Math.round(S_[1] - K_.neck[1] < 6 ? K_.neck[1] : S_[1]); y <= Math.min(n - 1, Math.round(H_[1]) + 3); y++) {
        let edge = S_[0] + (H_[0] - S_[0]) * Math.min(1, Math.max(0, (y - S_[1]) / Math.max(1, H_[1] - S_[1])));
        const gap = holes(A, n, y).find(([a, b]) => edge >= a - 7 && edge <= b + 7); if (gap) edge = (gap[0] + gap[1]) / 2;
        for (let x = 0; x < n; x++) if (A[y * n + x] && (x + .5 - edge) * sign > 0 && !label[y * n + x]) label[y * n + x] = "arm_" + side;
      }
    }
    for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) {
      const i = y * n + x; if (!A[i] || label[i]) continue;
      label[i] = y < K_.neck[1] ? "head" : y >= K_.hips[1] ? (x < K_.hips[0] ? "leg_l" : "leg_r") : "body";
    }
    return partsFromLabels(c, K_, label, LIMBS.map(p => p[0]));
  }
  function partsFromLabels(c, K_, label, ids) {
    const n = c.width, A = solidOf(c);
    // les bords adoucis suivent leur partie (sinon ils restent en « fantôme » quand elle bouge)
    for (let pass = 0; pass < 2; pass++) {
      const add = [];
      for (let i = n; i < n * n - n; i++) if (!A[i] && !label[i]) { const from_ = [i - 1, i + 1, i - n, i + n].find(j => label[j] && label[j] !== "body"); if (from_ !== undefined) add.push([i, label[from_]]); }
      for (const [i, l] of add) label[i] = l;
    }
    const parts = {};
    for (const id of ids) {
      const m = Uint8Array.from(label, l => l === id ? 1 : 0);
      // le haut du bras continue sous la tête (dessinée par-dessus) : pas de jour quand il se lève
      if (id === "arm_l" || id === "arm_r") { const top = Math.round(K_.neck[1]); for (let x = 0; x < n; x++) if (m[(top + 1) * n + x]) for (let y = top - 7; y <= top; y++) if (A[y * n + x]) m[y * n + x] = 1; }
      const pts = outline(m, n); if (!pts) continue;
      const b = info(pts);
      const pivot = id === "head" ? [K_.neck[0], K_.neck[1] - 10] : id === "extra" ? K_.ant.slice() : id === "arm_near" ? K_.sh.slice() : id.startsWith("arm") ? [K_["sh_" + id.slice(-1)][0] + (id === "arm_l" ? -5 : 5), K_["sh_" + id.slice(-1)][1] + 6] : [b.cx, b.y0 + 3];
      parts[id] = { pts, pivot, closed: true };
    }
    return parts;
  }
  function autoCut() {
    const src = srcs[view]; if (!src || !canCut(view)) return;
    const d = data[view]; d.marks = isSide(view) ? sideMarks(src, view) : findMarks(src);
    for (const id of FACE_PARTS) if (d.parts[id] && !closed(d.parts[id])) delete d.parts[id];
    applyMarks(); part = PARTS[view].map(p => p[0]).find(id => FACE_PARTS.includes(id) && !ready(view, id)) || "marks"; changed(view);
  }
  function applyMarks() {
    const d = data[view], keep = Object.fromEntries(FACE_PARTS.filter(id => d.parts[id]).map(id => [id, d.parts[id]]));
    d.parts = { ...partsFromMarks(srcs[view], d.marks, view), ...keep };
  }
  // Une tape sur un œil ou la bouche : la tache de la même couleur, entourée.
  function wand(m) {
    const src = srcs[view], n = src.width, a = src.getContext("2d").getImageData(0, 0, n, n).data, at0 = Math.floor(m[1]) * n + Math.floor(m[0]);
    const ref = [a[at0 * 4], a[at0 * 4 + 1], a[at0 * 4 + 2]], seen = new Uint8Array(n * n), list = [at0]; seen[at0] = 1;
    for (let k = 0; k < list.length && list.length < n * n * .03; k++) { const j = list[k]; for (const q_ of [j - 1, j + 1, j - n, j + n]) if (q_ >= 0 && q_ < n * n && !seen[q_] && a[q_ * 4 + 3] > 128 && Math.abs(a[q_ * 4] - ref[0]) + Math.abs(a[q_ * 4 + 1] - ref[1]) + Math.abs(a[q_ * 4 + 2] - ref[2]) < 130) { seen[q_] = 1; list.push(q_); } }
    if (list.length < 6 || list.length >= n * n * .03) return null;
    const grow = new Uint8Array(n * n); for (const j of list) for (let y = -2; y <= 2; y++) for (let x = -2; x <= 2; x++) { const q_ = j + y * n + x; if (q_ >= 0 && q_ < n * n) grow[q_] = 1; }
    return outline(grow, n);
  }

  /* ---------- écran ---------- */
  const W = 560;
  const q = s => $("#side").querySelector(s);
  // la face doit avoir au moins une partie entourée ; les autres vues servent même sans découpe (demi-tour, dos)
  const usable = v => !!srcs[v] && (v !== "face" || PARTS.face.some(p => !FACE_PARTS.includes(p[0]) && ready(v, p[0])));
  function rebuild(only) { for (const [v] of VIEWS_) if (!only || only === v) rigs[v] = usable(v) ? build(v) : null; }
  function paint() {
    paintParts();
    if (part === "marks" && srcs[view] && data[view].marks) paintMarks(q("#mcv").getContext("2d"), W / srcs[view].width);
  }
  function paintParts() {
    const c = q("#mcv"), g = c.getContext("2d"), src = srcs[view];
    g.clearRect(0, 0, W, W); g.fillStyle = "#2a2a30"; g.fillRect(0, 0, W, W);
    if (!src) { g.fillStyle = "#fff"; g.font = "18px sans-serif"; g.textAlign = "center"; g.fillText(q("#mnone").textContent, W / 2, W / 2); return; }
    const k = W / src.width; g.drawImage(src, 0, 0, W, W);
    for (const [id] of PARTS[view]) {
      const p = data[view].parts[id]; if (!p || !p.pts.length) continue;
      const cur = id === part; g.strokeStyle = cur ? "#ffd34d" : "rgba(255,255,255,.55)"; g.lineWidth = cur ? 2 : 1;
      path(g, p.pts, k); if (!p.closed) { g.beginPath(); p.pts.forEach(([x, y], i) => g[i ? "lineTo" : "moveTo"](x * k, y * k)); } g.stroke();
      if (cur) p.pts.forEach(([x, y], i) => { g.fillStyle = i ? "#ffd34d" : "#ff6a4d"; g.beginPath(); g.arc(x * k, y * k, i ? 3.5 : 6, 0, 7); g.fill(); });
      if (p.pivot && part !== "marks") { const [x, y] = p.pivot; g.strokeStyle = cur ? "#ff6a4d" : "rgba(255,120,90,.7)"; g.lineWidth = 2; g.beginPath(); g.arc(x * k, y * k, 7, 0, 7); g.moveTo(x * k - 11, y * k); g.lineTo(x * k + 11, y * k); g.moveTo(x * k, y * k - 11); g.lineTo(x * k, y * k + 11); g.stroke(); }
    }
  }
  function paintMarks(g, k) {
    g.font = "bold 13px sans-serif"; g.textAlign = "center";
    for (const [id, l] of marksOf(view)) { const [x, y] = data[view].marks[id]; g.fillStyle = "#ff3d81"; g.strokeStyle = "#fff"; g.lineWidth = 2; g.beginPath(); g.arc(x * k, y * k, 8, 0, 7); g.fill(); g.stroke(); g.fillStyle = "#fff"; g.fillText(l, x * k + (id.endsWith("_l") ? -38 : id.endsWith("_r") ? 38 : 0), y * k + (id.endsWith("_l") || id.endsWith("_r") ? 4 : -13)); }
  }
  /* ---------- annuler (bouton ou Ctrl+Z) ---------- */
  // Les images ne sont jamais modifiées sur place : garder leurs références suffit pour revenir en arrière.
  const snapshot = () => ({ json: JSON.stringify(data), srcs: { ...srcs }, variants: Object.fromEntries(Object.entries(variants).map(([v, o]) => [v, { ...o }])), view, part, tol });
  const same = (a, b) => Object.keys({ ...a, ...b }).every(k => a[k] === b[k]);
  function commit() {
    const now = snapshot();
    if (last && (now.json !== last.json || !same(now.srcs, last.srcs) || !VIEWS_.every(([v]) => same(now.variants[v] || {}, last.variants[v] || {})))) { past.push(last); if (past.length > 60) past.shift(); }
    last = now;
  }
  function undo() {
    const s = past.pop(); if (!s) return;
    drag = null; data = JSON.parse(s.json); srcs = { ...s.srcs }; variants = Object.fromEntries(Object.entries(s.variants).map(([v, o]) => [v, { ...o }]));
    view = s.view; part = s.part; tol = s.tol; q("#mtol").value = tol; q("#mtv").textContent = tol;
    last = s; rebuild(); panel();
  }
  function keys(e) { if ((e.ctrlKey || e.metaKey) && !e.shiftKey && e.key.toLowerCase() === "z") { e.preventDefault(); undo(); } }
  function panel() {
    commit(); q("#mundo").disabled = !past.length;
    const P = data[view].parts, cur = part && PARTS[view].find(p => p[0] === part);
    q("#mviews").innerHTML = VIEWS_.map(([v, l]) => `<button class="b s ${v === view ? "" : "sec"}" data-mv="${v}">${srcs[v] ? "✓ " : ""}<span>${l}</span></button>`).join(" ");
    q("#mmirror").style.display = view !== "face" && srcs[view] ? "" : "none";
    q("#mexpr").innerHTML = !srcs[view] || !FACES_OF[view] ? "" : `<h2>Expressions de cette vue</h2><p class="hint">La même image, seul le visage change. Entoure d'abord la tête.</p>` + FACES_OF[view].map(e => `<span class="row" style="display:inline-flex;gap:4px;margin:2px"><button class="b s ${variants[view]?.[e] ? "" : "sec"}" data-face="${e}">${variants[view]?.[e] ? "✓ " : "＋ "}<span>${esc(L(e))}</span></button>${variants[view]?.[e] ? `<button class="b sec s" data-unface="${e}">✕</button>` : ""}</span>`).join("") + `<div class="row"><button class="b sec s" id="mauto">Reprendre les images du compagnon</button></div>`;
    q("#mparts").innerHTML = PARTS[view].map(([id, l]) => `<button class="b s ${id === part ? "" : "sec"}" data-mp="${id}">${ready(view, id) ? "✓ " : ""}<span>${l}</span></button>`).join(" ");
    q("#mhelp").textContent = !srcs[view] ? "Choisis d'abord une image." : !cur ? "Choisis une partie à entourer." : !closed(P[part]) ? "Clique autour de la partie, point par point. Reviens sur le point rouge (ou « Fermer le contour ») pour finir." : cur[2] && !P[part].pivot ? "Clique sur l'articulation : l'endroit autour duquel la partie tourne." : "C'est bon. Tu peux déplacer les points et l'articulation à la souris.";
    const auto = canCut(view) && !!srcs[view];
    q("#mautocut").style.display = auto ? "" : "none";
    q("#mmarks").style.display = auto && data[view].marks ? "" : "none";
    q("#mmarks").classList.toggle("sec", part !== "marks");
    if (part === "marks") q("#mhelp").textContent = "Fais glisser les points roses : les contours suivent.";
    else if (auto && data[view].marks && FACE_PARTS.includes(part) && !P[part]) q("#mhelp").textContent = "Tape au milieu de l'œil ou de la bouche : le contour se fait seul.";
    q("#mclose").disabled = !(P[part] && !P[part].closed && P[part].pts.length >= 3);
    q("#mredo").disabled = !P[part];
    const front = cur && cur[2];
    q("#mfront").style.display = front ? "" : "none";
    if (front) q("#mfrontbox").checked = P[part]?.front ?? cur[3];
    const list = animations();
    q("#mfx").checked = data.fx !== false;
    q("#mmoves").innerHTML = [...MOVES, ...list.filter(a => !MOVES.some(m => m[0] === a[0]))].map(([id, l]) => { const why = missing(id); return `<div class="row"><label><input type="checkbox" data-on="${id}" ${!why && data.moves[id]?.on !== false ? "checked" : ""} ${why ? "disabled" : ""}> <span>${esc(l)}</span></label>${why ? `<span class="hint">${why}</span>` : `<button class="b s ${id === move ? "" : "sec"}" data-see="${id}">Voir</button>`}</div>`; }).join("");
    q("#mgo").disabled = !rigs.face;
    paint();
  }
  function changed(only) { rebuild(only); panel(); }
  // nouvelle image de base : sa découpe et ses expressions repartent de zéro
  function setImage(c) { srcs[view] = c; data[view] = { parts: {}, framing: c.framing }; variants[view] = {}; part = PARTS[view][0]?.[0]; changed(); }
  async function autoFaces() {
    if (!FACES_OF[view]) return;
    variants[view] = variants[view] || {};
    for (const e of FACES_OF[view]) if (view === "face" && has(e) && !variants[view][e]) variants[view][e] = await fromSprite(PFX() + e);
    changed(view);
  }
  function at(e) { const r = q("#mcv").getBoundingClientRect(), k = srcs[view].width / r.width; return [Math.round((e.clientX - r.left) * k * 10) / 10, Math.round((e.clientY - r.top) * k * 10) / 10]; }
  const close = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1]) < (coarse ? 16 : 9) * srcs[view].width / W;
  function down(e) {
    if (!srcs[view] || !part) return;
    if (part === "marks") {
      if (!data[view].marks) return;
      const m_ = at(e), best = marksOf(view).map(([id]) => [id, Math.hypot(data[view].marks[id][0] - m_[0], data[view].marks[id][1] - m_[1])]).sort((a, b) => a[1] - b[1])[0];
      if (best[1] < (coarse ? 22 : 12) * srcs[view].width / W) drag = ["mark", best[0]];
      return;
    }
    if (data[view].marks && FACE_PARTS.includes(part) && !data[view].parts[part]) { const pts = wand(at(e)); if (pts) { data[view].parts[part] = { pts, closed: true }; return next(); } }
    const m = at(e), P = data[view].parts, p = P[part] || (P[part] = { pts: [], closed: false });
    const needsPivot = PARTS[view].find(x => x[0] === part)[2];
    if (!p.closed) {
      if (p.pts.length >= 3 && close(m, p.pts[0])) p.closed = true; else if (p.pts.length < 60) p.pts.push(m);
      return p.closed ? finish() : panel();
    }
    if (p.pivot && close(m, p.pivot)) { drag = ["pivot"]; return; }
    if (coarse && needsPivot && !p.pivot) { p.pivot = m; next(); return; }      // au doigt : l'articulation peut toucher le contour
    const i = p.pts.findIndex(x => close(m, x));
    if (i >= 0) { drag = ["pt", i]; return; }
    if (needsPivot && !p.pivot) { p.pivot = m; next(); }
  }
  function finish() { if (!PARTS[view].find(x => x[0] === part)[2]) next(); else changed(view); }
  function next() {
    const list = PARTS[view].map(p => p[0]), i = list.indexOf(part);
    part = list.slice(i + 1).find(id => !ready(view, id)) || part; changed(view);
  }
  function moveDrag(e) {
    if (!drag) return;
    if (drag[0] === "mark") { data[view].marks[drag[1]] = at(e); applyMarks(); drag.moved = true; return paint(); }
    const p = data[view].parts[part], m = at(e); if (drag[0] === "pivot") p.pivot = m; else p.pts[drag[1]] = m; drag.moved = true; paint(); }
  function up() { if (drag) { const moved = drag.moved; drag = null; if (moved) changed(view); } }

  function animate() {
    const c = q("#mprev"); if (!c) return stop();
    const g = c.getContext("2d"), a = animations().find(x => x[0] === move) || animations()[0];
    g.clearRect(0, 0, c.width, c.height); g.fillStyle = "#000"; g.beginPath(); g.arc(c.width / 2, c.height / 2, c.width / 2, 0, 7); g.fill();
    if (a) drawMove(a[0], (performance.now() / 1000) % a[2], c);
  }
  function stop() { clearInterval(timerId); window.removeEventListener("pointerup", up); window.removeEventListener("keydown", keys); $("#side").style.width = ""; $("#side").oninput = null; }
  function quit() { stop(); modal(false); }
  async function store() {
    const images = {};
    for (const [v] of VIEWS_) if (srcs[v]) { images[v] = srcs[v].toDataURL("image/png"); for (const [e, c] of Object.entries(variants[v] || {})) images[`${v}__${e}`] = c.toDataURL("image/png"); }
    await api("/api/puppet/save", { id: pid, data, images });
  }
  // Animations que la carte ne connaît pas de base : on les ajoute au compagnon avant de les envoyer.
  const OWN = { marche_gauche: "marche vers la gauche", tourne: "demi-tour", boude: "boude, de dos" };
  async function generate() {
    const list = animations().filter(a => data.moves[a[0]]?.on !== false);
    if (!list.length) return toast("Aucune animation à créer", true);
    q("#mgo").disabled = true;
    try {
      await store();
      for (const [n] of list) if (!D.expressions[n] && OWN[n]) D.expressions[n] = { frames: [n], ms: 160, effect: "respire", brief: OWN[n] };
      D.render = "rig"; D.sd = true; setDirty();
      const ok = await save(); modal(true); if (!ok) return;
      let done = 0, total = 0;
      for (const [n, , dur] of list) {
        if (!D.expressions[n]) continue;
        const frames = Array.from({ length: Math.round(dur * FPS) }, (_, i) => frameURL(n, i / FPS));
        const r = await api("/api/seq/save", { id: pid, anims: { [n]: frames } });
        done++; total += r.images; q("#mstate").textContent = `${done} / ${list.length}`;
      }
      aid++; quit(); await load(); toast(`${done} animation(s), ${total} images créées`);
    } catch (e) { toast(e.message, true); } finally { if (q("#mgo")) q("#mgo").disabled = false; }
  }

  // Découpe une planche : les cases sont dans l'ordre annoncé par les prompts.
  async function importSheet(kind, url) {
    const g = RIG_SHEETS[kind], sheet = await image(url), cw = Math.floor(sheet.naturalWidth / g.cols), ch = Math.floor(sheet.naturalHeight / g.rows);
    const pieces = Array.from({ length: g.cols * g.rows }, (_, i) => { const c = cv(cw, ch); c.getContext("2d").drawImage(sheet, i % g.cols * cw, Math.floor(i / g.cols) * ch, cw, ch, 0, 0, cw, ch); return c.toDataURL("image/png"); });
    const cell = async (i, v, like) => { try { return await fromFile(pieces[i], v, like); } catch (e) { return null; } };   // case vide : ignorée
    let n = 0;
    if (kind === "views") {
      if (Object.values(data).some(d => d.parts && Object.keys(d.parts).length) && !confirm("Remplacer les vues ? Les découpes déjà faites seront effacées.")) return;
      for (const [i, v] of g.cells.entries()) { const c = await cell(i, v); if (!c) continue; srcs[v] = c; data[v] = { parts: {}, framing: c.framing }; variants[v] = {}; n++; }
      view = "face"; part = "head";
    } else if (kind === "faces") {
      if (!srcs.face) { srcs.face = await cell(0, "face"); if (!srcs.face) throw new Error("la première case (visage neutre) est vide"); }
      const first = await cell(0, "ref"); if (!first) throw new Error("la première case (visage neutre) est vide");
      variants.face = variants.face || {};
      for (const [i, e] of g.cells.entries()) if (i) { const c = await cell(i, "ref", first.framing); if (c) { variants.face[e] = c; n++; } }
    } else {
      for (const i of [0, 2]) {
        const v = g.cells[i], base = await cell(i, "ref"); if (!base) continue;
        if (!srcs[v]) { srcs[v] = base; n++; }
        const blinked = await cell(i + 1, "ref", base.framing); if (blinked) { (variants[v] = variants[v] || {}).clignement = blinked; n++; }
      }
    }
    changed(); toast(`${n} image(s) reprises de la planche`);
  }

  // La barre a bougé : on refait le détourage des images importées de cette vue, au même cadrage (les contours restent bons).
  async function recut(v) {
    const again = async c => { if (!c?.source) return c; const o = await fromFile(c.source, v, c.framing); return c.flipped ? mirrored(o) : o; };
    if (![srcs[v], ...Object.values(variants[v] || {})].some(c => c?.source)) return toast("Réimporte l'image pour régler son détourage");
    srcs[v] = await again(srcs[v]);
    for (const e of Object.keys(variants[v] || {})) variants[v][e] = await again(variants[v][e]);
    changed(v);
  }

  async function open(sheets) {
    pid = D.id; view = "face"; part = "head"; move = "neutre"; drag = null; srcs = {}; variants = {}; rigs = {};
    const got = await api("/api/puppet/get", { id: pid });
    data = got.data || {}; for (const [v] of VIEWS_) data[v] = data[v] || { parts: {} }; data.moves = data.moves || {};
    for (const [key, url] of Object.entries(got.images || {})) {
      const im = await image(url), c = cv(im.naturalWidth), [v, e] = key.split("__"); c.getContext("2d").drawImage(im, 0, 0);
      if (e) (variants[v] = variants[v] || {})[e] = c; else srcs[v] = c;
    }
    const sprites = S.sprites.map(s => s.name).filter(n => n.startsWith(PFX()));
    const fresh = !srcs.face && has("neutre");
    if (fresh) srcs.face = await fromSprite(PFX() + "neutre");
    $("#side").style.width = "min(1000px, 100%)";
    $("#side").innerHTML = `<div class="card"><h2>Atelier marionnette</h2><div class="row" id="mviews"></div>
      <div style="display:flex;gap:16px;flex-wrap:wrap;align-items:flex-start">
        <canvas id="mcv" width="${W}" height="${W}" style="width:${W}px;max-width:100%;border-radius:12px;cursor:crosshair;touch-action:none"></canvas>
        <div style="flex:1;min-width:280px">
          <div class="row"><button class="b sec s" id="mundo" title="Ctrl+Z" disabled>↶ Annuler</button></div>
          <div class="row"><button class="b s" id="mautocut">✨ Découpe assistée</button><button class="b sec s" id="mmarks">Ajuster les repères</button></div>
          <div class="row"><select id="msrc"><option value="">Prendre une image du compagnon…</option>${sprites.map(n => `<option>${esc(n)}</option>`).join("")}</select><button class="b sec s" id="mfile">Importer une image</button></div>
          <div class="row"><span class="hint">Planches (prompts dans l'onglet IA) :</span><button class="b sec s" data-sheet="views">Importer les 6 vues</button><button class="b sec s" data-sheet="faces">Importer les expressions</button><button class="b sec s" data-sheet="sides">Importer les clignements de profil</button></div>
          <div class="row"><label>Tolérance du fond <input type="range" id="mtol" min="0" max="140" value="${tol}"> <b id="mtv">${tol}</b></label></div><p class="hint">Plus haut : on enlève plus de fond. Plus bas : on garde mieux le personnage.</p>
          <div class="row" id="mmirror"><button class="b sec s" id="mflip">⇆ Retourner l'image</button></div>
          <span id="mnone" hidden>Aucune image</span>
          <div class="row" id="mparts"></div><p class="hint" id="mhelp"></p>
          <div class="row"><button class="b sec s" id="mclose">Fermer le contour</button><button class="b sec s" id="mredo">Recommencer cette partie</button></div>
          <div class="row" id="mfront"><label><input type="checkbox" id="mfrontbox"> Dessinée devant le corps</label></div>
          <div id="mexpr"></div>
          <h2>Animations</h2><div class="row"><label><input type="checkbox" id="mfx"> <span>Effets animés (joues rouges, fumée, larmes, Zzz…)</span></label></div><div id="mmoves"></div>
          <canvas id="mprev" width="284" height="284" style="display:block;margin:8px auto;width:240px"></canvas>
        </div></div>
      <p class="hint">Garde de préférence une image aux bras écartés du corps. Les séquences remplacent celles des mêmes animations ; tes images ne sont pas touchées.</p>
      <div class="row"><button class="b" id="mgo">Créer les animations</button><button class="b sec" id="msave">Enregistrer la marionnette</button><button class="b sec" id="mquit">Fermer</button><span class="hint" id="mstate"></span></div></div>`;
    modal(true);
    const c = q("#mcv"); c.style.touchAction = "none"; c.onpointerdown = e => { coarse = e.pointerType === "touch"; if (coarse) c.setPointerCapture(e.pointerId); down(e); }; c.onpointermove = moveDrag; c.onpointercancel = up; window.addEventListener("pointerup", up);
    $("#side").onclick = e => {
      const b = e.target.closest("button"); if (!b) return;
      if (b.dataset.mv) { view = b.dataset.mv; part = PARTS[view][0]?.[0]; panel(); }
      else if (b.dataset.face) { const e_ = b.dataset.face, v = view; pickFile(async f => { try { (variants[v] = variants[v] || {})[e_] = await fromFile(await readFile(f), v, data[v].framing); changed(v); } catch (err) { toast(err.message, true); } }); }
      else if (b.dataset.unface) { delete variants[view][b.dataset.unface]; changed(view); }
      else if (b.id === "mauto") autoFaces();
      else if (b.dataset.sheet) pickFile(async f => { try { await importSheet(b.dataset.sheet, await readFile(f)); } catch (err) { toast(err.message, true); } });
      else if (b.dataset.mp) { part = b.dataset.mp; panel(); }
      else if (b.dataset.see) { move = b.dataset.see; panel(); }
      else if (b.id === "mundo") undo();
      else if (b.id === "mautocut") { if (!Object.keys(data[view].parts).some(k => !FACE_PARTS.includes(k)) || confirm("Refaire les contours ? Ceux du corps seront remplacés.")) autoCut(); }
      else if (b.id === "mmarks") { part = part === "marks" ? "head" : "marks"; panel(); }
      else if (b.id === "mclose") { data[view].parts[part].closed = true; finish(); }
      else if (b.id === "mredo") { delete data[view].parts[part]; changed(view); }
      else if (b.id === "mflip") {
        const n = srcs[view].width; srcs[view] = mirrored(srcs[view]); for (const e_ in variants[view] || {}) variants[view][e_] = mirrored(variants[view][e_]);
        for (const p of Object.values(data[view].parts)) { p.pts = p.pts.map(([x, y]) => [n - x, y]); if (p.pivot) p.pivot = [n - p.pivot[0], p.pivot[1]]; }
        data[view].framing = null; delete data[view].marks; if (part === "marks") part = PARTS[view][0]?.[0]; changed(view);
      }
      else if (b.id === "mfile") { const v = view; pickFile(async f => { try { view = v; setImage(await fromFile(await readFile(f), v)); } catch (err) { toast(err.message, true); } }); }
      else if (b.id === "mgo") generate();
      else if (b.id === "msave") store().then(() => toast("Marionnette enregistrée"), err => toast(err.message, true));
      else if (b.id === "mquit") quit();
    };
    $("#side").oninput = e => { if (e.target.id === "mtol") q("#mtv").textContent = e.target.value; };
    $("#side").onchange = async e => {
      const t = e.target;
      if (t.id === "mtol") { tol = +t.value; const v = view; redo = redo.then(() => recut(v)).catch(err => toast(err.message, true)); }
      else if (t.id === "msrc") { if (t.value) setImage(await fromSprite(t.value)); t.value = ""; }
      else if (t.id === "mfrontbox") { const p = data[view].parts[part]; if (p) { p.front = t.checked; changed(view); } }
      else if (t.id === "mfx") { data.fx = t.checked; commit(); q("#mundo").disabled = false; }
      else if (t.dataset.on) { data.moves[t.dataset.on] = { ...data.moves[t.dataset.on], on: t.checked }; commit(); q("#mundo").disabled = false; }
    };
    window.addEventListener("keydown", keys); last = null; past = [];
    rebuild(); if (fresh && !sheets) await autoFaces(); else panel();
    past = []; q("#mundo").disabled = true;             // ce qui est là à l'ouverture ne s'annule pas
    if (sheets) toast("Choisis la planche à importer : 6 vues, expressions ou clignements"); clearInterval(timerId); timerId = setInterval(animate, 50);
  }
  return { open };
})();
