// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Cœur du compagnon, sans Arduino : lecture du fichier, jauges, choix des répliques, capteurs.
// Testé sur ordinateur (tests/test_core.cpp) et compilé tel quel pour la carte.
#pragma once
// Langue de la carte : celle du compagnon (ligne « LG » de c.txt). TR choisit entre le texte français et l'anglais.
extern bool gEnglish;
inline const char *TR(const char *fr, const char *en) { return gEnglish ? en : fr; }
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
struct HomeRoom { std::string key, name; int first = 0, count = 0; };   // pièce : une diapo ; ses entités dans Companion::entities
// Ce qu'on peut lui donner ou faire avec lui. cat : manger, boire, jeu. Les effets s'ajoutent aux jauges.
struct Care { std::string id, cat, name, expression, game, text; int faim, soif, bonheur, humeur, alcool, herbe; std::string boost; std::string sound; };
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
  std::vector<HomeEntity> entities;      // d'abord celles « partout », puis celles de chaque pièce
  std::vector<HomeRoom> rooms;
  int looseEntities() const { return rooms.empty() ? (int)entities.size() : rooms[0].first; }
  std::string progressState;     // capteur d'état de l'imprimante (facultatif)
  HomeEntity progress;           // capteur en % (impression 3D...) affiché en anneau ; id vide = aucun
  std::string progressTime;      // capteur du temps restant (facultatif)
  HomeEntity room;               // température d'une pièce, pour le point du matin (facultatif)
  struct Tier { std::string expression = "content", move = "immobile"; std::vector<std::string> lines; };
  Tier bond[4];                  // ce que débloquent les niveaux de complicité 2 à 5
  const HomeReaction *homeReaction(const std::string &id) const;
  std::string todo, calendar;    // liste de courses et agenda de Home Assistant (facultatifs)
  struct Watch { std::string id; char op = '='; std::string value; int minutes = 0; std::string text; };
  std::vector<Watch> watches;    // il prévient quand la condition tient
  struct Reminder { int at = -1, every = 0, day = 0; std::string expression, text; };   // at : minute du jour ; day : 1 lundi ... 7, 0 tous
  std::vector<Reminder> reminders;
  bool meet = false;             // saluer un autre compagnon proche
  // cadran de la montre (ligne F) : positions dans la scène de 466 x 544
  struct Face { bool on = true, front = false, pile = true; int x = 233, y = 272, size = 230, opacity = 45; uint16_t color = 0xFFFF; int away = 0; } face;
  struct Behave { int rock = 2, dance = 2, slide = 2, sulk = 6, routine = 1, dream = 1, season = 1, journal = 1, costume = 1, weekday = 1; } behave;   // 0 = coupé ; sensibilité 1 à 3 ; sulk en heures
  struct Date { int month = 1, day = 1; std::string label; };
  std::vector<Date> dates;
  int alarmAt = 420, alarmDays = 0;        // réveil : minute du jour ; 0 coupé, 1 tous les jours, 2 en semaine
  std::vector<std::string> jokes;
  std::vector<std::pair<std::string, std::string>> riddles;
  std::string night, person;     // lumière du soir, et personne (présence) dans Home Assistant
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
const char *needLine(const Needs &n);                     // ce qu'il réclame (faim, soif, ennui), ou nullptr
int restLevel(int hour, const Needs &n);                  // posture au repos : 0 debout, 1 assis, 2 couché
const char *restExpr(const Needs &n, uint32_t now);      // expression au repos selon son état, ou nullptr

