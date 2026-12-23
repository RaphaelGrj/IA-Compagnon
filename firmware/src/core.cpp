#include <cstdlib>
#include <cstdio>
#include <cmath>
#include "core.h"
#include <string.h>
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

const HomeReaction *Companion::homeReaction(const std::string &id) const {
  for (const HomeReaction &r : homeReactions) if (r.id == id) return &r;
  return nullptr;
}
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
    else if (k == "W" && n >= 2) { c.view = f[1]; if (n >= 3 && atof(f[2].c_str()) > 0) c.scale = (float)atof(f[2].c_str()); if (n >= 4) c.fade = atoi(f[3].c_str()) != 0; }
    else if (k == "G" && n >= 4) for (int i = 0; i < 3; i++) c.start[i] = num(f[1 + i]);
    else if (k == "D" && n >= 2) c.dayCap = num(f[1]);
    else if (k == "X" && n >= 5) { Expr e; e.name = f[1]; e.ms = num(f[2]); e.effect = f[3]; if (!f[4].empty()) e.frames = split(f[4], ','); if (n >= 6) e.loop = f[5] == "1"; c.exprs.push_back(e); }
    else if (k == "E" && n >= 5) { int ev = eventByName(f[1]); if (ev >= 0) for (int i = 0; i < 3; i++) c.react[ev].d[i] = num(f[2 + i]); }
    else if (k == "R" && n >= 4) { int ev = eventByName(f[1]); if (ev >= 0) { c.react[ev].expression = f[2]; c.react[ev].sound = f[3]; if (n >= 5) c.react[ev].move = f[4]; } }
    else if (k == "P" && n >= 4) { int ev = eventByName(f[1]); if (ev >= 0) c.react[ev].lines.push_back({num(f[2]), "", f[3]}); }
    else if (k == "A" && n >= 2) { c.chat = num(f[1]) != 0; c.persona = n >= 3 ? f[2] : ""; }
    else if (k == "H" && n >= 2) { c.home = num(f[1]) != 0; c.homeUrl = n >= 3 ? f[2] : ""; }
    else if (k == "HR" && n >= 5) c.homeReactions.push_back({f[1], f[2], f[3], f[4], n >= 6 ? f[5] : ""});
    else if (k == "HA" && n >= 3) c.homeActions.push_back({f[1], f[2], n >= 4 ? f[3] : f[2]});
    else if (k == "HE" && n >= 3) c.entities.push_back({f[1], f[2]});
    else if (k == "HP" && n >= 3) c.progress = {f[1], f[2]};
    else if (k == "B" && n >= 4) c.chatter.push_back({num(f[2]), f[1], f[3]});
    else if (k == "Q" && n >= 14) c.care.push_back({f[1], f[2], f[12], f[9], f[10], f[13], num(f[3]), num(f[4]), num(f[5]), num(f[6]), num(f[7]), num(f[8]), f[11]});
    else if (k == "QH" && n >= 2) c.high.push_back(f[1]);
    else if (k == "M" && n >= 3) c.menu.push_back({f[1], f[2]});
    else if (k == "QI" && n >= 2) c.drunk.push_back(f[1]);
  }
  if (c.menu.empty()) c.menu = {{"parler", "Parler"}, {"jeu", "Activités"}, {"manger", "Manger"}, {"boire", "Boire"}, {"fumer", "Fumer"}, {"jauges", "Jauges"}, {"dormir", "Dormir"}, {"maison", "Maison"}, {"reglages", "Réglages"}};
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

