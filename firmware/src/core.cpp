#include "core.h"
#include <math.h>
#include <stdlib.h>

const char *const EVENT_NAMES[EV_COUNT] = {
#define X(n) #n,
  EV_LIST(X)
#undef X
};
int eventByName(const std::string &n) {
  for (int i = 0; i < EV_COUNT; i++) if (n == EVENT_NAMES[i]) return i;
  return -1;
}
const Expr *Companion::expr(const std::string &n) const {
  for (const Expr &e : exprs) if (e.name == n) return &e;
  return nullptr;
}

static std::vector<std::string> split(const std::string &s, char sep) {
  std::vector<std::string> out; size_t a = 0;
  for (;;) { size_t b = s.find(sep, a); out.push_back(s.substr(a, b == std::string::npos ? b : b - a)); if (b == std::string::npos) return out; a = b + 1; }
}
static int num(const std::string &s) { return atoi(s.c_str()); }

bool companionParse(const std::string &text, Companion &c) {
  c = Companion();
  bool version = false;
  for (std::string l : split(text, '\n')) {
    if (!l.empty() && l.back() == '\r') l.pop_back();
    if (l.empty()) continue;
    std::vector<std::string> f = split(l, '\t');
    const std::string &k = f[0]; size_t n = f.size();
    if (k == "V" && n >= 2) version = f[1] == "1";
    else if (k == "I" && n >= 3) { c.id = f[1]; c.name = f[2]; }
    else if (k == "C" && n >= 3) { c.accent = (uint16_t)num(f[1]); c.bg = (uint16_t)num(f[2]); }
    else if (k == "T" && n >= 2) c.talk = f[1];
    else if (k == "W" && n >= 2) { c.view = f[1]; if (n >= 3 && atof(f[2].c_str()) > 0) c.scale = (float)atof(f[2].c_str()); }
    else if (k == "G" && n >= 4) for (int i = 0; i < 3; i++) c.start[i] = num(f[1 + i]);
    else if (k == "D" && n >= 2) c.dayCap = num(f[1]);
    else if (k == "X" && n >= 5) { Expr e; e.name = f[1]; e.ms = num(f[2]); e.effect = f[3]; if (!f[4].empty()) e.frames = split(f[4], ','); if (n >= 6) e.loop = f[5] == "1"; c.exprs.push_back(e); }
    else if (k == "E" && n >= 5) { int ev = eventByName(f[1]); if (ev >= 0) for (int i = 0; i < 3; i++) c.react[ev].d[i] = num(f[2 + i]); }
    else if (k == "R" && n >= 4) { int ev = eventByName(f[1]); if (ev >= 0) { c.react[ev].expression = f[2]; c.react[ev].sound = f[3]; if (n >= 5) c.react[ev].move = f[4]; } }
    else if (k == "P" && n >= 4) { int ev = eventByName(f[1]); if (ev >= 0) c.react[ev].lines.push_back({num(f[2]), "", f[3]}); }
    else if (k == "B" && n >= 4) c.chatter.push_back({num(f[2]), f[1], f[3]});
  }
  return version;
}

void moodApply(Mood &m, const Companion &c, int ev, int day) {
  if (ev < 0 || ev >= EV_COUNT) return;
  if (day != m.day) { m.day = day; m.dayGain = 0; }
  for (int i = 0; i < 3; i++) {
    int d = c.react[ev].d[i];
    if (i == 0 && d > 0) {                       // la confiance ne monte que d'un nombre limité de points par jour
      if (d > c.dayCap - m.dayGain) d = c.dayCap - m.dayGain;
      if (d < 0) d = 0;
      m.dayGain += d;
    }
    m.g[i] += d; if (m.g[i] < 0) m.g[i] = 0; if (m.g[i] > 100) m.g[i] = 100;
  }
}

// Choisit parmi les répliques permises par la confiance, sans répéter la précédente.
static const char *pick(const std::vector<Line> &v, const std::vector<int> &ok, int &last, uint32_t rnd) {
  if (ok.empty()) return nullptr;
  size_t i = rnd % ok.size();
  if (ok.size() > 1 && ok[i] == last) i = (i + 1) % ok.size();
  last = ok[i];
  return v[last].text.c_str();
}
const char *pickLine(Companion &c, int ev, int trust, uint32_t rnd) {
  if (ev < 0 || ev >= EV_COUNT) return nullptr;
  Reaction &r = c.react[ev]; std::vector<int> ok;
  for (size_t i = 0; i < r.lines.size(); i++) if (r.lines[i].level <= trust) ok.push_back((int)i);
  return pick(r.lines, ok, r.last, rnd);
}
const char *pickChatter(Companion &c, int hour, int trust, uint32_t rnd) {
  const char *now = hour < 0 ? "" : hour < 6 ? "nuit" : hour < 12 ? "matin" : hour < 18 ? "apresmidi" : hour < 22 ? "soir" : "nuit";
  std::vector<int> ok;
  for (size_t i = 0; i < c.chatter.size(); i++) { const Line &l = c.chatter[i]; if (l.level <= trust && (l.when == "any" || l.when == now)) ok.push_back((int)i); }
  return pick(c.chatter, ok, c.lastChatter, rnd);
}
uint32_t chatterDelayMs(const std::string &talk) { return talk == "bavard" ? 90000u : talk == "discret" ? 900000u : 300000u; }
uint32_t ignoreDelayMs(const std::string &talk) { return talk == "bavard" ? 600000u : talk == "discret" ? 3600000u : 1500000u; }