// Jeux. Même calcul dans studio/index.html.
enum { GAME_NONE, GAME_CATCH, GAME_GUESS, GAME_DANCE, GAME_MAZE, GAME_RPS, GAME_DIE, GAME_COIN, GAME_SIMON, GAME_BALL, GAME_PARROT, GAME_SEEK };   // les deux derniers : des activités, pas des parties
struct Game {
  int kind = GAME_NONE, round = 0, score = 0, x = 0, y = 0, look = 0;   // look : -1 gauche, 1 droite pendant la réponse
  uint32_t until = 0;
  std::string text, move;     // move : mouvement demandé par la dernière tape (danse)
  bool over = false;          // partie finie : les points sont à donner
  float bx = 233, by = 340;   // labyrinthe : la bille (lui), en pixels de l'écran
  std::string seq;            // Simon : la suite de zones, '0' à '3'
  int beep = 0;               // Simon : note à jouer (1 à 4), remise à 0 par l'appelant
  bool showing = false;       // Simon : c'est lui qui montre
  uint32_t flash = 0;         // Simon : fin de l'éclair de la zone touchée
};
int gameByName(const std::string &n);
void gameStart(Game &g, int kind, uint32_t now, uint32_t rnd);
void gameTap(Game &g, int px, int py, uint32_t now, uint32_t rnd);   // px, py : point touché sur l'écran (466 x 466)
void gameUpdate(Game &g, uint32_t now, uint32_t rnd);
void gameShake(Game &g, uint32_t now, uint32_t rnd);                 // secoué : il montre sa main, lance le dé ou la pièce
const char *rpsName(int i);                                          //                               // boutons en (137, 233 ou 329 ; 356)
void gameReward(const Game &g, Needs &n, Mood &m);

// Labyrinthe : on le fait rouler en penchant la carte (ou du doigt) jusqu'à l'étoile. 3 tableaux, 60 secondes.
struct Wall { int x, y, w, h; };
struct MazeLevel { int sx, sy, gx, gy, walls; Wall wall[3]; };
extern const MazeLevel MAZE[3];
void mazeMove(Game &g, float dx, float dy, uint32_t now);   // déplacement demandé, en pixels

// Vie au repos : respiration, dérive, clignements, coups d'œil, petits sauts. Même calcul dans studio/index.html (life).
struct Life { int dx, dy; float sx, sy; bool blink; int glance; };   // glance : -1 gauche, 0 face, 1 droite
// Part (0 à 1) du dessin suivant à mêler au dessin courant, pour ne pas changer d'un coup.
float fadeAt(uint32_t since, uint32_t ms);
Life lifeAt(uint32_t now);

// Positions et déplacements à l'écran (portrait et corps entier). Même calcul dans studio/index.html (wander, moveAt).
struct Wander { float x; bool walking, left; std::string act; };
const uint32_t MOMENT_MS = 150000;       // un « moment » de sa vie : même place, même posture
Wander wanderAt(const std::string &view, uint32_t now, int rest = 0);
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
// Portrait tiré du corps entier : facteur d'agrandissement et place du haut du personnage, calculés d'après
// l'image au repos (cadre de cw de large ; partie dessinée en x, y, w, h).
struct BustFrame { float k, cx, top; };               // cx, top : milieu et haut du personnage dans le cadre
static const int BUST_TOP = 56;                       // place du haut de la tête à l'écran
BustFrame bustFrame(int cw, int x, int y, int w, int h);
struct Spot { int x, y; };                                   // centre, en pixels de l'écran (466 x 466)
std::vector<Spot> bubbleLayout(int n);                       // 1 à 10 bulles, en nid d'abeille
int bubbleHit(const std::vector<Spot> &spots, int x, int y); // bulle touchée, ou -1

// ---------- entités Home Assistant ----------
struct HaState { bool known = false; std::string state, unit; };
HaState haParse(const std::string &json);                    // réponse de GET /api/states/<entité>
const char *haService(const std::string &id);                // « domaine/service » à appeler au toucher, "" = lecture seule
bool haOn(const HaState &s);                                 // allumé, ouvert, en lecture...
std::string haShort(const HaState &s);                       // valeur courte à écrire dans la bulle
int haPercent(const HaState &s);                             // 0 à 100, ou -1
// état d'un travail (imprimante) : mots des intégrations Bambu Lab, Klipper (Moonraker), OctoPrint...
enum { JOB_UNKNOWN, JOB_ACTIVE, JOB_PAUSED, JOB_DONE, JOB_FAILED, JOB_IDLE };
int jobState(const HaState &s);
int jobPercent(int percent, int job);                        // % à afficher, ou -1 quand rien n'est en cours
enum { JOB_EV_NONE, JOB_EV_DONE, JOB_EV_STOPPED };
struct Progress { int last = -1; bool seen = false, active = false; int feed(int percent, int job); };   // signale la fin ou l'arrêt

