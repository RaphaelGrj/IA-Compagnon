// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Compagnon — capteurs, écran tactile, batterie et GPS déclenchent des événements ; le compagnon réagit
// avec une expression, un son et une réplique. Tout son contenu vient de /c.txt et /s/*.spr (Studio).
#include <Wire.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <Preferences.h>
#include "phone.h"
#ifndef BOARD_WATCH
#include "TouchDrvCSTXXX.hpp"
#endif
#include "SensorPCF85063.hpp"
#include "SensorQMI8658.hpp"
#include "app.h"
#include "splash.h"
#include "version.h"
#include "storage.h"

#ifdef BOARD_WATCH
Arduino_DataBus *bus = new Arduino_ESP32SPI(PIN_LCD_DC, PIN_LCD_CS, PIN_LCD_SCLK, PIN_LCD_MOSI);
WatchPanel *panel = new WatchPanel(bus, PIN_LCD_RST, 0, true, 240, 280, 0, 20, 0, 20);
WatchCanvas *canvas = new WatchCanvas(panel);
static WatchTouch touch;
static uint32_t asideAt = 0;           // il se pousse pour laisser voir l'heure
static float asideNow(uint32_t now) {
  uint32_t t = now - asideAt;
  float k = !asideAt || t > 5700 ? 0 : t < 350 ? t / 350.0f : t < 5350 ? 1 : (5700 - t) / 350.0f;
  return k * k * (3 - 2 * k);
}
#else
Arduino_DataBus *bus = new Arduino_ESP32QSPI(PIN_LCD_CS, PIN_LCD_SCLK, PIN_LCD_D0, PIN_LCD_D1, PIN_LCD_D2, PIN_LCD_D3);
Arduino_CO5300 *panel = new Arduino_CO5300(bus, PIN_LCD_RST, 0, W, H, LCD_COL_OFFSET, 0, 0, 0);
Arduino_Canvas *canvas = new Arduino_Canvas(W, H, panel);

static TouchDrvCST92xx touch;
#endif
static SensorPCF85063 rtc;
static SensorQMI8658 imu;
static Preferences prefs;
static Companion comp;
static Mood mood;
static Needs needs;
static Game game;
static Countdown timer;                // minuteur réglé à la minute
static Bond bond;                      // complicité, gardée en mémoire
static bool flipped = false;           // endormi parce qu'on l'a posé face contre table
static Memory memo;                    // souvenirs : dernier repas, dernier jeu, dernière visite
static int today = 0;                  // jours depuis 1970, 0 sans horloge
static int fingerX = 0;                // où est le doigt, et quand il a touché l'écran en dernier
static uint32_t fingerAt = 0;
static std::string shownItem;          // objet qu'il est en train de consommer
static Focus focus;                    // concentration : 4 fois 25 + 5 minutes
static uint32_t napUntil = 0;          // somme : on l'a bercé
static bool sulking = false;           // il boude : on l'a oublié trop longtemps
static uint32_t lastCare = 0;          // dernier geste envers lui
static uint32_t danceUntil = 0;        // il entend de la musique
static bool zen = false;               // mode zen : il bouge et parle beaucoup moins
static bool wantDance(uint32_t now) {  // une petite danse de 6 s, puis pas avant cinq minutes
  static uint32_t last = 0;
  if (zen || (last && now - last < 300000u)) return false;
  last = now; danceUntil = now + 6000;
  return true;
}
static uint32_t sleptAt = 0;           // début du « Dormir », pour les rêves
static struct { int index = -1, count = 0; uint32_t at = 0; } nag;   // rappel en attente de deux tapes
static ReminderState remindState[8];
static Watching watching[8];
static Place here, car;                // position GPS, et voiture garée
static float course = -1;              // cap, quand on marche
static float slideX = 0, slideY = 0;   // il glisse quand on penche la carte
static std::string notes;              // petits mots en attente, un par ligne
static DayLog dayLog;                  // ce qu'on a fait aujourd'hui
static Away away;                      // départ et retour
static Place home;                     // « chez moi » : reste dans la carte
static float accX = 0, accY = 0, accZ = 1, baseX = 0, baseY = 0;   // dernière mesure ; position au début du labyrinthe
static float micNow = 0;               // niveau sonore (diagnostic)
static int monthNow = 0, dateNow = 0, yearNow = 0, season = SEASON_NONE;
static uint32_t partyUntil = 0;        // confettis d'un jour de fête
// Le choix fait sur la carte vaut tant que celui du Studio ne change pas.
static int costumeChoice() { return prefs.getInt("costStu", -1) == comp.behave.costume ? prefs.getInt("costume", comp.behave.costume) : comp.behave.costume; }
static void saveLog() { prefs.putBytes("jour", &dayLog, sizeof dayLog); }
// ---------- réveil, veilleuse, devinette, pas ----------
static uint32_t alarmSince = 0;        // il sonne depuis
static int alarmRung = 0;              // dernier jour où il a sonné
static uint32_t lampUntil = 0;         // veilleuse allumée jusqu'à
static uint32_t riddleAt = 0;          // quand donner la réponse
static std::string riddleAnswer;
static Pedometer pedometer;
static int steps = 0, stepDay = 0;
static bool stepsDirty = false;
// Le réglage fait sur la carte (ou à la voix) vaut tant que celui du Studio ne change pas.
static int alarmStudio() { return comp.alarmAt * 4 + comp.alarmDays; }
static int alarmAt() { return prefs.getInt("alStu", -1) == alarmStudio() ? prefs.getInt("alAt", comp.alarmAt) : comp.alarmAt; }
static int alarmDays() { return prefs.getInt("alStu", -1) == alarmStudio() ? prefs.getInt("alDays", comp.alarmDays) : comp.alarmDays; }
static void setAlarm(int at, int days) {
  prefs.putInt("alAt", ((at % 1440) + 1440) % 1440); prefs.putInt("alDays", days); prefs.putInt("alStu", alarmStudio()); prefs.putInt("alDay", 0); alarmRung = 0;
}
static std::string stepsLine() { return stepDay == today && steps ? std::to_string(steps) + TR(" pas aujourd'hui.", " steps today.") : TR("Aucun pas pour l'instant aujourd'hui.", "No steps yet today."); }
static std::string countLine() {
  if (!yearNow) return TR("Je n'ai pas encore l'heure.", "I don't have the time yet.");
  std::string line = countdownLine(comp.dates, yearNow, monthNow, dateNow);
  return line.empty() ? TR("Aucune date enregistrée.", "No date saved.") : line;
}
static std::string joke() { return comp.jokes.empty() ? TR("Je n'ai plus de blague en stock.", "I'm out of jokes.") : comp.jokes[esp_random() % comp.jokes.size()]; }
static std::string riddle(uint32_t now) {
  if (comp.riddles.empty()) return TR("Je n'ai pas de devinette.", "I have no riddle.");
  const auto &r = comp.riddles[esp_random() % comp.riddles.size()];
  riddleAnswer = r.second; riddleAt = now + 7000;
  return r.first;
}
// ---------- niveau, respiration, compteur ; perroquet et message vocal ; chaud-froid ; « où es-tu ? » ----------
enum { M_NONE, M_LEVEL, M_BREATH, M_COUNTER, M_CALL, M_NAV, M_QR };                  // écrans à part : il ne réagit plus au reste
static int mode = M_NONE, counter = 0;
static bool telOn = false, telText = false;                       // Bluetooth, et montrer le texte des messages
static uint32_t telPin = 0, callAt = 0;
static bool callQuiet = false;
static uint32_t telRing = 0;                                     // on fait sonner le téléphone : arrêt tout seul
static std::string caller;
static std::vector<PhoneMsg> inbox;                              // cinq notifications au plus, en attente
static bool telForget = true, telGps = false;                    // alerte d'oubli, GPS du téléphone
static PhoneAgenda agenda;
static LinkWatch linkWatch;
static PhoneMsg nav, replyTo;                                    // le guidage en cours ; la notification à laquelle répondre
static bool navOpen = false, navClosed = false, playing = false, gpsAsked = false;
static std::string track, trackTold;
static uint32_t replyUntil = 0, telWeatherAt = 0, lastFix = 0;
static Weather telWeather;
static int telZone = 0, stepsSent = 0;                           // décalage horaire en secondes
static const char *reply4(int i) {
  static const char *const FR[] = {"J'arrive", "Je te rappelle", "Ok !", "Pas maintenant"}, *const EN_[] = {"On my way", "I'll call you", "OK!", "Not now"};
  return (gEnglish ? EN_ : FR)[i & 3];
}
static Weather weatherNow() {                                    // le Wi-Fi d'abord, sinon le téléphone
  Weather w = netWeather();
  return !w.known && telWeatherAt && millis() - telWeatherAt < 10800000u ? telWeather : w;
}
static void phoneJson(const std::string &body) { phoneSend("{" + body + "}"); }
static uint32_t modeAt = 0;
static float levelX = 0, levelY = 0, zeroX = 0, zeroY = 0;     // inclinaison lissée et « zéro » choisi d'une tape
enum { R_NONE, R_PARROT, R_MESSAGE };
static int recording = R_NONE;
static bool voiceWaiting = false;                              // un message vocal l'attend
static const char *const VOICE_FILE = "/vocal.pcm";
static Seek seek;
static bool seeking = false;
static uint32_t seekAt = 0, findUntil = 0;
static bool noteKeep(const std::string &text) {
  if (!noteAdd(notes, text)) return false;
  prefs.putString("mots", notes.c_str());
  return true;
}
static Motion motion;
static bool hasTouch = false, hasRtc = false, hasImu = false;
static int volume = 3, bright = 6, talk = 1, sleepIdx = 3;      // son 0 à 5, lumière 1 à 10
static const int SLEEPS[] = {0, 1, 2, 3, 5, 10, 15, 30, 60};      // veille après x minutes sans interaction (0 : jamais)
static const int SLEEP_COUNT = sizeof SLEEPS / sizeof *SLEEPS;
static bool asleep = false;                                       // « Dormir » : ne pas déranger
static const char *const TALKS[] = {"discret", "normal", "bavard"};
static Routine vie;                       // son occupation du moment
static int offer = 0;                  // ce qu'il propose : deux tapes pour dire oui
static uint32_t offerUntil = 0;

static std::string shownExpr = "neutre", shownText;
static std::string shownMove = "immobile";
static uint32_t shownFrom = 0, shownUntil = 0, lastActivity = 0, screenUntil = 0, nextChatter = 0, lastIgnore = 0, lastMoodSave = 0;
static bool moodDirty = false, screenOn = true, menu = false, gpsSeen = false;

// ---------- heure (réglée par le Studio, gardée par l'horloge de la carte) ----------
static int hourNow = -1, minuteNow = 0, dayNow = 0;
static void readClock() {
  if (!hasRtc) return;
  RTC_DateTime d = rtc.getDateTime();
  if (d.getYear() < 2025) { hourNow = -1; return; }
  hourNow = d.getHour(); minuteNow = d.getMinute(); dayNow = d.getYear() * 400 + d.getMonth() * 31 + d.getDay();
  today = civilDay(d.getYear(), d.getMonth(), d.getDay());
  yearNow = d.getYear(); monthNow = d.getMonth(); dateNow = d.getDay(); dayRoll(dayLog, today);
}

static void setScreen(bool on) {
  screenOn = on;
  panel->setBrightness(!on ? 0 : asleep ? 40 : 15 + bright * 24);
}

static void say(const char *text, const std::string &expression, uint32_t now);
// Ce qu'on fait avec lui fait monter la complicité ; on fête chaque niveau.
static void closer(int points) {
  if (!bond.add(points, dayNow)) return;
  prefs.putBytes("lien", &bond, sizeof bond);
  uint32_t now = millis();
  std::string line = TR("On se connaît mieux ! Complicité ", "We're getting closer! Bond ") + std::to_string(bond.level()) + "/5";
  say(line.c_str(), "content", now);
  shownMove = "saute"; soundPlay("melodie", volume); screenUntil = now + 12000;
}
static void say(const char *text, const std::string &expression, uint32_t now) {
  shownItem.clear();
  shownText = text ? text : "";
  shownExpr = expression;
  shownMove = "immobile"; shownFrom = now;
  shownUntil = now + 2500 + shownText.size() * 60;
}

static const char *lastEvent = "";
static int greeted[3] = {0, 0, 0};                    // bonjour, midi, bonsoir : une fois par jour, écran allumé
static uint32_t lastEventAt = 0;
// appel des webhooks prévus pour ce geste (pas plus d'un toutes les 3 s par action)
static void homeActions(const char *on) {
  static std::vector<uint32_t> last;
  if (!comp.home || comp.homeUrl.empty()) return;
  last.resize(comp.homeActions.size(), 0);
  for (size_t i = 0; i < comp.homeActions.size(); i++) {
    const HomeAction &a = comp.homeActions[i];
    if (a.on != on || (last[i] && millis() - last[i] < 3000)) continue;
    last[i] = millis();
    netAction(comp.homeUrl + "/api/webhook/" + a.webhook, std::string("{\"evenement\":\"") + on + "\"}");
  }
}
// user : l'événement vient de la personne (réveille l'écran et remet le compteur d'inactivité à zéro)
static void trigger(int ev, bool user, const char *text = nullptr) {
  uint32_t now = millis();
  if (ev < 0 || ev >= EV_COUNT || asleep || aiBusy() || game.kind || mode || recording) return;   // il dort : on ne le dérange pas      // une conversation en cours n'est pas interrompue
  if (focus.running && !focus.rest && !user) return;       // il travaille
  if ((int32_t)(napUntil - now) > 0) {                     // il somnole : seule une secousse ou un toucher le réveille
    if (ev != EV_secoue && ev != EV_tape_douce && ev != EV_caresse && ev != EV_tapes_repetees) return;
    napUntil = 0; lastActivity = now;
    say(TR("Hmpf ! Je dormais si bien...", "Hmpf! I was sleeping so well..."), "fronces", now);
    shownMove = "secoue"; soundPlay("grogne", volume);
    return;
  }
  if (user) lastActivity = now;
  moodApply(mood, comp, ev, dayNow); moodDirty = true;
  const Reaction &r = comp.react[ev];
  const char *line = pickLine(comp, ev, mood.g[0], esp_random());
  say(text && *text ? text : line, r.expression, now);
  shownMove = r.move;
  soundPlay(r.sound, volume);
  screenUntil = now + 12000;
  lastEvent = EVENT_NAMES[ev]; lastEventAt = now;
  if (!text) homeActions(EVENT_NAMES[ev]);      // pas pour ce que la maison vient d'envoyer (boucle)
  if (!screenOn) setScreen(true);
  nextChatter = now + chatterDelayMs(TALKS[talk]);
  Serial.printf("evenement %s\n", EVENT_NAMES[ev]);
}

static void saveMood() {
  prefs.putBytes("souv", &memo, sizeof memo);
  prefs.putBytes("mood", &mood, sizeof mood);
  prefs.putBytes("lien", &bond, sizeof bond);
  prefs.putBytes("needs", &needs, sizeof needs);
  moodDirty = false; lastMoodSave = millis();
}
// « Dormir » : plus de réactions, de bavardage ni de sons jusqu'au réveil, même après un redémarrage
static void fallAsleep() {
  uint32_t now = millis();
  menu = false; game = Game(); flipped = false; prefs.putBool("pile", false);
  soundPlay("ronron", volume);
  asleep = true; prefs.putBool("dodo", true); riddleAt = 0; lampUntil = 0; mode = M_NONE; seeking = false;
  sleptAt = now; napUntil = 0; sulking = false; focus.stop();
  say(TR("Bonne nuit... ne me dérange pas.", "Good night... don't disturb me."), "endormi", now);
  shownUntil = now + 5000; screenUntil = now; lastActivity = now;
  setScreen(true);
}
static void wakeUp() {
  menu = false; asleep = false; flipped = false; prefs.putBool("dodo", false); prefs.putBool("pile", false);
  lastActivity = millis(); shownUntil = 0;
  setScreen(true);
  trigger(EV_reveil, true);
  if (comp.behave.dream && (!sleptAt || millis() - sleptAt > 600000)) {          // après un vrai sommeil, il raconte son rêve
    std::string dream = dreamLine(memo, esp_random());
    say(dream.c_str(), "grands_ouverts", millis()); shownMove = "salut";
  }
}

