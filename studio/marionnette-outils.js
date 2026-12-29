/* Atelier marionnette, suite : calculs sur les images et effets ajoutés aux expressions. © RaphaelGrj - R-Bot. */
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
/* ---------- effets ajoutés par-dessus certaines expressions ---------- */
// Positions notées autour des yeux d'une tête de 125 px de large, puis mises à l'échelle de la tête découpée.
function effetRig(g, rig, name, u) {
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