int jobMinutes(const HaState &s);                            // temps restant en minutes, ou -1
std::string durationText(int minutes, bool spoken = false);   // « 1 h 20 », « 45 min » ; spoken : en toutes lettres

// ---------- minuteur, à la minute près ----------
struct Countdown {
  int minutes = 10;                      // durée réglée, 1 à 180
  bool running = false, ringing = false;
  uint32_t end = 0, rang = 0;            // fin prévue ; début de la sonnerie
  float turned = 0;                      // degrés pas encore convertis en minutes
  void add(int delta);                   // change la durée réglée
  void turn(float degrees);              // tour du doigt sur le bord : 6° = 1 minute
  void start(uint32_t now);
  void stop();
  int left(uint32_t now) const;          // secondes restantes
  bool tick(uint32_t now);               // vrai une seule fois, quand le temps est écoulé
};
float dialAngle(int x0, int y0, int x1, int y1);   // angle parcouru autour du centre, en degrés (sens horaire : positif)
std::string clockText(int seconds);                // « 9:05 », « 1:02:00 »

// ---------- complicité : elle monte avec les jours passés ensemble et ne redescend jamais ----------
struct Bond {
  int points = 0, day = -1, today = 0;
  int level() const;                     // 1 à 5
  bool add(int n, int dayNow);           // 10 points par jour au plus ; vrai si un niveau est franchi
};

// ---------- commandes à la voix (ou tapées) : comprises par la carte, sans IA ----------
enum { CMD_NONE, CMD_TIMER, CMD_TIMER_STOP, CMD_PRINT, CMD_ON, CMD_OFF, CMD_FOCUS, CMD_FOCUS_STOP, CMD_SHOP, CMD_AGENDA, CMD_PARK, CMD_CAR, CMD_DAY, CMD_HOME_HERE, CMD_NOTE, CMD_NOTES,
       CMD_JOKE, CMD_RIDDLE, CMD_DIE, CMD_COIN, CMD_STEPS, CMD_ALARM, CMD_ALARM_STOP, CMD_LAMP, CMD_COUNTDOWN,
       CMD_LEVEL, CMD_BREATH, CMD_COUNTER, CMD_MESSAGE, CMD_FIND, CMD_BALL };
// QR codes à montrer : texte à encoder pour un réseau Wi-Fi, ou pour un lien tapé sans « https:// ».
std::string wifiQr(const std::string &ssid, const std::string &pass);
std::string linkQr(const std::string &text);

struct Command { int kind = CMD_NONE, minutes = 0, entity = -1; std::string item; };
std::string plainWords(const std::string &utf8);   // minuscules, sans accents ni ponctuation
Command parseCommand(const std::string &said, const std::vector<HomeEntity> &entities);
std::string haSetService(const std::string &id, bool on);   // « domaine/service » pour allumer ou éteindre, "" = impossible