// ---------- heure et réception d'un compagnon par le téléphone ----------
static void setClock(time_t t) {
  struct tm u; gmtime_r(&t, &u);                  // heure locale déjà appliquée par l'envoyeur
  if (hasRtc && t > 1700000000) rtc.setDateTime(u.tm_year + 1900, u.tm_mon + 1, u.tm_mday, u.tm_hour, u.tm_min, u.tm_sec);
  readClock();
}
// ---------- la maison : ce que Home Assistant envoie et lit ----------
static void ringMe();
static int homeEvent(const std::string &name, const char *text) {
  if (name == "trouve") { ringMe(); return 200; }                 // même s'il dort
  if (name == "mot") return text && noteKeep(text) ? 200 : 400;   // gardé même s'il dort
  if (!comp.home) return 403;
  if (asleep) return 423;
  if (const HomeReaction *r = comp.homeReaction(name)) {      // réaction ajoutée dans le Studio
    uint32_t now = millis();
    say(text ? text : r->text.c_str(), r->expression, now);
    shownMove = r->move;
    soundPlay(r->sound, volume);
    screenUntil = now + 12000;
    if (!screenOn) setScreen(true);
    static std::string keep; keep = r->id; lastEvent = keep.c_str(); lastEventAt = now;
    return 200;
  }
  int ev = eventByName(name);
  if (ev < 0) return 400;
  trigger(ev, false, text ? text : "");
  return 200;
}
static std::string homeState() {
  if (!comp.home) return "{}";
  char b[320];
  snprintf(b, sizeof b, "{\"faim\":%d,\"soif\":%d,\"bonheur\":%d,\"confiance\":%d,\"humeur\":%d,\"evasion\":%d,\"batterie\":%d,\"en_charge\":%s,\"ecran\":%s,\"evenement\":\"%s\",\"depuis\":%lu}",
           needs.faim, needs.soif, needs.bonheur, mood.g[0], mood.g[1], mood.g[2], gPow.pct, gPow.usb ? "true" : "false", screenOn ? "true" : "false",
           lastEvent, (unsigned long)((millis() - lastEventAt) / 1000));
  return b;
}
static void homeTime(const struct tm &t) {
  if (hasRtc) rtc.setDateTime(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
  readClock();
}
// ---------- « où en est l'impression ? » : deux tapes pendant qu'elle tourne ----------
static int jobNow() { return jobState(netHomeJob()); }
static int printing() {                                  // % pendant le travail, sinon -1
  return comp.home && !comp.progress.id.empty() ? jobPercent(haPercent(netHomeProgress()), jobNow()) : -1;
}
// « Impression : 47 %, encore 1 h 20 » ; spoken : la version dite à voix haute
static std::string progressLine(int percent, bool spoken) {
  std::string line = comp.progress.name + " : " + (jobNow() == JOB_PAUSED ? TR("en pause à ", "paused at ") : "") + std::to_string(percent) + (spoken ? TR(" pour cent", " percent") : " %");
  int left = jobMinutes(netHomeTime());
  if (left > 0) line += TR(", encore ", ", left: ") + durationText(left, spoken);
  return line;
}
static std::string focusLine() {
  return std::string(focus.rest ? "Pause" : "Concentration") + TR(", tour ", ", round ") + std::to_string(focus.round) + TR("/4 : encore ", "/4: left ") + clockText(focus.left(millis()));
}
static void startFocus() {
  timer.stop(); focus.start(millis()); danceUntil = 0;
}
// Ce qu'il annonce de lui-même : il allume l'écran et attire l'attention.
static void announce(const std::string &line, const char *expression, const char *move, const char *sound, uint32_t ms) {
  uint32_t now = millis();
  menu = false; napUntil = 0; game = Game(); lampUntil = 0; mode = M_NONE;
  say(line.c_str(), expression, now);
  shownMove = move; shownUntil = now + ms; screenUntil = now + ms + 8000; lastActivity = now;
  soundPlay(sound, volume);
  if (!screenOn) setScreen(true);
}
static std::string parkHere() {
  if (!here.known) return TR("Je ne capte pas encore les satellites. Réessaie dehors.", "No satellites yet. Try again outside.");
  car = here; prefs.putBytes("auto", &car, sizeof car);
  return TR("C'est noté : la voiture est ici.", "Got it: the car is here.");
}
static bool giveNote(uint32_t now) {
  if (!noteCount(notes)) return false;
  std::string line = TR("Un mot pour toi : ", "A note for you: ") + noteTake(notes);
  prefs.putString("mots", notes.c_str());
  say(line.c_str(), "content", now); shownMove = "approche"; shownUntil = now + 4000 + line.size() * 80; screenUntil = shownUntil; soundPlay("chirp", volume);
  return true;
}
static std::string setHome() {
  if (!here.known) return TR("Je ne capte pas encore les satellites. Essaie près d'une fenêtre.", "No satellites yet. Try near a window.");
  home = here; away = Away(); prefs.putBytes("maison", &home, sizeof home);
  return TR("C'est noté : ici, c'est chez nous.", "Got it: this is home.");
}
// Deux tapes pendant un minuteur ou une impression : il dit où on en est.
static bool tellNow(uint32_t now) {
  int percent = printing();
  std::string line, voice;
  if (focus.running) line = voice = focusLine();
  if (timer.running) { line = TR("Minuteur : encore ", "Timer: left ") + clockText(timer.left(now)); voice = TR("Minuteur : encore ", "Timer: left ") + durationText((timer.left(now) + 59) / 60, true); }
  if (percent >= 0) {
    line += (line.empty() ? "" : ". ") + progressLine(percent, false);
    voice += (voice.empty() ? "" : ". ") + progressLine(percent, true);
  }
  if (line.empty()) return false;
  say(line.c_str(), asleep ? "endormi" : "content", now);
  shownMove = "immobile"; shownUntil = now + 5000; screenUntil = now + 8000;
  if (!asleep && !aiSpeak(voice + ".", volume)) soundPlay("bip", volume);   // il dort : texte seul
  return true;
}
// Première tape du matin : la météo, la pièce et l'impression.
static bool tellMorning(uint32_t now) {
  if (asleep || hourNow < 5 || hourNow >= 12 || prefs.getInt("matin", -1) == dayNow) return false;
  int percent = printing();
  std::string line = morningLine(weatherNow(), comp.home ? comp.room.name : "", netHomeRoom(), percent >= 0 ? progressLine(percent, false) : "");
  Appointment next = netAppointment();
  if (comp.home && next.known && next.day == today) line += (line.empty() ? TR("Bonjour ! ", "Hello! ") : " ") + appointmentLine(next, today) + ".";
  std::string date = yearNow ? dateLine(comp.dates, yearNow, monthNow, dateNow) : "";
  if (!date.empty()) line += (line.empty() ? TR("Bonjour ! ", "Hello! ") : " ") + date;
  if (line.empty()) return false;
  prefs.putInt("matin", dayNow);
  greeted[0] = dayNow; lastEventAt = now;               // ne pas répéter « bonjour » par-dessus
  say(line.c_str(), "content", now);
  shownMove = "salut"; shownUntil = now + 9000; screenUntil = now + 15000;
  if (!aiSpeak(line, volume)) soundPlay("chirp", volume);
  return true;
}
// Une blague, une date, ses pas : il le dit, à voix haute si une voix est réglée.
static void telling(const std::string &line, const char *expression, uint32_t now) {
  menu = false;
  say(line.c_str(), expression, now);
  shownUntil = now + 4000 + line.size() * 80; screenUntil = shownUntil + 3000; lastActivity = now;
  if (!aiSpeak(line, volume)) soundPlay("chirp", volume);
}
static void lamp(bool on) {
  uint32_t now = millis();
  menu = false;
  lampUntil = on ? now + 30 * 60000u : 0;
  lastActivity = now; screenUntil = now + 8000;
  setScreen(true);
}
static void stopAlarm(uint32_t now) {
  alarmSince = 0;
  if (asleep) { asleep = false; flipped = false; prefs.putBool("dodo", false); prefs.putBool("pile", false); }
  lastActivity = now; screenUntil = now + 15000;
  setScreen(true);
  if (!tellMorning(now)) { say(TR("Bonjour ! Bien dormi ?", "Hello! Slept well?"), "content", now); shownMove = "salut"; }
}

static std::vector<QrCard> qrList;
static size_t qrAt = 0;
static void setMode(int m) {
  uint32_t now = millis();
  menu = false; game = Game(); lampUntil = 0; riddleAt = 0; napUntil = 0;
  mode = m; modeAt = now; lastActivity = now; lastCare = now; sulking = false;
  if (m == M_COUNTER) counter = prefs.getInt("cpt", 0);
  if (m == M_QR) { qrList = qrCards(); qrAt = 0; }
  if (m == M_LEVEL) { float ax, ay; levelAngles(accX, accY, accZ, ax, ay); levelX = ax; levelY = ay; }
  setScreen(true); soundPlay("chirp", volume);
}
static std::string startRecord(int kind) {
  if (!micReady()) return TR("Je n'ai pas d'oreilles sur cette carte.", "I have no ears on this board.");
  if (aiBusy() || recording || !recordStart(kind == R_MESSAGE ? VOICE_FILE : nullptr)) return TR("Une seconde, je suis occupé.", "One second, I'm busy.");
  uint32_t now = millis();
  menu = false; mode = M_NONE; game = Game(); recording = kind; lastActivity = now; lastCare = now;
  const char *line = kind == R_MESSAGE ? TR("Parle, je garde ton message...", "Speak, I'll keep your message...") : TR("Parle, je répète !", "Speak, I'll repeat!");
  say(line, "alertes", now); shownUntil = now + 12000; screenUntil = now + 12000; setScreen(true);
  return line;
}
static void handleRecord() {
  int16_t *pcm = nullptr; size_t n = 0;
  if (!recording || recordPoll(pcm, n) != REC_DONE) return;
  uint32_t now = millis();
  int kind = recording; recording = R_NONE;
  lastActivity = now; screenUntil = now + 10000;
  if (!n) { say(TR("Je n'ai rien entendu.", "I heard nothing."), "neutre", now); return; }
  if (kind == R_PARROT) {                                   // lu plus vite : une petite voix
    soundPcm(pcm, n, 24000, max(volume, 2));
    say(TR("Coco !", "Polly!"), "rire", now); shownMove = "saute"; closer(1);
  } else { voiceWaiting = true; say(TR("C'est gardé. Deux tapes et je le répète.", "Saved. Tap twice and I'll repeat it."), "content", now); soundPlay("bip", volume); }
}
static bool playMessage(uint32_t now) {
  if (!voiceWaiting) return false;
  voiceWaiting = false;
  File f = LittleFS.open(VOICE_FILE, "r");
  size_t n = f ? f.size() / 2 : 0;
  int16_t *pcm = n ? (int16_t *)ps_malloc(n * 2) : nullptr;
  if (pcm) n = f.read((uint8_t *)pcm, n * 2) / 2;
  if (f) f.close();
  LittleFS.remove(VOICE_FILE);
  if (!pcm) return false;
  soundPcm(pcm, n, 16000, max(volume, 3));                 // on l'a demandé : on l'entend même en sourdine
  say(TR("Un message pour toi !", "A message for you!"), "content", now); shownMove = "approche"; shownUntil = now + 2000 + n / 16; screenUntil = shownUntil + 3000;
  return true;
}
static std::string toggleSeek() {
  if (seeking) { seeking = false; return TR("J'arrête la partie de chaud-froid.", "Ending the hot and cold game."); }
  if (!here.known) return TR("Je ne capte pas encore les satellites. Essaie dehors.", "No satellites yet. Try outside.");
  seek = Seek(); seek.spot = here; seeking = true; seekAt = millis();
  return TR("Cachette notée ! Éloigne-toi puis fais-moi chercher.", "Spot saved! Walk away, then make me search.");
}
static void ringMe() {
  menu = false; mode = M_NONE; game = Game(); lampUntil = 0; napUntil = 0;
  findUntil = millis() + 30000;
}
static void found(uint32_t now) {
  findUntil = 0; lastActivity = now; screenUntil = now + 8000;
  say(TR("Ah, te voilà !", "Ah, there you are!"), asleep ? "endormi" : "content", now); shownMove = "saute";
}
static void modeTap(int x, int y, bool moved) {
  if (mode == M_CALL) {                                                 // deux pastilles : rien par accident
    if (!moved && abs(x - 233) < 90 && abs(y - 366) < 28) callQuiet = true;
    else if (!moved && abs(x - 233) < 90 && abs(y - 426) < 28) { phoneSend("{\"t\":\"call\",\"n\":\"REJECT\"}"); mode = M_NONE; }
    return;
  }
  if (y > 408 && abs(x - 233) < 75) { mode = M_NONE; return; }         // pastille « Fermer »
  if (mode == M_COUNTER) {
    if (y < 80 && abs(x - 233) < 80) counter = 0;
    else if (moved) counter = max(0, counter - 1);                     // on glisse : on enlève un
    else counter = min(9999, counter + 1);
    prefs.putInt("cpt", counter); soundPlay("bip", volume);
  } else if (mode == M_LEVEL) { zeroX = levelX; zeroY = levelY; soundPlay("bip", volume); }
  else if (mode == M_QR) { if (qrList.size() > 1) { qrAt = (qrAt + 1) % qrList.size(); soundPlay("bip", volume); } }   // tape : le suivant
  else if (mode != M_NAV) mode = M_NONE;                               // guidage : seul « Fermer » le quitte
}

// ---------- le téléphone relié en Bluetooth ----------
static long long localNow() { return today > 0 && hourNow >= 0 ? (long long)today * 86400 + hourNow * 3600 + minuteNow * 60 : 0; }
static bool phoneBusy(uint32_t now) {      // il fait quelque chose : on attend
  return menu || mode || game.kind || recording || aiBusy() || lampUntil || alarmSince || timer.ringing || findUntil ||
         (focus.running && !focus.rest) || (int32_t)(shownUntil - now) > 0;
}
static void phoneMessage(const PhoneMsg &m, uint32_t now) {
  if (m.kind == PH_TIME) setClock((time_t)m.time);
  else if (m.kind == PH_GONE) { for (size_t i = inbox.size(); i--;) if (inbox[i].id == m.id) inbox.erase(inbox.begin() + i); }
  else if (m.kind == PH_CALL_END) { if (mode == M_CALL) mode = M_NONE; }
  else if (m.kind == PH_FIND) { if (m.on) ringMe(); else findUntil = 0; }
  else if (m.kind == PH_TRACK) track = m.title.empty() ? "" : cleanText(m.app.empty() ? m.title : m.title + " - " + m.app, 60);
  else if (m.kind == PH_PLAY) playing = m.on;
  else if (m.kind == PH_EVENT) agenda.put(m.id, m.time + telZone, m.title, localNow());
  else if (m.kind == PH_EVENT_GONE) agenda.remove(m.id);
  else if (m.kind == PH_WEATHER) { telWeather.known = true; telWeather.temp = m.a; telWeather.sky = m.code; telWeatherAt = now; }
  else if (m.kind == PH_GPS) {
    if (telGps && (!lastFix || now - lastFix > 30000)) { netSetPosition(m.a, m.b); here = {(float)m.a, (float)m.b, true}; }
  } else if (m.kind == PH_ALARM) {
    if (m.days) { setAlarm(m.hour * 60 + m.minute, m.days); prefs.putBool("alTel", true); }
    else if (prefs.getBool("alTel", false)) { setAlarm(alarmAt(), 0); prefs.putBool("alTel", false); }
  } else if (m.kind == PH_NAV_END) { if (mode == M_NAV) mode = M_NONE; navOpen = navClosed = false; }
  else if (asleep) return;                                   // il dort : le téléphone s'en charge
  else if (m.kind == PH_NAV) {
    nav = m; nav.title = cleanText(m.title, 40);
    if (!navClosed && mode != M_CALL) {
      if (mode != M_NAV) { menu = false; game = Game(); lampUntil = 0; napUntil = 0; mode = M_NAV; modeAt = now; setScreen(true); soundPlay("chirp", volume); }
      navOpen = true; lastActivity = now;
    }
  } else if (m.kind == PH_CALL) {
    caller = m.title.empty() ? TR("Numéro masqué", "Hidden number") : cleanText(m.title, 30);
    menu = false; game = Game(); lampUntil = 0; napUntil = 0; recording = R_NONE; shownUntil = 0; navOpen = false;
    mode = M_CALL; modeAt = callAt = lastActivity = now; callQuiet = false; setScreen(true);
  } else if (m.kind == PH_NOTIFY) {
    for (size_t i = inbox.size(); i--;) if (inbox[i].id == m.id) inbox.erase(inbox.begin() + i);
    inbox.push_back(m);
    if (inbox.size() > 5) inbox.erase(inbox.begin());
  }
}
static void phoneLink(uint32_t now) {         // à la connexion, puis de temps en temps
  static bool was = false;
  static uint32_t helloAt = 0, sent = 0;
  bool linked = phoneLinked();
  if (linked && !was) { helloAt = now + 3000; }
  if (!linked && was) { playing = false; gpsAsked = false; if (mode == M_NAV || mode == M_CALL) mode = M_NONE; navOpen = navClosed = false; }
  was = linked;
  if (linkWatch.feed(linked, now) && telOn && telForget && !asleep) announce(TR("Tu oublies ton téléphone ?", "Forgetting your phone?"), "alertes", "salut", "melodie", 12000);
  if (!linked) return;
  if (helloAt && (int32_t)(now - helloAt) > 0) {
    helloAt = 0; sent = 0;
    phoneJson("\"t\":\"ver\",\"fw1\":\"compagnon\",\"hw\":\"1.75-G\"");
    phoneJson("\"t\":\"force_calendar_sync\",\"ids\":[]");
  }
  if (!helloAt && (!sent || now - sent > 300000)) {             // batterie et pas, toutes les 5 minutes
    sent = now;
    if (gPow.pct >= 0) phoneJson("\"t\":\"status\",\"bat\":" + std::to_string(gPow.pct) + ",\"chg\":" + (gPow.usb ? "1" : "0"));
    if (steps < stepsSent) stepsSent = 0;
    if (steps > stepsSent) { phoneJson("\"t\":\"act\",\"stp\":" + std::to_string(steps - stepsSent)); stepsSent = steps; }
  }
  bool need = telGps && (!lastFix || now - lastFix > 30000);
  if (need != gpsAsked) { gpsAsked = need; phoneJson(std::string("\"t\":\"gps_power\",\"status\":") + (need ? "true" : "false")); }
}
static void handlePhone(uint32_t now) {
  std::string raw;
  while (telOn && phonePoll(raw)) {
    size_t z = raw.find("setTimeZone(");
    if (raw.find("setTime(") != std::string::npos && z != std::string::npos) { int zone = (int)(atof(raw.c_str() + z + 12) * 3600); if (zone != telZone) { telZone = zone; prefs.putInt("telZone", zone); } }
    phoneMessage(phoneParse(raw), now);
  }
  phoneLink(now);
  if (mode != M_NAV && navOpen && mode != M_CALL) { navOpen = false; navClosed = true; }   // fermé à la main : on le laisse fermé
  if (mode == M_NAV) { lastActivity = now; screenUntil = now + 5000; }
  if (mode == M_CALL) {
    lastActivity = now; screenUntil = now + 5000;
    static uint32_t rang = 0;
    if (!callQuiet && now - rang > 2000) { rang = now; soundPlay("melodie", volume); }
    if (now - callAt > 45000) mode = M_NONE;
    return;
  }
  if (asleep) { inbox.clear(); return; }
  if (playing && comp.behave.dance && screenOn && !sulking && !(focus.running && !focus.rest)) wantDance(now);
  if (phoneBusy(now)) return;
  if (const PhoneEvent *e = agenda.due(localNow())) {
    long long left = (e->at - localNow() + 59) / 60;
    announce(TR("Dans ", "In ") + std::to_string(left) + " min : " + e->title, "alertes", "toque", "melodie", 15000);
    return;
  }
  if (!inbox.empty()) {                    // elle attend qu'il ait fini : ni le repas ni le jeu ne sont coupés
    PhoneMsg m = inbox.front();
    inbox.erase(inbox.begin());
    std::string line = phoneLine(m, telText);
    if (!inbox.empty()) line += " (+" + std::to_string(inbox.size()) + ")";
    announce(line, "alertes", "approche", "chirp", 4000 + line.size() * 70);
    if (m.on) { replyTo = m; replyUntil = shownUntil + 4000; }
    return;
  }
  if (playing && screenOn && !track.empty() && track != trackTold) { trackTold = track; say((TR("En écoute : ", "Now playing: ") + track).c_str(), "content", now); }
}
static void phoneApply() {
  if (!telPin) { telPin = 100000 + esp_random() % 900000; prefs.putUInt("telPin", telPin); }
  if (telOn) phoneStart(telPin); else { phoneStop(); inbox.clear(); linkWatch = LinkWatch(); playing = false; }
}

// ---------- commandes à la voix ou tapées sur le téléphone ----------
static bool understood(const std::string &said) { return parseCommand(said, comp.entities).kind != CMD_NONE; }
static void startTimer(int minutes) {
  timer.minutes = minutes; timer.turned = 0;
  timer.start(millis()); prefs.putUChar("minut", timer.minutes);
}
static std::string runCommand(const Command &c) {          // fait ce qui est demandé et dit ce qui a été fait
  if (c.kind == CMD_JOKE) return joke();
  if (c.kind == CMD_RIDDLE) return riddle(millis());
  if (c.kind == CMD_DIE) return TR("Le dé : ", "Dice: ") + std::to_string(1 + esp_random() % 6) + " !";
  if (c.kind == CMD_COIN) return esp_random() & 1 ? TR("Face !", "Heads!") : TR("Pile !", "Tails!");
  if (c.kind == CMD_STEPS) return stepsLine();
  if (c.kind == CMD_LEVEL) { setMode(M_LEVEL); return TR("Pose-moi à plat.", "Lay me flat."); }
  if (c.kind == CMD_BREATH) { setMode(M_BREATH); return TR("Respire avec moi.", "Breathe with me."); }
  if (c.kind == CMD_COUNTER) { setMode(M_COUNTER); return TR("Tape pour compter.", "Tap to count."); }
  if (c.kind == CMD_MESSAGE) return startRecord(R_MESSAGE);
  if (c.kind == CMD_FIND) { ringMe(); return TR("Je suis là !", "I'm here!"); }
  if (c.kind == CMD_BALL) { menu = false; mode = M_NONE; gameStart(game, GAME_BALL, millis(), esp_random()); return TR("Pose ta question, puis secoue-moi.", "Ask your question, then shake me."); }
  if (c.kind == CMD_COUNTDOWN) return countLine();
  if (c.kind == CMD_ALARM) { if (!c.minutes) return alarmText(alarmAt(), alarmDays()) + "."; setAlarm(c.minutes, alarmDays() == 2 ? 2 : 1); return alarmText(alarmAt(), alarmDays()) + "."; }
  if (c.kind == CMD_ALARM_STOP) { setAlarm(alarmAt(), 0); return TR("Réveil coupé.", "Alarm off."); }
  if (c.kind == CMD_LAMP) { lamp(!c.minutes); return c.minutes ? TR("Veilleuse éteinte.", "Night light off.") : TR("Veilleuse allumée pour 30 minutes.", "Night light on for 30 minutes."); }
  if (c.kind == CMD_TIMER) {
    if (!c.minutes) return TR("Combien de minutes ?", "How many minutes?");
    startTimer(c.minutes);
    return TR("C'est parti : ", "Here we go: ") + durationText(c.minutes) + " !";
  }
  if (c.kind == CMD_TIMER_STOP) { bool was = timer.running || timer.ringing; timer.stop(); return was ? TR("Minuteur arrêté.", "Timer stopped.") : TR("Aucun minuteur en cours.", "No timer running."); }
  if (c.kind == CMD_FOCUS) { startFocus(); return TR("On s'y met : 25 minutes, puis une pause.", "Let's work: 25 minutes, then a break."); }
  if (c.kind == CMD_FOCUS_STOP) { bool was = focus.running; focus.stop(); return was ? TR("Concentration terminée.", "Focus over.") : TR("On ne travaillait pas.", "We weren't working."); }
  if (c.kind == CMD_PARK) return parkHere();
  if (c.kind == CMD_HOME_HERE) return setHome();
  if (c.kind == CMD_DAY) return journalLine(dayLog);
  if (c.kind == CMD_NOTE) return noteKeep(c.item) ? TR("C'est noté, je le garde.", "Got it, I'll keep it.") : TR("J'ai déjà trop de mots en attente.", "I already hold too many notes.");
  if (c.kind == CMD_NOTES) { if (!noteCount(notes)) return TR("Aucun message.", "No message."); std::string first = noteTake(notes); prefs.putString("mots", notes.c_str()); return first; }
  if (c.kind == CMD_CAR) return carLine(here, car, course);
  if (c.kind == CMD_AGENDA) {
    if (const PhoneEvent *e = agenda.next(localNow())) {
      int minute = (int)(e->at % 86400 / 60);
      char when[24]; snprintf(when, sizeof when, "%d h %02d", minute / 60, minute % 60);
      if (e->at / 86400 == today) return e->title + " à " + when + ".";
      return e->title + TR(", un autre jour à ", ", another day at ") + when + ".";
    }
    if (!comp.home || comp.calendar.empty()) return TR("L'agenda n'est pas réglé.", "The calendar isn't set up.");
    std::string line = appointmentLine(netAppointment(), today);
    return line.empty() ? TR("Rien de prévu à l'agenda.", "Nothing on the calendar.") : line + ".";
  }
  if (c.kind == CMD_SHOP) {
    if (!comp.home || comp.todo.empty()) return TR("La liste de courses n'est pas réglée.", "The shopping list isn't set up.");
    if (*netHomeError()) return netHomeError();
    netTodo(c.item);
    return TR("J'ajoute à la liste : ", "Adding to the list: ") + cleanText(c.item, 60) + ".";
  }
  if (c.kind == CMD_PRINT) { int percent = printing(); return percent >= 0 ? progressLine(percent, false) : TR("Rien en cours d'impression.", "Nothing is printing."); }
  if (!comp.home || c.entity < 0 || c.entity >= (int)comp.entities.size()) return TR("La maison n'est pas réglée.", "Home isn't set up.");
  if (*netHomeError()) return netHomeError();
  netHomeSet(c.entity, c.kind == CMD_ON);
  return (c.kind == CMD_ON ? TR("J'allume ou j'ouvre : ", "Turning on or opening: ") : TR("J'éteins ou je ferme : ", "Turning off or closing: ")) + comp.entities[c.entity].name + ".";
}
static std::string lastReply;
static void voiceCommand(const std::string &said, uint32_t now) {
  lastReply = runCommand(parseCommand(said, comp.entities));
  say(lastReply.c_str(), "content", now);
  shownUntil = now + 5000; screenUntil = now + 8000; lastActivity = now;
  if (recording) return;                                  // il écoute : surtout ne pas parler par-dessus
  if (!aiSpeak(lastReply, volume)) soundPlay("bip", volume);
}
static bool talkTo(const std::string &text) {
  if (asleep || recording) return false;
  if (!text.empty() && understood(text)) { menu = false; if (!screenOn) setScreen(true); voiceCommand(text, millis()); return true; }
  if (!text.empty() && !comp.chat) return false;
  std::string context = comp.chat ? aiSystemPrompt(comp, mood, &needs) : std::string();
  std::string souvenir = memoryLine(memo, today, esp_random());
  if (comp.chat && !souvenir.empty()) context += TR(" Souvenir : ", " Memory: ") + souvenir;
  if (comp.chat && printing() >= 0) context += TR(" Travail en cours sur l'imprimante, '", " Current print job, '") + comp.progress.name + "' : " + std::to_string(printing()) + " %.";
  if (!aiAsk(context, text, volume)) return false;
  lastReply.clear(); lastActivity = millis(); menu = false;
  if (!screenOn) setScreen(true);
  return true;
}
static std::string replyText() { return lastReply; }
static void showStatus(const char *m) { canvas->fillScreen(RGB565_BLACK); drawCentered(m, 233, RGB565_WHITE); canvas->flush(); }
static void handleAi(uint32_t now) {
  int state; std::string text;
  while (aiPoll(state, text)) {
    if (state == AI_COMMAND) { voiceCommand(text, now); continue; }
    lastActivity = now; screenUntil = now + 30000;
    say(state == AI_LISTENING ? TR("J'écoute...", "Listening...") : state == AI_THINKING ? "..." : text.c_str(), state == AI_LISTENING ? "alertes" : "neutre", now);
    if (state == AI_LISTENING || state == AI_THINKING) shownUntil = now + 45000;
    if (state == AI_REPLY) { lastReply = text; shownUntil = now + 6000 + text.size() * 80; nextChatter = now + chatterDelayMs(TALKS[talk]); }
  }
}

static bool longPress() {
  static uint32_t since = 0, seen = 0;
  static bool released = false;                   // le doigt qui a ouvert ce mode doit d'abord se lever
  int16_t x[1], y[1];
  if (!hasTouch || touch.getPoint(x, y, 1) <= 0) {
    // la dalle ne répond pas à chaque lecture quand on l'interroge vite : un court trou n'est pas un doigt levé
    if (millis() - seen > 150) { since = 0; released = true; }
    return false;
  }
  seen = millis();
  if (!since) since = seen;
  return released && seen - since > 1500;
}

// ---------- menu caché (appui long) : bulles rondes, comme sur une montre ----------
enum { P_ROOT, P_LIST, P_GAUGES, P_SETTINGS, P_ADJUST, P_HOME, P_TIMER, P_PLACES, P_DIAG, P_ABOUT, P_TOOLS, P_ALARM, P_PHONE, P_MUSIC, P_PHACT, P_REPLY, P_PERSOS, P_ROOM };
enum { A_LIGHT, A_SOUND, A_SLEEP };
static int page = P_ROOT, part = 0, adjusting = A_LIGHT;
static uint32_t menuSince = 0;                              // les bulles grossissent à l'ouverture de chaque page
static int slide = 0, roomAt = -1;                          // Maison : diapo affichée (0 = tout l'appartement), pièce ouverte (-1 = partout)
static bool slides() { return page == P_HOME && comp.home && !comp.rooms.empty(); }
static void homeSlide(int way) {
  int n = (int)comp.rooms.size() + 1;
  slide = (slide + way + n) % n; menuSince = millis(); soundPlay("bip", volume);
}
static std::string listCat;
struct Bubble { std::string label, icon, act; const Care *care; const HomeAction *home; std::string mark; bool lit; int entity; };
static std::vector<const Care *> careList(const std::string &cat) {
  std::vector<const Care *> v;
  for (const Care &c : comp.care) if (c.cat == cat) v.push_back(&c);
  return v;
}
static bool canTalk() { return aiCanListen(); }
static std::vector<const HomeAction *> menuActions() {
  std::vector<const HomeAction *> v;
  if (comp.home) for (const HomeAction &a : comp.homeActions) if (a.on == "menu" && v.size() < 7) v.push_back(&a);
  return v;
}
static const char *volumeName(int i) {
  static const char *const FR[] = {"muet", "très bas", "bas", "moyen", "fort", "très fort"}, *const EN_[] = {"mute", "very low", "low", "medium", "loud", "very loud"};
  return (gEnglish ? EN_ : FR)[i];
}
static std::string sleepName() { return SLEEPS[sleepIdx] ? std::to_string(SLEEPS[sleepIdx]) + " min" : TR("jamais", "never"); }
static uint32_t offAsked = 0;                              // « Éteindre » : un second appui confirme
static std::vector<Persona> persos;                        // lus sur la microSD à l'ouverture des réglages
// Celui qui est affiché ("" : sa carte microSD manque, on peut le recharger).
static String shownSlot() { return storeSlot().length() ? (sdActive() ? storeSlot() : String()) : slotOf(comp.id.c_str()); }
static void open(int p) {
  page = p; menuSince = millis();
  if (p != P_SETTINGS && p != P_PERSOS) return;
  persos = storeList();
  if (persos.empty() || storeSlot().length()) return;       // celui de la mémoire de la carte figure aussi dans la liste
  String mine = slotOf(comp.id.c_str());
  for (const Persona &q : persos) if (q.id == mine) return;
  persos.insert(persos.begin(), {mine, comp.name.c_str()});
}

static std::vector<Bubble> bubbles() {
  std::vector<Bubble> r;
  auto add = [&](const std::string &label, const std::string &icon, const std::string &act) { r.push_back({label, icon, act, nullptr, nullptr, "", false, -1}); };
  if (page == P_ROOT) {                                    // ordre et noms choisis dans le Studio
    for (const auto &m : comp.menu) {
      const std::string &id = m.first;
      if (asleep && id != "dormir" && id != "jauges" && id != "reglages" && id != "maison") continue;   // éteindre la lumière reste possible
      if (id == "parler" && !canTalk()) continue;
      if (id == "fumer" && careList("fumer").empty()) continue;
      if (id == "dormir" && asleep) add(TR("Réveiller", "Wake up"), "m_lumiere", "dormir");
      else if (id == "minuteur" && (timer.running || focus.running)) add(clockText(timer.running ? timer.left(millis()) : focus.left(millis())), "m_minuteur", id);
      else add(m.second, id == "jeu" ? "m_activites" : id == "minuteur" ? "m_outils" : "m_" + id, id);
    }
  } else if (page == P_LIST) {                             // huit bulles au plus ; au-delà, sept et « Suite »
    auto list = careList(listCat);
    size_t per = list.size() > 8 ? 7 : 8;
    if (part * per >= list.size()) part = 0;
    for (size_t i = part * per; i < list.size() && i < (part + 1) * per; i++) r.push_back({list[i]->name, "i_" + list[i]->id, "objet", list[i], nullptr, "", false, -1});
    if (list.size() > 8) r.push_back({TR("Suite ", "More ") + std::to_string(part + 1) + "/" + std::to_string((list.size() + per - 1) / per), "", "suite", nullptr, nullptr, "»", false, -1});
  } else if (page == P_PERSOS) {                           // huit personnages par page ; au-delà, sept et « Suite »
    size_t per = persos.size() > 8 ? 7 : 8;
    if (part * per >= persos.size()) part = 0;
    for (size_t i = part * per; i < persos.size() && i < (part + 1) * per; i++) {
      std::string n = persos[i].name.c_str();
      size_t len = 1; while (len < n.size() && (n[len] & 0xC0) == 0x80) len++;       // première lettre, accent compris
      r.push_back({n, "", "perso", nullptr, nullptr, n.substr(0, len), persos[i].id == shownSlot(), (int)i});
    }
    if (persos.size() > 8) r.push_back({TR("Suite ", "More ") + std::to_string(part + 1) + "/" + std::to_string((persos.size() + per - 1) / per), "", "suite", nullptr, nullptr, "»", false, -1});
  } else if (page == P_SETTINGS) {
    if (persos.size() > (shownSlot().length() ? 1u : 0u)) r.push_back({TR("Personnage", "Character"), "", "persos", nullptr, nullptr, "@", false, -1});
    bool sure = offAsked && millis() - offAsked < 5000;
    r.push_back({sure ? TR("Confirmer ?", "Sure?") : TR("Éteindre", "Power off"), "", "eteindre", nullptr, nullptr, "off", sure, -1});
    add(TR("Lumière ", "Light ") + std::to_string(bright), "m_lumiere", "lumiere");
    add(std::string(TR("Son ", "Sound ")) + volumeName(volume), "m_son", "son");
    add(TR("Veille ", "Sleep ") + sleepName(), "m_veille", "veille");
    r.push_back({"Zen", "", "zen", nullptr, nullptr, "Z", zen, -1});                   // allumé : il se fait discret
    add(TALKS[talk], "m_bavardage", "bavardage");
    if (comp.view == "corps") r.push_back({"Portrait", "", "cadrage", nullptr, nullptr, "P", bustOn, -1});     // allumé : tête et épaules
    add("Wi-Fi", "m_wifi", "wifi");
    add(TR("Recevoir", "Receive"), "m_recevoir", "recevoir");
    static const char *const DRESS[] = {TR("Au naturel", "No costume"), TR("De saison", "Seasonal"), TR("Noël", "Xmas"), "Halloween"};
    add(DRESS[constrain(costumeChoice(), 0, 3)], "m_costume", "costume");
    add(TR("Lieux", "Places"), "m_lieux", "lieux");
    add(TR("Capteurs", "Sensors"), "m_capteurs", "diag");
    add(TR("À propos", "About"), "m_apropos", "apropos");
    if (r.size() > 10) {                                    // neuf par page, puis « Suite »
      std::vector<Bubble> all;
      all.swap(r);
      size_t per = 9;
      if (part * per >= all.size()) part = 0;
      for (size_t i = part * per; i < all.size() && i < (part + 1) * per; i++) r.push_back(all[i]);
      r.push_back({TR("Suite ", "More ") + std::to_string(part + 1) + "/" + std::to_string((all.size() + per - 1) / per), "", "suite", nullptr, nullptr, "»", false, -1});
    }
  } else if (page == P_ROOM || (page == P_HOME && !slides())) {
    std::vector<Bubble> all;                               // les entités, puis les boutons (webhooks) du Studio
    bool inRoom = page == P_ROOM && roomAt >= 0 && roomAt < (int)comp.rooms.size();
    size_t from = inRoom ? comp.rooms[roomAt].first : 0, to = inRoom ? from + comp.rooms[roomAt].count : comp.looseEntities();
    for (size_t i = from; comp.home && i < to && i < comp.entities.size(); i++) {
      const HomeEntity &e = comp.entities[i];
      HaState s = netHomeState(i);
      bool command = *haService(e.id);
      std::string domain = e.id.substr(0, e.id.find('.'));
      all.push_back({e.name, domain == "light" ? "m_lumiere" : domain == "media_player" ? "m_son" : "m_maison", "entite", nullptr, nullptr,
                     command ? "" : haShort(s), command && haOn(s), (int)i});
    }
    if (!inRoom) for (const HomeAction *a : menuActions()) all.push_back({a->label, "m_maison", "action", nullptr, a, "", false, -1});
    size_t per = all.size() > 8 ? 7 : 8;
    if (part * per >= all.size()) part = 0;
    for (size_t i = part * per; i < all.size() && i < (part + 1) * per; i++) r.push_back(all[i]);
    if (all.size() > 8) r.push_back({TR("Suite ", "More ") + std::to_string(part + 1) + "/" + std::to_string((all.size() + per - 1) / per), "", "suite", nullptr, nullptr, "»", false, -1});
  } else if (page == P_TOOLS) {                            // sept outils par page, puis « Suite »
    add(TR("Minuteur", "Timer"), "m_minuteur", "compte");
    add(TR("Réveil", "Alarm"), "m_reveil", "reveil");
    add(TR("Veilleuse", "Night light"), "m_veilleuse", "veilleuse");
    if (!comp.jokes.empty()) add(TR("Blague", "Joke"), "m_blague", "blague");
    if (!comp.riddles.empty()) add(TR("Devinette", "Riddle"), "m_devinette", "devinette");
    add(TR("Dé", "Dice"), "m_de", "de");
    add(TR("Pile ou face", "Coin flip"), "m_piece", "piece");
    add(TR("Pas", "Steps"), "m_pas", "pas");
    if (!comp.dates.empty()) add("Dates", "m_dates", "dates");
    add(TR("Niveau", "Level"), "m_niveau", "niveau");
    add(TR("Respirer", "Breathe"), "m_respirer", "respirer");
    add(TR("Compteur", "Counter"), "m_compteur", "compteur");
    r.push_back({"QR codes", "", "qr", nullptr, nullptr, "QR", false, -1});
    if (micReady()) add("Message", "m_message", "message");
    add(TR("Téléphone", "Phone"), "m_telephone", "telephone");
    if (r.size() > 8) {
      std::vector<Bubble> all;
      all.swap(r);
      size_t per = 7;
      if (part * per >= all.size()) part = 0;
      for (size_t i = part * per; i < all.size() && i < (part + 1) * per; i++) r.push_back(all[i]);
      r.push_back({TR("Suite ", "More ") + std::to_string(part + 1) + "/" + std::to_string((all.size() + per - 1) / per), "", "suite", nullptr, nullptr, "»", false, -1});
    }
  } else if (page == P_PHONE) {
    add(telOn ? TR("Activé", "On") : TR("Coupé", "Off"), "m_telephone", "tel");
    r.push_back({telText ? TR("Texte visible", "Text shown") : TR("Texte caché", "Text hidden"), "", "teltxt", nullptr, nullptr, "T", telText, -1});
    if (phoneLinked()) {
      r.push_back({TR("Le faire sonner", "Ring it"), "", "telsonne", nullptr, nullptr, "!", false, -1});
      r.push_back({TR("Musique", "Music"), "", "telmusique", nullptr, nullptr, "M", playing, -1});
      r.push_back({"Actions", "", "telactions", nullptr, nullptr, "A", false, -1});
    }
    r.push_back({TR("Alerte oubli", "Left-behind"), "", "teloubli2", nullptr, nullptr, "?", telForget, -1});
    r.push_back({TR("GPS du tél.", "Phone GPS"), "", "telgps", nullptr, nullptr, "G", telGps, -1});
    r.push_back({TR("Oublier", "Forget"), "", "teloubli", nullptr, nullptr, "x", false, -1});
  } else if (page == P_MUSIC) {
    r.push_back({TR("Précédent", "Previous"), "", "mu:previous", nullptr, nullptr, "«", false, -1});
    r.push_back({playing ? "Pause" : TR("Lecture", "Play"), "", playing ? "mu:pause" : "mu:play", nullptr, nullptr, playing ? "||" : ">", playing, -1});
    r.push_back({TR("Suivant", "Next"), "", "mu:next", nullptr, nullptr, "»", false, -1});
    r.push_back({"Volume -", "", "mu:volumedown", nullptr, nullptr, "-", false, -1});
    r.push_back({"Volume +", "", "mu:volumeup", nullptr, nullptr, "+", false, -1});
  } else if (page == P_PHACT) {
    r.push_back({TR("Lampe", "Torch"), "", "in:LAMPE", nullptr, nullptr, "L", false, -1});
    r.push_back({TR("Silencieux", "Silent"), "", "in:SILENCE", nullptr, nullptr, "S", false, -1});
    r.push_back({"Photo", "", "in:PHOTO", nullptr, nullptr, "P", false, -1});
  } else if (page == P_REPLY) {
    for (int i = 0; i < 4; i++) r.push_back({reply4(i), "", "rep:" + std::to_string(i), nullptr, nullptr, std::to_string(i + 1), false, -1});
  } else if (page == P_ALARM) {
    r.push_back({"-1 h", "", "h-", nullptr, nullptr, "-", false, -1});
    r.push_back({"+1 h", "", "h+", nullptr, nullptr, "+", false, -1});
    r.push_back({"-5 min", "", "m-", nullptr, nullptr, "-", false, -1});
    int days = alarmDays();
    r.push_back({days == 0 ? TR("Coupé", "Off") : days == 1 ? TR("Chaque jour", "Every day") : TR("En semaine", "Weekdays"), "m_reveil", "jours", nullptr, nullptr, "", days > 0, -1});
    r.push_back({"+5 min", "", "m+", nullptr, nullptr, "+", false, -1});
  } else if (page == P_TIMER) {
    if (timer.running) add(TR("Arrêter", "Stop"), "m_minuteur", "arreter");
    else if (focus.running) add(TR("Arrêter", "Stop"), "m_minuteur", "finir");
    else {
      r.push_back({"", "", "moins", nullptr, nullptr, "-", false, -1});
      add(TR("Lancer", "Start"), "m_minuteur", "lancer");
      r.push_back({"", "", "plus", nullptr, nullptr, "+", false, -1});
    }
  } else if (page == P_PLACES) {
    r.push_back({TR("Garer ici", "Park here"), "", "garer", nullptr, nullptr, "P", false, -1});
    r.push_back({TR("Chez moi", "My home"), "m_maison", "chezmoi", nullptr, nullptr, "M", false, -1});
  } else if (page == P_ADJUST) {
    r.push_back({"", "", "moins", nullptr, nullptr, "-", false, -1});
    r.push_back({"", "", "plus", nullptr, nullptr, "+", false, -1});
  }
  return r;
}
static std::vector<Spot> spotsFor(size_t n) {
  if (page == P_ADJUST) return {{90, 250}, {376, 250}};
  if (page == P_ALARM) return {{90, 190}, {376, 190}, {110, 316}, {233, 316}, {356, 316}};
  if (page == P_PLACES) return {{150, 318}, {316, 318}};
  if (page == P_DIAG || page == P_ABOUT) return {};
  if (page == P_TIMER) return n == 1 ? std::vector<Spot>{{233, 318}} : std::vector<Spot>{{100, 250}, {233, 318}, {366, 250}};
  return bubbleLayout((int)n);
}

static const std::string &oneOf(const std::vector<std::string> &v, const std::string &other) { return v.empty() ? other : v[esp_random() % v.size()]; }
static std::string stateLine() {                      // ce qu'il raconte quand il a bu ou qu'il plane
  static const std::string hips = TR("Hips !", "Hic!"), hehe = TR("Hé hé...", "Heh heh...");
  return needs.high && needs.herbe >= needs.alcool ? oneOf(comp.high, hehe) : needs.drunk ? oneOf(comp.drunk, hips) : oneOf(comp.high, hehe);
}
static void give(const Care &c) {
  uint32_t now = millis();
  menu = false;
  sulking = false; lastCare = now;
  if (c.cat == "manger") dayLog.meals++; else if (c.cat == "boire") dayLog.drinks++; else if (c.cat == "jeu") dayLog.games++;
  saveLog();
  baseX = accX; baseY = accY;                            // labyrinthe : la position de départ est « à plat »
  if (c.cat == "jeu") {
    int k = gameByName(c.game);
    if (!k) return;
    memoryNote(memo, c, today);
    if (k == GAME_PARROT) { std::string line = startRecord(R_PARROT); if (!recording) say(line.c_str(), "neutre", now); return; }
    if (k == GAME_SEEK) { std::string line = toggleSeek(); say(line.c_str(), "content", now); shownUntil = now + 6000; screenUntil = now + 10000; soundPlay("chirp", volume); return; }
    gameStart(game, k, now, esp_random()); soundPlay("chirp", volume);
    return;
  }
  bool was = needs.drunk || needs.high;
  int before = bond.level();
  if (!needsGive(needs, mood, c)) { say(c.cat == "manger" ? TR("Non merci, je n'ai plus faim.", "No thanks, I'm full.") : TR("Non merci, je n'ai pas soif.", "No thanks, I'm not thirsty."), "neutre", now); return; }
  bool fresh = (needs.drunk || needs.high) && !was;
  std::string line = fresh ? stateLine() : c.text;
  say(line.c_str(), c.expression, now);
  shownItem = c.id;
  memoryNote(memo, c, today);
  shownUntil = now + 5000;
  soundPlay(!c.sound.empty() && c.sound != "none" ? c.sound : fresh ? "melodie" : "ronron", volume);   // le bruit de l'objet
  nextChatter = now + (needs.drunk || needs.high ? 9000 : chatterDelayMs(TALKS[talk]));
  saveMood();
  if (before < 5) closer(2);
}
static void drawGauges() {
  canvas->fillScreen(RGB565_BLACK);
  char top[40] = "";
  Weather w = weatherNow();
  if (hourNow >= 0 && w.known) snprintf(top, sizeof top, "%02d:%02d  %d° %s", hourNow, minuteNow, (int)lroundf(w.temp), weatherName(w.sky));
  else if (hourNow >= 0) snprintf(top, sizeof top, "%02d:%02d", hourNow, minuteNow);
  if (*top) drawCentered(top, 46, comp.accent);
  const char *names[] = {TR("Bonheur", "Happiness"), TR("Humeur", "Mood"), TR("Faim", "Hunger"), TR("Soif", "Thirst")};
  const int v[] = {needs.bonheur, mood.g[1], needs.faim, needs.soif};
  const char *icons[] = {"g_bonheur", "g_humeur", "g_faim", "g_soif"};
  for (int i = 0; i < 4; i++) {
    int y = 90 + i * 78;
    drawCentered((std::string(names[i]) + " " + std::to_string(v[i]) + " %").c_str(), y, RGB565_WHITE);
    drawIcon(icons[i], 62, y + 24, 40);
    bool bad = i < 2 ? v[i] < 25 : v[i] > 75;          // faim et soif : plein = mauvais
    canvas->drawRoundRect(93, y + 12, 280, 24, 12, comp.accent);
    if (v[i] > 2) canvas->fillRoundRect(97, y + 16, 272 * v[i] / 100, 16, 8, bad ? RGB565(230, 70, 60) : comp.accent);
  }
  if (needs.high) drawCentered(needs.drunk ? TR("Ivre et il plane !", "Drunk and high!") : TR("Il plane !", "High!"), 420, RGB565(110, 210, 90));
  else if (needs.alcool > 0) drawCentered(needs.drunk ? TR("Il a trop bu !", "Too much to drink!") : TR("Il a bu un coup", "Had a drink"), 420, RGB565(240, 170, 20));
  else drawCentered((TR("Complicité ", "Bond ") + std::to_string(bond.level()) + "/5").c_str(), 420, 0x8410);
}
static void drawAdjust() {
  const char *titles[] = {TR("Luminosité", "Brightness"), TR("Son", "Sound"), TR("Mise en veille", "Screen sleep")};
  std::string value = adjusting == A_LIGHT ? std::to_string(bright * 10) + " %" : adjusting == A_SOUND ? volumeName(volume) : sleepName();
  int level = adjusting == A_LIGHT ? bright - 1 : adjusting == A_SOUND ? volume : sleepIdx, levels = adjusting == A_LIGHT ? 10 : adjusting == A_SOUND ? 6 : SLEEP_COUNT;
  drawCentered(titles[adjusting], 100, comp.accent);
  drawCentered(value.c_str(), 258, RGB565_WHITE);
  if (adjusting == A_SLEEP) drawCentered(SLEEPS[sleepIdx] ? TR("sans le toucher", "without touch") : TR("écran toujours allumé", "screen always on"), 290, 0x8410);
  for (int i = 0; i < levels; i++) {
    int x = 233 + (2 * i - (levels - 1)) * 11;
    if (i <= level) canvas->fillCircle(x, 340, 8, comp.accent); else canvas->drawCircle(x, 340, 8, comp.accent);
  }
}
static void drawTimer() {
  uint32_t now = millis();
  if (focus.running) {
    int left = focus.left(now);
    float end = 270 + 360.0f * left / ((focus.rest ? 5 : 25) * 60);
    canvas->drawCircle(233, 233, 229, RGB565(50, 50, 60));
    canvas->fillArc(233, 233, 232, 222, 270, end > 360 ? 360 : end, RGB565(170, 120, 255));
    if (end > 360) canvas->fillArc(233, 233, 232, 222, 0, end - 360, RGB565(170, 120, 255));
    drawCentered(focus.rest ? "Pause" : "Concentration", 96, comp.accent);
    drawCentered(clockText(left).c_str(), 170, RGB565_WHITE);
    drawCentered((TR("tour ", "round ") + std::to_string(focus.round) + "/4").c_str(), 205, 0x8410);
    return;
  }
  int seconds = timer.running ? timer.left(now) : timer.minutes * 60;
  float part = timer.running ? seconds / (timer.minutes * 60.0f) : ((timer.minutes - 1) % 60 + 1) / 60.0f;
  canvas->drawCircle(233, 233, 229, RGB565(50, 50, 60));
  float end = 270 + 360 * part;                            // part du haut, sens des aiguilles
  canvas->fillArc(233, 233, 232, 222, 270, end > 360 ? 360 : end, comp.accent);
  if (end > 360) canvas->fillArc(233, 233, 232, 222, 0, end - 360, comp.accent);
  if (timer.running) drawCentered(TR("Minuteur", "Timer"), 96, comp.accent); else drawPill("Concentration", 96, comp.accent);
  drawCentered(timer.running ? clockText(seconds).c_str() : durationText(timer.minutes).c_str(), 170, RGB565_WHITE);
  if (!timer.running) drawCentered(TR("glisse sur le bord", "slide along the edge"), 205, 0x8410);
}
// Écran « Capteurs » : pour vérifier sur la vraie carte que tout répond (et dans quel sens ça penche).
static void drawDiag() {
  char b[64];
  drawCentered(TR("Capteurs", "Sensors"), 52, comp.accent);
  if (hasImu) snprintf(b, sizeof b, TR("Penche x %+.2f  y %+.2f  z %+.2f", "Tilt x %+.2f  y %+.2f  z %+.2f"), accX, accY, accZ); else snprintf(b, sizeof b, TR("Accéléromètre absent", "No accelerometer"));
  drawCentered(b, 100, RGB565_WHITE);
  canvas->drawCircle(233, 205, 62, comp.accent);           // la bille doit rouler vers le côté qu'on baisse
  canvas->fillCircle(233 + lroundf(constrain(accX, -1.0f, 1.0f) * 52), 205 + lroundf(constrain(accY, -1.0f, 1.0f) * 52), 10, RGB565_WHITE);
  snprintf(b, sizeof b, TR("Micro %.3f", "Mic %.3f"), micNow);
  drawCentered(b, 286, RGB565_WHITE);
  canvas->fillRect(133, 304, (int)constrain(micNow * 600, 0.0f, 200.0f), 8, comp.accent);
  if (here.known) snprintf(b, sizeof b, "GPS %.4f  %.4f", (double)here.lat, (double)here.lon); else snprintf(b, sizeof b, TR("GPS : pas de satellites", "GPS: no satellites"));
  drawCentered(b, 326, RGB565_WHITE);
  if (gPow.pct >= 0) snprintf(b, sizeof b, TR("Batterie %d %%%s", "Battery %d %%%s"), gPow.pct, gPow.usb ? " (USB)" : ""); else snprintf(b, sizeof b, TR("Batterie ?", "Battery ?"));
  drawCentered(b, 356, RGB565_WHITE);
  drawCentered(netLabel().c_str(), 386, 0x8410);
}
static void drawArrow(const std::string &action, int cx, int cy, uint16_t color) {
  auto has = [&](const char *w) { return action.find(w) != std::string::npos; };
  int dx = has("left") ? -1 : has("right") ? 1 : 0;
  if (has("finish")) { canvas->fillRect(cx - 30, cy - 55, 8, 110, color); canvas->fillTriangle(cx - 22, cy - 55, cx + 45, cy - 32, cx - 22, cy - 8, color); }
  else if (has("round")) { for (int r = 30; r < 42; r++) canvas->drawCircle(cx, cy + 8, r, color); canvas->fillTriangle(cx, cy - 66, cx - 24, cy - 30, cx + 24, cy - 30, color); }
  else if (has("uturn")) { canvas->fillArc(cx, cy - 10, 40, 24, 180, 360, color); canvas->fillRect(cx + 24, cy - 10, 16, 60, color); canvas->fillRect(cx - 40, cy - 10, 16, 30, color); canvas->fillTriangle(cx - 56, cy + 18, cx - 8, cy + 18, cx - 32, cy + 50, color); }
  else if (dx) { canvas->fillRect(cx - 9 - dx * 22, cy - 20, 18, 75, color); canvas->fillRect(dx > 0 ? cx - 31 : cx - 14, cy - 27, 45, 18, color); canvas->fillTriangle(cx + dx * 14, cy - 50, cx + dx * 14, cy + 14, cx + dx * 56, cy - 18, color); }
  else { canvas->fillRect(cx - 9, cy - 14, 18, 68, color); canvas->fillTriangle(cx - 36, cy - 12, cx + 36, cy - 12, cx, cy - 58, color); }
}
// Niveau, respiration, compteur : un écran chacun, avec « Fermer » en bas.
static void drawMode(uint32_t now) {
  canvas->fillScreen(comp.bg);
  stage = Stage(); stage.on = true;
  if (mode == M_NAV) {
    stage.zoom = 0.3f; stage.y = 62;
    drawFace(comp, "concentres", now, "immobile", 0, false);
    drawArrow(nav.app, 233, 112, comp.accent);
    drawCentered(distanceText(nav.body).c_str(), 210, RGB565_WHITE);
    drawCentered(nav.title.c_str(), 372, RGB565_WHITE);
    if (!nav.tel.empty()) drawCentered((TR("Arrivée ", "Arrival ") + nav.tel).c_str(), 398, 0x8410);
    drawPill(TR("Fermer", "Close"), 436, comp.accent);
    return;
  }
  if (mode == M_CALL) {
    stage.zoom = 0.4f; stage.y = -15;
    drawFace(comp, "grands_ouverts", now, "saute", now - callAt, false);
    drawCentered(TR("Appel", "Call"), 56, comp.accent);
    drawCentered(caller.c_str(), 310, RGB565_WHITE);
    drawPill(TR("Silence", "Mute"), 366, comp.accent);
    drawPill(TR("Refuser", "Decline"), 426, RGB565(230, 70, 60));
    return;
  }
  if (mode == M_QR) {
    canvas->fillScreen(RGB565_BLACK);
    if (qrList.empty()) {
      drawCentered(TR("Aucun QR code", "No QR code"), 200, RGB565_WHITE);
      drawCentered(TR("Réglages puis Recevoir", "Settings, then Receive"), 250, 0x8410);
    } else {
      const QrCard &q = qrList[qrAt];
      drawCentered(q.name.c_str(), 55, comp.accent);
      drawQrCode(q.data.c_str());
      if (qrList.size() > 1) drawCentered((std::to_string(qrAt + 1) + "/" + std::to_string(qrList.size()) + TR("  tape : suivant", "  tap: next")).c_str(), 392, 0x8410);
    }
    drawPill(TR("Fermer", "Close"), 436, comp.accent);
    return;
  }
  if (mode == M_LEVEL) {                                   // il est la bulle : il monte du côté le plus haut
    float ax = levelX - zeroX, ay = levelY - zeroY;
    bool flat = fabsf(ax) < 1 && fabsf(ay) < 1;
    uint16_t c = flat ? RGB565(60, 220, 100) : comp.accent;
    stage.x = constrain(-ax * 9, -120.0f, 120.0f); stage.y = constrain(-ay * 9, -120.0f, 120.0f); stage.zoom = 0.24f;
    drawFace(comp, flat ? "content" : "concentres", now, "immobile", 0, false);
    canvas->drawCircle(233, 233, 138, 0x4208); canvas->drawCircle(233, 233, 62, c); canvas->drawCircle(233, 233, 63, c);
    char t[40]; snprintf(t, sizeof t, "%.1f°   %.1f°", fabsf(ax), fabsf(ay));
    drawCentered(flat ? TR("À plat !", "Level!") : TR("Niveau", "Level"), 60, c);
    drawCentered(t, 390, RGB565_WHITE);
  } else if (mode == M_BREATH) {
    uint32_t t = now - modeAt;
    if (t >= BREATH_MS) { mode = M_NONE; say(TR("Voilà. On se sent mieux, non ?", "There. Better, right?"), "fermes_souriants", now); shownUntil = now + 6000; screenUntil = now + 9000; soundPlay("melodie", volume); closer(1); return; }
    bool in; float size; breathAt(t, in, size);
    int radius = 90 + (int)(90 * size);
    stage.zoom = 0.36f;
    drawFace(comp, "fermes_souriants", now, "immobile", 0, false);
    for (int i = 0; i < 5; i++) canvas->drawCircle(233, 233, radius - i, comp.accent);
    drawCentered(in ? TR("Inspire...", "Breathe in...") : TR("Expire...", "Breathe out..."), 80, RGB565_WHITE);
    drawCentered(clockText((BREATH_MS - t + 999) / 1000).c_str(), 392, 0x8410);
  } else {
    canvas->drawCircle(233, 233, 229, comp.accent);
    drawPill(TR("Zéro", "Reset"), 56, comp.accent);
    char t[8]; snprintf(t, sizeof t, "%d", counter);
    drawBig(t, 262, RGB565_WHITE);
    drawCentered(TR("tape : +1", "tap: +1"), 320, 0x8410);
    drawCentered(TR("glisse : -1", "swipe: -1"), 350, 0x8410);
  }
  drawPill(TR("Fermer", "Close"), 436, comp.accent);
}
// Une diapo du menu Maison : l'image plein écran, son nom, ce qui est allumé et où l'on en est.
static void drawSlide() {
  canvas->fillScreen(RGB565_BLACK);
  if (slide > (int)comp.rooms.size()) slide = 0;
  const HomeRoom *room = slide ? &comp.rooms[slide - 1] : nullptr;
  std::string name = room ? room->name : TR("Maison", "Home");
  if (!drawPhoto("z_" + (room ? room->key : std::string("ensemble")))) drawCentered(name.c_str(), 240, RGB565_WHITE);
  drawPill(name.c_str(), 52, comp.accent);
  int lit = 0;
  if (room) for (int i = room->first; i < room->first + room->count; i++) lit += *haService(comp.entities[i].id) && haOn(netHomeState(i));
  if (*netHomeError()) drawCentered(netHomeError(), 376, RGB565(240, 170, 20));
  else if (lit) drawCentered((std::to_string(lit) + TR(" en marche", " on")).c_str(), 376, comp.accent);
  int n = (int)comp.rooms.size() + 1;
  for (int i = 0; i < n; i++) canvas->fillCircle(233 + (2 * i - n + 1) * 9, 396, i == slide ? 6 : 4, i == slide ? comp.accent : 0x4208);
  drawPill(TR("Fermer", "Close"), 436, comp.accent);
}
static void drawMenu() {
  if (page == P_GAUGES) { drawGauges(); return; }
  if (slides()) { drawSlide(); return; }
  canvas->fillScreen(RGB565_BLACK);
  auto list = bubbles();
  auto spots = spotsFor(list.size());
  float grow = (millis() - menuSince) / 180.0f; if (grow > 1) grow = 1;
  int room = list.size() >= 8 ? 112 : list.size() <= 4 ? 150 : 122;
  if (page == P_TIMER) drawTimer();
  for (size_t i = 0; i < list.size() && i < spots.size(); i++) drawBubble(spots[i], list[i].icon, list[i].mark.c_str(), list[i].label, room, comp.accent, grow, list[i].lit);
  if ((page == P_HOME || page == P_ROOM) && *netHomeError() && !comp.entities.empty()) drawCentered(netHomeError(), 52, RGB565(240, 170, 20));
  if ((page == P_HOME || page == P_ROOM) && list.empty()) {                    // la bulle est toujours là : on dit quoi faire quand il n'y a rien
    drawCentered(comp.home ? TR("Aucune entité", "No entity") : TR("Maison désactivée", "Home disabled"), 190, RGB565_WHITE);
    drawCentered(TR("Dans le Studio,", "In the Studio,"), 240, 0x8410);
    drawCentered(comp.home ? TR("onglet Maison, + Entité", "Home tab, + Entity") : TR("onglet Maison, Activé", "Home tab, Enabled"), 272, 0x8410);
  }
  if (page == P_ADJUST) drawAdjust();
  if (page == P_ALARM) {
    char t[8]; snprintf(t, sizeof t, "%02d:%02d", alarmAt() / 60, alarmAt() % 60);
    drawCentered(TR("Réveil", "Alarm"), 80, comp.accent);
    drawCentered(t, 198, alarmDays() ? RGB565_WHITE : 0x8410);
    if (hourNow < 0) drawCentered(TR("heure inconnue", "unknown time"), 232, RGB565(240, 170, 20));
  }
  if (page == P_PLACES) {                                  // les distances se mettent à jour en marchant
    std::string line = car.known ? carLine(here, car, course) : TR("Aucune place enregistrée", "No parking saved");
    size_t cut = line.find(", ");
    drawCentered(TR("Voiture", "Car"), 90, comp.accent);
    drawCentered(line.substr(0, cut).c_str(), 130, RGB565_WHITE);
    if (cut != std::string::npos) drawCentered(line.substr(cut + 2).c_str(), 162, RGB565_WHITE);
    char far[40];
    if (!home.known) snprintf(far, sizeof far, TR("Maison non enregistrée", "Home not saved"));
    else if (!here.known) snprintf(far, sizeof far, TR("Maison enregistrée", "Home saved"));
    else snprintf(far, sizeof far, TR("Maison à %d m", "Home %d m away"), (int)lroundf(distanceM(home, here)));
    drawCentered(far, 210, 0x8410);
  }
  if (page == P_DIAG) drawDiag();
  if (page == P_ABOUT) {
    drawCentered("Porthole Pal", 120, comp.accent);
    drawCentered("Version " FW_VERSION, 160, 0x8410);
    drawPill(TR("Mettre à jour", "Update"), 366, comp.accent);
    drawCentered("© 2026", 215, RGB565_WHITE);
    drawCentered("RaphaelGrj - R-Bot", 250, RGB565_WHITE);
    drawCentered(TR("Tous droits réservés", "All rights reserved"), 305, 0x8410);
  }
  if (page == P_PHONE) {
    std::string top = !telOn ? TR("Bluetooth coupé", "Bluetooth off") : phoneLinked() ? TR("Téléphone relié", "Phone linked") : std::string(TR("Code : ", "Code: ")) + std::to_string(telPin);
    drawCentered(top.c_str(), 46, telOn && !phoneLinked() ? RGB565_WHITE : 0x8410);
  }
  if (page == P_MUSIC) drawCentered(track.empty() ? TR("Musique", "Music") : track.c_str(), 60, RGB565_WHITE);
  if (page == P_PHACT) drawCentered(TR("Sur le téléphone", "On your phone"), 60, comp.accent);
  if (page == P_REPLY) drawCentered(TR("Répondre", "Reply"), 60, comp.accent);
  if (page == P_SETTINGS) {
    std::string top = netLabel();                          // une seule ligne : dessous, ce sont les bulles
    if (gPow.pct >= 0) { char p[16]; snprintf(p, sizeof p, " · %d %%", gPow.pct); top += p; }
    drawCentered(top.c_str(), 46, 0x8410);
  }
  drawPill(page == P_ROOT ? TR("Fermer", "Close") : TR("Retour", "Back"), 436, comp.accent);
}
static void adjust(int way) {
  if (adjusting == A_LIGHT) { bright = constrain(bright + way, 1, 10); prefs.putUChar("bright2", bright); setScreen(true); }
  else if (adjusting == A_SOUND) { volume = constrain(volume + way, 0, 5); prefs.putUChar("vol2", volume); soundPlay("bip", volume); }
  else { sleepIdx = constrain(sleepIdx + way, 0, SLEEP_COUNT - 1); prefs.putUChar("veille", sleepIdx); }
}
static void menuTap(int x, int y) {
  if (page == P_GAUGES) { open(P_ROOT); return; }
  if (y > 408 && abs(x - 233) < 75) {                     // la pastille du bas : Fermer ou Retour
    if (page == P_ROOT || page == P_REPLY) menu = false; else open(page == P_ROOM ? P_HOME : page == P_MUSIC || page == P_PHACT ? P_PHONE : page == P_ADJUST || page == P_PERSOS || page == P_PLACES || page == P_DIAG || page == P_ABOUT ? P_SETTINGS : page == P_TIMER || page == P_ALARM || page == P_PHONE ? P_TOOLS : P_ROOT);
    return;
  }
  if (page == P_TIMER && !timer.running && !focus.running && abs(y - 96) < 26 && abs(x - 233) < 100) {
    startFocus(); menu = false; say(TR("On s'y met : 25 minutes, puis une pause.", "Let's work: 25 minutes, then a break."), "concentres", millis()); soundPlay("chirp", volume); screenUntil = millis() + 8000; return;
  }
  if (page == P_ABOUT && abs(y - 366) < 28 && abs(x - 233) < 110 && !aiBusy()) {   // mise à jour du programme
    if (moodDirty) saveMood();
    const char *why = otaRun(showStatus);
    if (!why) { showStatus(TR("Mis à jour !", "Updated!")); delay(1500); ESP.restart(); }
    showStatus(why); delay(2500);
    lastActivity = menuSince = millis(); screenUntil = lastActivity + 8000;
    return;
  }
  if (slides()) {                                          // bords : diapo précédente ou suivante ; milieu, deux tapes : on ouvre
    static uint32_t tapAt = 0; static int tapSlide = -1;
    bool twice = tapSlide == slide && millis() - tapAt < 700;
    if (x < 70) homeSlide(-1);
    else if (x > 396) homeSlide(1);
    else if (!twice) { tapAt = millis(); tapSlide = slide; menuSince = tapAt; return; }
    else if (slide) { roomAt = slide - 1; part = 0; open(P_ROOM); }
    else if (comp.looseEntities() || !menuActions().empty()) { roomAt = -1; part = 0; open(P_ROOM); }
    else homeSlide(1);
    return;
  }
  auto list = bubbles();
  int k = bubbleHit(spotsFor(list.size()), x, y);
  if (k < 0 || k >= (int)list.size()) return;
  const Bubble b = list[k];
  const std::string &act = b.act;
  if (act == "objet") give(*b.care);
  else if (act == "suite") { part++; menuSince = millis(); }
  else if (act == "jauges") open(P_GAUGES);
  else if (act == "reglages") { part = 0; offAsked = 0; open(P_SETTINGS); }
  else if (act == "eteindre") {
    if (!offAsked || millis() - offAsked >= 5000) { offAsked = menuSince = millis(); soundPlay("bip", volume); }
    else {
      if (moodDirty) saveMood();
      saveLog(); prefs.putInt("pas", steps); prefs.putInt("pasJ", stepDay);
      netStop();
      showStatus(TR("Au revoir !", "Bye!")); soundPlay("ronron", volume); delay(1500);
      setScreen(false);
      powerOff();
    }
  }
  else if (act == "dormir") { if (asleep) wakeUp(); else fallAsleep(); }
  else if (act == "parler") {
    menu = false;
    if (!talkTo("")) say(WiFi.status() == WL_CONNECTED ? TR("Mes oreilles ne sont pas réglées.", "My ears aren't set up.") : TR("Je n'ai pas de Wi-Fi.", "I have no Wi-Fi."), "neutre", millis());
  }
  else if (act == "lumiere") { adjusting = A_LIGHT; open(P_ADJUST); }
  else if (act == "son") { adjusting = A_SOUND; open(P_ADJUST); }
  else if (act == "veille") { adjusting = A_SLEEP; open(P_ADJUST); }
  else if (act == "moins") { if (page == P_TIMER) timer.add(-1); else adjust(-1); }
  else if (act == "plus") { if (page == P_TIMER) timer.add(1); else adjust(1); }
  else if (act == "minuteur") { part = 0; open(timer.running || focus.running ? P_TIMER : P_TOOLS); }
  else if (act == "niveau") setMode(M_LEVEL);
  else if (act == "respirer") setMode(M_BREATH);
  else if (act == "compteur") setMode(M_COUNTER);
  else if (act == "qr") setMode(M_QR);
  else if (act == "message") startRecord(R_MESSAGE);
  else if (act == "compte") open(P_TIMER);
  else if (act == "telephone") open(P_PHONE);
  else if (act == "tel") { telOn = !telOn; prefs.putBool("tel", telOn); phoneApply(); menuSince = millis(); soundPlay("bip", volume); }
  else if (act == "teltxt") { telText = !telText; prefs.putBool("telTxt", telText); menuSince = millis(); soundPlay("bip", volume); }
  else if (act == "telsonne") { phoneSend("{\"t\":\"findPhone\",\"n\":true}"); telRing = millis(); menuSince = millis(); soundPlay("bip", volume); }
  else if (act == "telmusique") open(P_MUSIC);
  else if (act == "telactions") open(P_PHACT);
  else if (act == "teloubli2") { telForget = !telForget; prefs.putBool("telOubli", telForget); menuSince = millis(); soundPlay("bip", volume); }
  else if (act == "telgps") { telGps = !telGps; prefs.putBool("telGps", telGps); menuSince = millis(); soundPlay("bip", volume); }
  else if (act.rfind("mu:", 0) == 0) { phoneJson("\"t\":\"music\",\"n\":\"" + act.substr(3) + "\""); soundPlay("bip", volume); }
  else if (act.rfind("in:", 0) == 0) { phoneJson("\"t\":\"intent\",\"target\":\"broadcastreceiver\",\"action\":\"fr.rbot.compagnon." + act.substr(3) + "\""); soundPlay("bip", volume); }
  else if (act.rfind("rep:", 0) == 0) {
    std::string msg = reply4(atoi(act.c_str() + 4));
    phoneJson("\"t\":\"notify\",\"n\":\"REPLY\",\"id\":" + std::to_string(replyTo.id) + (replyTo.tel.empty() ? "" : ",\"tel\":\"" + cleanText(replyTo.tel, 30) + "\"") + ",\"msg\":\"" + msg + "\"");
    menu = false; say((TR("Envoyé : ", "Sent: ") + msg).c_str(), "content", millis()); soundPlay("chirp", volume);
  }
  else if (act == "teloubli") { phoneForget(); linkWatch = LinkWatch(); menuSince = millis(); soundPlay("bip", volume); }
  else if (act == "reveil") open(P_ALARM);
  else if (act == "h-" || act == "h+" || act == "m-" || act == "m+") { setAlarm(alarmAt() + (act[0] == 'h' ? 60 : 5) * (act[1] == '+' ? 1 : -1), alarmDays() ? alarmDays() : 1); soundPlay("bip", volume); }
  else if (act == "jours") { setAlarm(alarmAt(), (alarmDays() + 1) % 3); soundPlay("bip", volume); }
  else if (act == "veilleuse") lamp(true);
  else if (act == "blague") telling(joke(), "content", millis());
  else if (act == "devinette") telling(riddle(millis()), "concentres", millis());
  else if (act == "de" || act == "piece") { menu = false; sulking = false; lastCare = millis(); gameStart(game, act == "de" ? GAME_DIE : GAME_COIN, millis(), esp_random()); soundPlay("chirp", volume); }
  else if (act == "pas") telling(stepsLine(), "content", millis());
  else if (act == "dates") telling(countLine(), "content", millis());
  else if (act == "lancer") { startTimer(timer.minutes); menu = false; say((TR("C'est parti : ", "Here we go: ") + durationText(timer.minutes) + " !").c_str(), "concentres", millis()); soundPlay("chirp", volume); screenUntil = millis() + 8000; }
  else if (act == "arreter") { timer.stop(); menuSince = millis(); soundPlay("bip", volume); }
  else if (act == "cadrage") { bustOn = !bustOn; prefs.putBool("buste", bustOn); soundPlay("bip", volume); menuSince = millis(); }
  else if (act == "zen") { zen = !zen; prefs.putBool("zen", zen); vie = Routine(); offer = 0; nextChatter = millis() + chatterDelayMs("discret"); soundPlay("bip", volume); menuSince = millis(); }
  else if (act == "bavardage") { talk = (talk + 1) % 3; prefs.putUChar("talk", talk); }
  else if (act == "maison") { part = 0; slide = 0; open(P_HOME); }
  else if (act == "entite") { if (*haService(comp.entities[b.entity].id)) { netHomeCall(b.entity); soundPlay("bip", volume); } }
  else if (act == "wifi") netToggle();
  else if (act == "costume") { int next = (costumeChoice() + 1) % 4; prefs.putInt("costume", next); prefs.putInt("costStu", comp.behave.costume); soundPlay("bip", volume); menuSince = millis(); }
  else if (act == "persos") { part = 0; open(P_PERSOS); }
  else if (act == "perso") {
    if (b.entity < 0 || b.entity >= (int)persos.size() || aiBusy()) return;
    if (persos[b.entity].id == shownSlot()) { menu = false; return; }
    if (moodDirty) saveMood();
    netStop();
    if (storeSelect(persos[b.entity].id)) { showStatus(TR("J'arrive !", "Coming!")); delay(1200); ESP.restart(); }
    menu = false; say(TR("Je n'arrive pas à changer.", "I can't switch."), "tristes", millis()); screenUntil = millis() + 8000;
  }
  else if (act == "lieux") open(P_PLACES);
  else if (act == "diag") open(P_DIAG);
  else if (act == "apropos") open(P_ABOUT);
  else if (act == "chezmoi") { std::string line = setHome(); menu = false; say(line.c_str(), "content", millis()); soundPlay(here.known ? "chirp" : "bip", volume); screenUntil = millis() + 8000; }
  else if (act == "garer") { parkHere(); soundPlay(here.known ? "chirp" : "bip", volume); menuSince = millis(); }
  else if (act == "finir") { focus.stop(); menuSince = millis(); soundPlay("bip", volume); }
  else if (act == "action") { if (!comp.homeUrl.empty()) { netAction(comp.homeUrl + "/api/webhook/" + b.home->webhook, "{\"evenement\":\"menu\"}"); soundPlay("bip", volume); } }
  else if (act == "recevoir" && !aiBusy()) { if (moodDirty) saveMood(); netStop(); receiveMode(true, longPress, setClock); }
  else if (act == "jeu" || act == "manger" || act == "boire" || act == "fumer") { listCat = act; part = 0; open(P_LIST); }
}

// Il se souvient de la dernière visite : après deux jours ou plus, il le dit.
static bool reunion(uint32_t now) {
  if (today <= 0 || asleep) return false;
  std::string line = missedLine(memo, today);
  bool first = memo.seen != today;
  memo.seen = today;
  if (first) prefs.putBytes("souv", &memo, sizeof memo);
  if (line.empty()) return false;
  say(line.c_str(), "content", now);
  shownMove = "approche"; shownUntil = now + 6000; screenUntil = now + 12000;
  soundPlay("chirp", volume);
  return true;
}

// Il a proposé quelque chose et on a tapé deux fois : c'est oui.
static void acceptOffer(uint32_t now) {
  int k = offer;
  offer = 0; shownUntil = 0; lastCare = now; closer(1);
  if (k == 2) telling(joke(), "content", now);
  else if (k == 3) telling(riddle(now), "concentres", now);
  else if (k == 4 || k == 5) { listCat = k == 4 ? "manger" : "boire"; part = 0; menu = true; open(P_LIST); }
  else {
    std::vector<const Care *> games;
    for (const Care &c : comp.care) if (c.cat == "jeu") { int g = gameByName(c.game); if (g && g != GAME_PARROT && g != GAME_SEEK) games.push_back(&c); }
    if (!games.empty()) give(*games[esp_random() % games.size()]);
  }
}

// ---------- tactile : double tape, tapes répétées, caresse, appui long ----------
static void handleTouch(uint32_t now) {
  static bool was = false, moved = false, longDone = false, swallow = false;
  static int sx, sy, lx, ly;
  static uint32_t since = 0;
  static Taps tapper;
  int16_t x[1], y[1];
  bool down = hasTouch && touch.getPoint(x, y, 1) > 0;
  static bool dialing = false;
  static int px, py;
  if (down) { px = lx; py = ly; lx = x[0]; ly = y[0]; lastActivity = now; lastCare = now; fingerX = lx; fingerAt = now; }
  if (down && was && game.kind == GAME_MAZE && !menu) mazeMove(game, lx - px, ly - py, now);   // à défaut de pencher : on le glisse du doigt
  if (down && !was) {
    sx = lx; sy = ly; since = now; moved = longDone = dialing = false;
    swallow = !screenOn;
    if (findUntil) { swallow = true; setScreen(true); found(now); }
    else if (alarmSince) { swallow = true; stopAlarm(now); }
    else if (lampUntil) { swallow = true; lamp(false); }
    else if (swallow) {
      if (asleep) { setScreen(true); say(TR("Chut... je dors. Appui long pour me réveiller.", "Shh... I'm asleep. Long press to wake me."), "endormi", now); }
      else if (!reunion(now) && !tellMorning(now)) trigger(EV_reveil, true);
    }
  }
  if (down && (abs(lx - sx) > 60 || abs(ly - sy) > 60)) moved = true;
  // minuteur : le doigt qui tourne sur le bord règle les minutes
  if (down && was && !swallow && menu && page == P_TIMER && !timer.running && (sx - 233) * (sx - 233) + (sy - 233) * (sy - 233) > 150 * 150 && bubbleHit(spotsFor(3), sx, sy) < 0) {
    if (!dialing && (abs(lx - sx) > 15 || abs(ly - sy) > 15)) { dialing = true; timer.turned = 0; timer.turn(dialAngle(sx, sy, lx, ly)); }
    else if (dialing) timer.turn(dialAngle(px, py, lx, ly));
    if (dialing) longDone = true;
  }
  if (down && !swallow && !moved && !longDone && now - since > 1200) {
    longDone = true; open(P_ROOT);
    if (mode) { mode = M_NONE; }                       // appui long : on quitte l'écran à part
    else if (game.kind) { game = Game(); }                  // appui long pendant un jeu : on arrête
    else menu = !menu;
  }
  // Une seule tape ne dérange pas ce qu'il est en train de faire : il faut en donner deux. La caresse reste.
  // Les menus, les jeux, le compteur et l'arrêt d'une sonnerie réagissent toujours à la première.
  if (!down && was && !swallow && !longDone) {
    bool tap = !moved && now - since < 600;
    if (timer.ringing) { timer.stop(); shownUntil = 0; tapper.reset(); }
    else if (menu && slides() && abs(lx - sx) > 60 && abs(lx - sx) > abs(ly - sy)) { homeSlide(lx < sx ? 1 : -1); tapper.reset(); }
    else if (menu) { menuTap(lx, ly); tapper.reset(); }
    else if (mode) { modeTap(lx, ly, moved); tapper.reset(); }
    else if (recording) {}                              // il écoute
    else if (game.kind) {
      tapper.reset();
      gameTap(game, lx, ly, now, esp_random());
      if (!game.move.empty()) { shownMove = game.move; shownExpr = "content"; shownFrom = now; shownUntil = now + 1600; shownText.clear(); game.move.clear(); soundPlay("bip", volume); }
    }
    else if (moved) {                                    // la caresse
      tapper.reset();
      if (asleep) say(TR("Chut... je dors. Appui long pour me réveiller.", "Shh... I'm asleep. Long press to wake me."), "endormi", now);
      else if (sulking) { sulking = false; say(TR("Bon... ça va. Mais ne recommence pas.", "OK... we're fine. Don't do it again."), "fermes_souriants", now); shownMove = "approche"; soundPlay("ronron", volume); closer(1); }
      else if (!reunion(now)) { trigger(EV_caresse, true); closer(1); dayLog.strokes++; saveLog(); }
    }
    else if (tap) {
      int n = tapper.feed(now);
      if (n == 5 && !asleep && !sulking) { trigger(EV_tapes_repetees, true); closer(1); }
#ifdef BOARD_WATCH
      else if (n == 1 && comp.face.on && !asleep) asideAt = now;   // une tape : il se pousse, on lit l'heure
#endif
      else if (n != 2) {}                                // une tape seule (ou en trop) : il continue
      else if ((int32_t)(replyUntil - now) > 0 && !asleep && phoneLinked()) { replyUntil = 0; shownUntil = 0; menu = true; open(P_REPLY); }
      else if (sulking && !asleep) { say("Hmpf.", "fronces", now); soundPlay("grogne", volume); }
      else if (nag.index >= 0) { nag.index = -1; say(TR("C'est noté, bravo !", "Noted, well done!"), "content", now); shownMove = "saute"; soundPlay("chirp", volume); closer(1); }
      else if (offer && (int32_t)(offerUntil - now) > 0 && !asleep) acceptOffer(now);
      else if (!asleep && playMessage(now)) {}
      else if (!asleep && giveNote(now)) {}
      else if (tellNow(now)) {}
      else if (!asleep && comp.behave.journal && hourNow >= 21 && prefs.getInt("recit", 0) != today) {
        prefs.putInt("recit", today);
        std::string line = journalLine(dayLog);
        say(line.c_str(), "fermes_souriants", now); shownMove = "assis"; shownUntil = now + 9000;
      }
      else if (tellMorning(now)) closer(1);
      else if (asleep) say(TR("Chut... je dors. Appui long pour me réveiller.", "Shh... I'm asleep. Long press to wake me."), "endormi", now);
      else if (!reunion(now)) { trigger(EV_tape_douce, true); closer(1); }
    }
  }
  was = down;
}

static void handleMotion(uint32_t now) {
  static uint32_t last = 0;
  if (!hasImu || now - last < 20) return;
  last = now;
  float x, y, z;
  if (!imu.getDataReady() || !imu.getAccelerometer(x, y, z)) return;
  accX = x; accY = y; accZ = z;
  if (mode == M_LEVEL) {
    float ax, ay; levelAngles(x, y, z, ax, ay);
    levelX += 0.15f * (ax - levelX); levelY += 0.15f * (ay - levelY);
    return;
  }
  if (game.kind != GAME_MAZE) {                          // ses pas de la journée
    int n = pedometer.feed(sqrtf(x * x + y * y + z * z), now);
    if (n) {
      if (today > 0 && stepDay != today) { steps = 0; stepDay = today; }
      const char *bravo = stepMilestone(steps, steps + n);
      steps += n; stepsDirty = true;
      if (bravo && !asleep && !menu && !game.kind && !alarmSince && !mode && !recording) announce(bravo, "content", "saute", "melodie", 8000);
    }
  }
  if (game.kind == GAME_MAZE) {                          // on le fait rouler : les autres gestes attendent
    float dx = x - baseX, dy = y - baseY;
    if (fabsf(dx) > 0.04f || fabsf(dy) > 0.04f) mazeMove(game, dx * 25, dy * 25, now);
    lastActivity = now;
    return;
  }
  static float slowX = 0, slowY = 0;
  static bool first = true;
  if (first) { slowX = x; slowY = y; first = false; }
  slowX += 0.008f * (x - slowX); slowY += 0.008f * (y - slowY);   // la position habituelle ; on glisse quand on s'en écarte
#ifdef BOARD_WATCH
  if (!screenOn) return;                  // au poignet, bouger ne déclenche rien tant que l'écran est éteint
#endif
  int slide = comp.behave.slide;
  float gain = slide >= 3 ? 220 : slide <= 1 ? 120 : 160, dead = slide >= 3 ? 6 : slide <= 1 ? 20 : 12;
  float tx = constrain((x - slowX) * gain, -90.0f, 90.0f), ty = constrain((y - slowY) * gain, -60.0f, 60.0f);
  slideX += 0.12f * ((slide && fabsf(tx) > dead ? tx : 0) - slideX); slideY += 0.12f * ((slide && fabsf(ty) > dead ? ty : 0) - slideY);
  static Rocking sideways, forward;
  sideways.level = forward.level = comp.behave.rock;
  bool rocked = sideways.feed(x, y, z, now);
  rocked = forward.feed(y, x, z, now) || rocked;
  if (rocked && comp.behave.rock && !asleep && !menu && !game.kind && !mode && !recording && !sulking && !alarmSince && !lampUntil && !pedometer.walking(now)) {
    if ((int32_t)(napUntil - now) <= 0) { dayLog.naps++; saveLog(); say(TR("Mmh... continue à me bercer...", "Mmm... keep rocking me..."), "mi_clos", now); shownMove = "couche"; soundPlay("ronron", volume); if (!screenOn) setScreen(true); }
    napUntil = now + 45000; screenUntil = now + 45000; lastCare = lastActivity = now;
  }
  int ev = motion.feed(x, y, z, now);
  if (ev < 0) return;
#ifdef BOARD_WATCH
  if (ev != EV_secoue) return;            // un bras bouge sans cesse : seule une vraie secousse compte
#endif
  if (findUntil) { if (ev == EV_secoue) found(now); return; }
  if (alarmSince) { if (ev == EV_secoue) stopAlarm(now); return; }      // secoue-moi pour arrêter le réveil
  if (ev == EV_secoue) lastCare = now;
  if (ev == EV_secoue && (game.kind == GAME_RPS || game.kind == GAME_DIE || game.kind == GAME_COIN || game.kind == GAME_BALL)) { gameShake(game, now, esp_random()); soundPlay("bip", volume); return; }
  if (!screenOn && ev == EV_secoue) ev = EV_reveil;
  bool wasAsleep = asleep;
  trigger(ev, ev != EV_face_contre_table);
  if (ev == EV_face_contre_table && !wasAsleep) {       // posé face contre table : « Dormir », jusqu'à ce qu'on le retourne
    menu = false; game = Game(); asleep = true; flipped = true; lampUntil = 0; riddleAt = 0; mode = M_NONE; seeking = false;
    prefs.putBool("dodo", true); prefs.putBool("pile", true);
    shownExpr = "endormi"; shownUntil = now + 2000; screenUntil = now + 2000; lastActivity = now - 8000;
  }
}
// retourné : il se réveille (seulement s'il dormait à cause de ça)
static void handleFlip() {
  static bool down = false;
  if (!hasImu) return;
  if (motion.downDone) down = true;
  else if (down) { down = false; if (flipped) wakeUp(); }
}

static void handleSound(uint32_t now) {
  static Ears ears;
  float level = micLevel();
  if (level == -1) return;
  // son de la carte, menu ou doigt sur l'écran : ce n'est pas quelqu'un d'autre qui fait du bruit
  if (level < 0 || menu || mode || recording || aiBusy() || now - lastActivity < 1500) { ears.deaf(now); return; }
  static Beat beat;
  if (level >= 0) micNow = level;
  beat.level = comp.behave.dance;
  if (beat.feed(level, now) && comp.behave.dance && screenOn && !asleep && !sulking && (int32_t)(napUntil - now) <= 0 && !(focus.running && !focus.rest)) {
    if (wantDance(now)) {
      if ((int32_t)(now - shownUntil) > 0) say(TR("Oh, de la musique !", "Oh, music!"), "content", now);
      screenUntil = now + 8000;
    }
  }
  int ev = ears.feed(level, now);
  if ((int32_t)(danceUntil - now) > 0) return;             // il danse : la musique n'est pas un « bruit fort »
  // on ne rallume pas l'écran pour un bruit : la batterie y passerait
  if (ev < 0 || !screenOn || (ev != EV_bruit_fort && (int32_t)(shownUntil - now) > 0)) return;
  trigger(ev, false);
}

static void handleGps(uint32_t now) {
  static std::string line;
  static uint32_t baud = 9600, since = 0, lastMove = 0;
  static int moving = 0;
  static bool armed = true;
  while (Serial1.available()) {
    char c = (char)Serial1.read();
    if (c == '\n') {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      if (!line.empty() && line[0] == '$') gpsSeen = true;
      float la, lo;
      float v = nmeaSpeedKmh(line);
      if (nmeaPosition(line, la, lo)) { lastFix = now; netSetPosition(la, lo); here = {la, lo, true}; course = v >= 2.5f ? nmeaCourse(line) : -1; }
      if (v >= 2.5f && v < 30) { lastMove = now; if (++moving >= 10 && armed) { armed = false; trigger(EV_deplacement_gps, false); } }
      else if (v >= 0) moving = 0;
      line.clear();
    } else if (line.size() < 100) line += c;
  }
  if (!armed && now - lastMove > 300000) armed = true;
  if (!gpsSeen && now < 60000 && now - since > 5000) {   // vitesse du port inconnue : on essaie les deux
    since = now; baud = baud == 9600 ? 115200 : 9600; Serial1.updateBaudRate(baud);
  }
}

// ---------- commandes du Studio (port USB) ----------
// Wi-Fi, jeton et IA réglés depuis le PC par le câble : « P champ valeur » pour chaque champ, puis « P! ».
// Rien n'est renvoyé des mots de passe ni des clés.
static void paramCommand(const std::string &l) {
  static std::map<std::string, String> staged;
  if (l == "P?") {
    Preferences n; n.begin("net", false);
    String ssid = n.getString("ssid", ""), ip = netConnected() ? WiFi.localIP().toString() : String("-");
    bool token = n.getString("jeton", "").length();
    n.end();
    Serial.printf("PARAM wifi=%s ip=%s jeton=%s ia=%s son=%s reseau=%s\n", netConnected() ? "connecte" : "non", ip.c_str(), token ? "oui" : "non", aiReady() ? "oui" : "non", audioState(), ssid.c_str());
    return;
  }
  if (l == "P!") {
    auto has = [&](const char *k) { return staged.count(k) > 0; };
    if (has("ssid") || has("ssid2") || has("ville") || has("pass") || has("pass2")) {
      Preferences n; n.begin("net", false);
      auto value = [&](const char *k) { return has(k) ? staged[k] : n.getString(k, ""); };
      String ssid = value("ssid"), ssid2 = value("ssid2"), city = value("ville");
      // un réseau qui change ne garde pas l'ancien mot de passe
      String pass = has("pass") ? staged["pass"] : ssid == n.getString("ssid", "") ? n.getString("pass", "") : String();
      String pass2 = has("pass2") ? staged["pass2"] : ssid2 == n.getString("ssid2", "") ? n.getString("pass2", "") : String();
      n.end();
      if (ssid.length()) netSave(ssid, pass, ssid2, pass2, city);
    }
    if (has("jeton")) netSaveToken(staged["jeton"]);
    for (const char *k : {"type", "url", "mod", "cle", "surl", "smod", "scle", "voix", "turl", "tmod", "tvoix", "tcle"})
      if (has(k)) { aiSaveFields(staged); break; }
    staged.clear();
    Serial.println("PARAM fini");
    Serial.flush();
    delay(300);
    ESP.restart();                          // repart avec les nouveaux réglages
  }
  size_t sp = l.find(' ', 2);
  if (l.size() > 2 && l[1] == ' ' && sp != std::string::npos && staged.size() < 24) staged[l.substr(2, sp - 2)] = l.substr(sp + 1).c_str();
}
static void command(const std::string &l) {
  if (!l.empty() && l[0] == 'P') { paramCommand(l); return; }
  if (l == "s") { soundPlay("melodie", 5); Serial.printf("PARAM son=%s\n", audioState()); return; }   // essai du son, au plus fort
  if (l == "c" && hasImu) { for (int i = 0; i < 3; i++) motion.up[i] = motion.g[i]; prefs.putBytes("up", motion.up, sizeof motion.up); }
  else if (l == "r") { for (int i = 0; i < 3; i++) mood.g[i] = comp.start[i]; saveMood(); }
  else if (l.rfind("t ", 0) == 0) setClock((time_t)strtoll(l.c_str() + 2, nullptr, 10));
  else if (l.rfind("e ", 0) == 0) trigger(eventByName(l.substr(2)), true);
  else if (usbCommand(l, showStatus)) return;
  else if (l != "i") return;
  Serial.printf("COMPAGNON id=%s fw=1 conf=%d hum=%d eva=%d bat=%d gps=%d heure=%d sd=%s name=%s\n",
                comp.id.c_str(), mood.g[0], mood.g[1], mood.g[2], gPow.pct, gpsSeen, hourNow, sdActive() ? "utilisee" : sdReady() ? "presente" : "absente", comp.name.c_str());
}
static void handleSerial() {
  static std::string line;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n') { command(line); line.clear(); }
    else if (c != '\r' && line.size() < 700) line += c;
  }
}