static float dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static float angleDeg(const float *a, const float *b) {
  float d = sqrtf(dot(a, a) * dot(b, b)); if (d < 1e-6f) return 0;
  float c = dot(a, b) / d; if (c > 1) c = 1; if (c < -1) c = -1;
  return acosf(c) * 57.29578f;
}

int Motion::feed(float x, float y, float z, uint32_t now) {
  const float a[3] = {x, y, z};
  float mag = sqrtf(dot(a, a));
  if (!init) { for (int i = 0; i < 3; i++) g[i] = rest[i] = a[i]; init = true; return -1; }
  for (int i = 0; i < 3; i++) g[i] += 0.15f * (a[i] - g[i]);
  // secousse : plusieurs à-coups rapprochés
  if (fabsf(mag - 1.0f) > 0.7f) {
    if (now - lastJolt > 800) jolts = 0;
    if (now - lastJolt > 80) { jolts++; lastJolt = now; }
    if (jolts >= 3 && now >= quietUntil) { jolts = 0; quietUntil = now + 4000; downSince = standSince = tiltSince = 0; return EV_secoue; }
    return -1;
  }
  if (now - lastJolt < 800) return -1;
  float fromUp = angleDeg(g, up);
  if (fromUp > 150) { if (!downSince) downSince = now; if (!downDone && now - downSince > 1500) { downDone = true; for (int i = 0; i < 3; i++) rest[i] = g[i]; return EV_face_contre_table; } }
  else { downSince = 0; if (fromUp < 120) downDone = false; }
  if (fromUp > 37 && fromUp < 53 && fabsf(mag - 1.0f) < 0.08f) {
    if (!standSince) standSince = now;
    if (!standDone && now - standSince > 4000) { standDone = true; for (int i = 0; i < 3; i++) rest[i] = g[i]; return EV_pose_45; }
  } else { standSince = 0; if (fromUp < 25 || fromUp > 65) standDone = false; }
  // inclinaison : on s'écarte nettement de la position de repos
  if (angleDeg(g, rest) > 40 && now >= quietUntil) {
    if (!tiltSince) tiltSince = now;
    if (now - tiltSince > 600) {
      tiltSince = 0; quietUntil = now + 6000; for (int i = 0; i < 3; i++) rest[i] = g[i];
      if (fromUp <= 150 && !(fromUp > 37 && fromUp < 53)) return EV_incline;
    }
  } else tiltSince = 0;
  return -1;
}

float nmeaSpeedKmh(const std::string &line) {
  if (line.size() < 10 || line[0] != '$' || line.compare(3, 3, "RMC")) return -1;
  size_t star = line.find('*'); if (star == std::string::npos || star + 2 >= line.size()) return -1;
  uint8_t sum = 0; for (size_t i = 1; i < star; i++) sum ^= (uint8_t)line[i];
  if (sum != (uint8_t)strtol(line.substr(star + 1, 2).c_str(), nullptr, 16)) return -1;
  std::vector<std::string> f = split(line.substr(0, star), ',');
  if (f.size() < 8 || f[2] != "A" || f[7].empty()) return -1;
  return (float)atof(f[7].c_str()) * 1.852f;
}

static uint32_t mix(uint32_t k) { uint32_t h = k * 2654435761u; h ^= h >> 15; h *= 2246822519u; return h ^ (h >> 13); }

Life lifeAt(uint32_t now) {
  float t = now / 1000.0f, breath = sinf(t * 1.8f);
  Life l;
  l.sy = 1 + 0.028f * breath; l.sx = 1 - 0.012f * breath;
  l.dx = (int)lroundf(6 * sinf(t * 0.43f) + 2 * sinf(t * 1.7f));
  l.dy = (int)lroundf(-2 * breath + 2 * sinf(t * 0.9f));
  uint32_t h = mix(now / 4000), p = now % 4000, o = 400 + h % 3200;
  l.blink = (p >= o && p < o + 140) || (h % 5 == 0 && p >= o + 260 && p < o + 400);
  uint32_t r = mix(now / 7000 + 1000), q = now % 7000, from = 1500 + r % 3500;
  l.glance = (q >= from && q < from + 900 + (r >> 8) % 600) ? ((r >> 20) & 1 ? 1 : -1) : 0;
  int j = (int)(now % 17000) - (int)(3000 + mix(now / 17000 + 2000) % 10000);
  if (j >= 0 && j < 420) { float k = sinf(3.14159265f * j / 420); l.dy -= (int)lroundf(16 * k); l.sy += 0.04f * k; l.sx -= 0.02f * k; }
  return l;
}