// ---------- souvenirs ----------
// Sa vie derrière l'écran : des occupations qui s'enchaînent (il y va, il la fait, il conclut, il souffle).
// Même calcul dans studio/index.html (lifeStep).
struct Routine { int scene = -1, prev = -1, count = 0, offer = 0; uint32_t at = 0, walkMs = 0, busyMs = 0, pauseMs = 0; float from = 0, to = 0; bool arrived = false, ended = false; };
struct Living {
  float x = 0; bool walking = false, left = false;
  const char *expression = nullptr, *pose = "";      // ce qu'il montre pendant l'occupation
  bool arrive = false;                               // il vient d'arriver : dire `line` et faire `move`
  const char *line = "", *move = "immobile";
  int offer = 0;                                     // avec arrive : 1 jeu, 2 blague, 3 devinette, 4 manger, 5 boire, 6 jouer
};
// talk : 0 discret, 1 normal, 2 bavard. have : 1 jeux, 2 blagues, 4 devinettes. need : 0, ou 4 faim, 5 soif, 6 ennui.
Living lifeStep(Routine &l, uint32_t now, int hour, int rest, int need, int talk, int have, uint32_t rnd);
int needKind(const Needs &n);
struct Memory { int seen = -1, mealDay = -1, playDay = -1; char meal[24] = "", game[24] = ""; };
int civilDay(int year, int month, int day);        // jours depuis 1970 : deux dates se soustraient
void memoryNote(Memory &m, const Care &c, int today);
std::string memoryLine(const Memory &m, int today, uint32_t rnd);   // "" s'il n'y a rien à raconter
std::string missedLine(const Memory &m, int today);                 // après au moins deux jours sans le toucher

// ---------- rappels : boire, pause, poubelles... ----------
struct ReminderState { int day = -1, last = -1; };        // dernier jour (heure fixe) et dernière minute (périodique)
bool reminderDue(const Companion::Reminder &r, ReminderState &s, int today, int minute);

// ---------- concentration : 4 fois 25 minutes de travail et 5 de pause ----------
enum { FOCUS_NONE, FOCUS_BREAK, FOCUS_WORK, FOCUS_DONE };
struct Focus {
  bool running = false, rest = false;
  int round = 0;                         // 1 à 4
  uint32_t end = 0;
  void start(uint32_t now);
  void stop() { running = false; }
  int tick(uint32_t now);                // ce qui vient de commencer
  int left(uint32_t now) const;
};

// ---------- surveillances de la maison ----------
struct Watching { uint32_t since = 0; bool said = false; };
bool watchFeed(Watching &w, const Companion::Watch &rule, const HaState &s, uint32_t now);   // vrai : à annoncer maintenant

// ---------- agenda : l'entité calendrier de Home Assistant donne l'événement en cours ou le prochain ----------
struct Appointment { bool known = false; int day = 0, minute = 0; std::string title; };
Appointment appointmentParse(const std::string &json);
std::string appointmentLine(const Appointment &a, int today);
bool appointmentSoon(const Appointment &a, int today, int minute);      // dans le quart d'heure

// ---------- voiture garée ----------
struct Place { float lat = 0, lon = 0; bool known = false; };
float distanceM(const Place &a, const Place &b);
float bearingDeg(const Place &a, const Place &b);                       // 0 = nord, 90 = est
std::string carLine(const Place &me, const Place &car, float course);   // course < 0 : on ne marche pas
float nmeaCourse(const std::string &line);                              // cap en degrés, ou -1