static void fatal(const char *m) {
  canvas->fillScreen(RGB565_BLACK); drawCentered(m, 233, RGB565_WHITE); canvas->flush();
  while (true) { Serial.println(m); delay(2000); }
}

// animation de démarrage (voir splash.h)
static void splash() {
  uint32_t start = millis(), t = 0;
  while (t < SPLASH_MS) { t = millis() - start; splashDraw(canvas->getFramebuffer(), W, t); canvas->flush(); delay(1); }
}

// Les réglages de la carte (son, lumière, téléphone, maison, voiture...) suivent d'un personnage à l'autre ;
// les jauges, la complicité et les souvenirs restent propres à chacun.
static void followSettings(const std::string &now) {
  Preferences card; card.begin("_carte", false);
  String last = card.getString("dernier", "");
  if (last.length() && last != now.c_str()) {
    Preferences old; old.begin(last.c_str(), true);
    static uint8_t buf[512];
    for (const char *k : {"up", "maison", "auto"}) { size_t n = old.getBytesLength(k); if (n && n <= sizeof buf && old.getBytes(k, buf, n) == n) prefs.putBytes(k, buf, n); }
    for (const char *k : {"vol2", "bright2", "veille", "minut"}) if (old.isKey(k)) prefs.putUChar(k, old.getUChar(k));
    for (const char *k : {"tel", "telTxt", "telOubli", "telGps", "buste"}) if (old.isKey(k)) prefs.putBool(k, old.getBool(k));
    if (old.isKey("telPin")) prefs.putUInt("telPin", old.getUInt("telPin"));
    if (old.isKey("telZone")) prefs.putInt("telZone", old.getInt("telZone"));
    if (old.isKey("mots")) prefs.putString("mots", old.getString("mots"));
    old.end();
  }
  card.putString("dernier", now.c_str());
  card.end();
}

