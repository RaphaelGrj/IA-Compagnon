// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include "core.h"
#include <stdio.h>
#include <initializer_list>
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
  gEnglish = false;
  bool version = false;
  for (std::string l : split(text, '\n')) {
    if (!l.empty() && l.back() == '\r') l.pop_back();
    if (l.empty()) continue;
    std::vector<std::string> f = split(l, '\t');
    const std::string &k = f[0]; size_t n = f.size();
    if (k == "V" && n >= 2) version = f[1] == "1";
    else if (k == "LG" && n >= 2) gEnglish = f[1] == "en";
    else if (k == "I" && n >= 3) { c.id = f[1]; c.name = f[2]; }
    else if (k == "C" && n >= 3) { c.accent = (uint16_t)num(f[1]); c.bg = (uint16_t)num(f[2]); }
    else if (k == "T" && n >= 2) c.talk = f[1];
    else if (k == "W" && n >= 2) { c.view = f[1]; if (n >= 3 && atof(f[2].c_str()) > 0) c.scale = (float)atof(f[2].c_str()); if (n >= 4) c.fade = atoi(f[3].c_str()) != 0; }
    else if (k == "F" && n >= 10) { c.face.on = num(f[1]) != 0; c.face.pile = f[2] == "pile"; c.face.x = num(f[3]); c.face.y = num(f[4]); c.face.size = num(f[5]); c.face.front = num(f[6]) != 0; c.face.color = (uint16_t)num(f[7]); c.face.opacity = num(f[8]); c.face.away = f[9] == "bas" ? 1 : f[9] == "petit" ? 2 : 0; }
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
    else if (k == "HZ" && n >= 3) c.rooms.push_back({f[1], f[2], (int)c.entities.size(), 0});
    else if (k == "ZE" && n >= 3 && !c.rooms.empty()) { c.entities.push_back({f[1], f[2]}); c.rooms.back().count++; }
    else if (k == "HP" && n >= 3) { c.progress = {f[1], f[2]}; if (n >= 4) c.progressState = f[3]; if (n >= 5) c.progressTime = f[4]; }
    else if (k == "HT" && n >= 3) c.room = {f[1], f[2]};
    else if (k == "HL" && n >= 2) c.todo = f[1];
    else if (k == "HC" && n >= 2) c.calendar = f[1];
    else if (k == "HW" && n >= 6) c.watches.push_back({f[1], f[2].empty() ? '=' : f[2][0], f[3], num(f[4]), f[5]});
    else if (k == "RM" && n >= 6) c.reminders.push_back({num(f[1]), num(f[2]), num(f[3]), f[4], f[5]});
    else if (k == "MT" && n >= 2) c.meet = num(f[1]) != 0;
    else if (k == "BH" && n >= 9) c.behave = {num(f[1]), num(f[2]), num(f[3]), num(f[4]), num(f[5]), num(f[6]), num(f[7]), num(f[8]), n >= 10 ? num(f[9]) : 1, n >= 11 ? num(f[10]) : 1};
    else if (k == "AL" && n >= 3) { c.alarmAt = num(f[1]); c.alarmDays = num(f[2]); }
    else if (k == "JK" && n >= 2) c.jokes.push_back(f[1]);
    else if (k == "RD" && n >= 3) c.riddles.push_back({f[1], f[2]});
    else if (k == "DT" && n >= 4) c.dates.push_back({num(f[1]), num(f[2]), f[3]});
    else if (k == "HN" && n >= 2) c.night = f[1];
    else if (k == "HO" && n >= 2) c.person = f[1];
    else if (k == "L" && n >= 4) { int l = num(f[1]) - 2; if (l >= 0 && l < 4) { c.bond[l].expression = f[2]; c.bond[l].move = f[3]; } }
    else if (k == "LP" && n >= 3) { int l = num(f[1]) - 2; if (l >= 0 && l < 4) c.bond[l].lines.push_back(f[2]); }
    else if (k == "B" && n >= 4) c.chatter.push_back({num(f[2]), f[1], f[3]});
    else if (k == "Q" && n >= 14) c.care.push_back({f[1], f[2], f[12], f[9], f[10], f[13], num(f[3]), num(f[4]), num(f[5]), num(f[6]), num(f[7]), num(f[8]), f[11], n >= 15 ? f[14] : std::string()});
    else if (k == "QH" && n >= 2) c.high.push_back(f[1]);
    else if (k == "M" && n >= 3) c.menu.push_back({f[1], f[2]});
    else if (k == "QI" && n >= 2) c.drunk.push_back(f[1]);
  }
  if (c.menu.empty()) c.menu = {{"parler", TR("Parler", "Talk")}, {"jeu", TR("Activités", "Play")}, {"manger", TR("Manger", "Eat")}, {"boire", TR("Boire", "Drink")}, {"fumer", TR("Fumer", "Smoke")}, {"jauges", TR("Jauges", "Gauges")}, {"dormir", TR("Dormir", "Sleep")}, {"maison", TR("Maison", "Home")}, {"reglages", TR("Réglages", "Settings")}, {"minuteur", TR("Minuteur", "Timer")}};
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
int gameByName(const std::string &n) { return n == "attrape" ? GAME_CATCH : n == "devine" ? GAME_GUESS : n == "danse" ? GAME_DANCE : n == "labyrinthe" ? GAME_MAZE : n == "chifumi" ? GAME_RPS : n == "simon" ? GAME_SIMON : n == "boule" ? GAME_BALL : n == "perroquet" ? GAME_PARROT : n == "chaudfroid" ? GAME_SEEK : GAME_NONE; }
const MazeLevel MAZE[3] = {{233, 350, 233, 115, 1, {{143, 225, 180, 16}}},
                           {233, 385, 233, 92, 2, {{63, 165, 240, 16}, {163, 290, 240, 16}}},
                           {233, 390, 233, 185, 3, {{140, 140, 16, 190}, {310, 140, 16, 190}, {156, 290, 104, 16}}}};