static float wanderPos(uint32_t k) { return (float)(int)(mix(k + 5000) % 201) - 100; }

Wander wanderAt(const std::string &view, uint32_t now) {
  Wander w = {0, false, false, ""};
  if (view == "visage") return w;
  uint32_t k = now / 9000, p = now % 9000, r = mix(k + 6000) % 8;
  if (view == "portrait") {                 // le buste se balance ; de temps en temps un geste
    float t = now / 1000.0f;
    w.x = 16 * sinf(t * 0.31f) + 6 * sinf(t * 0.83f);
    if (p > 5000 && p < 7200) w.act = r == 5 ? "salut" : r == 7 ? "toque" : r == 4 ? "approche" : "";
    return w;
  }
  float from = wanderPos(k - 1), to = wanderPos(k), d = to - from, dur = fabsf(d) * 1000 / 55;
  if (p < dur) { w.x = from + d * p / dur; w.walking = true; w.left = d < 0; return w; }
  w.x = to;
  w.act = r == 4 ? "assis" : r == 5 ? "salut" : r == 6 ? "saute" : r == 7 ? "toque" : "";
  if ((w.act == "saute" || w.act == "salut") && p > dur + 1800) w.act = "";
  return w;
}

static float ramp(float u, float over) { float k = u / over; if (k > 1) k = 1; return k * k * (3 - 2 * k); }

Move moveAt(const std::string &move, uint32_t ms) {
  Move m = {0, 0, 1, false, false, ""};
  float u = ms / 1000.0f;
  if (move == "saute") { float a = 1 - u / 2; if (a > 0) { m.y = -fabsf(sinf(u * 6.2832f)) * 55 * a; m.pose = "saute"; } }
  else if (move == "approche") m.zoom = 1 + 0.3f * ramp(u, 0.5f);
  else if (move == "recule") m.zoom = 1 - 0.3f * ramp(u, 0.5f);
  else if (move == "secoue") { float a = 1 - u / 1.5f; if (a > 0) m.x = sinf(u * 40) * 18 * a; }
  else if (move == "tombe") { if (u < 0.6f) m.y = -(1 - (u / 0.6f) * (u / 0.6f)) * 300; else if (u < 1.0f) m.y = -sinf((u - 0.6f) * 7.854f) * 24; m.pose = "tombe"; }
  else if (move == "cache") m.y = u < 1.8f ? 330 * ramp(u, 0.4f) : 330 - 190 * ramp(u - 1.8f, 0.5f);
  else if (move == "toque") { float s = sinf(u * 11); m.zoom = 1.18f + 0.1f * (s > 0 ? s : 0); m.pose = "toque"; }
  else if (move == "salut") { m.x = sinf(u * 8) * 5; m.pose = "salut"; }
  else if (move == "marche") { m.x = sinf(u * 1.5f) * 100; m.left = cosf(u * 1.5f) < 0; m.walking = true; }
  else if (move == "assis" || move == "couche") m.pose = move;
  else if (move == "tourne") { m.x = cosf(u * 5) * 45; m.y = sinf(u * 5) * 22; }
  return m;
}

bool cpkNameOk(const std::string &n) {
  if (n == "/c.txt") return true;
  if (n.size() < 8 || n.size() > 42 || n.compare(0, 3, "/s/") != 0 || n.compare(n.size() - 4, 4, ".spr") != 0) return false;
  for (size_t i = 3; i < n.size() - 4; i++) if (!((n[i] >= 'a' && n[i] <= 'z') || (n[i] >= '0' && n[i] <= '9') || n[i] == '_')) return false;
  return true;
}

bool CpkReader::feed(const uint8_t *d, size_t n, CpkSink &out) {
  size_t i = 0;
  while (i < n && step < 5) {
    if (step == 4) {
      size_t k = n - i < left ? n - i : left;
      if (!out.write(d + i, k)) { step = 6; break; }
      i += k; left -= k;
      if (!left) { if (!out.close()) { step = 6; break; } files++; step = 1; }
      continue;
    }
    uint8_t c = d[i++];
    if (step == 1) { if (!c) { step = 5; break; } if (c > 42) { step = 6; break; } left = c; buf.clear(); step = 2; continue; }
    buf += (char)c;
    if (step == 0 && buf.size() == 4) { step = buf == "CPK1" ? 1 : 6; buf.clear(); }
    else if (step == 2 && buf.size() == left) { name = buf; buf.clear(); step = cpkNameOk(name) ? 3 : 6; }
    else if (step == 3 && buf.size() == 4) {
      left = (uint8_t)buf[0] | (uint8_t)buf[1] << 8 | (uint8_t)buf[2] << 16 | (uint32_t)(uint8_t)buf[3] << 24;
      buf.clear();
      step = left && left < 2000000 && out.open(name, left) ? 4 : 6;
    }
  }
  if (step == 5 && i < n) { /* octets en trop : ignorés */ }
  return step != 6;
}