void setup() {
  Serial.setRxBufferSize(8192);
  Serial.setTxBufferSize(1024);
  Serial.begin(115200);
#ifdef BOARD_WATCH
  watchBoot();
#endif
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  delay(100);
  if (!canvas->begin()) { Serial.println("ecran KO"); while (true) delay(1000); }
  touch.setPins(PIN_TP_RST, PIN_TP_INT);
  hasTouch = touch.begin(Wire, ADDR_TOUCH, PIN_I2C_SDA, PIN_I2C_SCL);
  if (hasTouch) { touch.setMaxCoordinates(W, H); touch.setMirrorXY(true, true); }
  hasRtc = rtc.begin(Wire, PIN_I2C_SDA, PIN_I2C_SCL);
  hasImu = imu.begin(Wire, ADDR_IMU, PIN_I2C_SDA, PIN_I2C_SCL);
  if (hasImu) {
    imu.configAccelerometer(SensorQMI8658::ACC_RANGE_4G, SensorQMI8658::ACC_ODR_125Hz);
    imu.enableAccelerometer();
  }
  if (!LittleFS.begin(true)) fatal(TR("Mémoire illisible", "Memory unreadable"));
  storageInit();
  std::string text;
  File f = storeOpen("/c.txt");
  if (f) { text.resize(f.size()); f.read((uint8_t *)&text[0], text.size()); f.close(); }
  File hf = storeOpen("/h.txt");                  // réglages maison, envoyés à part
  if (hf && !text.empty()) { std::string extra(hf.size(), 0); hf.read((uint8_t *)&extra[0], extra.size()); text += extra; }
  if (hf) hf.close();
  if (text.empty() || !companionParse(text, comp)) { setScreen(true); splash(); receiveMode(false, longPress, setClock); }   // pas encore de compagnon

  prefs.begin(comp.id.substr(0, 15).c_str(), false);
  followSettings(comp.id.substr(0, 15));
  for (int i = 0; i < 3; i++) mood.g[i] = comp.start[i];
  Mood saved;
  if (prefs.getBytes("mood", &saved, sizeof saved) == sizeof saved) mood = saved;
  Needs kept;
  if (prefs.getBytes("needs", &kept, sizeof kept) == sizeof kept) needs = kept;
  prefs.getBytes("up", motion.up, sizeof motion.up);
  static const int OLD_VOLUME[] = {0, 2, 3, 5};          // réglages d'une version précédente
  volume = constrain(prefs.getUChar("vol2", OLD_VOLUME[prefs.getUChar("vol", 2) & 3]), 0, 5);
  bright = constrain(prefs.getUChar("bright2", prefs.getUChar("bright", 3) * 2), 1, 10);
  sleepIdx = constrain(prefs.getUChar("veille", 3), 0, SLEEP_COUNT - 1);
  asleep = prefs.getBool("dodo", false);
  flipped = asleep && prefs.getBool("pile", false);
  timer.minutes = constrain(prefs.getUChar("minut", 10), 1, 180);
  Bond was;
  if (prefs.getBytes("lien", &was, sizeof was) == sizeof was) bond = was;
  Memory old;
  prefs.getBytes("auto", &car, sizeof car);
  prefs.getBytes("maison", &home, sizeof home);
  prefs.getBytes("jour", &dayLog, sizeof dayLog);
  alarmRung = prefs.getInt("alDay", 0);
  steps = prefs.getInt("pas", 0); stepDay = prefs.getInt("pasJ", 0);
  notes = prefs.getString("mots", "").c_str();
  netNotes(noteKeep);
  voiceWaiting = LittleFS.exists(VOICE_FILE);
  if (prefs.getBytes("souv", &old, sizeof old) == sizeof old) { memo = old; memo.meal[23] = memo.game[23] = 0; }
  zen = prefs.getBool("zen", false);
  talk = prefs.getUChar("talk", comp.talk == "bavard" ? 2 : comp.talk == "discret" ? 0 : 1) % 3;
  bustOn = prefs.getBool("buste", false);

  powerInit();
  audioInit();
#ifndef BOARD_WATCH
  Serial1.begin(9600, SERIAL_8N1, PIN_GPS_RX, PIN_GPS_TX);
#endif
  readClock();
  netInit(homeEvent, homeState, homeTime, talkTo, replyText, showStatus);
  telForget = prefs.getBool("telOubli", true); telGps = prefs.getBool("telGps", false); telZone = prefs.getInt("telZone", 0);
  telOn = prefs.getBool("tel", false); telText = prefs.getBool("telTxt", false); telPin = prefs.getUInt("telPin", 0);
  if (telOn) phoneApply();
  aiLocal(understood);
  if (comp.home) netHomeSetup(comp);
  if (comp.meet) netMeet(comp.name);
  setScreen(true);
  splash();                                                // reste à l'écran pendant le chargement des images
  preloadSprites(comp);
  trigger(EV_reveil, true);
}