static void catchSpot(Game &g, uint32_t now, uint32_t rnd) {
  static const int S[][2] = {{-110, -40}, {110, -40}, {-70, 90}, {70, 90}, {0, -110}, {0, 30}};
  int i = rnd % 6;
  if (S[i][0] == g.x && S[i][1] == g.y) i = (i + 1) % 6;
  g.x = S[i][0]; g.y = S[i][1]; g.until = now + 2500;
}
static void gameEnd(Game &g) {
  g.over = true; g.x = g.y = g.look = 0;
  g.text = g.kind == GAME_DANCE ? TR("Quelle danse !", "What a dance!") : TR("Fini : ", "Done: ") + std::to_string(g.score) + (g.kind == GAME_MAZE ? TR(" sur 3 !", " out of 3!") : TR(" sur 5 !", " out of 5!"));
}
void gameStart(Game &g, int kind, uint32_t now, uint32_t rnd) {
  g = Game(); g.kind = kind;
  if (kind == GAME_CATCH) { g.text = TR("Attrape-moi !", "Catch me!"); catchSpot(g, now, rnd); }
  if (kind == GAME_GUESS) { g.text = TR("Gauche ou droite ?", "Left or right?"); g.until = now + 10000; }
  if (kind == GAME_RPS) { g.text = TR("Choisis, ou secoue-moi !", "Pick one, or shake me!"); g.until = now + 20000; }
  if (kind == GAME_DIE) { g.text = TR("Secoue-moi : le dé !", "Shake me: the dice!"); g.until = now + 20000; }
  if (kind == GAME_COIN) { g.text = TR("Secoue-moi : pile ou face !", "Shake me: heads or tails!"); g.until = now + 20000; }
  if (kind == GAME_BALL) { g.text = TR("Pose ta question, puis secoue-moi.", "Ask your question, then shake me."); g.until = now + 20000; }
  if (kind == GAME_SIMON) { g.text = TR("Regarde bien...", "Watch closely..."); g.showing = true; g.seq = std::string(1, '0' + rnd % 4); g.until = now + 1200; }
  if (kind == GAME_DANCE) { g.text = TR("Tape pour me faire danser", "Tap to make me dance"); g.until = now + 20000; }
  if (kind == GAME_MAZE) { g.text = TR("Penche-moi jusqu'à l'étoile", "Tilt me to the star"); g.until = now + 60000; g.bx = MAZE[0].sx; g.by = MAZE[0].sy; }
}
const char *rpsName(int i) { return i == 0 ? TR("Pierre", "Rock") : i == 1 ? TR("Feuille", "Paper") : TR("Ciseaux", "Scissors"); }
bool gEnglish = false;
// his : sa main ; mine : la tienne (-1 : jouée en vrai, devant lui)
static void rpsPlay(Game &g, int mine, uint32_t now, uint32_t rnd) {
  int his = (rnd >> 4) % 3;
  g.look = his + 1; g.until = now + 2500;
  g.text = std::string(TR("Moi : ", "Me: ")) + rpsName(his) + " !";
  if (mine < 0) return;
  if (mine == his) g.text += TR(" Égalité.", " A tie.");
  else if ((mine - his + 3) % 3 == 1) { static const char *const L[] = {TR(" Ça ne compte pas !", " Doesn't count!"), TR(" Tu triches !", " You cheat!"), TR(" Revanche !", " Rematch!")}; g.score++; g.text += L[rnd % 3]; }
  else { static const char *const W[] = {TR(" Trop facile !", " Too easy!"), TR(" Je lis en toi.", " I can read you."), TR(" Gagné !", " I win!")}; g.text += W[rnd % 3]; }
}
void gameShake(Game &g, uint32_t now, uint32_t rnd) {
  if (g.over) return;
  if (g.kind == GAME_RPS) { if (!g.look) rpsPlay(g, -1, now, rnd); }
  else if (g.kind == GAME_DIE) { g.over = true; g.text = TR("Le dé : ", "Dice: ") + std::to_string(1 + (rnd >> 3) % 6) + " !"; }
  else if (g.kind == GAME_COIN) { g.over = true; g.text = (rnd >> 3) & 1 ? TR("Face !", "Heads!") : TR("Pile !", "Tails!"); }
  else if (g.kind == GAME_BALL) {
    static const char *const A[] = {TR("Oui !", "Yes!"), TR("Non.", "No."), TR("Sans aucun doute.", "No doubt."), TR("Redemande plus tard.", "Ask again later."), TR("Même pas en rêve.", "Not a chance."), TR("Mes capteurs disent oui.", "My sensors say yes."), TR("Hmm... non.", "Hmm... no."), TR("Fonce !", "Go for it!")};
    g.over = true; g.text = A[(rnd >> 3) % 8];
  }
}
void gameTap(Game &g, int px, int py, uint32_t now, uint32_t rnd) {
  if (g.over) return;
  if (g.kind == GAME_RPS) {
    for (int i = 0; i < 3 && !g.look; i++) { int dx = px - (137 + i * 96), dy = py - 356; if (dx * dx + dy * dy <= 48 * 48) rpsPlay(g, i, now, rnd); }
  } else if (g.kind == GAME_DIE || g.kind == GAME_COIN || g.kind == GAME_BALL) gameShake(g, now, rnd);
  else if (g.kind == GAME_SIMON) {
    if (g.showing) return;
    int pad = (px > 233 ? 1 : 0) + (py > 233 ? 2 : 0);
    g.look = pad + 1; g.beep = pad + 1; g.flash = now + 250; g.until = now + 8000;
    if (g.seq[g.round] - '0' != pad) { g.over = true; g.text = TR("Raté ! Suite de ", "Missed! Streak of ") + std::to_string(g.score) + "."; return; }
    if (++g.round < (int)g.seq.size()) return;
    g.score = g.round;
    if (g.score >= 12) { g.over = true; g.text = TR("12 sur 12 ! Tu es une machine.", "12 out of 12! You're a machine."); return; }
    g.seq += '0' + (rnd >> 5) % 4; g.showing = true; g.round = 0; g.text = TR("Bien !", "Nice!"); g.until = now + 900;
  }
  else if (g.kind == GAME_CATCH) {
    int dx = px - 233 - g.x, dy = py - 233 - g.y;
    if (dx * dx + dy * dy > 80 * 80) return;
    g.score++; g.text = TR("Aïe, trouvé !", "Ouch, found!");
    if (++g.round >= 5) gameEnd(g); else catchSpot(g, now, rnd);
  } else if (g.kind == GAME_GUESS && !g.look) {
    int side = px < 233 ? -1 : 1;
    g.look = (rnd >> 3) & 1 ? 1 : -1;
    bool won = side == g.look; g.score += won; g.text = won ? TR("Gagné !", "You win!") : TR("Raté !", "Missed!");
    g.until = now + 1400;
  } else if (g.kind == GAME_DANCE) {
    static const char *const M[] = {"saute", "tourne", "salut", "secoue"};
    g.move = M[rnd % 4]; g.score++; g.text = "";
  }
}
static bool mazeHit(const MazeLevel &l, float x, float y) {
  const float R = 16;
  if ((x - 233) * (x - 233) + (y - 233) * (y - 233) > 208.0f * 208.0f) return true;
  for (int i = 0; i < l.walls; i++) { const Wall &w = l.wall[i]; if (x > w.x - R && x < w.x + w.w + R && y > w.y - R && y < w.y + w.h + R) return true; }
  return false;
}
void mazeMove(Game &g, float dx, float dy, uint32_t now) {
  if (g.over || g.kind != GAME_MAZE) return;
  const MazeLevel &l = MAZE[g.round];
  dx = dx > 12 ? 12 : dx < -12 ? -12 : dx; dy = dy > 12 ? 12 : dy < -12 ? -12 : dy;   // jamais à travers un mur
  if (!mazeHit(l, g.bx + dx, g.by)) g.bx += dx;
  if (!mazeHit(l, g.bx, g.by + dy)) g.by += dy;
  if ((g.bx - l.gx) * (g.bx - l.gx) + (g.by - l.gy) * (g.by - l.gy) > 30.0f * 30.0f) return;
  g.score++; g.text = TR("Bravo !", "Bravo!");
  if (++g.round >= 3) { g.round = 2; gameEnd(g); return; }
  g.bx = MAZE[g.round].sx; g.by = MAZE[g.round].sy; (void)now;
}
void gameUpdate(Game &g, uint32_t now, uint32_t rnd) {
  if (g.kind == GAME_SIMON && !g.over) {
    if (g.showing) {
      if ((int32_t)(now - g.until) < 0) return;
      if (g.look) { g.look = 0; g.until = now + 220; }                       // noir entre deux zones
      else if (g.round < (int)g.seq.size()) { g.text = TR("Regarde bien...", "Watch closely..."); g.look = g.seq[g.round++] - '0' + 1; g.beep = g.look; g.until = now + 500; }
      else { g.showing = false; g.round = 0; g.text = TR("À toi !", "Your turn!"); g.until = now + 8000; }
      return;
    }
    if (g.look && (int32_t)(now - g.flash) >= 0) g.look = 0;
    if ((int32_t)(now - g.until) >= 0) { g.over = true; g.text = TR("Trop tard ! Suite de ", "Too late! Streak of ") + std::to_string(g.score) + "."; }
    return;
  }
  if (g.over || g.kind == GAME_NONE || (int32_t)(now - g.until) < 0) return;
  if (g.kind == GAME_CATCH) { g.text = TR("Raté !", "Missed!"); if (++g.round >= 5) gameEnd(g); else catchSpot(g, now, rnd); }
  else if (g.kind == GAME_GUESS && g.look) {
    g.look = 0; g.text = TR("Gauche ou droite ?", "Left or right?"); g.until = now + 10000;
    if (++g.round >= 5) gameEnd(g);
  } else if (g.kind == GAME_RPS && g.look) {
    g.look = 0; g.text = TR("Choisis, ou secoue-moi !", "Pick one, or shake me!"); g.until = now + 20000;
    if (++g.round >= 5) gameEnd(g);
  } else if (g.kind == GAME_DIE || g.kind == GAME_COIN || g.kind == GAME_BALL) { g.over = true; g.text = TR("Une autre fois.", "Another time."); }
  else gameEnd(g);
}
void gameReward(const Game &g, Needs &n, Mood &m) {
  if (g.kind == GAME_DIE || g.kind == GAME_COIN || g.kind == GAME_BALL) return;   // un coup de dé ne fatigue personne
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
uint32_t chatterDelayMs(const std::string &talk) { return talk == "bavard" ? 240000u : talk == "discret" ? 1800000u : 600000u; }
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

BustFrame bustFrame(int cw, int x, int y, int w, int h) {
  float k = (466 - BUST_TOP) / (0.74f * (h > 0 ? h : 1));       // tête et épaules : les trois quarts du haut
  if (w > 0 && k > 460.0f / w) k = 460.0f / w;                  // un personnage large reste dans l'écran
  if (cw > 0 && k > 880.0f / cw) k = 880.0f / cw;
  if (k < 1) k = 1;
  return {k, x + w / 2.0f, (float)y};
}
std::vector<Spot> bubbleLayout(int n) {
  static const int ROWS[11][3] = {{0}, {1}, {2}, {1, 2}, {2, 2}, {2, 3}, {3, 3}, {2, 3, 2}, {3, 2, 3}, {3, 3, 3}, {3, 4, 3}};
  std::vector<Spot> out;
  if (n < 1) return out;
  if (n > 10) n = 10;
  int rows = 0; while (rows < 3 && ROWS[n][rows]) rows++;
  for (int r = 0; r < rows; r++) {
    int k = ROWS[n][r], gap = n == 10 ? 112 : n == 8 ? (k == 2 ? 130 : 118) : k == 3 ? 126 : n <= 4 ? 156 : 140;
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
  static const char *const WORDS[][2] = {{"on", "oui"}, {"off", "non"}, {"open", "ouvert"}, {"closed", TR("fermé", "closed")}, {"home", "ici"}, {"not_home", "parti"},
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
int jobState(const HaState &s) {
  if (!s.known) return JOB_UNKNOWN;
  std::string t = s.state;
  for (char &ch : t) if (ch >= 'A' && ch <= 'Z') ch += 32;
  static const struct { const char *word; int job; } WORDS[] = {
    {"printing", JOB_ACTIVE}, {"running", JOB_ACTIVE}, {"prepare", JOB_ACTIVE}, {"slicing", JOB_ACTIVE}, {"resuming", JOB_ACTIVE}, {"on", JOB_ACTIVE},
    {"pause", JOB_PAUSED}, {"paused", JOB_PAUSED}, {"pausing", JOB_PAUSED},
    {"finish", JOB_DONE}, {"finished", JOB_DONE}, {"complete", JOB_DONE}, {"completed", JOB_DONE},
    {"failed", JOB_FAILED}, {"error", JOB_FAILED}, {"cancelled", JOB_FAILED}, {"canceled", JOB_FAILED}, {"cancelling", JOB_FAILED}, {"stopped", JOB_FAILED},
    {"idle", JOB_IDLE}, {"standby", JOB_IDLE}, {"operational", JOB_IDLE}, {"off", JOB_IDLE}, {"ready", JOB_IDLE}};
  for (const auto &w : WORDS) if (t == w.word) return w.job;
  return JOB_UNKNOWN;                                  // mot inconnu : on se fie au pourcentage
}
int jobPercent(int percent, int job) {
  if (job == JOB_ACTIVE || job == JOB_PAUSED) return percent;
  return job == JOB_UNKNOWN && percent > 0 && percent < 100 ? percent : -1;
}
int Progress::feed(int percent, int job) {
  if (job == JOB_UNKNOWN) {                            // sans capteur d'état, seul le pourcentage parle
    if (seen || percent < 0) return JOB_EV_NONE;       // état ou mesure momentanément perdus : on attend
    bool done = last >= 1 && last < 100 && (percent >= 100 || (percent == 0 && last >= 98));
    last = percent;
    return done ? JOB_EV_DONE : JOB_EV_NONE;
  }
  seen = true;
  if (job == JOB_ACTIVE || job == JOB_PAUSED) {
    active = true;
    if (percent >= 0) last = percent;
    return JOB_EV_NONE;
  }
  if (!active) return JOB_EV_NONE;
  active = false;
  return job == JOB_DONE || (job == JOB_IDLE && last >= 98) ? JOB_EV_DONE : JOB_EV_STOPPED;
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
  static const char *const N[] = {"", TR("soleil", "sunny"), TR("nuages", "cloudy"), TR("pluie", "rain"), TR("neige", "snow"), TR("orage", "storm")};
  return sky >= 0 && sky <= SKY_STORM ? N[sky] : "";
}

static uint32_t mix(uint32_t k) { uint32_t h = k * 2654435761u; h ^= h >> 15; h *= 2246822519u; return h ^ (h >> 13); }

// Au repos il est calme : il respire, cligne, jette parfois un coup d'œil. Rien d'autre.
Life lifeAt(uint32_t now) {
  float t = now / 1000.0f, breath = sinf(t * 1.4f);
  Life l;
  l.sy = 1 + 0.022f * breath; l.sx = 1 - 0.01f * breath;
  l.dx = (int)lroundf(2 * sinf(t * 0.21f));
  l.dy = (int)lroundf(-2 * breath);
  uint32_t h = mix(now / 5000), p = now % 5000, o = 500 + h % 4000;
  l.blink = (p >= o && p < o + 140) || (h % 6 == 0 && p >= o + 260 && p < o + 400);
  uint32_t r = mix(now / 18000 + 1000), q = now % 18000, from = 3000 + r % 9000;
  l.glance = (r % 3 && q >= from && q < from + 1500 + (r >> 8) % 1000) ? ((r >> 20) & 1 ? 1 : -1) : 0;
  return l;
}

float fadeAt(uint32_t since, uint32_t ms) {
  if (ms < 80) return 0;                                  // clignement : trop court pour un fondu
  float win = ms * 0.4f < 90 ? ms * 0.4f : 90, p = (float)(since % ms);
  return p > ms - win ? (p - (ms - win)) / win : 0;
}

// Sa vie au fil de la journée, par « moments » de deux minutes et demie : il reste là où il est, parfois assis,
// et change de place une fois sur deux au début d'un moment. rest : 0 en forme, 1 il s'assoit, 2 il se couche.
static float wanderPos(uint32_t k) { return (float)(int)(mix(k / 2 + 5000) % 181) - 90; }

Wander wanderAt(const std::string &view, uint32_t now, int rest) {
  Wander w = {0, false, false, ""};
  if (view == "visage") return w;
  if (view == "portrait") { w.x = 5 * sinf(now / 1000.0f * 0.2f); return w; }   // le buste bouge à peine
  uint32_t k = now / MOMENT_MS, p = now % MOMENT_MS;
  float from = wanderPos(k ? k - 1 : 0), to = wanderPos(k), d = to - from, dur = fabsf(d) * 1000 / 55;
  if (p < dur) { w.x = from + d * p / dur; w.walking = true; w.left = d < 0; return w; }
  w.x = to;
  w.act = rest >= 2 ? "couche" : rest == 1 || mix(k + 6000) % 4 == 0 ? "assis" : "";
  return w;
}
const char *needLine(const Needs &n) {
  return n.faim >= 75 ? TR("J'ai faim... tu me donnes à manger ?", "I'm hungry... will you feed me?")
       : n.soif >= 75 ? TR("J'ai soif. Tu m'offres à boire ?", "I'm thirsty. A drink, please?")
       : n.bonheur <= 30 ? TR("Je m'ennuie. Tu joues avec moi ?", "I'm bored. Play with me?") : nullptr;
}
int restLevel(int hour, const Needs &n) { return hour >= 23 || (hour >= 0 && hour < 6) ? 2 : needLine(n) || hour >= 21 ? 1 : 0; }

struct Scene { int x, seconds, when; const char *expression, *move, *pose, *start, *end; };
static const Scene SCENES[] = {
  {88, 20, 7, "content", "immobile", "", TR("Je fais le tour de mon écran.", "Touring my screen."), TR("Voilà. C'est vite fait.", "Done. That was quick.")},
  {0, 25, 7, "content", "toque", "", TR("Toc toc... elle est épaisse, cette vitre.", "Knock knock... thick glass, this."), TR("Rien à faire, elle tient.", "No luck, it holds.")},
  {90, 25, 7, "cherchent", "immobile", "", TR("Qu'est-ce qu'il y a, après le bord ?", "What's past the edge?"), TR("Du noir. Beaucoup de noir.", "Black. Lots of black.")},
  {-90, 25, 7, "regard_gauche", "immobile", "", TR("Il doit bien y avoir une sortie par là.", "There must be a way out here."), TR("Non. Toujours pas.", "Nope. Still not.")},
  {-50, 75, 7, "concentres", "immobile", "assis", TR("Je lis le mode d'emploi de mon écran.", "Reading my screen's manual."), TR("Fini. Je n'ai rien compris.", "Done. Didn't get a thing.")},
  {40, 60, 6, "cherchent", "immobile", "assis", TR("Je compte les pixels. Un, deux, trois...", "Counting pixels. One, two, three..."), TR("Zut, j'ai perdu le compte.", "Bother, I lost count.")},
  {0, 20, 3, "content", "saute", "", TR("Un peu d'exercice, ça détend.", "A bit of exercise."), TR("Ouf !", "Phew!")},
  {-60, 80, 6, "fermes", "immobile", "couche", TR("Petite pause, je m'allonge.", "Short break, lying down."), TR("J'ai rêvé que je sortais d'ici.", "I dreamt I got out of here.")},
  {30, 70, 7, "fermes_souriants", "immobile", "assis", TR("C'est calme, de ce côté de l'écran.", "It's quiet on this side of the glass."), TR("", "")},
  {0, 20, 6, "content", "tourne", "", TR("J'ai une chanson dans la tête.", "There's a song in my head."), TR("", "")},
  {60, 45, 3, "concentres", "immobile", "", TR("Je range mon coin.", "Tidying my corner."), TR("Voilà. Enfin... c'est vide.", "There. Well... it's empty.")},
  {-70, 40, 7, "regard_droite", "immobile", "", TR("Je te vois, tu sais.", "I can see you, you know."), TR("Fais comme si je n'étais pas là.", "Act like I'm not here.")},
  {0, 20, 1, "mi_clos", "immobile", "", TR("Haaa... bien dormi, et toi ?", "Haaa... slept well, you?"), TR("", "")},
  {0, 60, 4, "concentres", "immobile", "assis", TR("Je repense à la journée.", "Thinking about the day."), TR("", "")},
  {-40, 90, 8, "mi_clos", "immobile", "couche", TR("Il est tard...", "It's late..."), TR("", "")},
  {-40, 150, 8, "endormi", "immobile", "couche", TR("", ""), TR("", "")},
  {0, 60, 8, "fermes_souriants", "immobile", "assis", TR("La nuit, l'écran est tout à moi.", "At night the screen is all mine."), TR("", "")}
};
static const char *const OFFERS[] = {
  TR("On joue ? Tape deux fois si tu veux.", "Fancy a game? Tap twice."),
  TR("J'ai une blague. Tape deux fois pour l'entendre.", "I've got a joke. Tap twice to hear it."),
  TR("Une devinette ? Tape deux fois.", "A riddle? Tap twice."),
  TR("J'ai faim... tape deux fois pour me servir.", "I'm hungry... tap twice to feed me."),
  TR("J'ai soif. Tape deux fois, s'il te plaît.", "I'm thirsty. Tap twice, please."),
  TR("Je m'ennuie. Tape deux fois et on joue.", "I'm bored. Tap twice and we play.")
};
int needKind(const Needs &n) { return n.faim >= 75 ? 4 : n.soif >= 75 ? 5 : n.bonheur <= 30 ? 6 : 0; }

Living lifeStep(Routine &l, uint32_t now, int hour, int rest, int need, int talk, int have, uint32_t rnd) {
  const int count = sizeof SCENES / sizeof *SCENES;
  const int when = hour >= 23 || (hour >= 0 && hour < 6) ? 8 : hour >= 18 ? 4 : hour >= 11 || hour < 0 ? 2 : 1;
  Living v;
  uint32_t total = l.walkMs + l.busyMs + l.pauseMs;
  if (l.scene < 0 || now - l.at >= total) {                 // occupation suivante
    float here = l.scene < 0 ? 0 : l.to;
    int before = l.scene;
    l.count++;
    l.offer = 0;
    int every = talk >= 2 ? 3 : talk == 1 ? 5 : 10;         // une proposition toutes les N occupations
    if (when != 8 && need && l.count % 3 == 0) l.offer = need;
    else if (when != 8 && !need && have && l.count % every == 0) {
      int k = 1 + rnd % 3;
      while (!(have & (1 << (k - 1)))) k = k % 3 + 1;
      l.offer = k;
    }
    int pick = (rnd >> 3) % count;
    for (int i = 0; i < count; i++, pick = (pick + 1) % count)
      if ((SCENES[pick].when & when) && pick != before && pick != l.prev) break;
    l.prev = before; l.scene = pick; l.at = now; l.from = here;
    l.to = l.offer ? 0 : SCENES[pick].x;
    l.walkMs = (uint32_t)(fabsf(l.to - l.from) * 1000 / 45);
    l.busyMs = l.offer ? 20000 : SCENES[pick].seconds * 1000u;
    l.pauseMs = talk >= 2 ? 6000 + (rnd >> 9) % 10000 : talk == 1 ? 10000 + (rnd >> 9) % 25000 : 40000 + (rnd >> 9) % 50000;
    l.arrived = l.ended = false;
  }
  const Scene &s = SCENES[l.scene];
  uint32_t p = now - l.at;
  v.x = l.to;
  if (p < l.walkMs) { v.x = l.from + (l.to - l.from) * p / l.walkMs; v.walking = true; v.left = l.to < l.from; return v; }
  if (p < l.walkMs + l.busyMs) {
    v.expression = l.offer ? "content" : s.expression;
    v.pose = l.offer ? (l.offer >= 4 ? "assis" : "") : s.pose;
    if (!l.arrived) {
      l.arrived = v.arrive = true;
      v.offer = l.offer;
      v.move = l.offer ? (l.offer >= 4 ? "assis" : "approche") : *s.pose ? s.pose : s.move;
      v.line = l.offer ? OFFERS[l.offer - 1] : talk == 0 && rnd % 3 ? "" : s.start;
    }
    return v;
  }
  v.pose = rest >= 2 ? "couche" : rest == 1 ? "assis" : "";
  if (!l.ended) {                                           // il conclut
    l.ended = true;
    const char *end = l.offer && l.offer < 4 ? TR("Bon... je m'occupe tout seul.", "Alright... I'll keep myself busy.") : l.offer ? "" : s.end;
    if (*end && (talk >= 2 || (talk == 1 && rnd % 2))) { v.arrive = true; v.line = end; v.move = *v.pose ? v.pose : "immobile"; v.expression = "content"; }
  }
  return v;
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
  else if (move == "tourne") { m.x = cosf(u * 5) * 45; m.y = sinf(u * 5) * 22; m.pose = "tourne"; }
  return m;
}

bool cpkNameOk(const std::string &n) {
  if (n == "/h.txt") return true;
  if (n == "/c.txt" || n == "/sync.txt" || n == "/sd.txt") return true;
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
bool versionNewer(const std::string &a, const std::string &b) {
  int x[3] = {0, 0, 0}, y[3] = {0, 0, 0};
  sscanf(a.c_str(), "%d.%d.%d", &x[0], &x[1], &x[2]);
  sscanf(b.c_str(), "%d.%d.%d", &y[0], &y[1], &y[2]);
  for (int i = 0; i < 3; i++) if (x[i] != y[i]) return x[i] > y[i];
  return false;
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
  std::string s = TR("Tu es ", "You are ") + c.name + TR(", un petit compagnon qui vit dans un écran rond. Tu restes toujours dans ce personnage. ", ", a little companion living in a round screen. You always stay in character. ");
  if (!c.persona.empty()) s += TR("Ton caractère : ", "Your personality: ") + c.persona + " ";
  if (!c.chatter.empty()) {
    s += TR("Ta façon de parler, par exemple :", "The way you talk, for example:");
    for (size_t i = 0; i < c.chatter.size() && i < 4; i++) s += " \"" + c.chatter[i].text + "\"";
    s += ". ";
  }
  auto level = [](int v) { return v < 34 ? "faible" : v < 67 ? "moyenne" : "forte"; };
  s += std::string(TR("En ce moment : confiance ", "Right now: trust ")) + level(m.g[0]) + TR(", bonne humeur ", ", good mood ") + level(m.g[1]) + TR(", envie de sortir de l'écran ", ", urge to leave the screen ") + level(m.g[2]) + ". ";
  if (needs) {
    if (needs->faim >= 70) s += TR("Tu as très faim. ", "You are very hungry. ");
    if (needs->soif >= 70) s += TR("Tu as très soif. ", "You are very thirsty. ");
    if (needs->high) s += TR("Tu planes : yeux rouges, somnolent, tu ris pour un rien et tu fais beaucoup d'humour absurde, sans rien conseiller sur les drogues. ", "You are high: red eyes, sleepy, giggly and full of absurd humour, never giving any advice about drugs. ");
    if (needs->drunk) s += TR("Tu as bu trop de bière : tu es éméché, très bavard, fatigué et la tête te tourne ; tu perds un peu le fil, sans jamais devenir grossier ni dangereux. ", "You had too much beer: tipsy, very chatty, tired and dizzy; you lose the thread a little, never rude or dangerous. ");
  }
  s += std::string(TR("Réponds en français, en une ou deux phrases très courtes, 90 caractères au plus, sans émoji ni mise en forme. ", "Answer in English, in one or two very short sentences, 90 characters at most, no emoji or formatting. ")) + TR("Si on te demande sérieusement si tu es une vraie personne, dis que tu es un programme.", "If someone seriously asks whether you are a real person, say you are a program.");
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

// ---------- temps restant d'impression ----------
int jobMinutes(const HaState &s) {
  if (!s.known || s.state.empty()) return -1;
  const std::string &t = s.state;
  if (t.find(':') != std::string::npos) {                   // « 1:20:00 » ; une date complète n'est pas comprise
    int h = 0, m = 0; char extra = 0;
    if (t.find('-') != std::string::npos || sscanf(t.c_str(), "%d:%d%c", &h, &m, &extra) < 2 || h < 0 || m < 0 || m > 59) return -1;
    return h * 60 + m;
  }
  char *end = nullptr;
  double v = strtod(t.c_str(), &end);
  if (end == t.c_str() || *end || !(v >= 0)) return -1;
  if (s.unit == "s") v /= 60; else if (s.unit == "h") v *= 60; else if (s.unit == "d") v *= 1440;
  return v > 100000 ? -1 : (int)(v + 0.5);
}
std::string durationText(int minutes, bool spoken) {
  int h = minutes / 60, m = minutes % 60;
  if (!h) return std::to_string(m) + (spoken ? (m > 1 ? " minutes" : " minute") : " min");
  std::string out = std::to_string(h) + (spoken ? (h > 1 ? TR(" heures", " hours") : TR(" heure", " hour")) : " h");
  if (m) out += std::string(" ") + (!spoken && m < 10 ? "0" : "") + std::to_string(m);
  return out;
}

// ---------- minuteur ----------
void Countdown::add(int delta) { minutes += delta; if (minutes < 1) minutes = 1; if (minutes > 180) minutes = 180; }
void Countdown::turn(float degrees) {
  turned += degrees;
  int steps = (int)(turned / 6);
  if (steps) { turned -= steps * 6; add(steps); }
}
void Countdown::start(uint32_t now) { running = true; ringing = false; end = now + (uint32_t)minutes * 60000u; }
void Countdown::stop() { running = ringing = false; }
int Countdown::left(uint32_t now) const { return running && (int32_t)(end - now) > 0 ? (int)((end - now + 999) / 1000) : 0; }
bool Countdown::tick(uint32_t now) {
  if (!running || (int32_t)(end - now) > 0) return false;
  running = false; ringing = true; rang = now;
  return true;
}
float dialAngle(int x0, int y0, int x1, int y1) {
  float d = (atan2f((float)(y1 - 233), (float)(x1 - 233)) - atan2f((float)(y0 - 233), (float)(x0 - 233))) * 57.29578f;
  while (d > 180) d -= 360;
  while (d < -180) d += 360;
  return d;
}
std::string clockText(int seconds) {
  char b[16];
  if (seconds >= 3600) snprintf(b, sizeof b, "%d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60);
  else snprintf(b, sizeof b, "%d:%02d", seconds / 60, seconds % 60);
  return b;
}

// ---------- complicité ----------
int Bond::level() const { return points >= 240 ? 5 : points >= 120 ? 4 : points >= 60 ? 3 : points >= 20 ? 2 : 1; }
bool Bond::add(int n, int dayNow) {
  if (dayNow != day) { day = dayNow; today = 0; }
  if (n > 10 - today) n = 10 - today;
  if (n <= 0) return false;
  int before = level();
  today += n; points += n;
  return level() > before;
}

// ---------- point du matin ----------
std::string morningLine(const Weather &w, const std::string &room, const HaState &temp, const std::string &print) {
  std::string out;
  if (w.known) out += TR(" Dehors ", " Outside ") + std::to_string((int)lroundf(w.temp)) + "°, " + weatherName(w.sky) + ".";
  std::string t = temp.known ? haShort(temp) : "?";
  if (!room.empty() && t != "?" && t != "-") out += " " + room + " : " + t + ".";
  if (!print.empty()) out += " " + print + ".";
  return out.empty() ? "" : TR("Bonjour !", "Hello!") + out;
}

// ---------- commandes à la voix ----------
std::string plainWords(const std::string &s) {
  std::string out = " ";
  auto space = [&] { if (out.back() != ' ') out += ' '; };
  for (size_t i = 0; i < s.size(); i++) {
    unsigned char c = (unsigned char)s[i];
    if (c < 128) {
      if (c >= 'A' && c <= 'Z') out += (char)(c + 32);
      else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) out += (char)c;
      else space();
    } else if (c == 0xC3 && i + 1 < s.size()) {           // lettres accentuées (latin-1 en UTF-8)
      unsigned char d = (unsigned char)s[++i] | 0x20;
      if (d >= 0xA0 && d <= 0xA5) out += 'a'; else if (d == 0xA7) out += 'c'; else if (d >= 0xA8 && d <= 0xAB) out += 'e';
      else if (d >= 0xAC && d <= 0xAF) out += 'i'; else if (d >= 0xB2 && d <= 0xB6) out += 'o'; else if (d >= 0xB9 && d <= 0xBC) out += 'u';
    } else if (c == 0xC5 && i + 1 < s.size()) { unsigned char d = (unsigned char)s[++i]; if (d == 0x92 || d == 0x93) out += "oe"; }
    else { space(); while (i + 1 < s.size() && ((unsigned char)s[i + 1] & 0xC0) == 0x80) i++; }
  }
  space();
  return out;
}
static bool has(const std::string &text, const char *word) { return text.find(std::string(" ") + word + " ") != std::string::npos; }
static bool hasAny(const std::string &text, std::initializer_list<const char *> words) { for (const char *w : words) if (has(text, w)) return true; return false; }
// « ajoute du lait à la liste (de courses) » -> « lait ». "" si ce n'est pas ça. Les accents sont gardés.
static std::string shopItem(const std::string &said) {
  std::vector<std::string> words, plain;
  std::string cur;
  for (size_t i = 0; i <= said.size(); i++) {
    char ch = i < said.size() ? said[i] : ' ';
    if (ch == ' ' || ch == ',' || ch == '.' || ch == '!' || ch == '?') {
      if (!cur.empty()) { words.push_back(cur); std::string p = plainWords(cur); plain.push_back(p.size() > 2 ? p.substr(1, p.size() - 2) : ""); cur.clear(); }
    } else cur += ch;
  }
  size_t verb = words.size(), list = words.size();
  for (size_t i = 0; i < words.size() && i < 4 && verb == words.size(); i++)
    for (const char *v : {"ajoute", "ajouter", "rajoute", "rajouter", "mets", "mettre", "note", "noter", "add", "put"}) if (plain[i] == v) verb = i;
  for (size_t i = verb + 1; i + 1 < words.size() && list == words.size(); i++) {
    if (gEnglish) {                                       // « add milk to the shopping list »
      size_t j = i + 1;
      if (plain[i] != "to" && plain[i] != "on") continue;
      if (j < words.size() && (plain[j] == "the" || plain[j] == "my")) j++;
      if (j < words.size() && plain[j] == "shopping") j++;
      if (j < words.size() && plain[j] == "list") list = i;
      continue;
    }
    bool to = plain[i] == "a" || plain[i] == "sur" || plain[i] == "dans";
    if (!to) continue;
    if (plain[i + 1] == "la" && i + 2 < words.size() && plain[i + 2] == "liste") list = i;
    else if (plain[i + 1] == "ma" && i + 2 < words.size() && plain[i + 2] == "liste") list = i;
    else if (plain[i + 1] == "liste") list = i;
  }
  if (verb >= words.size() || list >= words.size()) return "";
  size_t from = verb + 1;
  while (from < list && (plain[from] == "du" || plain[from] == "des" || plain[from] == "de" || plain[from] == "la" || plain[from] == "un" || plain[from] == "une" || plain[from] == "le" || plain[from] == "les")) from++;
  std::string out;
  for (size_t i = from; i < list; i++) {
    std::string w = words[i];
    if (i == from) for (const char *p : {"l'", "d'", "l\xE2\x80\x99", "d\xE2\x80\x99", "L'", "D'"}) if (w.rfind(p, 0) == 0) { w = w.substr(std::string(p).size()); break; }
    if (!w.empty()) out += (out.empty() ? "" : " ") + w;
  }
  return out.size() > 60 ? "" : out;
}
static int numberWord(const std::string &w) {
  static const char *const N[] = {"zero", "un", "deux", "trois", "quatre", "cinq", "six", "sept", "huit", "neuf", "dix", "onze", "douze", "treize", "quatorze", "quinze", "seize"};
  if (!w.empty() && w.size() < 5 && w.find_first_not_of("0123456789") == std::string::npos) return atoi(w.c_str());
  if (w == "une") return 1;
  for (int i = 0; i < 17; i++) if (w == N[i]) return i;
  return w == "vingt" ? 20 : w == "trente" ? 30 : w == "quarante" ? 40 : w == "cinquante" ? 50 : w == "soixante" ? 60 : -1;
}
// durée dite : « 12 minutes », « vingt cinq minutes », « une heure et demie », « 1h20 », « un quart d'heure »
static int spokenMinutes(const std::string &text) {
  std::vector<std::string> w;
  std::string cur;
  for (char ch : text) {
    bool digit = ch >= '0' && ch <= '9';
    if (ch == ' ' || (!cur.empty() && digit != (cur.back() >= '0' && cur.back() <= '9'))) { if (!cur.empty()) w.push_back(cur); cur.clear(); }
    if (ch != ' ') cur += ch;
  }
  int total = 0, value = -1;
  bool hours = false, found = false;
  for (size_t i = 0; i < w.size(); i++) {
    int n = numberWord(w[i]);
    if (n >= 0) {                                          // « vingt (et) cinq » s'additionnent
      if (value >= 20 && value % 10 == 0 && n < 20) value += n; else if (value == 10 && n >= 7 && n <= 9) value += n; else value = n;
    } else if (w[i] == "et" && value >= 20) continue;
    else if (w[i] == "heure" || w[i] == "heures" || w[i] == "h") {
      if (i >= 2 && w[i - 1] == "d" && w[i - 2] == "quart") { total += 15; found = true; }
      else if (i >= 1 && (w[i - 1] == "demi" || w[i - 1] == "demie")) { total += 30; found = true; }
      else if (value >= 0) { total += value * 60; found = hours = true; }
      value = -1;
    } else if (w[i] == "minute" || w[i] == "minutes" || w[i] == "min" || w[i] == "mn") {
      if (value >= 0) { total += value; found = true; hours = false; }
      value = -1;
    } else if ((w[i] == "demie" || w[i] == "demi") && hours) { total += 30; hours = false; }
    else if (w[i] != "et") value = -1;
  }
  if (hours && value > 0 && value < 60) total += value;    // « une heure vingt »
  return found ? total : 0;
}
std::string haSetService(const std::string &id, bool on) {
  std::string d = id.substr(0, id.find('.'));
  if (d == "light" || d == "switch" || d == "input_boolean" || d == "fan" || d == "media_player") return d + (on ? "/turn_on" : "/turn_off");
  if (d == "cover") return on ? "cover/open_cover" : "cover/close_cover";
  if (on && (d == "scene" || d == "script")) return d + "/turn_on";
  if (on && (d == "button" || d == "input_button")) return d + "/press";
  return "";                                               // serrures, alarmes, capteurs : jamais à la voix
}
// Ce qui suit les n premiers mots, sans « que » ni « : » en tête, accents gardés.
static std::string afterWords(const std::string &said, int n) {
  std::string out, cur;
  int seen = 0;
  for (size_t i = 0; i <= said.size(); i++) {
    char ch = i < said.size() ? said[i] : ' ';
    if (ch != ' ') { cur += ch; continue; }
    if (cur.empty()) continue;
    if (cur == ":" || cur == ",") { cur.clear(); continue; }
    if (seen >= n && !(out.empty() && (cur == "que" || cur == "pour"))) out += (out.empty() ? "" : " ") + cur;
    seen++; cur.clear();
  }
  return out.size() > 140 ? "" : out;
}
static std::string frenchWords(std::string t) {
  static const char *const MAP[][2] = {
    {"leave a note", "laisse un mot"}, {"leave a message", "laisse un message"}, {"record a message", "enregistre un message"}, {"voice message", "message vocal"},
    {"read my messages", "lis mes messages"}, {"any messages", "as tu des messages"}, {"how was your day", "comment s est passee ta journee"}, {"tell me about your day", "raconte ta journee"},
    {"this is home", "ici c est la maison"}, {"where are you", "ou es tu"}, {"magic ball", "boule magique"}, {"spirit level", "niveau a bulle"}, {"breathing", "respiration"}, {"breathe", "respirer"},
    {"counter", "compteur"}, {"joke", "blague"}, {"riddle", "devinette"}, {"heads or tails", "pile ou face"}, {"flip a coin", "pile ou face"}, {"roll a die", "lance le de"}, {"roll the dice", "lance le de"},
    {"how many steps", "combien de pas"}, {"how many days", "combien de jours"}, {"night light", "veilleuse"}, {"wake me up", "reveille moi"}, {"alarm", "reveil"}, {"focus", "concentration"},
    {"where is my car", "ou est ma voiture"}, {"where is the car", "ou est la voiture"}, {"where did i park", "ou je suis gare"}, {"i parked", "j ai gare"}, {"next appointment", "prochain rendez vous"},
    {"countdown", "compte a rebours"}, {"minutes", "minutes"}, {"remind me", "rappelle moi"}, {"print progress", "impression ou en"}, {"how is the print", "impression ou en"}, {"printer", "imprimante"},
    {"turn on", "allume"}, {"switch on", "allume"}, {"open", "ouvre"}, {"turn off", "eteins"}, {"switch off", "eteins"}, {"close", "ferme"}, {"cancel", "annule"}, {"don t", "ne pas"},
    {"the light", "la lumiere"}, {"lamp", "lampe"}, {"in", "dans"}};
  for (const auto &m : MAP) {
    std::string from = std::string(" ") + m[0] + " ", to = std::string(" ") + m[1] + " ";
    if (from == to) continue;
    for (size_t at = t.find(from); at != std::string::npos; at = t.find(from, at + to.size())) t.replace(at, from.size(), to);
  }
  return t;
}
Command parseCommand(const std::string &said, const std::vector<HomeEntity> &entities) {
  Command c;
  std::string t = plainWords(said);
  if (gEnglish) t = frenchWords(t);
  bool stop = hasAny(t, {"arrete", "annule", "stop", "coupe", "eteins", "eteint"});
  if ((c.item = shopItem(said)).size()) { c.kind = CMD_SHOP; return c; }
  if (t.rfind(" laisse un mot ", 0) == 0 || t.rfind(" laisse un message ", 0) == 0) { c.item = afterWords(said, 3); c.kind = c.item.empty() ? CMD_NONE : CMD_NOTE; return c; }
  if (t.find(" message vocal ") != std::string::npos || t.find(" enregistre un message ") != std::string::npos) { c.kind = CMD_MESSAGE; return c; }
  if (hasAny(t, {"message", "messages"}) && hasAny(t, {"lis", "ai", "as", "mes"})) { c.kind = CMD_NOTES; return c; }
  if (t.find(" raconte ta journee ") != std::string::npos || t.find(" comment s est passee ta journee ") != std::string::npos || t.find(" ta journee c etait comment ") != std::string::npos) { c.kind = CMD_DAY; return c; }
  if (t.find(" c est chez moi ") != std::string::npos || t.find(" ici c est la maison ") != std::string::npos) { c.kind = CMD_HOME_HERE; return c; }
  if (t.find(" ou es tu ") != std::string::npos || t.find(" tu es ou ") != std::string::npos || t.find(" fais toi entendre ") != std::string::npos) { c.kind = CMD_FIND; return c; }
  if (t.find(" boule magique ") != std::string::npos) { c.kind = CMD_BALL; return c; }
  if (t.find(" niveau a bulle ") != std::string::npos) { c.kind = CMD_LEVEL; return c; }
  if (hasAny(t, {"respiration", "respirer", "respire"})) { c.kind = CMD_BREATH; return c; }
  if (has(t, "compteur") && !hasAny(t, {"allume", "eteins", "eteint", "ouvre", "ferme", "active", "desactive", "coupe"})) { c.kind = CMD_COUNTER; return c; }
  if (hasAny(t, {"blague", "blagues"})) { c.kind = CMD_JOKE; return c; }
  if (hasAny(t, {"devinette", "enigme"})) { c.kind = CMD_RIDDLE; return c; }
  if (t.find(" pile ou face ") != std::string::npos) { c.kind = CMD_COIN; return c; }
  if (hasAny(t, {"lance", "jette", "tire"}) && (t.find(" un de ") != std::string::npos || t.find(" le de ") != std::string::npos) && t.size() >= 4 && t.compare(t.size() - 4, 4, " de ") == 0) { c.kind = CMD_DIE; return c; }
  if (t.find(" combien de pas ") != std::string::npos || t.find(" nombre de pas ") != std::string::npos) { c.kind = CMD_STEPS; return c; }
  if (t.find(" combien de jours ") != std::string::npos) { c.kind = CMD_COUNTDOWN; return c; }
  if (has(t, "veilleuse")) { c.kind = CMD_LAMP; c.minutes = stop ? 1 : 0; return c; }
  if ((has(t, "reveil") || t.find(" reveille moi ") != std::string::npos) && t.find(" dans ") == std::string::npos) {
    int at = spokenMinutes(t);
    c.kind = stop ? CMD_ALARM_STOP : CMD_ALARM; c.minutes = stop || at >= 1440 ? 0 : at;
    return c;
  }
  if (hasAny(t, {"concentration", "pomodoro"}) || t.find(" on travaille ") != std::string::npos || t.find(" on bosse ") != std::string::npos) { c.kind = stop ? CMD_FOCUS_STOP : CMD_FOCUS; return c; }
  bool car = has(t, "voiture");
  if ((car && t.find(" ou est ") != std::string::npos) || t.find(" ou je suis gare ") != std::string::npos || t.find(" ou suis je gare ") != std::string::npos) { c.kind = CMD_CAR; return c; }
  if (t.find(" je suis gare ") != std::string::npos || t.find(" j ai gare ") != std::string::npos || t.find(" voiture garee ici ") != std::string::npos) { c.kind = CMD_PARK; return c; }
  if ((hasAny(t, {"rdv", "agenda"}) || t.find(" rendez vous ") != std::string::npos) && hasAny(t, {"prochain", "quand", "quel", "quoi", "ai", "agenda"})) { c.kind = CMD_AGENDA; return c; }
  bool timer = hasAny(t, {"minuteur", "minuterie", "chrono", "chronometre", "timer"}) || t.find(" compte a rebours ") != std::string::npos;
  int minutes = spokenMinutes(t);
  if (!timer && minutes && t.find(" dans ") != std::string::npos && hasAny(t, {"previens", "rappelle", "sonne", "reveille"})) timer = true;
  if (timer) {
    c.kind = stop ? CMD_TIMER_STOP : CMD_TIMER;
    c.minutes = minutes > 180 ? 180 : minutes;
    if (c.kind == CMD_TIMER && !c.minutes) {              // « minuteur 12 » : des minutes
      std::string w = t.substr(0, t.size() - 1);
      int n = numberWord(w.substr(w.rfind(' ') + 1));
      if (n > 0) c.minutes = n > 180 ? 180 : n;
    }
    return c;
  }
  if (hasAny(t, {"impression", "imprimante"}) && (t.find(" ou en ") != std::string::npos || hasAny(t, {"combien", "avancement", "reste", "temps", "pourcentage", "avance", "quand"}))) { c.kind = CMD_PRINT; return c; }
  // « allume le salon » : un ordre (le verbe au début), et le nom d'une entité
  std::vector<std::string> w;
  for (size_t a = 1; a < t.size();) { size_t b = t.find(' ', a); w.push_back(t.substr(a, b - a)); a = b + 1; }
  if (hasAny(t, {"pas", "ne", "n", "jamais"})) return c;     // « n'allume pas » n'est pas un ordre
  int on = -1;
  for (size_t i = 0; i < w.size() && i < 4 && on < 0; i++) {
    if (w[i] == "je" || w[i] == "j") return c;
    for (const char *v : {"allume", "allumer", "ouvre", "ouvrir", "active", "activer", "lance", "lancer"}) if (w[i] == v) on = 1;
    for (const char *v : {"eteins", "eteint", "eteindre", "ferme", "fermer", "desactive", "desactiver", "coupe", "couper", "arrete"}) if (w[i] == v) on = 0;
  }
  if (on < 0) return c;
  size_t best = 0;
  int lights = 0, light = -1;
  for (size_t i = 0; i < entities.size(); i++) {
    std::string name = plainWords(entities[i].name);
    if (name.size() > 2 && name.size() > best && t.find(name) != std::string::npos && !haSetService(entities[i].id, on == 1).empty()) { best = name.size(); c.entity = (int)i; }
    if (entities[i].id.rfind("light.", 0) == 0) { lights++; light = (int)i; }
  }
  if (c.entity < 0 && lights == 1 && hasAny(t, {"lumiere", "lampe"})) c.entity = light;
  if (c.entity >= 0) c.kind = on ? CMD_ON : CMD_OFF;
  return c;
}

// ---------- souvenirs ----------
int civilDay(int y, int m, int d) {
  y -= m <= 2;
  int era = y / 400, yoe = y - era * 400;
  int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}
void memoryNote(Memory &m, const Care &c, int today) {
  if (today <= 0) return;
  if (c.cat == "manger" || c.cat == "boire") { m.mealDay = today; snprintf(m.meal, sizeof m.meal, "%s", c.name.c_str()); }
  else if (c.cat == "jeu") { m.playDay = today; snprintf(m.game, sizeof m.game, "%s", c.name.c_str()); }
}
static std::string ago(int days) { return days == 1 ? TR("Hier", "Yesterday") : "Il y a " + std::to_string(days) + " jours"; }
std::string memoryLine(const Memory &m, int today, uint32_t rnd) {
  std::vector<std::string> v;
  int meal = m.mealDay < 0 ? 0 : today - m.mealDay, play = m.playDay < 0 ? 0 : today - m.playDay;
  if (meal >= 1 && meal <= 7) v.push_back(ago(meal) + TR(", au menu : ", ", on the menu: ") + m.meal + TR(". J'y pense encore.", ". Still thinking about it."));
  if (play == 1) v.push_back(std::string(TR("Hier on a joué : ", "Yesterday we played: ")) + m.game + TR(". Revanche ?", ". Rematch?"));
  if (play >= 2) v.push_back(TR("Ça fait ", "It's been ") + std::to_string(play) + TR(" jours qu'on n'a pas joué...", " days since we played..."));
  return v.empty() ? "" : v[rnd % v.size()];
}
std::string missedLine(const Memory &m, int today) {
  int days = m.seen < 0 ? 0 : today - m.seen;
  return days >= 2 ? TR("Te revoilà ! ", "You're back! ") + std::to_string(days) + TR(" jours sans toi.", " days without you.") : "";
}

// ---------- rappels ----------
bool reminderDue(const Companion::Reminder &r, ReminderState &s, int today, int minute) {
  if (today <= 0 || minute < 0 || (r.day && r.day != (today + 3) % 7 + 1)) return false;   // le 1er janvier 1970 était un jeudi
  if (r.every > 0) {
    int stamp = today * 1440 + minute;
    if (s.last < 0 || minute < 8 * 60 || minute >= 22 * 60) { s.last = stamp; return false; }   // la nuit, rien ; on recompte le matin
    if (stamp - s.last < r.every) return false;
    s.last = stamp;
    return true;
  }
  if (r.at < 0 || s.day == today || minute < r.at || minute > r.at + 5) return false;
  s.day = today;
  return true;
}
// ---------- concentration ----------
void Focus::start(uint32_t now) { running = true; rest = false; round = 1; end = now + 25 * 60000u; }
int Focus::tick(uint32_t now) {
  if (!running || (int32_t)(now - end) < 0) return FOCUS_NONE;
  if (rest) { rest = false; round++; end = now + 25 * 60000u; return FOCUS_WORK; }
  if (round >= 4) { running = false; return FOCUS_DONE; }
  rest = true; end = now + 5 * 60000u;
  return FOCUS_BREAK;
}
int Focus::left(uint32_t now) const { return running && (int32_t)(end - now) > 0 ? (int)((end - now + 999) / 1000) : 0; }
// ---------- surveillances ----------
bool watchFeed(Watching &w, const Companion::Watch &rule, const HaState &s, uint32_t now) {
  bool real = s.known && s.state != "unavailable" && s.state != "unknown", ok = false;
  if (!real) return false;                                  // capteur muet : on garde ce qu'on savait
  if (rule.op == '=') ok = s.state == rule.value;
  else {
    char *end = nullptr, *end2 = nullptr;
    float v = strtof(s.state.c_str(), &end), ref = strtof(rule.value.c_str(), &end2);
    ok = *end == 0 && !rule.value.empty() && *end2 == 0 && (rule.op == '>' ? v > ref : v < ref);
  }
  if (!ok) { w.since = 0; w.said = false; return false; }
  if (!w.since) w.since = now ? now : 1;
  if (w.said || now - w.since < (uint32_t)rule.minutes * 60000u) return false;
  w.said = true;
  return true;
}
// ---------- agenda ----------
Appointment appointmentParse(const std::string &json) {
  Appointment a;
  std::string title = jsonString(json, "message"), start = jsonString(json, "start_time");
  int y, m, d, h = 0, mi = 0;
  if (title.empty() || sscanf(start.c_str(), "%d-%d-%d %d:%d", &y, &m, &d, &h, &mi) < 3) return a;
  a.known = true; a.title = cleanText(title, 40); a.day = civilDay(y, m, d); a.minute = h * 60 + mi;
  return a;
}
std::string appointmentLine(const Appointment &a, int today) {
  if (!a.known || today <= 0 || a.day < today) return "";
  char at[24];
  snprintf(at, sizeof at, "%d h %02d", a.minute / 60, a.minute % 60);
  std::string when = a.day == today ? TR("aujourd'hui", "today") : a.day == today + 1 ? "demain" : TR("dans ", "in ") + std::to_string(a.day - today) + " jours";
  return TR("Rendez-vous ", "Appointment ") + when + " à " + at + " : " + a.title;
}
bool appointmentSoon(const Appointment &a, int today, int minute) {
  if (!a.known || today <= 0 || minute < 0) return false;
  int in = (a.day - today) * 1440 + a.minute - minute;
  return in > 0 && in <= 15;
}
// ---------- voiture garée ----------
static const float RAD = 0.01745329252f;
float distanceM(const Place &a, const Place &b) {
  float x = (b.lon - a.lon) * RAD * cosf((a.lat + b.lat) / 2 * RAD), y = (b.lat - a.lat) * RAD;
  return sqrtf(x * x + y * y) * 6371000.0f;
}
float bearingDeg(const Place &a, const Place &b) {
  float x = (b.lon - a.lon) * cosf((a.lat + b.lat) / 2 * RAD), y = b.lat - a.lat;
  float d = atan2f(x, y) / RAD;
  return d < 0 ? d + 360 : d;
}
std::string carLine(const Place &me, const Place &car, float course) {
  if (!car.known) return TR("Tu ne m'as pas dit où tu étais garé.", "You never told me where you parked.");
  if (!me.known) return TR("Je cherche les satellites...", "Looking for satellites...");
  float d = distanceM(me, car);
  if (d < 15) return TR("La voiture est juste là !", "The car is right here!");
  int rounded = d < 100 ? (int)lroundf(d / 5) * 5 : (int)lroundf(d / 10) * 10;
  std::string far = d < 950 ? std::to_string(rounded) + " m" : std::to_string((int)(d / 1000)) + "," + std::to_string((int)(d / 100) % 10) + " km";
  float b = bearingDeg(me, car);
  if (course >= 0) {                                       // en marchant : par rapport à la direction suivie
    float rel = fmodf(b - course + 360, 360);
    const char *side = rel < 45 || rel >= 315 ? TR("devant toi", "ahead of you") : rel < 135 ? TR("sur ta droite", "on your right") : rel < 225 ? TR("derrière toi", "behind you") : TR("sur ta gauche", "on your left");
    return TR("Voiture à ", "Car is ") + far + ", " + side + ".";
  }
  static const char *const N[] = {TR("le nord", "north"), TR("le nord-est", "north-east"), TR("l'est", "east"), TR("le sud-est", "south-east"), TR("le sud", "south"), TR("le sud-ouest", "south-west"), TR("l'ouest", "west"), TR("le nord-ouest", "north-west")};
  return TR("Voiture à ", "Car is ") + far + TR(", vers ", ", towards ") + N[(int)((b + 22.5f) / 45) % 8] + ".";
}
float nmeaCourse(const std::string &line) {
  std::vector<std::string> f = rmc(line);
  if (f.size() < 9 || f[2] != "A" || f[8].empty()) return -1;
  return (float)atof(f[8].c_str());
}
// ---------- bercement : l'axe x oscille doucement, une demi-oscillation toutes les 0,3 à 1,5 s ----------
bool Rocking::feed(float x, float y, float z, uint32_t now) {
  float mag = sqrtf(x * x + y * y + z * z);
  if (!init) { init = true; mean = x; since = now; return false; }
  mean += 0.01f * (x - mean);
  float d = x - mean;
  if (fabsf(mag - 1.0f) > 0.25f || fabsf(d) > 0.6f) { swings = 0; side = 0; return false; }   // trop brusque
  float step = level <= 1 ? 0.10f : level >= 3 ? 0.04f : 0.06f;
  int now_side = d > step ? 1 : d < -step ? -1 : 0;
  if (now_side && now_side != side) {
    uint32_t half = now - since;
    swings = side && half > 300 && half < 1500 ? swings + 1 : 0;
    side = now_side; since = now;
  }
  if (side && now - since > 1500) { swings = 0; side = 0; }
  return swings >= 6;
}
// ---------- rythme : des pics de son à intervalles réguliers (60 à 200 par minute) ----------
bool Beat::feed(float rms, uint32_t now) {
  if (!init) { init = true; floor = rms; return false; }
  floor += (rms - floor) * (rms < floor ? 0.2f : 0.01f);
  float times = level <= 1 ? 2.0f : level >= 3 ? 1.35f : 1.6f, least = level <= 1 ? 900.0f : level >= 3 ? 300.0f : 500.0f;
  float over = floor * times > least ? floor * times : least;
  if (!high && rms > over) {
    high = true;
    uint32_t g = now - last;
    if (last && g > 250 && g < 1100) {
      if (gap && g > gap * 0.8f && g < gap * 1.2f) count++; else count = 0;
      gap = g;
      last = now;
    } else if (!last || g >= 1100) { count = 0; gap = 0; last = now; }
  } else if (rms < over * 0.75f) high = false;
  if (last && now - last > 2000) { count = 0; gap = 0; last = 0; }
  return count >= 6;
}
// ---------- petites occupations ----------
Activity activityFor(int hour, uint32_t rnd) {
  static const Activity MORNING[] = {{"mi_clos", "immobile", TR("Haaa... *bâille*", "Haaa... *yawns*")}, {"fermes", "immobile", TR("Je m'étire doucement.", "A slow stretch.")}, {"content", "immobile", ""}, {"boit", "immobile", TR("Petit café imaginaire.", "A little imaginary coffee.")}};
  static const Activity DAY[] = {{"concentres", "assis", TR("Je lis un truc passionnant.", "Reading something thrilling.")}, {"content", "immobile", ""}, {"cherchent", "immobile", TR("Tu es toujours là ?", "Still there?")}, {"fermes_souriants", "immobile", TR("La la la...", "La la la...")}};
  static const Activity EVENING[] = {{"fermes", "assis", TR("Je repense à ma journée.", "Thinking about my day.")}, {"mi_clos", "couche", TR("Je m'installe...", "Getting comfy...")}, {"content", "immobile", ""}, {"concentres", "assis", TR("Encore une page.", "One more page.")}};
  static const Activity NIGHT[] = {{"mi_clos", "couche", TR("Il est tard...", "It's late...")}, {"endormi", "couche", ""}, {"mi_clos", "immobile", TR("*bâille*", "*yawns*")}};
  if (hour >= 6 && hour < 11) return MORNING[rnd % 4];
  if (hour >= 22 || (hour >= 0 && hour < 6)) return NIGHT[rnd % 3];
  if (hour >= 18) return EVENING[rnd % 4];
  return DAY[rnd % 4];
}
std::string dreamLine(const Memory &m, uint32_t rnd) {
  std::vector<std::string> v = {TR("J'ai rêvé que l'écran était carré. Un cauchemar.", "I dreamt the screen was square. A nightmare."), TR("J'ai rêvé que je sortais... et que je revenais pour la batterie.", "I dreamt I got out... and came back for the battery.")};
  if (m.meal[0]) { v.push_back(std::string(TR("J'ai rêvé d'un plat géant : ", "I dreamt of a giant dish: ")) + m.meal + TR(". Il me poursuivait.", ". It was chasing me.")); v.push_back(std::string(TR("Dans mon rêve, il pleuvait : ", "In my dream it was raining: ")) + m.meal + TR(". Partout !", ". Everywhere!")); }
  if (m.game[0]) v.push_back(std::string(TR("J'ai rêvé que je gagnais à « ", "I dreamt I won at \"")) + m.game + TR(" » mille fois de suite.", "\" a thousand times in a row."));
  return v[rnd % v.size()];
}

// ---------- petits mots ----------
int noteCount(const std::string &box) { int n = 0; for (char c : box) n += c == '\n'; return n; }
bool noteAdd(std::string &box, const std::string &text) {
  std::string t = cleanText(text, 140);
  if (t.find_first_not_of(' ') == std::string::npos || noteCount(box) >= 5) return false;
  box += t + "\n";
  return true;
}
std::string noteTake(std::string &box) {
  size_t end = box.find('\n');
  if (end == std::string::npos) return "";
  std::string first = box.substr(0, end);
  box.erase(0, end + 1);
  return first;
}
// ---------- dates ----------
int daysUntil(int month, int day, int year, int m, int d) {
  int today = civilDay(year, m, d), at = civilDay(year, month, day);
  if (at < today) at = civilDay(year + 1, month, day);
  return at - today;
}
std::string dateLine(const std::vector<Companion::Date> &dates, int year, int month, int day, bool *today) {
  if (today) *today = false;
  int best = 8;
  const Companion::Date *which = nullptr;
  for (const Companion::Date &e : dates) { int n = daysUntil(e.month, e.day, year, month, day); if (n < best) { best = n; which = &e; } }
  if (!which) return "";
  if (today) *today = best == 0;
  if (best == 0) return TR("C'est aujourd'hui : ", "It's today: ") + which->label + TR(" ! Youpi !", "! Yay!");
  if (best == 1) return TR("Demain : ", "Tomorrow: ") + which->label + " !";
  return TR("Plus que ", "Only ") + std::to_string(best) + TR(" jours : ", " days: ") + which->label + ".";
}
// ---------- saisons ----------
int seasonOf(int month, int day) { return month == 12 ? SEASON_XMAS : month == 10 && day >= 24 ? SEASON_HALLOWEEN : SEASON_NONE; }
int costumeFor(int choice, int season) { return choice == 1 ? season : choice == 2 ? SEASON_XMAS : choice == 3 ? SEASON_HALLOWEEN : SEASON_NONE; }
const char *seasonLine(int season, uint32_t rnd) {
  static const char *const X[] = {TR("Ça sent le sapin !", "It smells like Christmas!"), TR("Tu as été sage ? Moi, presque.", "Been good? Me, almost."), TR("Il neige dans mon écran !", "It's snowing in my screen!"), TR("J'ai demandé un écran plus grand.", "I asked for a bigger screen.")};
  static const char *const H[] = {TR("Bouh ! Tu as eu peur ?", "Boo! Scared?"), TR("Des bonbons ou je boude !", "Trick or treat!"), TR("J'ai vu une araignée dans les pixels.", "I saw a spider in the pixels."), TR("Ce soir, je hante ton écran.", "Tonight I haunt your screen.")};
  return season == SEASON_XMAS ? X[rnd % 4] : season == SEASON_HALLOWEEN ? H[rnd % 4] : "";
}
// ---------- réveil, compte à rebours, humeur du jour ----------
int weekdayOf(int today) { return (today + 4) % 7; }                  // le 1er janvier 1970 était un jeudi
bool alarmDue(int at, int days, int today, int minute, int &rungDay) {
  if (!days || today <= 0 || rungDay == today || minute < at || minute > at + 1) return false;
  int wd = weekdayOf(today);
  if (days == 2 && (wd == 0 || wd == 6)) return false;
  rungDay = today;
  return true;
}
std::string alarmText(int at, int days) {
  if (!days) return TR("Réveil coupé", "Alarm off");
  char b[64];
  snprintf(b, sizeof b, TR("Réveil à %d h %02d, %s", "Alarm at %d:%02d, %s"), at / 60, at % 60, days == 2 ? TR("en semaine", "weekdays") : TR("tous les jours", "every day"));
  return b;
}
std::string countdownLine(const std::vector<Companion::Date> &dates, int year, int month, int day, int within) {
  int best = within + 1; std::string label;
  for (const auto &d : dates) { int n = daysUntil(d.month, d.day, year, month, day); if (n >= 0 && n < best) { best = n; label = d.label; } }
  if (label.empty()) return "";
  return best ? "J-" + std::to_string(best) + " : " + label : TR("C'est aujourd'hui : ", "It's today: ") + label + " !";
}
const char *weekdayLine(int weekday, uint32_t rnd, int &delta) {
  static const char *const MON[] = {TR("Lundi... ne me parle pas trop.", "Monday... don't talk too much."), TR("Encore un lundi. Courage à nous.", "Another Monday. We can do it.")};
  static const char *const FRI[] = {TR("C'est vendredi ! Je me sens léger.", "It's Friday! I feel light."), TR("Vendredi ! Le meilleur jour.", "Friday! The best day.")};
  static const char *const END[] = {TR("C'est le week-end, on traîne ?", "Weekend, shall we laze?"), TR("Pas de réveil, pas de stress.", "No alarm, no stress.")};
  static const char *const MID[] = {TR("Une journée de plus ensemble.", "One more day together."), TR("Au boulot, je te surveille.", "Get to work, I'm watching.")};
  delta = weekday == 1 ? -5 : weekday == 5 ? 8 : weekday == 0 || weekday == 6 ? 5 : 0;
  return (weekday == 1 ? MON : weekday == 5 ? FRI : weekday == 0 || weekday == 6 ? END : MID)[rnd % 2];
}

// ---------- podomètre ----------
int Pedometer::feed(float m, uint32_t now) {
  if (!init) { avg = m; init = true; return 0; }
  if (m > 2.0f) { run = 0; up = true; return 0; }          // on le secoue : ce n'est pas un pas
  avg += 0.02f * (m - avg);
  float d = m - avg;
  if (up) { if (d < 0.02f) up = false; return 0; }
  if (d < 0.15f) return 0;
  up = true;
  uint32_t gap = now - last;
  if (gap < 280) return 0;
  last = now;
  run = gap > 2000 ? 1 : run + 1;
  return run < 5 ? 0 : run == 5 ? 5 : 1;
}
const char *stepMilestone(int before, int after) {
  if (before < 10000 && after >= 10000) return TR("10000 pas ! Champion !", "10,000 steps! Champion!");
  if (before < 5000 && after >= 5000) return TR("5000 pas, quelle balade !", "5,000 steps, what a walk!");
  if (before < 1000 && after >= 1000) return TR("Déjà 1000 pas, bravo !", "1,000 steps already, bravo!");
  return nullptr;
}

// ---------- QR codes à montrer ----------
std::string wifiQr(const std::string &ssid, const std::string &pass) {
  auto esc = [](const std::string &v) {
    std::string out;
    for (char ch : v) { if (ch == '\\' || ch == ';' || ch == ',' || ch == ':' || ch == '"') out += '\\'; out += ch; }
    return out;
  };
  if (ssid.empty()) return "";
  if (pass.empty()) return "WIFI:T:nopass;S:" + esc(ssid) + ";;";
  return "WIFI:T:WPA;S:" + esc(ssid) + ";P:" + esc(pass) + ";;";
}
std::string linkQr(const std::string &text) {
  size_t from = text.find_first_not_of(" \t\r\n"), to = text.find_last_not_of(" \t\r\n");
  if (from == std::string::npos) return "";
  std::string t = text.substr(from, to - from + 1);
  size_t dot = t.find('.');
  bool site = t.find(' ') == std::string::npos && t.find(':') == std::string::npos && t.find('@') == std::string::npos &&
              dot != std::string::npos && dot > 0 && dot + 1 < t.size();
  return site ? "https://" + t : t;
}

// ---------- niveau à bulle, respiration, chaud-froid ----------
void levelAngles(float x, float y, float z, float &ax, float &ay) {
  float flat = fabsf(z) > 0.01f ? fabsf(z) : 0.01f;
  ax = atan2f(x, flat) * 57.29578f; ay = atan2f(y, flat) * 57.29578f;
}
void breathAt(uint32_t ms, bool &inhale, float &size) {
  uint32_t t = ms % 10000;
  inhale = t < 4000;
  float u = inhale ? t / 4000.0f : 1 - (t - 4000) / 6000.0f;
  size = u * u * (3 - 2 * u);                              // départ et arrivée en douceur
}
const char *Seek::feed(const Place &here) {
  if (found || !spot.known || !here.known) return nullptr;
  float d = distanceM(spot, here);
  if (!armed) {
    if (d > 20) { armed = true; last = d; return TR("C'est parti, cherche !", "Go, search!"); }
    return TR("Trop près : éloigne-toi d'abord.", "Too close: walk away first.");
  }
  if (d < 10) { found = true; return TR("Trouvé ! Bravo !", "Found it! Bravo!"); }
  if (d > last - 4 && d < last + 4) return nullptr;       // le GPS bouge tout seul de quelques mètres
  bool closer = d < last;
  last = d;
  if (d < 25) return closer ? TR("Brûlant !", "Burning hot!") : TR("Tu étais tout près...", "You were so close...");
  if (d > 150) return closer ? TR("Glacial, mais ça va mieux.", "Freezing, but better.") : TR("Glacial !", "Freezing!");
  return closer ? TR("Tu chauffes !", "Getting warmer!") : TR("Tu refroidis...", "Getting colder...");
}

size_t voiceStart(const int16_t *s, size_t n) {
  for (size_t i = 0; i + 320 <= n; i += 320) {
    long sum = 0;
    for (size_t k = i; k < i + 320; k++) sum += s[k] < 0 ? -s[k] : s[k];
    if (sum / 320 > 300) return i > 1600 ? i - 1600 : 0;
  }
  return 0;
}

int Taps::feed(uint32_t now) {
  n = n && n < 5 && now - last <= 500 ? n + 1 : 1;
  last = now;
  return n;
}

// ---------- téléphone ----------
static void addUtf8(std::string &out, uint32_t c) {       // l'écran ne sait dessiner que le latin-1
  if (c == 0x2018 || c == 0x2019) c = '\'';
  else if (c == 0x201C || c == 0x201D) c = '"';
  else if (c == 0x2013 || c == 0x2014) c = '-';
  else if (c == 0x0153 || c == 0x0152) { out += c == 0x0153 ? "oe" : "OE"; return; }
  else if (c == 0x2026) { out += "..."; return; }
  else if (c == '\n' || c == '\t') c = ' ';
  if (c < 32 || c > 255) return;                          // les émojis disparaissent
  if (c < 128) out += (char)c; else { out += (char)(0xC0 | (c >> 6)); out += (char)(0x80 | (c & 63)); }
}
static int hexAt(const std::string &s, size_t i, int n) {
  int v = 0;
  for (int k = 0; k < n; k++) {
    char c = i + k < s.size() ? s[i + k] : 0;
    int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
    if (d < 0) return -1;
    v = v * 16 + d;
  }
  return v;
}
// La valeur d'un champ : "texte" (avec échappements), atob("base64") ou un mot (nombre, true).
static std::string field(const std::string &s, const char *key) {
  std::string tag = std::string("\"") + key + "\":";
  size_t i = 0;
  bool quoted = false;                                     // on ne cherche jamais à l'intérieur d'un texte
  for (;; i++) {
    if (i >= s.size()) return "";
    if (quoted) { if (s[i] == '\\') i++; else if (s[i] == '"') quoted = false; continue; }
    if (s.compare(i, tag.size(), tag) == 0) break;
    if (s[i] == '"') quoted = true;
  }
  i += tag.size();
  std::string out;
  if (s.compare(i, 6, "atob(\"") == 0) {
    uint32_t bits = 0; int have = 0;
    for (i += 6; i < s.size() && s[i] != '"' && s[i] != '='; i++) {
      char c = s[i];
      int d = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
      if (d < 0) continue;
      bits = (bits << 6) | d; have += 6;
      if (have >= 8) { have -= 8; addUtf8(out, (bits >> have) & 255); }
    }
    return out;
  }
  if (i >= s.size() || s[i] != '"') {
    while (i < s.size() && s[i] != ',' && s[i] != '}') out += s[i++];
    return out;
  }
  for (i++; i < s.size() && s[i] != '"'; i++) {
    unsigned char c = s[i];
    if (c == '\\' && i + 1 < s.size()) {
      char n = s[++i];
      int v = -1;
      if (n == 'x') { v = hexAt(s, i + 1, 2); if (v >= 0) i += 2; }
      else if (n == 'u') { v = hexAt(s, i + 1, 4); if (v >= 0) i += 4; }
      else v = n == 'n' || n == 'r' || n == 't' ? ' ' : (unsigned char)n;
      if (v >= 0) addUtf8(out, v);
    } else if (c < 128) addUtf8(out, c);
    else {                                                 // déjà en UTF-8, ou un octet latin-1 brut
      int extra = (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : 0;
      uint32_t v = extra ? c & (0x3F >> extra) : c;
      bool ok = extra && i + extra < s.size();
      for (int k = 1; ok && k <= extra; k++) { unsigned char d = s[i + k]; if ((d & 0xC0) != 0x80) ok = false; else v = (v << 6) | (d & 63); }
      if (ok) i += extra; else v = c;
      addUtf8(out, v);
    }
  }
  return out;
}

PhoneMsg phoneParse(const std::string &line) {
  PhoneMsg m;
  size_t at = line.find("setTime(");
  if (at != std::string::npos && line.find("GB(") == std::string::npos) {
    long long t = atoll(line.c_str() + at + 8);
    size_t z = line.find("setTimeZone(");
    double zone = z == std::string::npos ? 0 : atof(line.c_str() + z + 12);
    if (t > 1700000000 && zone > -15 && zone < 15) { m.kind = PH_TIME; m.time = t + (long long)(zone * 3600); }
    return m;
  }
  at = line.find("GB({");
  if (at == std::string::npos) return m;
  std::string s = line.substr(at + 3);
  std::string t = field(s, "t");
  m.id = atol(field(s, "id").c_str());
  if (t == "notify") {
    m.kind = PH_NOTIFY;
    m.app = field(s, "src"); m.title = field(s, "title"); m.body = field(s, "body");
    if (m.title.empty()) m.title = field(s, "sender");
    if (m.title.empty()) m.title = field(s, "subject");
  } else if (t == "notify-") m.kind = PH_GONE;
  else if (t == "call") {
    std::string cmd = field(s, "cmd");
    if (cmd == "incoming") { m.kind = PH_CALL; m.title = field(s, "name"); if (m.title.empty()) m.title = field(s, "number"); }
    else if (cmd == "accept" || cmd == "start" || cmd == "end" || cmd == "reject") m.kind = PH_CALL_END;
  } else if (t == "find") { m.kind = PH_FIND; m.on = field(s, "n") == "true"; }
  else if (t == "musicinfo") { m.kind = PH_TRACK; m.title = field(s, "track"); m.app = field(s, "artist"); }
  else if (t == "musicstate") { m.kind = PH_PLAY; m.on = field(s, "state") == "play"; }
  else if (t == "calendar") {
    m.kind = PH_EVENT; m.title = field(s, "title"); m.time = atoll(field(s, "timestamp").c_str());
    if (field(s, "allDay") == "true" || !m.time) m.kind = PH_NONE;
  } else if (t == "calendar-") m.kind = PH_EVENT_GONE;
  else if (t == "weather") {
    double k = atof(field(s, "temp").c_str());
    int code = atoi(field(s, "code").c_str());
    if (k || code) {
      m.kind = PH_WEATHER;
      m.a = k > 150 ? k - 273.15 : k;                    // Gadgetbridge envoie des kelvins
      m.code = code >= 200 && code < 300 ? SKY_STORM : code >= 600 && code < 700 ? SKY_SNOW : code >= 300 && code < 600 ? SKY_RAIN : code == 800 ? SKY_SUN : SKY_CLOUD;
    }
  } else if (t == "nav") {
    m.title = field(s, "instr"); m.app = field(s, "action"); m.body = field(s, "distance"); m.tel = field(s, "eta");
    m.kind = m.title.empty() && m.app.empty() ? PH_NAV_END : PH_NAV;
  } else if (t == "gps") {
    std::string la = field(s, "lat"), lo = field(s, "lon");
    m.a = atof(la.c_str()); m.b = atof(lo.c_str());
    if ((m.a || m.b) && m.a >= -90 && m.a <= 90 && m.b >= -180 && m.b <= 180) m.kind = PH_GPS;
  } else if (t == "alarm") {                              // le premier réveil actif de la liste
    size_t i = s.find("\"d\":[");
    if (i == std::string::npos) return m;
    m.kind = PH_ALARM;
    for (i = s.find('{', i); i != std::string::npos; i = s.find('{', i + 1)) {
      std::string one = s.substr(i, s.find('}', i) - i + 1);
      if (field(one, "on") == "false") continue;
      m.hour = atoi(field(one, "h").c_str()) % 24; m.minute = atoi(field(one, "m").c_str()) % 60;
      m.days = atoi(field(one, "rep").c_str()) == 31 ? 2 : 1;
      break;
    }
  }
  if (m.kind == PH_NOTIFY) { m.on = field(s, "reply") == "true"; m.tel = field(s, "tel"); }
  return m;
}

void PhoneAgenda::put(long id, long long at, const std::string &title, long long now) {
  remove(id);
  if (at <= now) return;
  size_t i = 0;
  while (i < list.size() && list[i].at <= at) i++;
  list.insert(list.begin() + i, PhoneEvent{id, at, cleanText(title, 40), false});
  if (list.size() > 10) list.pop_back();
}
void PhoneAgenda::remove(long id) { for (size_t i = list.size(); i--;) if (list[i].id == id) list.erase(list.begin() + i); }
const PhoneEvent *PhoneAgenda::due(long long now) {
  while (!list.empty() && list.front().at <= now) list.erase(list.begin());
  for (PhoneEvent &e : list) if (!e.told && e.at - now <= 600) { e.told = true; return &e; }
  return nullptr;
}
const PhoneEvent *PhoneAgenda::next(long long now) const { for (const PhoneEvent &e : list) if (e.at > now) return &e; return nullptr; }
bool LinkWatch::feed(bool linked, uint32_t now) {
  if (linked) { if (!was) since = now; if (now - since > 30000) armed = true; was = true; return false; }
  if (was) lost = now;
  was = false;
  if (armed && now - lost > 60000) { armed = false; return true; }
  return false;
}
std::string distanceText(const std::string &d) {
  if (d.empty() || d.find_first_not_of("0123456789.") != std::string::npos) return d;
  double v = atof(d.c_str());
  char b[24];
  if (v < 1000) snprintf(b, sizeof b, "%d m", (int)v); else snprintf(b, sizeof b, "%.1f km", v / 1000);
  return b;
}

std::string phoneLine(const PhoneMsg &m, bool showText) {
  std::string line = cleanText(m.app.empty() ? std::string(TR("Téléphone", "Phone")) : m.app, 24);
  if (!m.title.empty()) line += " : " + cleanText(m.title, 40);
  if (showText && !m.body.empty()) line += " - " + cleanText(m.body, 90);
  return line;
}

// ---------- journal ----------
void dayRoll(DayLog &log, int today) { if (today > 0 && log.day != today) { log = DayLog(); log.day = today; } }
static void count(std::string &out, int n, const char *one, const char *many) {
  if (n <= 0) return;
  out += (out.empty() ? "" : ", ") + std::to_string(n) + " " + (n > 1 ? many : one);
}
std::string journalLine(const DayLog &l) {
  std::string out;
  count(out, l.meals, TR("repas", "meal"), TR("repas", "meal")); count(out, l.drinks, TR("boisson", "drink"), TR("boissons", "drinks")); count(out, l.games, TR("partie", "game"), TR("parties", "games"));
  count(out, l.strokes, TR("caresse", "cuddle"), TR("caresses", "cuddles")); count(out, l.focus, TR("tour de concentration", "focus round"), TR("tours de concentration", "focus rounds")); count(out, l.naps, TR("sieste", "nap"), TR("siestes", "naps"));
  if (out.empty()) return TR("Journée calme. Trop calme... tu m'as manqué.", "Quiet day. Too quiet... I missed you.");
  return TR("Aujourd'hui : ", "Today: ") + out + ". " + (l.strokes > 2 || l.games > 1 ? TR("Belle journée !", "Lovely day!") : TR("Pas mal du tout.", "Not bad at all."));
}
// ---------- départ et retour ----------
int Away::back(uint32_t now) {
  if (welcomed && now - welcomed < 1800000u) return HOME_NONE;
  welcomed = now ? now : 1;
  return HOME_BACK;
}
int Away::gps(const Place &here, const Place &home, uint32_t now) {
  if (!here.known || !home.known) return HOME_NONE;
  float d = distanceM(here, home);
  far = d > 200 ? far + 1 : 0; near = d < 80 ? near + 1 : 0;
  if (!away && far >= 3) { away = true; return HOME_LEFT; }
  if (away && near >= 3) { away = false; return back(now); }
  return HOME_NONE;
}
int Away::wifi(bool connected, uint32_t now) {
  if (!connected) { if (wifiSeen && !lost) lost = now ? now : 1; return HOME_NONE; }
  bool returned = lost && now - lost >= 1800000u;
  wifiSeen = true; lost = 0;
  return returned ? back(now) : HOME_NONE;
}
int Away::presence(const HaState &s, uint32_t now) {
  if (!s.known || s.state == "unavailable" || s.state == "unknown") return HOME_NONE;
  int in = s.state == "home" || s.state == "on";
  int was = person;
  person = in;
  if (was < 0 || was == in) return HOME_NONE;
  return in ? back(now) : HOME_LEFT;
}

