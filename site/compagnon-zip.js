/* Porthole Pal — © 2026 RaphaelGrj - R-Bot. Tous droits réservés.
   Lit un .zip de compagnon dans le navigateur : nom, et portrait (sprite neutre de face). */
"use strict";
async function lireZip(fichier) {
  const d = new DataView(await fichier.arrayBuffer()), mauvais = new Error("Ce fichier n'est pas un zip de compagnon lisible.");
  let fin = d.byteLength - 22;
  while (fin >= 0 && d.getUint32(fin, true) !== 0x06054b50) fin--;
  if (fin < 0) throw mauvais;
  const n = d.getUint16(fin + 10, true), entrees = new Map();
  let p = d.getUint32(fin + 16, true);
  for (let i = 0; i < n; i++) {
    if (d.getUint32(p, true) !== 0x02014b50) throw mauvais;
    const methode = d.getUint16(p + 10, true), taille = d.getUint32(p + 20, true), longueur = d.getUint32(p + 24, true);
    const ln = d.getUint16(p + 28, true), le = d.getUint16(p + 30, true), lc = d.getUint16(p + 32, true), local = d.getUint32(p + 42, true);
    const nom = new TextDecoder().decode(new Uint8Array(d.buffer, p + 46, ln));
    entrees.set(nom, { methode, taille, longueur, local });
    p += 46 + ln + le + lc;
  }
  return async nom => {
    const e = entrees.get(nom);
    if (!e) return null;
    if (e.longueur > 5e6) throw mauvais;                       // garde-fou : aucun fichier d'un compagnon n'est aussi gros
    const debut = e.local + 30 + d.getUint16(e.local + 26, true) + d.getUint16(e.local + 28, true);
    const brut = new Blob([new Uint8Array(d.buffer, debut, e.taille)]);
    if (e.methode === 0) return brut;
    if (e.methode !== 8) throw mauvais;
    return new Response(brut.stream().pipeThrough(new DecompressionStream("deflate-raw"))).blob();
  };
}

async function lireCompagnon(fichier) {
  const lire = await lireZip(fichier), json = await lire("companion.json");
  if (!json) throw new Error("Ce zip n'est pas un compagnon exporté depuis le Studio (companion.json manque).");
  const c = JSON.parse(await json.text());
  const prefixe = { portrait: "p_", corps: "c_" }[c.view] || "";
  const image = c.expressions?.neutre?.frames?.[0] || "neutre";
  const png = await lire(`sprites/${prefixe}${image}.png`) || await lire("sprites/neutre.png");
  if (!png) throw new Error("Ce compagnon n'a pas d'image au repos (neutre).");
  return { nom: String(c.name || "Compagnon").slice(0, 60), prive: !!c.private, langue: c.lang === "en" ? "en" : "fr", fond: /^#[0-9a-f]{6}$/i.test(c.background) ? c.background : "#0b1420", apercu: await apercu(png, c.background) };
}

/* Le personnage sur son écran rond, recadré sur ce qui est dessiné. */
async function apercu(png, fond) {
  const img = await createImageBitmap(new Blob([png], { type: "image/png" }));
  const t = document.createElement("canvas"); t.width = img.width; t.height = img.height;
  const g = t.getContext("2d"); g.drawImage(img, 0, 0);
  const a = g.getImageData(0, 0, t.width, t.height).data;
  let x0 = t.width, y0 = t.height, x1 = 0, y1 = 0;
  for (let y = 0; y < t.height; y++) for (let x = 0; x < t.width; x++) if (a[(y * t.width + x) * 4 + 3] > 20) {
    if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y;
  }
  if (x1 <= x0) throw new Error("L'image au repos est vide.");
  const c = document.createElement("canvas"); c.width = c.height = 600;
  const d = c.getContext("2d");
  d.fillStyle = "#fff"; d.fillRect(0, 0, 600, 600);
  d.beginPath(); d.arc(300, 300, 296, 0, 7); d.fillStyle = /^#[0-9a-f]{6}$/i.test(fond) ? fond : "#0b1420"; d.fill(); d.clip();
  const k = 470 / Math.max(x1 - x0 + 1, y1 - y0 + 1), l = (x1 - x0 + 1) * k, h = (y1 - y0 + 1) * k;
  d.drawImage(img, x0, y0, x1 - x0 + 1, y1 - y0 + 1, 300 - l / 2, 300 - h / 2, l, h);
  return new Promise(ok => c.toBlob(ok, "image/png"));
}
