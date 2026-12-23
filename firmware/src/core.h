// Cœur du compagnon, sans Arduino : lecture du fichier, jauges, choix des répliques, capteurs.
// Testé sur ordinateur (tests/test_core.cpp) et compilé tel quel pour la carte.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

#define EV_LIST(X) X(reveil) X(tape_douce) X(tapes_repetees) X(caresse) X(secoue) X(incline) X(face_contre_table) \
  X(pose_45) X(ignore_longtemps) X(tentative_evasion) X(batterie_faible) X(en_charge) X(deplacement_gps) X(notification) X(bonne_nuit) \
  X(bruit_fort) X(on_parle) X(calme) \
  X(bonjour) X(midi) X(bonsoir) X(soleil) X(pluie) X(orage) X(neige) X(froid) X(chaud)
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
struct HomeReaction { std::string id, expression, sound, move, text; };
struct HomeAction { std::string on, webhook, label; };   // on : « menu » ou un nom d'événement
struct HomeEntity { std::string id, name; };               // entité Home Assistant du panneau « Maison »
// Ce qu'on peut lui donner ou faire avec lui. cat : manger, boire, jeu. Les effets s'ajoutent aux jauges.
struct Care { std::string id, cat, name, expression, game, text; int faim, soif, bonheur, humeur, alcool, herbe; std::string boost; };
struct Companion {
  std::string id = "vide", name = "Compagnon", talk = "normal", view = "visage";
  float scale = 1;               // agrandissement des images à l'écran
  bool fade = true;              // fondu entre deux dessins (pas en pixel-art)
  uint16_t accent = 0x07FF, bg = 0;
  int start[3] = {50, 60, 30};   // confiance, humeur, évasion
  int dayCap = 10;
  std::vector<Expr> exprs;
  Reaction react[EV_COUNT];
  std::vector<Line> chatter;
  bool chat = false;             // conversation avec une IA
  std::string persona;
  bool home = false;             // Home Assistant activé
  std::string homeUrl;
  std::vector<HomeReaction> homeReactions;
  std::vector<HomeAction> homeActions;
  std::vector<HomeEntity> entities;
  HomeEntity progress;           // capteur en % (impression 3D...) affiché en anneau ; id vide = aucun
  const HomeReaction *homeReaction(const std::string &id) const;
  std::vector<Care> care;
  std::vector<std::string> drunk;   // ce qu'il dit quand il a trop bu
  std::vector<std::string> high;    // ce qu'il dit quand il plane
  std::vector<std::pair<std::string, std::string>> menu;   // bulles du menu principal (identifiant, nom), dans l'ordre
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

// Besoins : faim et soif montent avec le temps (100 = affamé, assoiffé), la bière monte puis redescend.
enum { BOOST_NONE, BOOST_RIRE, BOOST_DODO, BOOST_ENERGIE, BOOST_CALIN, BOOST_ETOURDI };
struct Needs { int faim = 20, soif = 20, bonheur = 70, alcool = 0; bool drunk = false; uint32_t seconds = 0; int herbe = 0; bool high = false; int boost = 0, boostLeft = 0; };
void needsTick(Needs &n, Mood &m, uint32_t seconds);
bool needsGive(Needs &n, Mood &m, const Care &c);        // false : il n'en veut pas (plus faim, plus soif)
const char *drunkExpr(uint32_t now);                     // expression au repos quand il a trop bu
const char *highExpr(uint32_t now);                      // ... quand il plane
const char *restExpr(const Needs &n, uint32_t now);      // expression au repos selon son état, ou nullptr

// Jeux. Même calcul dans studio/index.html.
enum { GAME_NONE, GAME_CATCH, GAME_GUESS, GAME_DANCE };
struct Game {
  int kind = GAME_NONE, round = 0, score = 0, x = 0, y = 0, look = 0;   // look : -1 gauche, 1 droite pendant la réponse
  uint32_t until = 0;
  std::string text, move;     // move : mouvement demandé par la dernière tape (danse)
  bool over = false;          // partie finie : les points sont à donner
};
int gameByName(const std::string &n);
void gameStart(Game &g, int kind, uint32_t now, uint32_t rnd);
void gameTap(Game &g, int px, int py, uint32_t now, uint32_t rnd);   // px, py : point touché sur l'écran (466 x 466)
void gameUpdate(Game &g, uint32_t now, uint32_t rnd);
void gameReward(const Game &g, Needs &n, Mood &m);

// Vie au repos : respiration, dérive, clignements, coups d'œil, petits sauts. Même calcul dans studio/index.html (life).
struct Life { int dx, dy; float sx, sy; bool blink; int glance; };   // glance : -1 gauche, 0 face, 1 droite
// Part (0 à 1) du dessin suivant à mêler au dessin courant, pour ne pas changer d'un coup.
float fadeAt(uint32_t since, uint32_t ms);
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

// Écoute, à partir du volume seul (rien n'est enregistré). rms : niveau d'un petit bloc de son (16 bits).
struct Ears {
  float floor = 100;            // bruit de fond, ajusté en continu
  uint32_t window = 0, lastSound = 0, loudAt = 0, voiceAt = 0;
  int heard = 0, blocks = 0;
  bool init = false, calmDone = false;
  int feed(float rms, uint32_t now);   // renvoie un Event ou -1
  void deaf(uint32_t now);             // la carte fait elle-même du bruit : on n'écoute pas
};

// Texte venu de la maison : on ne garde que ce que la police sait afficher (latin-1), sur une ligne, n caractères au plus.
std::string cleanText(const std::string &utf8, size_t n);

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
uint32_t crc32(const uint8_t *data, size_t n, uint32_t crc = 0);
bool keptBy(const std::string &list, const std::string &name);   // name est-il une des lignes de list ?

// ---------- menu en bulles. Même calcul dans studio/index.html (bubbleLayout). ----------
struct Spot { int x, y; };                                   // centre, en pixels de l'écran (466 x 466)
std::vector<Spot> bubbleLayout(int n);                       // 1 à 9 bulles, en nid d'abeille
int bubbleHit(const std::vector<Spot> &spots, int x, int y); // bulle touchée, ou -1

// ---------- entités Home Assistant ----------
struct HaState { bool known = false; std::string state, unit; };
HaState haParse(const std::string &json);                    // réponse de GET /api/states/<entité>
const char *haService(const std::string &id);                // « domaine/service » à appeler au toucher, "" = lecture seule
bool haOn(const HaState &s);                                 // allumé, ouvert, en lecture...
std::string haShort(const HaState &s);                       // valeur courte à écrire dans la bulle
int haPercent(const HaState &s);                             // 0 à 100, ou -1
struct Progress { int last = -1; bool feed(int percent); };  // true quand le travail suivi vient de finir

// ---------- heure et météo ----------
int periodEvent(int hour);                                   // EV_bonjour, EV_midi, EV_bonsoir ou -1
enum { SKY_NONE, SKY_SUN, SKY_CLOUD, SKY_RAIN, SKY_SNOW, SKY_STORM };
struct Weather { bool known = false; int sky = SKY_NONE; float temp = 0; };
Weather weatherParse(const std::string &json);               // réponse « current » d'Open-Meteo
int weatherEvent(const Weather &w);                          // événement à jouer, ou -1
const char *weatherName(int sky);
bool jsonNumber(const std::string &json, const char *key, float &out, size_t from = 0);
bool nmeaPosition(const std::string &line, float &lat, float &lon);   // trame « RMC » avec position

// ---------- conversation ----------
std::string jsonEscape(const std::string &s);                    // latin-1 déjà en UTF-8
std::string jsonString(const std::string &json, const char *key); // première valeur texte de cette clé, ou ""
std::string aiSystemPrompt(const Companion &c, const Mood &m, const Needs *needs = nullptr);
std::string aiBody(bool anthropic, const std::string &model, const std::string &system,
                   const std::vector<std::pair<std::string, std::string>> &history, const std::string &said);
void wavHeader(uint8_t *out44, size_t samples, int rate);        // mono 16 bits
int wavData(const uint8_t *wav, size_t n, size_t &from);         // fréquence et début du son, 0 si illisible
