// Cœur du compagnon, sans Arduino : lecture du fichier, jauges, choix des répliques, capteurs.
// Testé sur ordinateur (tests/test_core.cpp) et compilé tel quel pour la carte.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

#define EV_LIST(X) X(reveil) X(tape_douce) X(tapes_repetees) X(caresse) X(secoue) X(incline) X(face_contre_table) \
  X(pose_45) X(ignore_longtemps) X(tentative_evasion) X(batterie_faible) X(en_charge) X(deplacement_gps) X(notification) X(bonne_nuit)
enum Event {
#define X(n) EV_##n,
  EV_LIST(X)
#undef X
  EV_COUNT
};
extern const char *const EVENT_NAMES[EV_COUNT];
int eventByName(const std::string &n);

struct Expr { std::string name, effect; int ms = 600; std::vector<std::string> frames; bool loop = true; };
struct Line { int level; std::string when, text; };
struct Reaction { std::string expression = "neutre", sound = "none", move = "immobile"; std::vector<Line> lines; int d[3] = {0, 0, 0}; int last = -1; };
struct Companion {
  std::string id = "vide", name = "Compagnon", talk = "normal", view = "visage";
  float scale = 1;               // agrandissement des images à l'écran
  uint16_t accent = 0x07FF, bg = 0;
  int start[3] = {50, 60, 30};   // confiance, humeur, évasion
  int dayCap = 10;
  std::vector<Expr> exprs;
  Reaction react[EV_COUNT];
  std::vector<Line> chatter;
  int lastChatter = -1;
  const Expr *expr(const std::string &n) const;
};
bool companionParse(const std::string &text, Companion &c);

struct Mood { int g[3] = {50, 60, 30}; int dayGain = 0; int day = -1; };
void moodApply(Mood &m, const Companion &c, int ev, int day);
const char *pickLine(Companion &c, int ev, int trust, uint32_t rnd);
const char *pickChatter(Companion &c, int hour, int trust, uint32_t rnd);
uint32_t chatterDelayMs(const std::string &talk);
uint32_t ignoreDelayMs(const std::string &talk);

// Vie au repos : respiration, dérive, clignements, coups d'œil, petits sauts. Même calcul dans studio/index.html (life).
struct Life { int dx, dy; float sx, sy; bool blink; int glance; };   // glance : -1 gauche, 0 face, 1 droite
Life lifeAt(uint32_t now);

// Positions et déplacements à l'écran (portrait et corps entier). Même calcul dans studio/index.html (wander, moveAt).
struct Wander { float x; bool walking, left; std::string act; };
Wander wanderAt(const std::string &view, uint32_t now);
struct Move { float x, y, zoom; bool left, walking; std::string pose; };
Move moveAt(const std::string &move, uint32_t ms);      // ms depuis le début de la réaction

// Mouvements, à partir de l'accéléromètre (en g). « up » = direction mesurée quand la carte est à plat, écran vers le haut.
struct Motion {
  float up[3] = {0, 0, 1};
  float g[3] = {0, 0, 1}, rest[3] = {0, 0, 1};
  bool init = false;
  int jolts = 0;
  uint32_t lastJolt = 0, downSince = 0, standSince = 0, tiltSince = 0, quietUntil = 0;
  bool downDone = false, standDone = false;
  int feed(float x, float y, float z, uint32_t now);   // renvoie un Event ou -1
};

// Trame NMEA « RMC » : vitesse en km/h, ou -1 (pas de position, autre trame, somme fausse).
float nmeaSpeedKmh(const std::string &line);

// Paquet « CPK1 » envoyé par le téléphone : une suite de fichiers, lue au fil de l'eau.
struct CpkSink {
  virtual bool open(const std::string &name, uint32_t size) = 0;
  virtual bool write(const uint8_t *data, size_t n) = 0;
  virtual bool close() = 0;
};
struct CpkReader {
  int step = 0;                 // 0 en-tête, 1 longueur du nom, 2 nom, 3 taille, 4 données, 5 fini, 6 erreur
  std::string buf, name;
  uint32_t left = 0, files = 0;
  bool feed(const uint8_t *data, size_t n, CpkSink &out);   // false = paquet refusé
  bool done() const { return step == 5; }
};
bool cpkNameOk(const std::string &name);
