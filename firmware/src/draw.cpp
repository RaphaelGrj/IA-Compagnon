// Affichage : images du compagnon (chargées à la demande en PSRAM), visage de secours dessiné, texte.
#include <LittleFS.h>
#include <U8g2lib.h>
#include <math.h>
#include "app.h"

struct Sprite { std::string name; uint16_t cw, ch, x, y, w, h; uint8_t *data; uint32_t used; size_t size; };
static std::vector<Sprite> cache;
static size_t cached = 0;
static const size_t CACHE_MAX = 6 * 1024 * 1024;

static const Sprite *sprite(const std::string &name) {
  for (Sprite &s : cache) if (s.name == name) { s.used = millis(); return &s; }
  File f = LittleFS.open(("/s/" + name + ".spr").c_str(), "r");
  if (!f) return nullptr;
  uint16_t hdr[6];                                             // cadre (l, h), position (x, y), taille (l, h)
  if (f.read((uint8_t *)hdr, 12) != 12 || !hdr[4] || !hdr[5] || hdr[0] > W || hdr[1] > H || hdr[4] > hdr[0] || hdr[5] > hdr[1]) return nullptr;
  size_t n = (size_t)hdr[4] * hdr[5], size = 512 + n + (n + 1) / 2;
  while (!cache.empty() && cached + size > CACHE_MAX) {       // on libère la moins récemment utilisée
    size_t old = 0; for (size_t i = 1; i < cache.size(); i++) if (cache[i].used < cache[old].used) old = i;
    cached -= cache[old].size; free(cache[old].data); cache.erase(cache.begin() + old);
  }
  uint8_t *d = (uint8_t *)ps_malloc(size);
  if (!d || f.read(d, size) != size) { free(d); return nullptr; }
  cached += size;
  cache.push_back({name, hdr[0], hdr[1], hdr[2], hdr[3], hdr[4], hdr[5], d, millis(), size});
  return &cache.back();
}

// Charge les images à l'avance (les plus fréquentes d'abord) pour que les animations ne saccadent pas.
void preloadSprites(const Companion &c) {
  auto load = [&](const Expr *e) { if (e) for (const std::string &f : e->frames) if (cached < CACHE_MAX - 300000) sprite(f); };
  for (const char *n : {"neutre", "clignement", "marche", "parle"}) load(c.expr(n));
  for (const Expr &e : c.exprs) load(&e);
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

// Visage de secours quand l'image manque : mêmes formes que l'aperçu du Studio.
static void eyes(const std::string &e, int cx, int cy, uint16_t col, uint16_t bg) {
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

static bool usable(const Expr *x) { return x && !x->frames.empty(); }
// since : temps passé dans cette animation ; une animation sans boucle reste sur sa dernière image.
static const Sprite *frameOf(const Expr *x, uint32_t since) {
  if (!usable(x)) return nullptr;
  size_t i = since / (uint32_t)max(40, x->ms), n = x->frames.size();
  return sprite(x->frames[x->loop ? i % n : (i < n ? i : n - 1)]);
}

void drawFace(const Companion &c, const std::string &expression, uint32_t now, const std::string &move, uint32_t since, bool reacting) {
  static float curX = 0; static uint32_t last = 0;
  bool face = c.view == "visage", body = c.view == "corps";
  Life life = lifeAt(now);
  Wander w = wanderAt(c.view, now);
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
  if (walking) dy -= (int)fabsf(sinf(t * 9) * 7);
  float sx = life.sx, sy = life.sy;
  const Expr *rest = c.expr("neutre");
  if (rest && rest->frames.size() >= 3) sx = sy = 1;       // la respiration est déjà dessinée
  int look = name == "regard_gauche" ? -1 : name == "regard_droite" ? 1 : 0;
  const std::string pose = !m.pose.empty() ? m.pose : w.act;

  const Sprite *s = frameOf(x, now - from);
  if (!s) {                                 // image pas fournie : on anime l'image « au repos » plutôt que de changer de visage
    s = frameOf(rest, now);
    if (s) {
      if (name == "clignement") sy *= 0.93f;
      if (name == "parle") sy *= 1.04f;
      dx += look * 18;
    }
  }
  if (s && body && name != pose) {      // pose sans image : on la suggère en tassant l'image
    if (pose == "assis") sy *= 0.82f;
    if (pose == "couche") { sy *= 0.6f; sx *= 1.15f; }
  }
  if (s) {
    float k = c.scale;
    int h0 = (int)lroundf(s->ch * k), dw = (int)lroundf(s->cw * k * sx * m.zoom), dh = (int)lroundf(h0 * sy * m.zoom);
    int foot = face ? 196 + h0 / 2 : body ? 415 : H + 8;       // le bas du cadre reste posé
    int cy = face ? 196 - (dh - h0) / 2 : foot - dh / 2;
    blit(*s, W / 2 + dx - dw / 2, cy + dy - dh / 2, dw, dh, walking && left);
  } else eyes(x ? x->name : "neutre", W / 2 + dx + look * 30, 190 + dy, c.accent, c.bg);
}

static void font() { canvas->setFont(u8g2_font_helvB18_tf); canvas->setUTF8Print(true); }
static int width(const char *s) { int16_t x, y; uint16_t w, h; canvas->getTextBounds(s, 0, 0, &x, &y, &w, &h); return w; }
void drawCentered(const char *s, int y, uint16_t color) { font(); canvas->setTextColor(color); canvas->setCursor((W - width(s)) / 2, y); canvas->print(s); }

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