void loop() {
  uint32_t now = millis();
  static uint32_t lastSlow = 0, lastEscape = 0;
  static bool usbWas = gPow.usb, lowDone = false;
  static int nightDay = 0;

  handleTouch(now);
  handlePhone(now);
  if (telRing && now - telRing > 20000) { telRing = 0; phoneSend("{\"t\":\"findPhone\",\"n\":false}"); }
  handleMotion(now);
#ifdef BOARD_WATCH
  if (watchButtonHeld()) powerOff();
  if (watchRaised(accX, accY, accZ, now) && !screenOn && !asleep) { lastActivity = now; setScreen(true); }
#else
  handleFlip();
#endif
  handleSound(now);
#ifndef BOARD_WATCH
  handleGps(now);
#endif
  handleSerial();
  handleRecord();
  netPoll();
  handleAi(millis());
  now = millis();

  static uint32_t lastNeed = 0;
  static Progress job;                                  // impression 3D... : on annonce la fin ou l'arrêt
  if (comp.home && !comp.progress.id.empty()) {
    int ev = job.feed(haPercent(netHomeProgress()), jobNow());
    if (ev != JOB_EV_NONE && !asleep) {
      bool done = ev == JOB_EV_DONE;
      std::string line = comp.progress.name + (done ? TR(" : terminé !", ": done!") : TR(" : arrêtée à ", ": stopped at ") + std::to_string(job.last < 0 ? 0 : job.last) + " %");
      say(line.c_str(), done ? "content" : "tristes", now);
      shownMove = done ? "saute" : "immobile"; soundPlay(done ? "melodie" : "bip", volume); screenUntil = now + 20000; shownUntil = now + 8000;
      if (!screenOn) setScreen(true);
      lastActivity = now;
    }
  }
  if (timer.tick(millis())) { menu = false; game = Game(); mode = M_NONE; }
  if (timer.ringing) {                                   // il sonne jusqu'à ce qu'on le touche (une minute au plus), même s'il dort
    static uint32_t ring = 0;
    now = millis();
    if (now - timer.rang > 60000) timer.stop();
    else {
      if (now - ring > 4000 || now - timer.rang < 50) {
        ring = now; say(TR("C'est l'heure ! Touche-moi.", "Time's up! Touch me."), "grands_ouverts", now); shownMove = "saute"; soundPlay("alarme", volume);
      }
      screenUntil = now + 3000; if (!screenOn) setScreen(true);
    }
  }
  // ---- réveil : la lumière monte, le son aussi ; on l'arrête en le touchant ou en le secouant ----
  if (alarmSince) {
    static uint32_t ring = 0;
    now = millis();
    uint32_t t = now - alarmSince;
    if (t > 5 * 60000u) alarmSince = 0;                     // personne : il abandonne
    else {
      if (now - ring > 4000 || t < 50) {
        ring = now; say(TR("Debout ! Secoue-moi ou touche-moi.", "Get up! Shake or touch me."), "grands_ouverts", now); shownMove = "saute";
        int loud = 1 + t / 12000;
        soundPlay("alarme", min(loud, max(volume, 4)));      // il sonne même si le son est coupé
      }
      screenUntil = now + 3000; if (!screenOn) setScreen(true);
    }
  }
  if (findUntil) {                                       // « Où es-tu ? » : il sonne fort, même en sourdine
    static uint32_t ring = 0;
    now = millis();
    if ((int32_t)(now - findUntil) >= 0) findUntil = 0;
    else {
      if (now - ring > 1500) { ring = now; say(TR("Je suis là !", "I'm here!"), "grands_ouverts", now); shownMove = "saute"; soundPlay("alarme", 5); }
      screenUntil = now + 3000; if (!screenOn) setScreen(true);
    }
  }
  if (riddleAt && (int32_t)(millis() - riddleAt) >= 0 && !menu && !game.kind && !mode && !recording) { riddleAt = 0; now = millis(); telling(TR("Réponse : ", "Answer: ") + riddleAnswer, "content", now); shownMove = "saute"; }
  // ---- concentration, rappels, maison, agenda, voisins, bouderie ----
  int step = focus.tick(millis());
  if (step == FOCUS_BREAK || step == FOCUS_DONE) { dayLog.focus++; saveLog(); }
  if (step == FOCUS_BREAK) announce(TR("Pause ! 5 minutes, étire-toi.", "Break! 5 minutes, stretch."), "content", "saute", "melodie", 8000);
  else if (step == FOCUS_WORK) announce(TR("On reprend ! Tour ", "Back to it! Round ") + std::to_string(focus.round) + "/4.", "concentres", "salut", "chirp", 6000);
  else if (step == FOCUS_DONE) { announce(TR("Quatre tours ! Beau travail.", "Four rounds! Great work."), "fermes_souriants", "tourne", "melodie", 10000); closer(2); }
  now = millis();
  static uint32_t lastCheck = 0;
  if (now - lastCheck > 2000) {
    lastCheck = now;
    season = comp.behave.season && yearNow ? seasonOf(monthNow, dateNow) : SEASON_NONE;
    if (!alarmSince && hourNow >= 0 && !(menu && page == P_ALARM) && alarmDue(alarmAt(), alarmDays(), today, hourNow * 60 + minuteNow, alarmRung)) {
      prefs.putInt("alDay", alarmRung);
      menu = false; game = Game(); lampUntil = 0; napUntil = 0; sulking = false; riddleAt = 0; mode = M_NONE;
      alarmSince = now;
    }
    if (seeking) {                                       // chaud-froid : il commente quand la distance change
      if (now - seekAt > 1800000u) seeking = false;
      else if (!asleep && !mode && !game.kind) {
        const char *hint = seek.feed(here);
        if (hint && seek.armed) announce(hint, seek.found ? "content" : "alertes", seek.found ? "saute" : "immobile", seek.found ? "melodie" : "chirp", 7000);
        if (seek.found) { seeking = false; closer(2); }
      }
    }
    if (stepsDirty) { static uint32_t saved = 0; if (now - saved > 30000) { saved = now; prefs.putInt("pas", steps); prefs.putInt("pasJ", stepDay); stepsDirty = false; } }
    // l'humeur du jour : une fois par jour, grognon le lundi, en forme le vendredi
    if (comp.behave.weekday && today > 0 && hourNow >= 7 && !asleep && screenOn && !menu && !game.kind && !mode && !recording && !aiBusy() && !alarmSince && now - lastEventAt > 12000 && (int32_t)(now - shownUntil) > 0 && prefs.getInt("jsem", 0) != today) {
      prefs.putInt("jsem", today);
      int delta = 0;
      std::string line = weekdayLine(weekdayOf(today), esp_random(), delta);
      mood.g[1] = constrain(mood.g[1] + delta, 0, 100); moodDirty = true;
      std::string soon = countdownLine(comp.dates, yearNow, monthNow, dateNow, 30);
      if (!soon.empty()) line += " " + soon + ".";
      say(line.c_str(), delta < 0 ? "fronces" : delta > 0 ? "content" : "neutre", now);
      shownMove = delta > 0 ? "saute" : "immobile"; shownUntil = now + 7000;
    }
    if (hourNow >= 9 && !asleep && !aiBusy() && prefs.getInt("fete", 0) != today) {   // un jour de fête : il le dit une fois
      bool fete = false;
      std::string line = dateLine(comp.dates, yearNow, monthNow, dateNow, &fete);
      if (fete) { prefs.putInt("fete", today); partyUntil = now + 20000; announce(line, "content", "saute", "melodie", 15000); }
    }
    int move = away.wifi(netConnected(), now);
    if (move == HOME_NONE && comp.home && !comp.person.empty()) move = away.presence(netHomePerson(), now);
    if (move == HOME_NONE) move = away.gps(here, home, now);
    if (move == HOME_BACK && !asleep) announce(noteCount(notes) || voiceWaiting ? TR("Te voilà rentré ! J'ai un mot pour toi, tape deux fois.", "You're home! I have a note, tap twice.") : TR("Te voilà ! Bienvenue à la maison.", "There you are! Welcome home."), "content", "saute", "melodie", 12000);
    else if (move == HOME_LEFT && !asleep && screenOn) announce(TR("Bonne route !", "Safe trip!"), "content", "salut", "bip", 4000);
    if (comp.home && !comp.night.empty()) {              // la lumière du soir s'éteint : il bâille
      static int lamp = -1;
      HaState s = netHomeNight();
      if (s.known && s.state != "unavailable" && s.state != "unknown") {
        int lit = s.state == "on";
        if (lamp == 1 && !lit && !asleep && hourNow >= 0 && (hourNow >= 20 || hourNow < 3)) announce(TR("Tu éteins ? Alors bonne nuit...", "Lights out? Good night then..."), "mi_clos", "couche", "ronron", 8000);
        lamp = lit;
      }
    }
    for (size_t i = 0; i < comp.reminders.size() && i < 8; i++)
      if (hourNow >= 0 && reminderDue(comp.reminders[i], remindState[i], today, hourNow * 60 + minuteNow)) { nag.index = (int)i; nag.count = 0; }
    if (comp.home && !asleep && !aiBusy()) {
      for (size_t i = 0; i < comp.watches.size() && i < 8; i++)
        if (watchFeed(watching[i], comp.watches[i], netHomeWatched(i), now)) announce(comp.watches[i].text, "alertes", "salut", "melodie", 15000);
      static int told = 0;
      Appointment a = netAppointment();
      if (hourNow >= 0 && appointmentSoon(a, today, hourNow * 60 + minuteNow) && told != a.day * 1440 + a.minute) { told = a.day * 1440 + a.minute; announce(TR("Bientôt ! ", "Soon! ") + appointmentLine(a, today), "alertes", "toque", "melodie", 15000); }
      if (netTodoFailed()) announce(TR("Je n'ai pas pu l'ajouter à la liste.", "I couldn't add it to the list."), "tristes", "immobile", "bip", 8000);
    }
    static std::string friendName; static uint32_t friendAt = 0;
    std::string peer = comp.meet ? netPeer() : "";
    if (!peer.empty() && !asleep && (peer != friendName || now - friendAt > 600000u)) { friendName = peer; friendAt = now; announce(TR("Oh ! Salut ", "Oh! Hi ") + peer + " !", "content", "salut", "chirp", 8000); }
    if (comp.behave.sulk && !asleep && !sulking && !focus.running && hourNow >= 9 && hourNow < 21 && now - lastCare > comp.behave.sulk * 3600000u) { sulking = true; say(TR("Tu m'as oublié...", "You forgot me..."), "fronces", now); }
  }
  if (nag.index >= 0 && nag.index < (int)comp.reminders.size() && !asleep && !(focus.running && !focus.rest) && (!nag.count || millis() - nag.at > 300000u)) {
    if (nag.count >= 3) nag.index = -1;                  // trois fois sans réponse : il laisse tomber
    else {
      const Companion::Reminder &r = comp.reminders[nag.index];
      nag.count++; nag.at = millis();
      announce(r.text, r.expression.c_str(), "toque", "chirp", 30000);
    }
  }
  now = millis();
  if (now - lastNeed >= 1000) { uint32_t s = (now - lastNeed) / 1000; needsTick(needs, mood, s); lastNeed += s * 1000; moodDirty = true; }

  if (now - lastSlow > 2000) {
    lastSlow = now;
    powerPoll(); readClock();
    if (gPow.usb && !usbWas) trigger(EV_en_charge, false);
    usbWas = gPow.usb;
    if (gPow.usb || gPow.pct > 25) lowDone = false;
    else if (gPow.battery && gPow.pct >= 0 && gPow.pct <= 15 && !lowDone) { lowDone = true; trigger(EV_batterie_faible, false); }
    if (hourNow == 22 && minuteNow >= 30 && nightDay != dayNow) { nightDay = dayNow; trigger(EV_bonne_nuit, false); }
    int period = hourNow < 0 ? -1 : periodEvent(hourNow);
    if (period >= 0 && !asleep && screenOn && !menu && now - lastEventAt > 8000 && greeted[period - EV_bonjour] != dayNow) { greeted[period - EV_bonjour] = dayNow; trigger(period, false); }
    static int skyEvent = -1; static uint32_t skyAt = 0;  // la météo : quand elle change, puis toutes les 3 heures
    int sky = weatherEvent(weatherNow());
    if (sky >= 0 && !asleep && screenOn && !menu && now - lastEventAt > 20000 && (sky != skyEvent || now - skyAt > 10800000u)) { skyEvent = sky; skyAt = now; trigger(sky, false); }
    uint32_t wait = ignoreDelayMs(TALKS[talk]);
    if (!zen && now - lastActivity > wait && now - lastIgnore > wait) { lastIgnore = now; trigger(EV_ignore_longtemps, false); }
    if (screenOn && !zen && now - lastEscape > 600000) {          // une envie de s'évader de temps en temps
      lastEscape = now;
      if ((int)(esp_random() % 400) < mood.g[2]) trigger(EV_tentative_evasion, false);
    }
    if (moodDirty && now - lastMoodSave > 60000) saveMood();
  }

  // écran : veille réglable après x minutes sans interaction ; quand il dort, il s'éteint au bout de 8 secondes
  uint32_t limit = asleep ? 8000u : SLEEPS[sleepIdx] * 60000u;
  if (lampUntil && (int32_t)(now - lampUntil) >= 0) { lampUntil = 0; screenUntil = now; lastActivity = now - limit; }
  if (mode && now - lastActivity > (mode == M_COUNTER ? 600000u : 180000u)) mode = M_NONE;   // oublié : il se rendort
  bool want = menu || mode || recording || findUntil || game.kind || focus.running || alarmSince || lampUntil || !limit || now - lastActivity < limit || (int32_t)(screenUntil - now) > 0;
  if (page == P_ROOM || page == P_HOME) {                  // on ne relit que les entités à l'écran
    int r = page == P_ROOM ? roomAt : slides() ? slide - 1 : -1;
    if (r >= 0 && r < (int)comp.rooms.size()) netHomeShow(comp.rooms[r].first, comp.rooms[r].count);
    else netHomeShow(0, comp.looseEntities());
  }
  netHomeWatch(menu && (page == P_HOME || page == P_ROOM));
  if (want != screenOn) setScreen(want);
  if (!screenOn) { delay(30); return; }

  if (lampUntil && !menu && !timer.ringing && !alarmSince) {        // veilleuse : une lumière chaude et douce
    uint32_t left = lampUntil - now;
    int glow = 25 + bright * 9;
    panel->setBrightness(left < 60000 ? max(3, (int)(glow * (left / 60000.0f))) : glow);
    canvas->fillScreen(RGB565_BLACK);
    for (int i = 0; i < 8; i++) canvas->fillCircle(233, 233, 225 - i * 24, RGB565(90 + i * 22, 45 + i * 18, 10 + i * 9));
    canvas->flush(); delay(100); return;
  }
  { static uint32_t lit = 0;                                   // la lumière du réveil monte pendant une minute
    static bool dawn = false;
    if (alarmSince) { if (now - lit > 300) { lit = now; dawn = true; panel->setBrightness(15 + (int)(240 * min(1.0f, (now - alarmSince) / 60000.0f))); } }
    else if (dawn) { dawn = false; setScreen(true); } }
#ifdef BOARD_WATCH
  if (menu || mode) watchStatus(hourNow, minuteNow, true, gPow.pct);
#endif
  if (menu) { if (now - lastActivity > (page == P_PLACES || page == P_DIAG ? 300000u : page == P_ALARM ? 60000u : 20000u)) menu = false; drawMenu(); canvas->flush(); delay(page == P_DIAG ? 5 : 30); return; }
  if (mode) { drawMode(now); canvas->flush(); delay(10); return; }

  static std::string tipsy;
  bool napping = (int32_t)(napUntil - now) > 0, working = focus.running && !focus.rest, dancing = (int32_t)(danceUntil - now) > 0;
  if (!asleep && !napping && !working && !dancing && !sulking && !aiBusy() && !game.kind && !alarmSince && !riddleAt && !recording && !findUntil && now > nextChatter && (int32_t)(now - shownUntil) > 0) {
    if (needs.drunk || needs.high) {                    // il a trop bu ou il plane : beaucoup plus bavard
      nextChatter = now + 6000 + esp_random() % 6000;
      tipsy = stateLine(); say(tipsy.c_str(), restExpr(needs, now), now);
    } else {
      const char *need = needLine(needs);
      int chat = zen ? 0 : talk;
      nextChatter = now + (need && chat ? min<uint32_t>(chatterDelayMs(TALKS[chat]), 360000u) : chatterDelayMs(TALKS[chat]));
      int tier = bond.level() - 1;                      // 0 à 4 : niveaux débloqués
      if (!need && season && esp_random() % 4 == 0) say(seasonLine(season, esp_random()), "content", now);
      else if (!need && !comp.jokes.empty() && esp_random() % 10 == 0) { say(joke().c_str(), "content", now); shownUntil = now + 8000; }
      else if (!need && !comp.riddles.empty() && esp_random() % 14 == 0) { say(riddle(now).c_str(), "concentres", now); shownUntil = riddleAt + 500; }
      else if (!need && !zen && tier > 0 && esp_random() % 3 == 0) {  // une habitude de complice : phrase et geste
        const Companion::Tier &h = comp.bond[esp_random() % tier];
        if (!h.lines.empty()) { say(h.lines[esp_random() % h.lines.size()].c_str(), h.expression, now); shownMove = h.move; }
      } else {
        std::string souvenir = !need && esp_random() % 4 == 0 ? memoryLine(memo, today, esp_random()) : "";
        const char *t = need ? need : !souvenir.empty() ? souvenir.c_str() : pickChatter(comp, hourNow, mood.g[0], esp_random());
        if (t) say(t, "neutre", now);
      }
    }
  }
  if (game.kind) {
    lastActivity = now;
    gameUpdate(game, now, esp_random());
    if (game.beep) { static const char *const TONES[] = {"ton1", "ton2", "ton3", "ton4"}; soundPlay(TONES[game.beep - 1], volume); game.beep = 0; }
    if (game.over) {
      gameReward(game, needs, mood); saveMood();
      say(game.text.c_str(), "content", now); soundPlay("melodie", volume); game = Game();
    }
  }
  // sa vie derrière l'écran : quand rien d'autre ne l'occupe
  static Living living;
  bool libre = !zen && comp.behave.routine && !asleep && !napping && !working && !dancing && !sulking && !aiBusy() && !game.kind && !alarmSince && !recording && !findUntil && !needs.drunk && !needs.high;
  if (libre) {
    int have = 2 * !comp.jokes.empty() + 4 * !comp.riddles.empty();
    for (const Care &c : comp.care) if (c.cat == "jeu") { int k = gameByName(c.game); if (k && k != GAME_PARROT && k != GAME_SEEK) have |= 1; }
    living = lifeStep(vie, now, hourNow, restLevel(hourNow, needs), needKind(needs), talk, have, esp_random());
    if (living.arrive && (int32_t)(now - shownUntil) > 0 && !riddleAt) {
      say(living.line, living.expression, now); shownMove = living.move;
      if (living.offer) { offer = living.offer; offerUntil = now + 20000; shownUntil = now + 12000; }
    }
  }
  bool reacting = (int32_t)(shownUntil - now) > 0;
  const char *state = restExpr(needs, now);
  std::string e = asleep ? "endormi" : reacting ? shownExpr : state ? state : libre && living.expression ? living.expression : "neutre";
  bool late = hourNow >= 23 || (hourNow >= 0 && hourNow < 6);
  if (e == "neutre" && !reacting && late && now % 40000 < 2000) e = "mi_clos";      // tard : un bâillement de temps en temps
  if (e == "neutre" && !reacting && needLine(needs) && now % 45000 < 3000) e = "tristes";   // il réclame : ça se voit
  stage = Stage();
  stage.rest = asleep ? 0 : restLevel(hourNow, needs);
  if (libre) { stage.alive = true; stage.w = {comp.view == "portrait" ? living.x * 0.15f : comp.view == "visage" ? 0 : living.x, living.walking && comp.view == "corps", living.left, living.pose}; }
  int dress = costumeFor(costumeChoice(), season);
  if (!asleep && !game.kind && e == "neutre" && dress) {     // déguisement, si le compagnon en a un
    const char *costume = dress == SEASON_XMAS ? "noel" : "halloween";
    const Expr *x = comp.expr(costume);
    if (x && !x->frames.empty()) e = costume;
  }
  if (!asleep && !game.kind) {
    if (napping) e = "endormi";
    else if (!reacting && sulking) e = comp.expr("boude") ? "boude" : now / 4000 % 2 ? "fronces" : "regard_droite";
    else if (!reacting && dancing) e = "content";
    else if (!reacting && working) e = "concentres";
    if (sulking) { stage.on = true; stage.x = 100; stage.y = 40; stage.zoom = 0.7f; }   // il se met à l'écart
    else if (!napping) { stage.px = slideX; stage.py = slideY; }
  }
  if (!game.kind && !asleep) stage.woozy = e == "rire" ? 3 : needs.high && needs.herbe >= needs.alcool ? 2 : needs.drunk ? 1 : needs.high ? 2 : 0;
  if (game.kind == GAME_MAZE && !game.over) {
    stage.on = true; stage.x = game.bx - 233; stage.y = game.by - 233; stage.zoom = 0.22f; e = "content";
  } else if (game.kind) {
    stage.on = true; stage.x = game.x; stage.y = game.y; stage.zoom = game.kind == GAME_CATCH ? 0.55f : 0.85f;
    if (game.kind == GAME_GUESS) e = game.look ? (game.look < 0 ? "regard_gauche" : "regard_droite") : "concentres";
    else if (game.kind == GAME_SIMON) { e = "concentres"; stage.zoom = 0.42f; stage.y = -20; }
    else if (game.kind == GAME_RPS) { e = game.look ? "content" : "concentres"; stage.y = -38; stage.zoom = 0.66f; }
    else if (!reacting) e = "content";
  }
  // il suit le doigt du regard
  bool gaze = false;
  if (!asleep && !game.kind && fingerAt && now - fingerAt < 700 && (e == "neutre" || (reacting && shownText.empty() && shownItem.empty() && shownMove == "immobile")) && abs(fingerX - 233) > 55) {
    e = fingerX < 233 ? "regard_gauche" : "regard_droite"; gaze = true;
  }
  if (e == "neutre" && !gaze) {
    Life life = lifeAt(now);
    const Expr *talking = comp.expr("parle");
    bool mouths = talking && talking->frames.size() >= 3;
    if (reacting && !shownText.empty() && (mouths || (now / 220) % 2)) e = "parle";
    else if (life.blink) e = "clignement";
    else if (life.glance) e = life.glance < 0 ? "regard_gauche" : "regard_droite";
    // repos en séquence (20 images/s) : il cligne déjà, on ne saute pas vers une image fixe
    const Expr *idle = comp.expr("neutre"), *other = comp.expr(e);
    if (e != "parle" && idle && idle->ms < 80 && (!other || other->ms >= 80)) e = "neutre";
  }
  canvas->fillScreen(comp.bg);
  if (!asleep && !game.kind) { Weather w = weatherNow(); if (w.known) drawSky(w.sky, now); }
#ifdef BOARD_WATCH
  bool clockOn = comp.face.on && !game.kind && !asleep && hourNow >= 0;
  float aside = clockOn ? asideNow(now) : 0;
  if (aside > 0) {
    if (comp.face.away == 0) stage.px += 190 * aside;
    else if (comp.face.away == 1) stage.py += 250 * aside;
    else { stage.on = true; stage.x = 100 * aside; stage.y = 133 * aside; stage.zoom = 1 - 0.6f * aside; }
  }
  if (clockOn && !comp.face.front) watchClock(canvas, comp.face, hourNow, minuteNow, aside);
#endif
  bool hop = !asleep && !reacting && !game.kind && needs.boost == BOOST_ENERGIE && now % 10000 < 900;    // surexcité : il sautille
  static const char *const STEPS[] = {"saute", "tourne", "salut", "secoue"};
  if (dancing && !napping && !asleep && !game.kind) drawFace(comp, e, now, STEPS[now / 2000 % 4], now % 2000, true);
  else drawFace(comp, e, now, hop ? "saute" : shownMove, hop ? now % 10000 : now - shownFrom, hop || (reacting && !(shownExpr == "neutre" && shownMove == "immobile")));
  if (!game.kind && !asleep) drawAmbiance(comp, e, now);
  if (!game.kind && !asleep) drawSeason(season, now);
#ifdef BOARD_WATCH
  if (clockOn && comp.face.front) watchClock(canvas, comp.face, hourNow, minuteNow, aside);
  watchStatus(hourNow, minuteNow, !clockOn, gPow.pct);
#endif
  if ((int32_t)(partyUntil - now) > 0) drawConfetti(now);
  if (game.kind == GAME_MAZE && !game.over) {
    const MazeLevel &l = MAZE[game.round];
    for (int i = 0; i < l.walls; i++) canvas->fillRoundRect(l.wall[i].x, l.wall[i].y, l.wall[i].w, l.wall[i].h, 8, comp.accent);
    canvas->drawCircle(233, 233, 226, comp.accent);
    drawStar(l.gx, l.gy, 22);
    canvas->drawCircle(game.bx, game.by, 18, RGB565_WHITE);             // la bille : lui, en tout petit
    drawCentered(game.text.c_str(), 48, RGB565_WHITE);                  // en haut, pour ne pas le cacher
  }
  if (!game.kind && !asleep && (noteCount(notes) || voiceWaiting)) drawEnvelope(233, 62, comp.accent);
  if (asleep || napping) drawSleep(comp.accent, now);
  if (napping && comp.behave.dream && now > napUntil - 1000) { napUntil = 0; std::string dream = dreamLine(memo, esp_random()); say(dream.c_str(), "grands_ouverts", now); }
  int percent = game.kind ? -1 : printing();
  if (!game.kind && timer.running) {                    // le minuteur passe devant : l'anneau se vide
    int left = timer.left(now);
    float end = 270 + 360.0f * left / (timer.minutes * 60);
    canvas->drawCircle(233, 233, 229, RGB565(50, 50, 60));
    canvas->fillArc(233, 233, 232, 225, 270, end > 360 ? 360 : end, comp.accent);
    if (end > 360) canvas->fillArc(233, 233, 232, 225, 0, end - 360, comp.accent);
    drawCentered(clockText(left).c_str(), 34, RGB565_WHITE);
  } else if (!game.kind && focus.running) {
    int left = focus.left(now);
    float end = 270 + 360.0f * left / ((focus.rest ? 5 : 25) * 60);
    canvas->drawCircle(233, 233, 229, RGB565(50, 50, 60));
    canvas->fillArc(233, 233, 232, 225, 270, end > 360 ? 360 : end, RGB565(170, 120, 255));
    if (end > 360) canvas->fillArc(233, 233, 232, 225, 0, end - 360, RGB565(170, 120, 255));
    drawCentered(clockText(left).c_str(), 34, RGB565_WHITE);
  } else if (percent >= 0 && percent < 100) drawRing(percent, comp.progress.name.c_str(), jobNow() == JOB_PAUSED ? RGB565(240, 170, 20) : comp.accent);
  if (reacting && !shownItem.empty()) {               // ce qu'il consomme, qu'il porte à sa bouche
    int lift = (int)(fabsf(sinf(now / 380.0f)) * 30);
    drawIcon("i_" + shownItem, 345 - lift / 2, 290 - lift, 112);
  }
  if (game.kind == GAME_SIMON) {                        // quatre zones en couronne : haut gauche, haut droite, bas gauche, bas droite
    static const float FROM[] = {182, 272, 92, 2};
    static const uint16_t DIM[] = {RGB565(20, 90, 40), RGB565(100, 20, 20), RGB565(100, 85, 0), RGB565(15, 40, 100)};
    static const uint16_t LIT[] = {RGB565(60, 240, 110), RGB565(255, 70, 60), RGB565(255, 220, 40), RGB565(60, 130, 255)};
    for (int i = 0; i < 4; i++) canvas->fillArc(233, 233, 230, 150, FROM[i], FROM[i] + 86, game.look == i + 1 ? LIT[i] : DIM[i]);
    drawCentered(game.text.c_str(), 340, RGB565_WHITE);
  } else if (game.kind == GAME_RPS && !game.over) {
    drawCentered(game.text.c_str(), 56, RGB565_WHITE);
    for (int i = 0; i < 3 && !game.look; i++) drawBubble({137 + i * 96, 356}, "", std::string(rpsName(i)).substr(0, 1).c_str(), rpsName(i), 96, comp.accent, 1, false);
  } else if (game.kind && (game.kind != GAME_MAZE || game.over)) drawText(game.text.c_str(), RGB565_WHITE, comp.view != "visage");
  else if (reacting && !shownText.empty()) drawText(shownText.c_str(), RGB565_WHITE, comp.view != "visage");
  canvas->flush();
  perfTick();
  delay(5);
}