// ---------- vivant : bercement, rythme, petites occupations, rêves ----------
struct Rocking {
  int level = 2;                         // sensibilité, 1 à 3                         // balancement doux et régulier
  float mean = 0;
  bool init = false;
  int side = 0, swings = 0;
  uint32_t since = 0;
  bool feed(float x, float y, float z, uint32_t now);   // vrai tant qu'on le berce
};
// Tapes rapprochées : renvoie 1, 2, 3... tant qu'elles se suivent. Une seule tape n'agit pas sur lui.
struct Taps {
  int n = 0;
  uint32_t last = 0;
  int feed(uint32_t now);
  void reset() { n = 0; }
};
// Ce qu'envoie le téléphone (protocole « Bangle.js » de Gadgetbridge), une ligne à la fois.
enum { PH_NONE, PH_NOTIFY, PH_GONE, PH_CALL, PH_CALL_END, PH_TIME, PH_FIND, PH_TRACK, PH_PLAY, PH_EVENT, PH_EVENT_GONE, PH_WEATHER, PH_NAV, PH_NAV_END, PH_GPS, PH_ALARM };
struct PhoneMsg {
  int kind = PH_NONE;
  long id = 0;
  std::string app, title, body;                 // appel : title = qui appelle ; PH_FIND : on = sonner
  long long time = 0;                           // PH_TIME : secondes, déjà à l'heure locale
  bool on = false;                              // PH_PLAY : en lecture ; PH_FIND : sonner ; PH_NOTIFY : réponse possible
  std::string tel;                              // numéro, pour répondre à un SMS
  double a = 0, b = 0;                          // météo : température °C ; GPS : latitude, longitude
  int code = 0, hour = 0, minute = 0, days = 0; // ciel (SKY_*) ; réveil : heure et jours (0 coupé, 1 tous, 2 semaine)
};
// Les rendez-vous du téléphone : les dix prochains, et un rappel dix minutes avant.
struct PhoneEvent { long id; long long at; std::string title; bool told; };
struct PhoneAgenda {
  std::vector<PhoneEvent> list;                 // du plus proche au plus lointain ; heures locales
  void put(long id, long long at, const std::string &title, long long now);
  void remove(long id);
  const PhoneEvent *due(long long now);         // à annoncer maintenant, une seule fois
  const PhoneEvent *next(long long now) const;
};
// « Tu oublies ton téléphone ? » : la liaison était établie et reste coupée une minute.
struct LinkWatch {
  uint32_t since = 0, lost = 0;
  bool was = false, armed = false;
  bool feed(bool linked, uint32_t now);
};
std::string distanceText(const std::string &d);  // « 350 m », « 1.2 km »
PhoneMsg phoneParse(const std::string &line);
std::string phoneLine(const PhoneMsg &m, bool showText);   // ce qu'il annonce
struct Beat {
  int level = 2;                         // sensibilité, 1 à 3                            // coups réguliers au micro : de la musique
  float floor = 100;
  bool high = false, init = false;
  uint32_t last = 0, gap = 0;
  int count = 0;
  bool feed(float rms, uint32_t now);    // vrai tant que le rythme tient
};
struct Activity { const char *expression, *move, *line; };
Activity activityFor(int hour, uint32_t rnd);             // ce qu'il fait de lui-même selon l'heure (line peut être vide)
std::string dreamLine(const Memory &m, uint32_t rnd);

// ---------- heure et météo ----------
int periodEvent(int hour);                                   // EV_bonjour, EV_midi, EV_bonsoir ou -1
enum { SKY_NONE, SKY_SUN, SKY_CLOUD, SKY_RAIN, SKY_SNOW, SKY_STORM };
struct Weather { bool known = false; int sky = SKY_NONE; float temp = 0; };
Weather weatherParse(const std::string &json);               // réponse « current » d'Open-Meteo
int weatherEvent(const Weather &w);                          // événement à jouer, ou -1
const char *weatherName(int sky);
// Point du matin : météo, température d'une pièce, impression. "" s'il n'y a rien à dire.
std::string morningLine(const Weather &w, const std::string &room, const HaState &temp, const std::string &print);
bool jsonNumber(const std::string &json, const char *key, float &out, size_t from = 0);
bool nmeaPosition(const std::string &line, float &lat, float &lon);   // trame « RMC » avec position

// ---------- conversation ----------
bool versionNewer(const std::string &a, const std::string &b);   // "0.10.0" après "0.9.1" (le texte après les chiffres est ignoré)
std::string jsonEscape(const std::string &s);                    // latin-1 déjà en UTF-8
std::string jsonString(const std::string &json, const char *key); // première valeur texte de cette clé, ou ""
std::string aiSystemPrompt(const Companion &c, const Mood &m, const Needs *needs = nullptr);
std::string aiBody(bool anthropic, const std::string &model, const std::string &system,
                   const std::vector<std::pair<std::string, std::string>> &history, const std::string &said);