static int pct(int v) { return v < 0 ? 0 : v > 100 ? 100 : v; }
void needsTick(Needs &n, Mood &m, uint32_t seconds) {
  for (uint32_t i = 0; i < seconds; i++) {
    uint32_t s = ++n.seconds;
    if (s % 240 == 0) n.faim = pct(n.faim + 1);               // affamé en 5 à 6 heures
    if (s % 180 == 0) n.soif = pct(n.soif + 1);
    if (s % 600 == 0) n.bonheur = pct(n.bonheur - 1);
    if (s % 300 == 0 && (n.faim >= 80 || n.soif >= 80)) { m.g[1] = pct(m.g[1] - 2); n.bonheur = pct(n.bonheur - 2); }
    if (s % 20 == 0) n.alcool = pct(n.alcool - 1);             // une bière passe en 8 minutes environ
    if (s % 15 == 0) n.herbe = pct(n.herbe - 1);              // un joint passe en 8 minutes environ
    if (n.boostLeft > 0 && --n.boostLeft == 0) n.boost = BOOST_NONE;
  }
  if (n.alcool < 30) n.drunk = false;
  if (n.herbe < 10) n.high = false;
}
bool needsGive(Needs &n, Mood &m, const Care &c) {
  if (c.cat == "manger" && n.faim < 8 && !n.high) return false;   // en planant, il a toujours faim
  if (c.cat == "boire" && c.alcool <= 0 && n.soif < 8) return false;
  n.faim = pct(n.faim + c.faim); n.soif = pct(n.soif + c.soif); n.bonheur = pct(n.bonheur + c.bonheur); n.alcool = pct(n.alcool + c.alcool);
  m.g[1] = pct(m.g[1] + c.humeur);
  n.herbe = pct(n.herbe + c.herbe);
  if (n.alcool >= 60) n.drunk = true;                        // trois bières rapprochées
  if (n.herbe >= 30) n.high = true;                          // un seul joint suffit
  static const char *const B[] = {"", "rire", "dodo", "energie", "calin", "etourdi"};
  for (int i = 1; i < 6; i++) if (c.boost == B[i]) { n.boost = i; n.boostLeft = 90; }
  return true;
}
const char *drunkExpr(uint32_t now) {
  static const char *const E[] = {"ivre", "spirales", "ivre", "mi_clos"};
  return E[now / 4000 % 4];
}

