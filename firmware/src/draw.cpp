// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Affichage : images du compagnon (chargées à la demande en PSRAM), visage de secours dessiné, texte.
#include <U8g2lib.h>
#include <esp_heap_caps.h>
#include <fcntl.h>
#include <unistd.h>
#include <math.h>
#include "app.h"
#include "storage.h"

Stage stage;
bool bustOn = false;
struct Sprite { std::string name; uint16_t cw, ch, x, y, w, h; uint8_t *data; uint32_t used; size_t size; };
static std::vector<Sprite> cache;
static size_t cached = 0;
static const size_t CACHE_MAX = 6 * 1024 * 1024;

// Mesure de fluidité, écrite sur le câble USB toutes les 5 s (Studio : onglet Carte, journal de la carte).
static uint32_t perfFrames, perfLoads, perfOpen, perfMs, perfWorst, perfKo, perfSeq;

// Lecture par gros blocs dans un tampon de la mémoire interne : lue directement vers la PSRAM, la microSD
// ne donne qu'un secteur de 512 octets à la fois (environ 1 Mo/s).
static const size_t BOUNCE = 16 * 1024;
static uint8_t *loadSprite(const std::string &name, uint16_t *hdr, size_t &size) {
  static uint8_t *bounce = (uint8_t *)heap_caps_malloc(BOUNCE, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
  if (!bounce) return nullptr;
  uint32_t t0 = millis();
  int fd = open((String(sdActive() ? "/sdcard" : "/littlefs") + storePath(sdActive(), ("/s/" + name + ".spr").c_str(), storeSlot())).c_str(), O_RDONLY);
  if (fd < 0) return nullptr;
  perfOpen += millis() - t0;
  uint8_t *d = nullptr;
  ssize_t got = read(fd, bounce, BOUNCE);
  if (got > 12) {
    memcpy(hdr, bounce, 12);                                   // cadre (l, h), position (x, y), taille (l, h)
    size_t n = (size_t)hdr[4] * hdr[5];
    size = 512 + n + (n + 1) / 2;
    if (hdr[4] && hdr[5] && hdr[0] <= W && hdr[1] <= H && hdr[4] <= hdr[0] && hdr[5] <= hdr[1]) {
      auto drop = [] {                                          // on libère la moins récemment utilisée
        size_t old = 0; for (size_t i = 1; i < cache.size(); i++) if (cache[i].used < cache[old].used) old = i;
        cached -= cache[old].size; free(cache[old].data); cache.erase(cache.begin() + old);
      };
      while (!cache.empty() && cached + size > CACHE_MAX) drop();
      // mémoire pleine ou morcelée (grandes images des pièces) : on fait encore de la place ; la dernière utilisée reste
      while (!(d = (uint8_t *)ps_malloc(size)) && cache.size() > 1) drop();
    }
  }
  if (d) {
    size_t done = min((size_t)got - 12, size);
    memcpy(d, bounce + 12, done);
    while (done < size && (got = read(fd, bounce, min(BOUNCE, size - done))) > 0) { memcpy(d + done, bounce, got); done += got; }
    if (done != size) { free(d); d = nullptr; }
  }
  close(fd);
  return d;
}

static const Sprite *sprite(const std::string &name) {
  for (Sprite &s : cache) if (s.name == name) { s.used = millis(); return &s; }
  uint32_t t0 = millis();
  uint16_t hdr[6];
  size_t size = 0;
  uint8_t *d = loadSprite(name, hdr, size);
  if (!d) return nullptr;
  uint32_t took = millis() - t0;
  perfLoads++; perfMs += took; perfWorst = max(perfWorst, took); perfKo += size / 1024; perfSeq += name.rfind("r_", 0) == 0;
  cached += size;
  cache.push_back({name, hdr[0], hdr[1], hdr[2], hdr[3], hdr[4], hdr[5], d, millis(), size});
  return &cache.back();
}

void perfTick() {
  static uint32_t since = 0;
  if (!since) since = millis();
  perfFrames++;
  uint32_t now = millis(), span = now - since;
  if (span < 5000) return;
  char line[220];
  int len = snprintf(line, sizeof line, "fluidite : %.1f images/s | %u lues (%u de la marionnette), %u ms (dont %u pour ouvrir) et %u Ko en moyenne, pire %u ms | en memoire : %u images, %u Ko\n",
                     perfFrames * 1000.0f / span, (unsigned)perfLoads, (unsigned)perfSeq, (unsigned)(perfLoads ? perfMs / perfLoads : 0), (unsigned)(perfLoads ? perfOpen / perfLoads : 0),
                     (unsigned)(perfLoads ? perfKo / perfLoads : 0), (unsigned)perfWorst, (unsigned)cache.size(), (unsigned)(cached / 1024));
  if (Serial.availableForWrite() >= len) Serial.write((const uint8_t *)line, len);   // personne n'écoute : on n'attend pas
  since = now; perfFrames = perfLoads = perfOpen = perfMs = perfWorst = perfKo = perfSeq = 0;
}

// Charge les images à l'avance (les plus fréquentes d'abord) pour que les animations ne saccadent pas.
void preloadSprites(const Companion &c) {
  auto load = [&](const Expr *e) { if (e) for (const std::string &f : e->frames) if (cached < CACHE_MAX - 300000) sprite(f); };
  for (const char *n : {"neutre", "clignement", "marche", "parle"}) load(c.expr(n));
  const Expr *rest = c.expr("neutre");                        // séquences 3D : trop d'images pour tout lire au démarrage
  if (!rest || rest->ms >= 80) for (const Expr &e : c.exprs) load(&e);
}

static uint16_t blend(uint16_t bg, uint16_t fg, uint8_t alpha) {
  uint32_t a = ((uint32_t)alpha + 4) >> 3;
  uint32_t b = ((uint32_t)bg | ((uint32_t)bg << 16)) & 0x07E0F81Fu, f = ((uint32_t)fg | ((uint32_t)fg << 16)) & 0x07E0F81Fu;
  uint32_t r = ((((f - b) * a) >> 5) + b) & 0x07E0F81Fu;
  return (uint16_t)(r | (r >> 16));
}

// Cadre de l'image posé en (left, top) et étiré à dw x dh (plus proche voisin) : c'est ce qui le fait « respirer ».
static void blit(const Sprite &s, int left, int top, int dw, int dh, bool mirror) {
  static uint16_t xs[900];
  dw = constrain(dw, 1, 900); dh = constrain(dh, 1, 900);
  uint16_t *fb = canvas->getFramebuffer();
  const uint16_t *pal = (const uint16_t *)s.data; const uint8_t *px8 = s.data + 512, *al = px8 + (size_t)s.w * s.h;
  int ox = mirror ? s.cw - s.x - s.w : s.x;                    // partie utile dans le cadre
  int x0 = left + ox * dw / s.cw, y0 = top + s.y * dh / s.ch;
  int pw = constrain(s.w * dw / s.cw, 1, 900), ph = max(1, s.h * dh / s.ch);
  for (int x = 0; x < pw; x++) { int u = (uint32_t)x * s.w / pw; xs[x] = mirror ? s.w - 1 - u : u; }
  for (int y = 0; y < ph; y++) {
    int py = y0 + y; if (py < 0 || py >= H) continue;
    size_t row = (size_t)((uint32_t)y * s.h / ph) * s.w;
    for (int x = 0; x < pw; x++) {
      int px = x0 + x; if (px < 0 || px >= W) continue;
      size_t i = row + xs[x]; uint8_t a = (al[i >> 1] >> ((i & 1) * 4)) & 15;
      if (!a) continue;
      uint16_t *d = fb + (size_t)py * W + px;
      *d = a == 15 ? pal[px8[i]] : blend(*d, pal[px8[i]], a * 17);
    }
  }
}

// Comme blit, mais lissé : pour le portrait, où l'image est agrandie près de trois fois.
static uint16_t join(uint16_t c0, int a0, uint16_t c1, int a1, int w) { return !a0 ? c1 : !a1 ? c0 : c0 == c1 ? c0 : blend(c0, c1, w * 8); }
static void blitSmooth(const Sprite &s, int left, int top, int dw, int dh, bool mirror) {
  static uint16_t xa[900], xb[900]; static uint8_t xw[900];
  dw = constrain(dw, 1, 900); dh = constrain(dh, 1, 1200);
  uint16_t *fb = canvas->getFramebuffer();
  const uint16_t *pal = (const uint16_t *)s.data; const uint8_t *px8 = s.data + 512, *al = px8 + (size_t)s.w * s.h;
  int ox = mirror ? s.cw - s.x - s.w : s.x;
  int x0 = left + ox * dw / s.cw, y0 = top + s.y * dh / s.ch;
  int pw = constrain(s.w * dw / s.cw, 1, 900), ph = max(1, s.h * dh / s.ch);
  for (int x = 0; x < pw; x++) {                              // position dans l'image, au 1/32 de pixel
    int f = constrain((int)((int64_t)(2 * x + 1) * s.w * 16 / pw) - 16, 0, (s.w - 1) * 32);
    int u = f >> 5, v = min(u + 1, s.w - 1);
    xa[x] = mirror ? s.w - 1 - u : u; xb[x] = mirror ? s.w - 1 - v : v; xw[x] = f & 31;
  }
  for (int y = max(0, -y0); y < ph && y0 + y < H; y++) {
    int f = constrain((int)((int64_t)(2 * y + 1) * s.h * 16 / ph) - 16, 0, (s.h - 1) * 32);
    int v = f >> 5, wy = f & 31;
    size_t r0 = (size_t)v * s.w, r1 = (size_t)min(v + 1, s.h - 1) * s.w;
    uint16_t *line = fb + (size_t)(y0 + y) * W;
    for (int x = max(0, -x0); x < pw && x0 + x < W; x++) {
      size_t i[4] = {r0 + xa[x], r0 + xb[x], r1 + xa[x], r1 + xb[x]};
      int a[4]; for (int k = 0; k < 4; k++) a[k] = ((al[i[k] >> 1] >> ((i[k] & 1) * 4)) & 15) * 17;
      if (!(a[0] | a[1] | a[2] | a[3])) continue;
      int wx = xw[x], at = a[0] + ((a[1] - a[0]) * wx >> 5), ab = a[2] + ((a[3] - a[2]) * wx >> 5), alpha = at + ((ab - at) * wy >> 5);
      if (!alpha) continue;
      uint16_t ct = join(pal[px8[i[0]]], a[0], pal[px8[i[1]]], a[1], wx), cb = join(pal[px8[i[2]]], a[2], pal[px8[i[3]]], a[3], wx);
      uint16_t c = join(ct, at, cb, ab, wy), *d = line + x0 + x;
      *d = alpha >= 250 ? c : blend(*d, c, alpha);
    }
  }
}

// Zone de l'écran couverte par une image, et colonne source de chaque pixel.
struct Area { int x0, y0, w, h; uint16_t xs[900]; };
static void place(Area &a, const Sprite &s, int left, int top, int dw, int dh, bool mirror) {
  int ox = mirror ? s.cw - s.x - s.w : s.x;
  a.x0 = left + ox * dw / s.cw; a.y0 = top + s.y * dh / s.ch;
  a.w = constrain(s.w * dw / s.cw, 1, 900); a.h = max(1, s.h * dh / s.ch);
  for (int x = 0; x < a.w; x++) { int u = (uint32_t)x * s.w / a.w; a.xs[x] = mirror ? s.w - 1 - u : u; }
}
static uint16_t over(const Area &a, const Sprite &s, int px, int py, uint16_t bg) {
  int x = px - a.x0, y = py - a.y0;
  if (x < 0 || x >= a.w || y < 0 || y >= a.h) return bg;
  size_t i = (size_t)((uint32_t)y * s.h / a.h) * s.w + a.xs[x];
  const uint16_t *pal = (const uint16_t *)s.data; const uint8_t *px8 = s.data + 512, *al = px8 + (size_t)s.w * s.h;
  uint8_t v = (al[i >> 1] >> ((i & 1) * 4)) & 15;
  return !v ? bg : v == 15 ? pal[px8[i]] : blend(bg, pal[px8[i]], v * 17);
}
// Deux dessins mêlés (mix : 0 = le premier, 255 = le second), dans le même cadre.
static void blitMix(const Sprite &s, const Sprite &t, uint8_t mix, int left, int top, int dw, int dh, bool mirror) {
  static Area a, b;
  dw = constrain(dw, 1, 900); dh = constrain(dh, 1, 900);
  place(a, s, left, top, dw, dh, mirror); place(b, t, left, top, dw, dh, mirror);
  int x0 = max(0, min(a.x0, b.x0)), x1 = min((int)W, max(a.x0 + a.w, b.x0 + b.w));
  int y0 = max(0, min(a.y0, b.y0)), y1 = min((int)H, max(a.y0 + a.h, b.y0 + b.h));
  uint16_t *fb = canvas->getFramebuffer();
  for (int py = y0; py < y1; py++)
    for (int px = x0; px < x1; px++) {
      uint16_t *d = fb + (size_t)py * W + px;
      uint16_t c1 = over(a, s, px, py, *d), c2 = over(b, t, px, py, *d);
      *d = c1 == c2 ? c1 : blend(c1, c2, mix);
    }
}

// Visage de secours quand l'image manque : mêmes formes que l'aperçu du Studio.
static void eyes(const std::string &name, int cx, int cy, uint16_t col, uint16_t bg) {
  std::string e = name;
  if (e == "plane" || e == "rire") { col = RGB565(255, 60, 50); e = e == "plane" ? "mi_clos" : "content"; }   // yeux rouges
  else if (e == "ivre") e = "spirales";
  for (int side = -1; side <= 1; side += 2) {
    int x = cx + side * 80, w = 74, h = 100, y = cy;
    if (e == "clignement" || e == "fermes" || e == "endormi") { canvas->fillRoundRect(x - 37, y - 8, 74, 16, 8, col); continue; }
    if (e == "content" || e == "fermes_souriants") {
      int up = e == "content" ? 1 : -1;
      canvas->fillCircle(x, y, 40, col); canvas->fillCircle(x, y + up * 16, 38, bg); continue;
    }
    if (e == "grands_ouverts") { w = 96; h = 124; }
    else if (e == "mi_clos" || e == "concentres") { h = 50; y += 16; }
    else if (e == "tristes") { h = 70; y += 16; }
    else if (e == "alertes") { w = 64; h = 118; }
    else if (e == "glissent") { x += 26; y += 14; }
    else if (e == "cherchent") { x += (int)(sinf(millis() / 400.0f) * 36); }
    else if (e == "spirales") { for (int r = 46; r > 6; r -= 16) { canvas->drawCircle(x, y, r, col); canvas->drawCircle(x, y, r - 1, col); canvas->drawCircle(x, y, r - 2, col); } continue; }
    else if (e == "fronces") { h = 70; y += 14; }
    canvas->fillRoundRect(x - w / 2, y - h / 2, w, h, min(w, h) / 2, col);
    if (e == "fronces") canvas->fillTriangle(x - 50, y - 46, x + 50, y - 46, x - side * 50, y - 6, bg);
    if (e == "tristes") canvas->fillTriangle(x - 50, y - 46, x + 50, y - 46, x + side * 50, y - 6, bg);
  }
  if (e == "parle" || e == "grands_ouverts") canvas->fillCircle(cx, cy + 108, 22, col);
}

static void font();
void drawCentered(const char *s, int y, uint16_t color);
bool drawPhoto(const std::string &name) {
  const Sprite *s = sprite(name);
  if (!s) return false;
  int big = max(s->cw, s->ch), dw = s->cw * 450 / big, dh = s->ch * 450 / big;
  blit(*s, 233 - dw / 2, 233 - dh / 2, dw, dh, false);
  return true;
}
bool drawIcon(const std::string &name, int cx, int cy, int size) {
  const Sprite *s = sprite(name);
  if (!s) return false;
  float k = (float)size / max(s->cw, s->ch);
  int dw = (int)lroundf(s->cw * k), dh = (int)lroundf(s->ch * k);
  blit(*s, cx - dw / 2, cy - dh / 2, dw, dh, false);
  return true;
}
void drawAmbiance(const Companion &c, const std::string &e, uint32_t now) {
  if (e == "fume") for (int i = 0; i < 6; i++) {                    // petits nuages qui montent
    int p = (now / 12 + i * 37) % 220;
    canvas->fillCircle(300 + (int)(sinf(p / 25.0f + i) * 22), 270 - p, 7 + p / 14, RGB565(190 - p / 2, 200 - p / 2, 190 - p / 2));
  }
  const Expr *x = c.expr(e);
  if ((e == "rire" || e == "plane") && (!x || x->frames.empty())) {   // sans dessin : on l'entend rire
    int p = (now / 20) % 60;
    font(); canvas->setTextColor(RGB565(255, 90, 80));
    canvas->setCursor(96, 130 - p / 3); canvas->print(e == "rire" ? "HA HA !" : TR("hé hé...", "heh heh..."));
    if (e == "rire") { canvas->setCursor(300, 170 - p / 3); canvas->print("hi hi"); }
  }
}

static bool usable(const Expr *x) { return x && !x->frames.empty(); }
// since : temps passé dans cette animation ; une animation sans boucle reste sur sa dernière image.
// next et mix : le dessin qui suit et sa part dans le fondu (0 = pas de fondu).
static const Sprite *frameOf(const Expr *x, uint32_t since, std::string &next, float &mix) {
  if (!usable(x)) return nullptr;
  uint32_t ms = max(40, x->ms); size_t i = since / ms, n = x->frames.size();
  size_t a = x->loop ? i % n : (i < n ? i : n - 1), b = x->loop ? (i + 1) % n : (i + 1 < n ? i + 1 : n - 1);
  next = x->frames[b]; mix = x->frames[a] == next ? 0 : fadeAt(since, ms);
  return sprite(x->frames[a]);
}

void drawFace(const Companion &c, const std::string &expression, uint32_t now, const std::string &move, uint32_t since, bool reacting) {
  static float curX = 0; static uint32_t last = 0;
  bool face = c.view == "visage", body = c.view == "corps";
  // Portrait : le corps entier agrandi sur la tête et les épaules. Les jeux et la bouderie gardent le personnage entier.
  BustFrame bust = {0, 0, 0};
  int bustCell = 0;
  if (bustOn && body && !stage.on) {
    const Expr *idle = c.expr("neutre");
    const Sprite *r = idle && !idle->frames.empty() ? sprite(idle->frames[0]) : nullptr;
    if (r) { bust = bustFrame(r->cw, r->x, r->y, r->w, r->h); bustCell = r->cw; body = false; }
  }
  Life life = lifeAt(now);
  Wander w = stage.alive ? stage.w : wanderAt(bust.k > 0 ? "portrait" : c.view, now, stage.rest);   // sa vie du moment, ou le repos (zen)
  if (stage.alive && bust.k > 0) { w.x *= 0.15f; w.walking = false; }          // en portrait : sans marcher
  if (stage.on || stage.woozy) w = {0, false, false, ""};
  Move m = moveAt(reacting ? move : (w.act == "approche" || w.act == "toque" || w.act == "saute" ? w.act : "immobile"), reacting ? since : now % 9000);
  // position : on rejoint la cible en marchant, pour ne jamais « sauter » d'un endroit à l'autre
  float target = reacting ? curX : w.x, step = min<uint32_t>(now - last, 100) * 0.09f;
  last = now;
  float gap = target - curX;
  curX += constrain(gap, -step, step);
  bool walking = m.walking || (body && !reacting && (w.walking || fabsf(gap) > 3));
  bool left = m.walking ? m.left : (fabsf(gap) > 3 ? gap < 0 : w.left);

  std::string name = expression;
  if (!m.pose.empty() && usable(c.expr(m.pose))) name = m.pose;
  else if (!reacting && !w.act.empty() && usable(c.expr(w.act))) name = w.act;
  if (walking && usable(c.expr("marche"))) name = "marche";
  bool own = walking && left && usable(c.expr("marche_gauche"));      // vraie vue de gauche : pas de miroir
  if (own) name = "marche_gauche";
  if (name == "tourne" && usable(c.expr("tourne"))) m.x = m.y = 0;   // il se retourne sur place
  const Expr *x = c.expr(name);
  if (!x) x = c.expr("neutre");
  static std::string playing; static uint32_t from = 0;
  if (name != playing) { playing = name; from = now; }

  float t = now / 1000.0f; int dx = 0, dy = 0;
  const std::string fx = x && face ? x->effect : "none";
  if (fx == "respire") dy = (int)lroundf(sinf(t * 2.0f) * 4);
  else if (fx == "rebond") dy = -(int)fabsf(sinf(t * 5) * 14);
  else if (fx == "balance") dx = (int)(sinf(t * 2.5f) * 14);
  else if (fx == "tremble") dx = (int)(sinf(t * 38) * 6);
  else if (fx == "tourne") { dx = (int)(cosf(t * 7) * 10); dy = (int)(sinf(t * 7) * 10); }
  else if (fx == "glisse") { dx = (int)(sinf(t * 1.3f) * 30); }
  dx += life.dx + (int)lroundf(m.x + curX); dy += life.dy + (int)lroundf(m.y);
  if (walking && !(name.compare(0, 6, "marche") == 0 && x && x->frames.size() >= 3)) dy -= (int)fabsf(sinf(t * 9) * 7);
  if (stage.woozy == 1) { dx += (int)(sinf(t * 2.1f) * 30); dy += (int)(sinf(t * 3.3f) * 8); }
  if (stage.woozy == 2) { dx += (int)(sinf(t * 0.8f) * 24); dy += (int)(sinf(t * 1.1f) * 6) + 6; }     // tout mou
  if (stage.woozy == 3) dy -= (int)fabsf(sinf(t * 14) * 12);                                          // secoué de rire
  if (stage.on) { dx = (int)stage.x + (int)lroundf(m.x); dy = (int)stage.y + (int)lroundf(m.y); }
  dx += (int)lroundf(stage.px); dy += (int)lroundf(stage.py);
  float sx = life.sx, sy = life.sy;
  const Expr *rest = c.expr("neutre");
  if (rest && rest->frames.size() >= 3 && name != "assis" && name != "couche") sx = sy = 1;   // la respiration est déjà dessinée
  int look = name == "regard_gauche" ? -1 : name == "regard_droite" ? 1 : 0;
  const std::string pose = !m.pose.empty() ? m.pose : w.act;

  std::string next; float mix = 0;
  const Sprite *s = frameOf(x, now - from, next, mix);
  if (!s) {                                 // image pas fournie : on anime l'image « au repos » plutôt que de changer de visage
    s = frameOf(rest, now, next, mix);
    if (s) {
      if (name == "clignement") sy *= 0.93f;
      if (name == "parle") sy *= 1.04f;
      dx += look * 18;
    }
  }
  if (s) {
    float k = c.scale * (stage.on ? stage.zoom : 1);
    int h0 = (int)lroundf(s->ch * k), dw = (int)lroundf(s->cw * k * sx * m.zoom), dh = (int)lroundf(h0 * sy * m.zoom);
    int foot = face ? 196 + h0 / 2 : body ? 415 : H + 8;       // le bas du cadre reste posé
    int cy = stage.on ? H / 2 : face ? 196 - (dh - h0) / 2 : foot - dh / 2;
    int lx = W / 2 + dx - dw / 2, ly = cy + dy - dh / 2; bool mirror = walking && left && !own;
    Sprite cur = *s;                        // copie : charger le suivant peut déplacer le cache
    if (bust.k > 0) {                       // le haut de la tête reste à sa place ; les mouvements sont adoucis
      float z = 1 + (m.zoom - 1) * 0.3f, kx = bust.k * sx * z, ky = bust.k * sy * z;
      float mid = mirror ? bustCell - bust.cx : bust.cx;
      blitSmooth(cur, W / 2 + dx - (int)lroundf(mid * kx), BUST_TOP + dy - (int)lroundf(bust.top * ky), (int)lroundf(cur.cw * kx), (int)lroundf(cur.ch * ky), mirror);
      return;
    }
    const Sprite *nx = c.fade && mix > 0 ? sprite(next) : nullptr;
    if (nx && nx->cw == cur.cw && nx->ch == cur.ch) blitMix(cur, *nx, (uint8_t)(mix * 255), lx, ly, dw, dh, mirror);
    else blit(cur, lx, ly, dw, dh, mirror);
  } else eyes(x ? x->name : "neutre", W / 2 + dx + look * 30, 190 + dy, c.accent, c.bg);
}

static void font() { canvas->setFont(u8g2_font_helvB18_tf); canvas->setUTF8Print(true); }
static int width(const char *s) { int16_t x, y; uint16_t w, h; canvas->getTextBounds(s, 0, 0, &x, &y, &w, &h); return w; }
static void drawCenteredAt(const char *s, int x, int y, uint16_t color) { font(); canvas->setTextColor(color); canvas->setCursor(x - width(s) / 2, y); canvas->print(s); }
void drawCentered(const char *s, int y, uint16_t color) { font(); canvas->setTextColor(color); canvas->setCursor((W - width(s)) / 2, y); canvas->print(s); }

void drawBig(const char *s, int y, uint16_t color) { canvas->setFont(u8g2_font_logisoso62_tn); canvas->setTextColor(color); canvas->setCursor((W - width(s)) / 2, y); canvas->print(s); }

// Bulle ronde du menu, avec son image et son nom dessous. grow (0 à 1) : apparition à l'ouverture.
void drawBubble(const Spot &at, const std::string &icon, const char *mark, const std::string &label, int maxLabel, uint16_t accent, float grow, bool lit) {
  int r = (int)(44 * (0.5f + 0.5f * grow));
  canvas->fillCircle(at.x, at.y, r, lit ? (uint16_t)((accent >> 1) & 0x7BEF) : RGB565(30, 30, 40));   // allumé : bulle teintée
  canvas->drawCircle(at.x, at.y, r, lit ? RGB565_WHITE : accent); canvas->drawCircle(at.x, at.y, r - 1, lit ? RGB565_WHITE : accent);
  if (mark && !strcmp(mark, "off")) {                  // symbole marche / arrêt
    canvas->fillArc(at.x, at.y, 19, 15, 300, 360, RGB565_WHITE); canvas->fillArc(at.x, at.y, 19, 15, 0, 240, RGB565_WHITE);
    canvas->fillRoundRect(at.x - 2, at.y - 23, 5, 22, 2, RGB565_WHITE);
  }
  else if (mark && *mark) { canvas->setFont(u8g2_font_logisoso32_tf); canvas->setTextColor(RGB565_WHITE); canvas->setCursor(at.x - width(mark) / 2, at.y + 16); canvas->print(mark); }
  else if (icon.empty() || !drawIcon(icon, at.x, at.y, (int)(58 * grow) + 1)) {
    std::string first = label.substr(0, label.size() > 1 && (label[0] & 0x80) ? 2 : 1);
    drawCenteredAt(first.c_str(), at.x, at.y + 9, RGB565_WHITE);
  }
  std::string t = label;
  canvas->setFont(u8g2_font_helvB14_tf); canvas->setUTF8Print(true);
  while (t.size() > 3 && width(t.c_str()) > maxLabel) {          // nom trop long : on le coupe proprement
    bool dot = !t.empty() && t.back() == '.'; if (dot) t.pop_back();
    while (!t.empty() && (t.back() & 0xC0) == 0x80) t.pop_back();
    if (!t.empty()) t.pop_back();
    t += '.';
  }
  canvas->setTextColor(RGB565_WHITE); canvas->setCursor(at.x - width(t.c_str()) / 2, at.y + 60); canvas->print(t.c_str());
}
void drawRing(int percent, const char *label, uint16_t accent) {
  float end = 270 + 3.6f * percent;                       // part du haut, sens des aiguilles
  canvas->drawCircle(233, 233, 229, RGB565(50, 50, 60));
  canvas->fillArc(233, 233, 232, 225, 270, end > 360 ? 360 : end, accent);
  if (end > 360) canvas->fillArc(233, 233, 232, 225, 0, end - 360, accent);
  char t[40]; snprintf(t, sizeof t, "%s %d %%", label, percent);
  drawCentered(t, 34, RGB565_WHITE);
}
void drawPill(const char *label, int y, uint16_t accent) {
  canvas->setFont(u8g2_font_helvB14_tf); canvas->setUTF8Print(true); canvas->setTextColor(RGB565_WHITE);
  int w = width(label) + 36 > 100 ? width(label) + 36 : 100;
  canvas->drawRoundRect(233 - w / 2, y - 17, w, 34, 17, accent);
  canvas->setCursor(233 - width(label) / 2, y + 6); canvas->print(label);
}
void drawSky(int sky, uint32_t now) {
  if (sky == SKY_RAIN || sky == SKY_STORM || sky == SKY_SNOW) {
    bool snow = sky == SKY_SNOW;
    for (int i = 0; i < 26; i++) {
      int x = 40 + (i * 149) % 390, y = 30 + (int)((now / (snow ? 26 : 5) + i * 97) % 400);
      if (snow) canvas->fillCircle(x + (int)(sinf(now / 600.0f + i) * 8), y, 2 + i % 2, RGB565(200, 210, 230));
      else canvas->drawLine(x, y, x - 3, y + 13, RGB565(70, 130, 220));
    }
    if (sky == SKY_STORM && now % 5000 < 140) { canvas->drawLine(350, 40, 325, 90, RGB565_YELLOW); canvas->drawLine(325, 90, 345, 90, RGB565_YELLOW); canvas->drawLine(345, 90, 318, 145, RGB565_YELLOW); }
  } else if (sky == SKY_SUN) {
    canvas->fillCircle(360, 92, 22, RGB565(250, 200, 40));
    for (int i = 0; i < 8; i++) { float a = now / 4000.0f + i * 0.785f; canvas->drawLine(360 + cosf(a) * 29, 92 + sinf(a) * 29, 360 + cosf(a) * 40, 92 + sinf(a) * 40, RGB565(250, 200, 40)); }
  } else if (sky == SKY_CLOUD) {
    int x = 340 + (int)(sinf(now / 5000.0f) * 18);
    uint16_t g = RGB565(110, 115, 130);
    canvas->fillCircle(x, 92, 20, g); canvas->fillCircle(x + 24, 84, 26, g); canvas->fillCircle(x + 48, 94, 18, g); canvas->fillRect(x, 92, 48, 21, g);
  }
}
void drawSleep(uint16_t color, uint32_t now) {
  canvas->setFont(u8g2_font_helvB24_tf); canvas->setTextColor(color);
  for (int i = 0; i < 3; i++) {
    int p = (int)((now / 25 + i * 33) % 100);
    canvas->setCursor(300 + i * 22 + p / 6, 150 - i * 26 - p / 5); canvas->print(i == 2 ? "Z" : "z");
  }
}

// Réplique en bas de l'écran rond, découpée en lignes (4 au maximum).
void drawText(const char *s, uint16_t color, bool boxed) {
  font();
  std::vector<std::string> lines; std::string line;
  const char *p = s;
  while (*p) {
    const char *e = p; while (*e && *e != ' ') e++;
    std::string mot(p, e - p), test = line.empty() ? mot : line + " " + mot;
    if (!line.empty() && width(test.c_str()) > 300) { lines.push_back(line); line = mot; } else line = test;
    p = e; while (*p == ' ') p++;
  }
  if (!line.empty()) lines.push_back(line);
  int n = min((int)lines.size(), 4), y = 370 - (n - 1) * 13;       // en bas : le visage reste visible
  if (boxed) canvas->fillRoundRect(70, y - 30, 326, n * 27 + 18, 18, RGB565(24, 24, 32));
  for (int i = 0; i < n; i++) drawCentered(lines[i].c_str(), y + i * 27, color);
}

// ---------- fêtes, mots en attente, labyrinthe ----------
void drawSeason(int season, uint32_t now) {
  if (season == SEASON_XMAS) {
    static const uint16_t BULB[] = {RGB565(230, 60, 60), RGB565(60, 200, 90), RGB565(250, 200, 40), RGB565(70, 130, 230)};
    for (int i = 0; i <= 16; i++) {                       // guirlande en haut de l'écran
      float a = 3.55f + i * (2.32f / 16);
      canvas->fillCircle(233 + lroundf(cosf(a) * 222), 233 + lroundf(sinf(a) * 222), 6, BULB[(i + now / 600) % 4]);
    }
    for (int i = 0; i < 14; i++) canvas->fillCircle(40 + (i * 149) % 390 + lroundf(sinf(now / 600.0f + i) * 8), 40 + (now / 30 + i * 97) % 390, 2 + i % 2, RGB565(200, 210, 230));
  } else if (season == SEASON_HALLOWEEN) {
    for (int i = 0; i < 3; i++) {                         // trois chauves-souris
      int x = 90 + i * 140 + lroundf(sinf(now / 900.0f + i * 2) * 30), y = 70 + lroundf(cosf(now / 700.0f + i) * 14), flap = lroundf(sinf(now / 90.0f) * 8);
      uint16_t c = RGB565(150, 90, 200);
      canvas->fillCircle(x, y, 6, c);
      canvas->fillTriangle(x - 4, y, x - 24, y - flap, x - 12, y + 6, c);
      canvas->fillTriangle(x + 4, y, x + 24, y - flap, x + 12, y + 6, c);
    }
  }
}
void drawConfetti(uint32_t now) {
  static const uint16_t C[] = {RGB565(230, 60, 60), RGB565(60, 200, 90), RGB565(250, 200, 40), RGB565(70, 130, 230), RGB565(220, 90, 200)};
  for (int i = 0; i < 40; i++) canvas->fillRect(30 + (i * 83) % 400 + lroundf(sinf(now / 300.0f + i) * 10), 20 + (now / (6 + i % 5) + i * 53) % 420, 7, 10, C[i % 5]);
}
void drawEnvelope(int x, int y, uint16_t color) {
  canvas->drawRoundRect(x - 20, y - 13, 40, 26, 3, color);
  canvas->drawLine(x - 19, y - 11, x, y + 3, color);
  canvas->drawLine(x + 19, y - 11, x, y + 3, color);
}
void drawStar(int x, int y, int r) {
  uint16_t c = RGB565(250, 200, 40);
  int px[10], py[10];
  for (int i = 0; i < 10; i++) { float a = -1.5708f + i * 0.628319f, k = i % 2 ? r * 0.45f : r; px[i] = x + lroundf(cosf(a) * k); py[i] = y + lroundf(sinf(a) * k); }
  for (int i = 0; i < 10; i++) canvas->fillTriangle(x, y, px[i], py[i], px[(i + 1) % 10], py[(i + 1) % 10], c);
}