void wavHeader(uint8_t *out44, size_t samples, int rate);        // mono 16 bits
int wavData(const uint8_t *wav, size_t n, size_t &from);         // fréquence et début du son, 0 si illisible

// ---------- petits mots : laissés depuis le téléphone ou la maison, un par ligne, 5 au plus ----------
bool noteAdd(std::string &box, const std::string &text);
std::string noteTake(std::string &box);                    // le plus ancien, ou ""
int noteCount(const std::string &box);

// ---------- dates qui comptent ----------
int daysUntil(int month, int day, int year, int m, int d);      // jours jusqu'au prochain « jour/mois »
std::string dateLine(const std::vector<Companion::Date> &dates, int year, int month, int day, bool *today = nullptr);   // à 7 jours ou moins

// ---------- fêtes de saison ----------
enum { SEASON_NONE, SEASON_XMAS, SEASON_HALLOWEEN };
int seasonOf(int month, int day);
int costumeFor(int choice, int season);      // choix : 0 jamais, 1 selon la saison, 2 Noël, 3 Halloween -> saison à porter
const char *seasonLine(int season, uint32_t rnd);

// ---------- réveil, compte à rebours, humeur du jour ----------
int weekdayOf(int today);                                              // jours depuis 1970 -> 0 dimanche ... 6 samedi
bool alarmDue(int at, int days, int today, int minute, int &rungDay);  // vrai une fois, à l'heure
std::string alarmText(int at, int days);
std::string countdownLine(const std::vector<Companion::Date> &dates, int year, int month, int day, int within = 400);   // « J-3 : vacances »
const char *weekdayLine(int weekday, uint32_t rnd, int &delta);        // delta : ce que ça fait à son humeur

// ---------- podomètre : des à-coups réguliers. Les cinq premiers confirment qu'on marche. ----------
struct Pedometer {
  float avg = 1;
  bool init = false, up = false;
  uint32_t last = 0;
  int run = 0;
  int feed(float magnitude, uint32_t now);      // pas à ajouter (0, 1 ou 5)
  bool walking(uint32_t now) const { return run >= 5 && now - last < 2500; }
};
const char *stepMilestone(int before, int after);      // « 1000 pas ! » en franchissant un palier, ou nullptr

// ---------- niveau à bulle, respiration, chaud-froid ----------
void levelAngles(float x, float y, float z, float &ax, float &ay);     // inclinaison en degrés, carte posée à plat
static const uint32_t BREATH_MS = 120000;                              // deux minutes
void breathAt(uint32_t ms, bool &inhale, float &size);                 // 4 s d'inspiration, 6 s d'expiration ; size de 0 à 1
struct Seek {
  Place spot;
  bool armed = false, found = false;    // armé : on s'est assez éloigné pour chercher
  float last = -1;
  const char *feed(const Place &here);  // ce qu'il dit, ou nullptr s'il n'y a rien de neuf
};

// début de la voix dans un enregistrement (on garde un dixième de seconde avant)
size_t voiceStart(const int16_t *s, size_t n);

// ---------- journal de la journée ----------
struct DayLog { int day = -1, meals = 0, drinks = 0, games = 0, strokes = 0, focus = 0, naps = 0; };
void dayRoll(DayLog &log, int today);                      // un nouveau jour : on repart de zéro
std::string journalLine(const DayLog &log);

// ---------- départ et retour à la maison ----------
enum { HOME_NONE, HOME_LEFT, HOME_BACK };
struct Away {
  bool away = false, wifiSeen = false;
  int far = 0, near = 0, person = -1;
  uint32_t lost = 0, welcomed = 0;
  int gps(const Place &here, const Place &home, uint32_t now);   // 3 positions de suite pour y croire
  int wifi(bool connected, uint32_t now);                        // retour après 30 minutes sans le Wi-Fi
  int presence(const HaState &s, uint32_t now);                  // personne Home Assistant : home / not_home
  int back(uint32_t now);                                        // un seul accueil par demi-heure
};