const char *highExpr(uint32_t now) {
  static const char *const E[] = {"plane", "rire", "plane", "mi_clos", "rire"};
  return E[now / 3500 % 5];
}
const char *restExpr(const Needs &n, uint32_t now) {
  if (n.high && n.herbe >= n.alcool) return highExpr(now);
  if (n.drunk) return drunkExpr(now);
  if (n.high) return highExpr(now);
  static const char *const B[] = {nullptr, "rire", "mi_clos", "content", "fermes_souriants", "spirales"};
  return n.boost > 0 && n.boost < 6 ? B[n.boost] : nullptr;
}
int gameByName(const std::string &n) { return n == "attrape" ? GAME_CATCH : n == "devine" ? GAME_GUESS : n == "danse" ? GAME_DANCE : GAME_NONE; }
static void catchSpot(Game &g, uint32_t now, uint32_t rnd) {
  static const int S[][2] = {{-110, -40}, {110, -40}, {-70, 90}, {70, 90}, {0, -110}, {0, 30}};
  int i = rnd % 6;
  if (S[i][0] == g.x && S[i][1] == g.y) i = (i + 1) % 6;
  g.x = S[i][0]; g.y = S[i][1]; g.until = now + 2500;
}
static void gameEnd(Game &g) {
  g.over = true; g.x = g.y = g.look = 0;
  g.text = g.kind == GAME_DANCE ? "Quelle danse !" : "Fini : " + std::to_string(g.score) + " sur 5 !";
}
void gameStart(Game &g, int kind, uint32_t now, uint32_t rnd) {
  g = Game(); g.kind = kind;
  if (kind == GAME_CATCH) { g.text = "Attrape-moi !"; catchSpot(g, now, rnd); }
  if (kind == GAME_GUESS) { g.text = "Gauche ou droite ?"; g.until = now + 10000; }
  if (kind == GAME_DANCE) { g.text = "Tape pour me faire danser"; g.until = now + 20000; }
}
void gameTap(Game &g, int px, int py, uint32_t now, uint32_t rnd) {
  if (g.over) return;
  if (g.kind == GAME_CATCH) {
    int dx = px - 233 - g.x, dy = py - 233 - g.y;
    if (dx * dx + dy * dy > 80 * 80) return;
    g.score++; g.text = "Aïe, trouvé !";
    if (++g.round >= 5) gameEnd(g); else catchSpot(g, now, rnd);
  } else if (g.kind == GAME_GUESS && !g.look) {
    int side = px < 233 ? -1 : 1;
    g.look = (rnd >> 3) & 1 ? 1 : -1;
    bool won = side == g.look; g.score += won; g.text = won ? "Gagné !" : "Raté !";
    g.until = now + 1400;
  } else if (g.kind == GAME_DANCE) {
    static const char *const M[] = {"saute", "tourne", "salut", "secoue"};
    g.move = M[rnd % 4]; g.score++; g.text = "";
  }
}
void gameUpdate(Game &g, uint32_t now, uint32_t rnd) {
  if (g.over || g.kind == GAME_NONE || (int32_t)(now - g.until) < 0) return;
  if (g.kind == GAME_CATCH) { g.text = "Raté !"; if (++g.round >= 5) gameEnd(g); else catchSpot(g, now, rnd); }
  else if (g.kind == GAME_GUESS && g.look) {
    g.look = 0; g.text = "Gauche ou droite ?"; g.until = now + 10000;
    if (++g.round >= 5) gameEnd(g);
  } else gameEnd(g);
}
void gameReward(const Game &g, Needs &n, Mood &m) {
  int points = g.kind == GAME_DANCE ? (g.score > 15 ? 15 : g.score) : g.score * 4;
  n.bonheur = pct(n.bonheur + points); m.g[1] = pct(m.g[1] + points / 2);
  n.faim = pct(n.faim + 3); n.soif = pct(n.soif + 5);            // jouer creuse et donne soif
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

void Ears::deaf(uint32_t now) { window = now; heard = blocks = 0; lastSound = now; }

int Ears::feed(float rms, uint32_t now) {
  if (!init) { init = true; floor = rms > 50 ? rms : 50; window = lastSound = now; return -1; }
  float over = floor * 2.5f > 400 ? floor * 2.5f : 400;       // au-dessus : ce n'est plus le bruit de fond
  float loud = floor * 8 > 4000 ? floor * 8 : 4000;
  floor += (rms - floor) * (rms < floor ? 0.2f : 0.002f);
  if (floor < 50) floor = 50;
  if (rms > over) { lastSound = now; calmDone = false; heard++; }
  blocks++;
  if (rms > loud && (!loudAt || now - loudAt > 8000)) { loudAt = now; window = now; heard = blocks = 0; return EV_bruit_fort; }
  if (now - window >= 1500) {                                // « on parle » : du son pendant une bonne part de 1,5 s
    bool voice = heard * 100 >= blocks * 40 && (!voiceAt || now - voiceAt > 30000) && (!loudAt || now - loudAt > 3000);
    window = now; heard = blocks = 0;
    if (voice) { voiceAt = now; return EV_on_parle; }
  }
  if (!calmDone && now - lastSound > 120000) { calmDone = true; return EV_calme; }
  return -1;
}

std::string cleanText(const std::string &s, size_t n) {
  std::string out; size_t count = 0;
  for (size_t i = 0; i < s.size() && count < n;) {
    unsigned char c = s[i];
    size_t len = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
    if (i + len > s.size()) break;
    std::string ch = s.substr(i, len); i += len;
    if (ch == "\u2019" || ch == "\u2018") ch = "'";
    else if (ch == "\u0153") ch = "oe";
    else if (ch == "\u2026") ch = "...";
    else if (len == 1 && (c < 32 || c >= 127)) ch = c == '\n' || c == '\t' ? " " : "";
    else if (len == 2 && c != 0xC2 && c != 0xC3) ch = "";     // au-delà du latin-1
    else if (len > 2) ch = "";
    if (ch.empty()) continue;
    out += ch; count++;
  }
  return out;
}

static std::vector<std::string> rmc(const std::string &line) {       // champs d'une trame RMC valide, ou rien
  if (line.size() < 10 || line[0] != '$' || line.compare(3, 3, "RMC")) return {};
  size_t star = line.find('*'); if (star == std::string::npos || star + 2 >= line.size()) return {};
  uint8_t sum = 0; for (size_t i = 1; i < star; i++) sum ^= (uint8_t)line[i];
  if (sum != (uint8_t)strtol(line.substr(star + 1, 2).c_str(), nullptr, 16)) return {};
  return split(line.substr(0, star), ',');
}
bool nmeaPosition(const std::string &line, float &lat, float &lon) {
  std::vector<std::string> f = rmc(line);
  if (f.size() < 8 || f[2] != "A" || f[3].size() < 4 || f[5].size() < 5) return false;
  auto deg = [](const std::string &v) { double x = atof(v.c_str()); int d = (int)(x / 100); return (float)(d + (x - d * 100) / 60); };
  lat = deg(f[3]) * (f[4] == "S" ? -1 : 1); lon = deg(f[5]) * (f[6] == "W" ? -1 : 1);
  return true;
}
float nmeaSpeedKmh(const std::string &line) {
  std::vector<std::string> f = rmc(line);
  if (f.size() < 8 || f[2] != "A" || f[7].empty()) return -1;
  return (float)atof(f[7].c_str()) * 1.852f;
}

std::vector<Spot> bubbleLayout(int n) {
  static const int ROWS[10][3] = {{0}, {1}, {2}, {1, 2}, {2, 2}, {2, 3}, {3, 3}, {2, 3, 2}, {3, 2, 3}, {3, 3, 3}};
  std::vector<Spot> out;
  if (n < 1) return out;
  if (n > 9) n = 9;
  int rows = 0; while (rows < 3 && ROWS[n][rows]) rows++;
  for (int r = 0; r < rows; r++) {
    int k = ROWS[n][r], gap = n == 8 ? (k == 2 ? 130 : 118) : k == 3 ? 126 : n <= 4 ? 156 : 140;
    for (int i = 0; i < k; i++) out.push_back({233 + (2 * i - (k - 1)) * gap / 2, 222 + (2 * r - (rows - 1)) * (rows == 3 ? 112 : 124) / 2});
  }
  return out;
}
int bubbleHit(const std::vector<Spot> &spots, int x, int y) {
  for (size_t i = 0; i < spots.size(); i++) {
    int dx = x - spots[i].x, dy = y - spots[i].y - 8;            // le nom sous la bulle compte aussi
    if (dx * dx + dy * dy <= 60 * 60) return (int)i;
  }
  return -1;
}
int periodEvent(int hour) { return hour >= 6 && hour < 11 ? EV_bonjour : hour >= 12 && hour < 14 ? EV_midi : hour >= 18 && hour < 22 ? EV_bonsoir : -1; }
bool jsonNumber(const std::string &json, const char *key, float &out, size_t from) {
  size_t p = json.find(std::string("\"") + key + "\"", from);
  if (p == std::string::npos) return false;
  p = json.find(':', p); if (p == std::string::npos) return false;
  const char *a = json.c_str() + p + 1; char *end;
  float v = strtof(a, &end);
  if (end == a) return false;
  out = v; return true;
}
HaState haParse(const std::string &json) {
  HaState s; s.state = jsonString(json, "state"); s.unit = jsonString(json, "unit_of_measurement"); s.known = !s.state.empty(); return s;
}
const char *haService(const std::string &id) {
  std::string d = id.substr(0, id.find('.'));
  if (d == "light" || d == "switch" || d == "input_boolean" || d == "fan") return "homeassistant/toggle";
  if (d == "cover") return "cover/toggle";
  if (d == "media_player") return "media_player/media_play_pause";
  if (d == "scene") return "scene/turn_on";
  if (d == "script") return "script/turn_on";
  if (d == "button") return "button/press";
  if (d == "input_button") return "input_button/press";
  return "";                                             // capteurs, et par prudence serrures et alarmes
}
bool haOn(const HaState &s) { return s.state == "on" || s.state == "open" || s.state == "opening" || s.state == "playing"; }
static bool haNumber(const std::string &t, float &v) {
  char *end; v = strtof(t.c_str(), &end); return !t.empty() && end == t.c_str() + t.size();
}
std::string haShort(const HaState &s) {
  if (!s.known || s.state == "unknown" || s.state == "unavailable") return "?";
  float v;
  if (haNumber(s.state, v)) {
    char b[24];
    if (s.unit == "%" || std::fabs(v) >= 100 || v == (float)(int)v) snprintf(b, sizeof b, "%d", (int)std::lround(v));
    else snprintf(b, sizeof b, "%.1f", v);
    std::string u = s.unit == "°C" ? "°" : s.unit;
    return u.size() <= 2 ? b + u : std::string(b);
  }
  static const char *const WORDS[][2] = {{"on", "oui"}, {"off", "non"}, {"open", "ouvert"}, {"closed", "fermé"}, {"home", "ici"}, {"not_home", "parti"},
    {"playing", "joue"}, {"paused", "pause"}, {"idle", "repos"}, {"printing", "imprime"}, {"finish", "fini"}, {"running", "marche"}};
  for (const auto &w : WORDS) if (s.state == w[0]) return w[1];
  std::string t = s.state.substr(0, 6);
  while (!t.empty() && (t.back() & 0xC0) == 0x80) t.pop_back();
  if (!t.empty() && (t.back() & 0xC0) == 0xC0) t.pop_back();
  return t;
}
int haPercent(const HaState &s) {
  float v;
  if (!s.known || !haNumber(s.state, v) || v < 0 || v > 100.5f) return -1;
  return (int)std::lround(v);
}
bool Progress::feed(int percent) {
  if (percent < 0) return false;                       // injoignable : on garde la dernière valeur
  bool done = last >= 1 && last < 100 && (percent >= 100 || (percent == 0 && last >= 98));
  last = percent;
  return done;
}
Weather weatherParse(const std::string &json) {
  Weather w;
  size_t from = json.find("\"current\":");                      // « current_units » a les mêmes clés, avec du texte
  float t, code;
  if (from == std::string::npos || !jsonNumber(json, "temperature_2m", t, from) || !jsonNumber(json, "weather_code", code, from)) return w;
  int c = (int)code;
  w.known = true; w.temp = t;
  w.sky = c <= 1 ? SKY_SUN : c >= 95 ? SKY_STORM : (c >= 71 && c <= 77) || c == 85 || c == 86 ? SKY_SNOW : c >= 51 ? SKY_RAIN : SKY_CLOUD;
  return w;
}
int weatherEvent(const Weather &w) {
  if (!w.known) return -1;
  if (w.sky == SKY_STORM) return EV_orage;
  if (w.sky == SKY_SNOW) return EV_neige;
  if (w.sky == SKY_RAIN) return EV_pluie;
  if (w.temp >= 28) return EV_chaud;
  if (w.temp <= 3) return EV_froid;
  return w.sky == SKY_SUN ? EV_soleil : -1;
}
const char *weatherName(int sky) {
  static const char *const N[] = {"", "soleil", "nuages", "pluie", "neige", "orage"};
  return sky >= 0 && sky <= SKY_STORM ? N[sky] : "";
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

float fadeAt(uint32_t since, uint32_t ms) {
  if (ms < 80) return 0;                                  // clignement : trop court pour un fondu
  float win = ms * 0.4f < 90 ? ms * 0.4f : 90, p = (float)(since % ms);
  return p > ms - win ? (p - (ms - win)) / win : 0;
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
  if (n == "/h.txt") return true;
  if (n == "/c.txt" || n == "/sync.txt") return true;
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

uint32_t crc32(const uint8_t *d, size_t n, uint32_t crc) {
  crc = ~crc;
  for (size_t i = 0; i < n; i++) { crc ^= d[i]; for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1))); }
  return ~crc;
}
bool keptBy(const std::string &list, const std::string &name) {
  return ("\n" + list + "\n").find("\n" + name + "\n") != std::string::npos;
}
std::string jsonEscape(const std::string &s) {
  std::string out;
  for (unsigned char c : s) {
    if (c == '"' || c == '\\') { out += '\\'; out += (char)c; }
    else if (c < 32) out += ' ';
    else out += (char)c;
  }
  return out;
}
static void utf8(std::string &o, uint32_t u) {
  if (u < 0x80) o += (char)u;
  else if (u < 0x800) { o += (char)(0xC0 | u >> 6); o += (char)(0x80 | (u & 63)); }
  else if (u < 0x10000) { o += (char)(0xE0 | u >> 12); o += (char)(0x80 | ((u >> 6) & 63)); o += (char)(0x80 | (u & 63)); }
  else { o += (char)(0xF0 | u >> 18); o += (char)(0x80 | ((u >> 12) & 63)); o += (char)(0x80 | ((u >> 6) & 63)); o += (char)(0x80 | (u & 63)); }
}
static int hex4(const std::string &s, size_t i) {
  int v = 0;
  for (int k = 0; k < 4; k++) {
    char c = i + k < s.size() ? s[i + k] : 'x';
    int d = c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1;
    if (d < 0) return -1;
    v = v * 16 + d;
  }
  return v;
}
std::string jsonString(const std::string &j, const char *key) {
  std::string want = std::string("\"") + key + "\"";
  for (size_t at = j.find(want); at != std::string::npos; at = j.find(want, at + 1)) {
    size_t i = j.find_first_not_of(" \t\r\n", at + want.size());
    if (i == std::string::npos || j[i] != ':') continue;          // c'était une valeur, pas la clé
    i = j.find_first_not_of(" \t\r\n", i + 1);
    if (i == std::string::npos || j[i] != '"') continue;          // valeur non textuelle
    std::string out;
    for (i++; i < j.size() && j[i] != '"'; i++) {
      if (j[i] != '\\' || i + 1 >= j.size()) { out += j[i]; continue; }
      char e = j[++i];
      if (e == 'n' || e == 't' || e == 'r') out += ' ';
      else if (e == 'u') {
        int u = hex4(j, i + 1);
        if (u < 0) continue;
        i += 4;
        if (u >= 0xD800 && u < 0xDC00 && i + 6 < j.size() && j[i + 1] == '\\' && j[i + 2] == 'u') {
          int v = hex4(j, i + 3);
          if (v >= 0xDC00 && v < 0xE000) { u = 0x10000 + ((u - 0xD800) << 10) + (v - 0xDC00); i += 6; }
        }
        utf8(out, u);
      } else out += e;
    }
    return out;
  }
  return "";
}
// les textes de c.txt sont en UTF-8 : ils vont tels quels dans la demande
std::string aiSystemPrompt(const Companion &c, const Mood &m, const Needs *needs) {
  std::string s = "Tu es " + c.name + ", un petit compagnon qui vit dans un écran rond. Tu restes toujours dans ce personnage. ";
  if (!c.persona.empty()) s += "Ton caractère : " + c.persona + " ";
  if (!c.chatter.empty()) {
    s += "Ta façon de parler, par exemple :";
    for (size_t i = 0; i < c.chatter.size() && i < 4; i++) s += " \"" + c.chatter[i].text + "\"";
    s += ". ";
  }
  auto level = [](int v) { return v < 34 ? "faible" : v < 67 ? "moyenne" : "forte"; };
  s += std::string("En ce moment : confiance ") + level(m.g[0]) + ", bonne humeur " + level(m.g[1]) + ", envie de sortir de l'écran " + level(m.g[2]) + ". ";
  if (needs) {
    if (needs->faim >= 70) s += "Tu as très faim. ";
    if (needs->soif >= 70) s += "Tu as très soif. ";
    if (needs->high) s += "Tu planes : yeux rouges, somnolent, tu ris pour un rien et tu fais beaucoup d'humour absurde, sans rien conseiller sur les drogues. ";
    if (needs->drunk) s += "Tu as bu trop de bière : tu es éméché, très bavard, fatigué et la tête te tourne ; tu perds un peu le fil, sans jamais devenir grossier ni dangereux. ";
  }
  s += "Réponds en français, en une ou deux phrases très courtes, 90 caractères au plus, sans émoji ni mise en forme. "
       "Si on te demande sérieusement si tu es une vraie personne, dis que tu es un programme.";
  return s;
}
std::string aiBody(bool anthropic, const std::string &model, const std::string &system,
                   const std::vector<std::pair<std::string, std::string>> &history, const std::string &said) {
  auto msg = [](const char *role, const std::string &t) { return std::string("{\"role\":\"") + role + "\",\"content\":\"" + jsonEscape(t) + "\"}"; };
  std::string m;
  if (!anthropic) m = msg("system", system) + ",";
  for (const auto &h : history) m += msg("user", h.first) + "," + msg("assistant", h.second) + ",";
  m += msg("user", said);
  std::string b = "{\"model\":\"" + jsonEscape(model) + "\",";
  if (anthropic) b += "\"max_tokens\":200,\"system\":\"" + jsonEscape(system) + "\",";
  return b + "\"messages\":[" + m + "]}";
}
static void le(uint8_t *p, uint32_t v, int n) { for (int i = 0; i < n; i++) p[i] = v >> (8 * i); }
static uint32_t rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
void wavHeader(uint8_t *h, size_t samples, int rate) {
  memcpy(h, "RIFF", 4); le(h + 4, 36 + samples * 2, 4); memcpy(h + 8, "WAVEfmt ", 8); le(h + 16, 16, 4);
  le(h + 20, 1, 2); le(h + 22, 1, 2); le(h + 24, rate, 4); le(h + 28, rate * 2, 4); le(h + 32, 2, 2); le(h + 34, 16, 2);
  memcpy(h + 36, "data", 4); le(h + 40, samples * 2, 4);
}
int wavData(const uint8_t *w, size_t n, size_t &from) {
  if (n < 44 || memcmp(w, "RIFF", 4) || memcmp(w + 8, "WAVE", 4)) return 0;
  int rate = 0;
  for (size_t i = 12; i + 8 <= n;) {
    uint32_t len = rd32(w + i + 4);
    if (!memcmp(w + i, "fmt ", 4) && i + 24 <= n) {
      if (w[i + 8] != 1 || w[i + 10] != 1 || w[i + 22] != 16) return 0;   // PCM mono 16 bits seulement
      rate = rd32(w + i + 12);
    } else if (!memcmp(w + i, "data", 4)) { from = i + 8; return rate >= 8000 && rate <= 48000 ? rate : 0; }
    if (len > n) break;
    i += 8 + len + (len & 1);
  }
  return 0;
}
