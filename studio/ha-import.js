// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Lit Home Assistant (zones, entités, tableaux de bord) pour en faire les pièces du menu « Maison ».
// Rien n'y est écrit, et le jeton n'est gardé nulle part.
(function (root) {
  const norm = s => String(s || "").normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase().trim();

  function read(url, token) {
    return new Promise((done, fail) => {
      let ws, id = 0;
      const waiting = new Map();
      const stop = msg => { try { ws.close(); } catch (e) { /* déjà fermé */ } fail(new Error(msg)); };
      try { ws = new WebSocket(url.replace(/^http/, "ws").replace(/\/+$/, "") + "/api/websocket"); }
      catch (e) { return fail(new Error("adresse de Home Assistant invalide")); }
      const timer = setTimeout(() => stop("Home Assistant ne répond pas"), 30000);
      const call = (type, more) => new Promise((ok, ko) => { waiting.set(++id, [ok, ko]); ws.send(JSON.stringify({ id, type, ...more })); });
      ws.onerror = () => stop("impossible de joindre Home Assistant à cette adresse");
      ws.onmessage = async ev => {
        const m = JSON.parse(ev.data);
        if (m.type === "auth_required") return ws.send(JSON.stringify({ type: "auth", access_token: token }));
        if (m.type === "auth_invalid") return stop("jeton refusé par Home Assistant");
        if (m.type === "result") {
          const w = waiting.get(m.id);
          if (w) { waiting.delete(m.id); m.success ? w[0](m.result) : w[1](new Error(m.error?.message || "refusé")); }
          return;
        }
        if (m.type !== "auth_ok") return;
        try {
          const [areas, devices, entities, states, list] = await Promise.all([call("config/area_registry/list"), call("config/device_registry/list"),
            call("config/entity_registry/list"), call("get_states"), call("lovelace/dashboards/list").catch(() => [])]);
          const dashboards = [];
          for (const d of [{ title: "Aperçu", url_path: null }, ...list]) {
            const config = await call("lovelace/config", { url_path: d.url_path }).catch(() => null);
            if (config) dashboards.push({ title: d.title, url_path: d.url_path, config });
          }
          clearTimeout(timer); ws.close(); done({ areas, devices, entities, states, dashboards });
        } catch (e) { clearTimeout(timer); stop(e.message); }
      };
    });
  }

  // Adresse d'image que le Studio sait télécharger, sinon "".
  function imagePath(v) {
    if (v && typeof v === "object") v = v.media_content_id;
    const s = String(v || "").split("?")[0];
    const m = s.match(/^media-source:\/\/image_upload\/([0-9a-f]+)$/);
    if (m) return `/api/image/serve/${m[1]}/original`;
    return /^\/(api\/image\/serve|local)\//.test(s) ? s : "";
  }

  // Le texte d'une étiquette dessinée (image « data:image/svg+xml » posée sous une tuile).
  function svgText(v) {
    if (!/^data:image\/svg/.test(String(v))) return "";
    let s = String(v).slice(String(v).indexOf(",") + 1);
    try { s = /;base64,/.test(v) ? atob(s) : decodeURIComponent(s); } catch (e) { return ""; }
    return [...s.matchAll(/<text[^>]*>([^<]*)<\/text>/g)].map(m => m[1]).join(" ").trim();
  }

  // Les tuiles d'un tableau de bord : { name, path, entity } et l'image d'ensemble (la plus large sans nom).
  function tilesOf(config) {
    const tiles = [];
    let overview = "", widest = 49;
    const walk = c => {
      if (Array.isArray(c)) return c.forEach(walk);
      if (!c || typeof c !== "object") return;
      if (c.type === "picture-elements") {
        const flat = [];
        const push = e => { if (!e || typeof e !== "object") return; if (e.type === "conditional") return (e.elements || []).forEach(push); flat.push(e); };
        (c.elements || []).forEach(push);
        const pos = e => ({ x: parseFloat(e.style?.left), y: parseFloat(e.style?.top), w: parseFloat(e.style?.width) });
        const labels = flat.map(e => ({ ...pos(e), text: svgText(e.image) })).filter(l => l.text);
        for (const e of flat) {
          if (e.type !== "image") continue;
          const path = imagePath(e.image), p = pos(e);
          if (!path) continue;
          const label = labels.filter(l => Math.abs(l.x - p.x) < 2 && l.y > p.y && l.y - p.y < 16).sort((a, b) => a.y - b.y)[0];
          if (label) tiles.push({ name: label.text, path, entity: e.entity || "" });
          else if (p.w > widest) { widest = p.w; overview = path; }
        }
        return;
      }
      if (["picture-entity", "picture-glance", "picture"].includes(c.type)) {
        const name = c.title || c.name, path = imagePath(c.image);
        if (name && path) tiles.push({ name: String(name), path, entity: c.entity || "" });
      }
      for (const v of Object.values(c)) walk(v);
    };
    walk(config?.views || []);
    return { tiles, overview };
  }

  const ORDER = ["light", "switch", "fan", "cover", "climate", "media_player", "vacuum", "scene", "script", "input_boolean", "sensor"];
  const SENSORS = ["temperature", "humidity", "pm25"];

  // Les pièces : d'abord celles du tableau de bord, puis les zones de Home Assistant qui ont des entités.
  function rooms(data, config) {
    const state = Object.fromEntries(data.states.map(s => [s.entity_id, s]));
    const device = Object.fromEntries(data.devices.map(d => [d.id, d]));
    const byArea = {};
    for (const e of data.entities) {
      const area = e.area_id || device[e.device_id]?.area_id, domain = e.entity_id.split(".")[0];
      if (!area || e.hidden_by || e.disabled_by || e.entity_category || !ORDER.includes(domain) || !state[e.entity_id]) continue;
      if (domain === "sensor" && !SENSORS.includes(state[e.entity_id].attributes.device_class)) continue;
      (byArea[area] ||= []).push(e.entity_id);
    }
    const entry = (id, room) => {
      const full = String(state[id]?.attributes.friendly_name || id.split(".")[1].replace(/_/g, " "));
      const short = full.split(/\s+/).filter(w => norm(w) !== norm(room)).join(" ") || full;
      return { id, name: short.slice(0, 12).trim() };
    };
    const rank = id => ORDER.indexOf(id.split(".")[0]);
    const { tiles, overview } = tilesOf(config);
    const out = [], used = new Set();
    const make = (name, ids, path) => out.push({ name: name.slice(0, 14), path, entities: [...new Set(ids)].slice(0, 16).map(id => entry(id, name)) });
    for (const t of tiles) {
      if (out.some(r => norm(r.name) === norm(t.name.slice(0, 14)))) continue;
      const area = data.areas.find(a => norm(a.name) === norm(t.name));
      if (area) used.add(area.area_id);
      const ids = (area ? byArea[area.area_id] || [] : []).slice().sort((a, b) => rank(a) - rank(b));
      make(t.name, state[t.entity] ? [t.entity, ...ids] : ids, t.path);
    }
    for (const a of data.areas) if (!used.has(a.area_id) && byArea[a.area_id])
      make(a.name, byArea[a.area_id].slice().sort((x, y) => rank(x) - rank(y)), imagePath(a.picture));
    return { overview, rooms: out.slice(0, 8) };
  }

  // La page d'un tableau de bord qui a le plus d'images de pièces.
  const bestView = config => (config?.views || []).map((v, i) => [tilesOf({ views: [v] }).tiles.length, i]).sort((a, b) => b[0] - a[0] || a[1] - b[1])[0]?.[1] ?? 0;

  root.HaImport = { read, tilesOf, rooms, bestView };
  if (typeof module !== "undefined") module.exports = root.HaImport;
})(typeof window !== "undefined" ? window : globalThis);
