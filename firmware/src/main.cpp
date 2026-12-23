// Compagnon — capteurs, écran tactile, batterie et GPS déclenchent des événements ; le compagnon réagit
// avec une expression, un son et une réplique. Tout son contenu vient de /c.txt et /s/*.spr (Studio).
#include <Wire.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <Preferences.h>
#include "TouchDrvCSTXXX.hpp"
#include "SensorPCF85063.hpp"
#include "SensorQMI8658.hpp"
#include "app.h"

Arduino_DataBus *bus = new Arduino_ESP32QSPI(PIN_LCD_CS, PIN_LCD_SCLK, PIN_LCD_D0, PIN_LCD_D1, PIN_LCD_D2, PIN_LCD_D3);
Arduino_CO5300 *panel = new Arduino_CO5300(bus, PIN_LCD_RST, 0, W, H, LCD_COL_OFFSET, 0, 0, 0);
Arduino_Canvas *canvas = new Arduino_Canvas(W, H, panel);

static TouchDrvCST92xx touch;
static SensorPCF85063 rtc;
static SensorQMI8658 imu;
static Preferences prefs;
static Companion comp;
static Mood mood;
static Needs needs;
static Game game;
static std::string shownItem;          // objet qu'il est en train de consommer
static Motion motion;
static bool hasTouch = false, hasRtc = false, hasImu = false;
static int volume = 3, bright = 6, talk = 1, sleepIdx = 3;      // son 0 à 5, lumière 1 à 10
static const int SLEEPS[] = {0, 1, 2, 3, 5, 10, 15, 30, 60};      // veille après x minutes sans interaction (0 : jamais)
static const int SLEEP_COUNT = sizeof SLEEPS / sizeof *SLEEPS;
static bool asleep = false;                                       // « Dormir » : ne pas déranger
static const char *const TALKS[] = {"discret", "normal", "bavard"};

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
}

static void setScreen(bool on) {
  screenOn = on;
  panel->setBrightness(!on ? 0 : asleep ? 40 : 15 + bright * 24);
}

static void say(const char *text, const std::string &expression, uint32_t now) {
  shownItem.clear();
  shownText = text ? text : "";
  shownExpr = expression;
  shownMove = "immobile"; shownFrom = now;
  shownUntil = now + 2500 + shownText.size() * 60;
}

static const char *lastEvent = "";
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
  if (ev < 0 || ev >= EV_COUNT || asleep || aiBusy() || game.kind) return;   // il dort : on ne le dérange pas      // une conversation en cours n'est pas interrompue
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
  prefs.putBytes("mood", &mood, sizeof mood);
  prefs.putBytes("needs", &needs, sizeof needs);
  moodDirty = false; lastMoodSave = millis();
}
// « Dormir » : plus de réactions, de bavardage ni de sons jusqu'au réveil, même après un redémarrage
static void fallAsleep() {
  uint32_t now = millis();
  menu = false; game = Game();
  soundPlay("ronron", volume);
  asleep = true; prefs.putBool("dodo", true);
  say("Bonne nuit... ne me dérange pas.", "endormi", now);
  shownUntil = now + 5000; screenUntil = now; lastActivity = now;
  setScreen(true);
}
static void wakeUp() {
  menu = false; asleep = false; prefs.putBool("dodo", false);
  lastActivity = millis(); shownUntil = 0;
  setScreen(true);
  trigger(EV_reveil, true);
}

// ---------- heure et réception d'un compagnon par le téléphone ----------
static void setClock(time_t t) {
  struct tm u; gmtime_r(&t, &u);                  // heure locale déjà appliquée par l'envoyeur
  if (hasRtc && t > 1700000000) rtc.setDateTime(u.tm_year + 1900, u.tm_mon + 1, u.tm_mday, u.tm_hour, u.tm_min, u.tm_sec);
  readClock();
}
// ---------- la maison : ce que Home Assistant envoie et lit ----------
static int homeEvent(const std::string &name, const char *text) {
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
// ---------- « où en est l'impression ? » : une tape pendant qu'elle tourne ----------
static int printing() {                                  // 1 à 99 pendant le travail, sinon -1
  int p = comp.home && !comp.progress.id.empty() ? haPercent(netHomeProgress()) : -1;
  return p > 0 && p < 100 ? p : -1;
}
static void tellProgress(int percent, uint32_t now) {
  std::string line = comp.progress.name + " : " + std::to_string(percent) + " %";
  say(line.c_str(), asleep ? "endormi" : "content", now);
  shownMove = "immobile"; shownUntil = now + 5000; screenUntil = now + 8000;
  if (!asleep && !aiSpeak(comp.progress.name + " : " + std::to_string(percent) + " pour cent.", volume)) soundPlay("bip", volume);   // il dort : texte seul
}
// ---------- conversation ----------
static std::string lastReply;
static bool talkTo(const std::string &text) {
  if (!comp.chat || asleep) return false;
  std::string context = aiSystemPrompt(comp, mood, &needs);
  if (printing() >= 0) context += " Travail en cours sur l'imprimante, '" + comp.progress.name + "' : " + std::to_string(printing()) + " %.";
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
    lastActivity = now; screenUntil = now + 30000;
    say(state == AI_LISTENING ? "J'écoute..." : state == AI_THINKING ? "..." : text.c_str(), state == AI_LISTENING ? "alertes" : "neutre", now);
    if (state == AI_LISTENING || state == AI_THINKING) shownUntil = now + 45000;
    if (state == AI_REPLY) { lastReply = text; shownUntil = now + 6000 + text.size() * 80; nextChatter = now + chatterDelayMs(TALKS[talk]); }
  }
}

static bool longPress() {
  static uint32_t since = 0;
  static bool released = false;                   // le doigt qui a ouvert ce mode doit d'abord se lever
  int16_t x[1], y[1];
  if (!hasTouch || touch.getPoint(x, y, 1) <= 0) { since = 0; released = true; return false; }
  if (!since) since = millis();
  return released && millis() - since > 1500;
}

// ---------- menu caché (appui long) : bulles rondes, comme sur une montre ----------
enum { P_ROOT, P_LIST, P_GAUGES, P_SETTINGS, P_ADJUST, P_HOME };
enum { A_LIGHT, A_SOUND, A_SLEEP };
static int page = P_ROOT, part = 0, adjusting = A_LIGHT;
static uint32_t menuSince = 0;                              // les bulles grossissent à l'ouverture de chaque page
static std::string listCat;
struct Bubble { std::string label, icon, act; const Care *care; const HomeAction *home; std::string mark; bool lit; int entity; };
static std::vector<const Care *> careList(const std::string &cat) {
  std::vector<const Care *> v;
  for (const Care &c : comp.care) if (c.cat == cat) v.push_back(&c);
  return v;
}
static bool canTalk() { return comp.chat && aiReady(); }
static bool hasHomePanel();
static std::vector<const HomeAction *> menuActions() {
  std::vector<const HomeAction *> v;
  if (comp.home) for (const HomeAction &a : comp.homeActions) if (a.on == "menu" && v.size() < 7) v.push_back(&a);
  return v;
}
static bool hasHomePanel() { return comp.home && (!comp.entities.empty() || !menuActions().empty()); }
static const char *const VOLUMES[] = {"muet", "très bas", "bas", "moyen", "fort", "très fort"};
static std::string sleepName() { return SLEEPS[sleepIdx] ? std::to_string(SLEEPS[sleepIdx]) + " min" : "jamais"; }
static void open(int p) { page = p; menuSince = millis(); }

static std::vector<Bubble> bubbles() {
  std::vector<Bubble> r;
  auto add = [&](const std::string &label, const std::string &icon, const std::string &act) { r.push_back({label, icon, act, nullptr, nullptr, "", false, -1}); };
  if (page == P_ROOT) {                                    // ordre et noms choisis dans le Studio
    for (const auto &m : comp.menu) {
      const std::string &id = m.first;
      if (asleep && id != "dormir" && id != "jauges" && id != "reglages" && id != "maison") continue;   // éteindre la lumière reste possible
      if (id == "maison" && !hasHomePanel()) continue;
      if (id == "parler" && !canTalk()) continue;
      if (id == "fumer" && careList("fumer").empty()) continue;
      if (id == "dormir" && asleep) add("Réveiller", "m_lumiere", "dormir");
      else add(m.second, id == "jeu" ? "m_activites" : "m_" + id, id);
    }
  } else if (page == P_LIST) {                             // huit bulles au plus ; au-delà, sept et « Suite »
    auto list = careList(listCat);
    size_t per = list.size() > 8 ? 7 : 8;
    if (part * per >= list.size()) part = 0;
    for (size_t i = part * per; i < list.size() && i < (part + 1) * per; i++) r.push_back({list[i]->name, "i_" + list[i]->id, "objet", list[i], nullptr, "", false, -1});
    if (list.size() > 8) r.push_back({"Suite " + std::to_string(part + 1) + "/" + std::to_string((list.size() + per - 1) / per), "", "suite", nullptr, nullptr, "»", false, -1});
  } else if (page == P_SETTINGS) {
    add("Lumière " + std::to_string(bright), "m_lumiere", "lumiere");
    add(std::string("Son ") + VOLUMES[volume], "m_son", "son");
    add("Veille " + sleepName(), "m_veille", "veille");
    add(TALKS[talk], "m_bavardage", "bavardage");
    add("Wi-Fi", "m_wifi", "wifi");
    add("Recevoir", "m_recevoir", "recevoir");
  } else if (page == P_HOME) {
    std::vector<Bubble> all;                               // les entités, puis les boutons (webhooks) du Studio
    for (size_t i = 0; i < comp.entities.size(); i++) {
      const HomeEntity &e = comp.entities[i];
      HaState s = netHomeState(i);
      bool command = *haService(e.id);
      std::string domain = e.id.substr(0, e.id.find('.'));
      all.push_back({e.name, domain == "light" ? "m_lumiere" : domain == "media_player" ? "m_son" : "m_maison", "entite", nullptr, nullptr,
                     command ? "" : haShort(s), command && haOn(s), (int)i});
    }
    for (const HomeAction *a : menuActions()) all.push_back({a->label, "m_maison", "action", nullptr, a, "", false, -1});
    size_t per = all.size() > 8 ? 7 : 8;
    if (part * per >= all.size()) part = 0;
    for (size_t i = part * per; i < all.size() && i < (part + 1) * per; i++) r.push_back(all[i]);
    if (all.size() > 8) r.push_back({"Suite " + std::to_string(part + 1) + "/" + std::to_string((all.size() + per - 1) / per), "", "suite", nullptr, nullptr, "»", false, -1});
  } else if (page == P_ADJUST) {
    r.push_back({"", "", "moins", nullptr, nullptr, "-", false, -1});
    r.push_back({"", "", "plus", nullptr, nullptr, "+", false, -1});
  }
  return r;
}
static std::vector<Spot> spotsFor(size_t n) { return page == P_ADJUST ? std::vector<Spot>{{90, 250}, {376, 250}} : bubbleLayout((int)n); }

static const std::string &oneOf(const std::vector<std::string> &v, const std::string &other) { return v.empty() ? other : v[esp_random() % v.size()]; }
static std::string stateLine() {                      // ce qu'il raconte quand il a bu ou qu'il plane
  static const std::string hips = "Hips !", hehe = "Hé hé...";
  return needs.high && needs.herbe >= needs.alcool ? oneOf(comp.high, hehe) : needs.drunk ? oneOf(comp.drunk, hips) : oneOf(comp.high, hehe);
}
static void give(const Care &c) {
  uint32_t now = millis();
  menu = false;
  if (c.cat == "jeu") { int k = gameByName(c.game); if (k) { gameStart(game, k, now, esp_random()); soundPlay("chirp", volume); } return; }
  bool was = needs.drunk || needs.high;
  if (!needsGive(needs, mood, c)) { say(c.cat == "manger" ? "Non merci, je n'ai plus faim." : "Non merci, je n'ai pas soif.", "neutre", now); return; }
  bool fresh = (needs.drunk || needs.high) && !was;
  std::string line = fresh ? stateLine() : c.text;
  say(line.c_str(), c.expression, now);
  shownItem = c.id;
  shownUntil = now + 5000;
  soundPlay(fresh ? "melodie" : "ronron", volume);
  nextChatter = now + (needs.drunk || needs.high ? 9000 : chatterDelayMs(TALKS[talk]));
  saveMood();
}
static void drawGauges() {
  canvas->fillScreen(RGB565_BLACK);
  char top[40] = "";
  Weather w = netWeather();
  if (hourNow >= 0 && w.known) snprintf(top, sizeof top, "%02d:%02d  %d° %s", hourNow, minuteNow, (int)lroundf(w.temp), weatherName(w.sky));
  else if (hourNow >= 0) snprintf(top, sizeof top, "%02d:%02d", hourNow, minuteNow);
  if (*top) drawCentered(top, 46, comp.accent);
  const char *names[] = {"Bonheur", "Humeur", "Faim", "Soif"};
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
  if (needs.high) drawCentered(needs.drunk ? "Ivre et il plane !" : "Il plane !", 420, RGB565(110, 210, 90));
  else if (needs.alcool > 0) drawCentered(needs.drunk ? "Il a trop bu !" : "Il a bu un coup", 420, RGB565(240, 170, 20));
}
static void drawAdjust() {
  const char *titles[] = {"Luminosité", "Son", "Mise en veille"};
  std::string value = adjusting == A_LIGHT ? std::to_string(bright * 10) + " %" : adjusting == A_SOUND ? VOLUMES[volume] : sleepName();
  int level = adjusting == A_LIGHT ? bright - 1 : adjusting == A_SOUND ? volume : sleepIdx, levels = adjusting == A_LIGHT ? 10 : adjusting == A_SOUND ? 6 : SLEEP_COUNT;
  drawCentered(titles[adjusting], 100, comp.accent);
  drawCentered(value.c_str(), 258, RGB565_WHITE);
  if (adjusting == A_SLEEP) drawCentered(SLEEPS[sleepIdx] ? "sans le toucher" : "écran toujours allumé", 290, 0x8410);
  for (int i = 0; i < levels; i++) {
    int x = 233 + (2 * i - (levels - 1)) * 11;
    if (i <= level) canvas->fillCircle(x, 340, 8, comp.accent); else canvas->drawCircle(x, 340, 8, comp.accent);
  }
}
static void drawMenu() {
  if (page == P_GAUGES) { drawGauges(); return; }
  canvas->fillScreen(RGB565_BLACK);
  auto list = bubbles();
  auto spots = spotsFor(list.size());
  float grow = (millis() - menuSince) / 180.0f; if (grow > 1) grow = 1;
  int room = list.size() >= 8 ? 112 : list.size() <= 4 ? 150 : 122;
  for (size_t i = 0; i < list.size() && i < spots.size(); i++) drawBubble(spots[i], list[i].icon, list[i].mark.c_str(), list[i].label, room, comp.accent, grow, list[i].lit);
  if (page == P_HOME && *netHomeError() && !comp.entities.empty()) drawCentered(netHomeError(), 52, RGB565(240, 170, 20));
  if (page == P_ADJUST) drawAdjust();
  if (page == P_SETTINGS) {
    drawCentered(netLabel().c_str(), 52, 0x8410);
    if (gPow.pct >= 0) { char p[24]; snprintf(p, sizeof p, "Batterie %d %%", gPow.pct); drawCentered(p, 82, 0x8410); }
  }
  drawPill(page == P_ROOT ? "Fermer" : "Retour", 436, comp.accent);
}
static void adjust(int way) {
  if (adjusting == A_LIGHT) { bright = constrain(bright + way, 1, 10); prefs.putUChar("bright2", bright); setScreen(true); }
  else if (adjusting == A_SOUND) { volume = constrain(volume + way, 0, 5); prefs.putUChar("vol2", volume); soundPlay("bip", volume); }
  else { sleepIdx = constrain(sleepIdx + way, 0, SLEEP_COUNT - 1); prefs.putUChar("veille", sleepIdx); }
}
static void menuTap(int x, int y) {
  if (page == P_GAUGES) { open(P_ROOT); return; }
  if (y > 408 && abs(x - 233) < 75) {                     // la pastille du bas : Fermer ou Retour
    if (page == P_ROOT) menu = false; else open(page == P_ADJUST ? P_SETTINGS : P_ROOT);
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
  else if (act == "reglages") open(P_SETTINGS);
  else if (act == "dormir") { if (asleep) wakeUp(); else fallAsleep(); }
  else if (act == "parler") {
    menu = false;
    if (!talkTo("")) say(WiFi.status() == WL_CONNECTED ? "Mes oreilles ne sont pas réglées." : "Je n'ai pas de Wi-Fi.", "neutre", millis());
  }
  else if (act == "lumiere") { adjusting = A_LIGHT; open(P_ADJUST); }
  else if (act == "son") { adjusting = A_SOUND; open(P_ADJUST); }
  else if (act == "veille") { adjusting = A_SLEEP; open(P_ADJUST); }
  else if (act == "moins") adjust(-1);
  else if (act == "plus") adjust(1);
  else if (act == "bavardage") { talk = (talk + 1) % 3; prefs.putUChar("talk", talk); }
  else if (act == "maison") { part = 0; open(P_HOME); }
  else if (act == "entite") { if (*haService(comp.entities[b.entity].id)) { netHomeCall(b.entity); soundPlay("bip", volume); } }
  else if (act == "wifi") netToggle();
  else if (act == "action") { if (!comp.homeUrl.empty()) { netAction(comp.homeUrl + "/api/webhook/" + b.home->webhook, "{\"evenement\":\"menu\"}"); soundPlay("bip", volume); } }
  else if (act == "recevoir" && !aiBusy()) { if (moodDirty) saveMood(); netStop(); receiveMode(true, longPress, setClock); }
  else if (act == "jeu" || act == "manger" || act == "boire" || act == "fumer") { listCat = act; part = 0; open(P_LIST); }
}

// ---------- tactile : tape, tapes répétées, caresse, appui long ----------
static void handleTouch(uint32_t now) {
  static bool was = false, moved = false, longDone = false, swallow = false;
  static int sx, sy, lx, ly, taps = 0;
  static uint32_t since = 0, firstTap = 0;
  int16_t x[1], y[1];
  bool down = hasTouch && touch.getPoint(x, y, 1) > 0;
  if (down) { lx = x[0]; ly = y[0]; lastActivity = now; }
  if (down && !was) {
    sx = lx; sy = ly; since = now; moved = longDone = false;
    swallow = !screenOn;
    if (swallow) {
      if (asleep) { setScreen(true); say("Chut... je dors. Appui long pour me réveiller.", "endormi", now); }
      else trigger(EV_reveil, true);
    }
  }
  if (down && (abs(lx - sx) > 60 || abs(ly - sy) > 60)) moved = true;
  if (down && !swallow && !moved && !longDone && now - since > 1200) {
    longDone = true; open(P_ROOT);
    if (game.kind) { game = Game(); }                  // appui long pendant un jeu : on arrête
    else menu = !menu;
  }
  if (!down && was && !swallow && !longDone) {
    if (menu) menuTap(lx, ly);
    else if (!game.kind && !moved && now - since < 600 && printing() >= 0) tellProgress(printing(), now);
    else if (asleep) say("Chut... je dors. Appui long pour me réveiller.", "endormi", now);
    else if (game.kind) {
      gameTap(game, lx, ly, now, esp_random());
      if (!game.move.empty()) { shownMove = game.move; shownExpr = "content"; shownFrom = now; shownUntil = now + 1600; shownText.clear(); game.move.clear(); soundPlay("bip", volume); }
    }
    else if (moved) trigger(EV_caresse, true);
    else if (now - since < 600) {
      if (now - firstTap > 3000) { firstTap = now; taps = 0; }
      if (++taps >= 5) { taps = 0; trigger(EV_tapes_repetees, true); }
      else trigger(EV_tape_douce, true);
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
  int ev = motion.feed(x, y, z, now);
  if (ev < 0) return;
  if (!screenOn && ev == EV_secoue) ev = EV_reveil;
  trigger(ev, ev != EV_face_contre_table);
}

static void handleSound(uint32_t now) {
  static Ears ears;
  float level = micLevel();
  if (level == -1) return;
  // son de la carte, menu ou doigt sur l'écran : ce n'est pas quelqu'un d'autre qui fait du bruit
  if (level < 0 || menu || aiBusy() || now - lastActivity < 1500) { ears.deaf(now); return; }
  int ev = ears.feed(level, now);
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
      if (nmeaPosition(line, la, lo)) netSetPosition(la, lo);
      float v = nmeaSpeedKmh(line);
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
static void command(const std::string &l) {
  if (l == "c" && hasImu) { for (int i = 0; i < 3; i++) motion.up[i] = motion.g[i]; prefs.putBytes("up", motion.up, sizeof motion.up); }
  else if (l == "r") { for (int i = 0; i < 3; i++) mood.g[i] = comp.start[i]; saveMood(); }
  else if (l.rfind("t ", 0) == 0) setClock((time_t)strtoll(l.c_str() + 2, nullptr, 10));
  else if (l.rfind("e ", 0) == 0) trigger(eventByName(l.substr(2)), true);
  else if (l != "i") return;
  Serial.printf("COMPAGNON id=%s fw=1 conf=%d hum=%d eva=%d bat=%d gps=%d heure=%d name=%s\n",
                comp.id.c_str(), mood.g[0], mood.g[1], mood.g[2], gPow.pct, gpsSeen, hourNow, comp.name.c_str());
}
static void handleSerial() {
  static std::string line;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n') { command(line); line.clear(); }
    else if (c != '\r' && line.size() < 60) line += c;
  }
}

static void fatal(const char *m) {
  canvas->fillScreen(RGB565_BLACK); drawCentered(m, 233, RGB565_WHITE); canvas->flush();
  while (true) { Serial.println(m); delay(2000); }
}

void setup() {
  Serial.begin(115200);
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
  if (!LittleFS.begin(true)) fatal("Mémoire illisible");
  std::string text;
  File f = LittleFS.open("/c.txt", "r");
  if (f) { text.resize(f.size()); f.read((uint8_t *)&text[0], text.size()); f.close(); }
  File hf = LittleFS.open("/h.txt", "r");                  // réglages maison, envoyés à part
  if (hf && !text.empty()) { std::string extra(hf.size(), 0); hf.read((uint8_t *)&extra[0], extra.size()); text += extra; }
  if (hf) hf.close();
  if (text.empty() || !companionParse(text, comp)) { setScreen(true); receiveMode(false, longPress, setClock); }   // pas encore de compagnon

  prefs.begin(comp.id.substr(0, 15).c_str(), false);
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
  talk = prefs.getUChar("talk", comp.talk == "bavard" ? 2 : comp.talk == "discret" ? 0 : 1) % 3;

  powerInit();
  audioInit();
  Serial1.begin(9600, SERIAL_8N1, PIN_GPS_RX, PIN_GPS_TX);
  readClock();
  netInit(homeEvent, homeState, homeTime, talkTo, replyText, showStatus);
  if (comp.home) netHomeSetup(comp.homeUrl, comp.entities, comp.progress.id);
  setScreen(true);
  canvas->fillScreen(RGB565_BLACK); drawCentered("...", 233, comp.accent); canvas->flush();
  preloadSprites(comp);
  trigger(EV_reveil, true);
}

void loop() {
  uint32_t now = millis();
  static uint32_t lastSlow = 0, lastEscape = 0;
  static bool usbWas = gPow.usb, lowDone = false;
  static int nightDay = 0;

  handleTouch(now);
  handleMotion(now);
  handleSound(now);
  handleGps(now);
  handleSerial();
  netPoll();
  handleAi(millis());
  now = millis();

  static uint32_t lastNeed = 0;
  static Progress job;                                  // impression 3D... : on fête la fin
  if (comp.home && !comp.progress.id.empty() && job.feed(haPercent(netHomeProgress())) && !asleep) {
    say((comp.progress.name + " : terminé !").c_str(), "content", now);
    shownMove = "saute"; soundPlay("melodie", volume); screenUntil = now + 20000; shownUntil = now + 8000;
    if (!screenOn) setScreen(true);
    lastActivity = now;
  }
  if (now - lastNeed >= 1000) { uint32_t s = (now - lastNeed) / 1000; needsTick(needs, mood, s); lastNeed += s * 1000; moodDirty = true; }

  if (now - lastSlow > 2000) {
    lastSlow = now;
    powerPoll(); readClock();
    if (gPow.usb && !usbWas) trigger(EV_en_charge, false);
    usbWas = gPow.usb;
    if (gPow.usb || gPow.pct > 25) lowDone = false;
    else if (gPow.battery && gPow.pct >= 0 && gPow.pct <= 15 && !lowDone) { lowDone = true; trigger(EV_batterie_faible, false); }
    if (hourNow == 22 && minuteNow >= 30 && nightDay != dayNow) { nightDay = dayNow; trigger(EV_bonne_nuit, false); }
    static int greeted[3] = {0, 0, 0};                    // bonjour, midi, bonsoir : une fois par jour, écran allumé
    int period = hourNow < 0 ? -1 : periodEvent(hourNow);
    if (period >= 0 && !asleep && screenOn && !menu && now - lastEventAt > 8000 && greeted[period - EV_bonjour] != dayNow) { greeted[period - EV_bonjour] = dayNow; trigger(period, false); }
    static int skyEvent = -1; static uint32_t skyAt = 0;  // la météo : quand elle change, puis toutes les 3 heures
    int sky = weatherEvent(netWeather());
    if (sky >= 0 && !asleep && screenOn && !menu && now - lastEventAt > 20000 && (sky != skyEvent || now - skyAt > 10800000u)) { skyEvent = sky; skyAt = now; trigger(sky, false); }
    uint32_t wait = ignoreDelayMs(TALKS[talk]);
    if (now - lastActivity > wait && now - lastIgnore > wait) { lastIgnore = now; trigger(EV_ignore_longtemps, false); }
    if (screenOn && now - lastEscape > 120000) {          // une envie de s'évader de temps en temps
      lastEscape = now;
      if ((int)(esp_random() % 400) < mood.g[2]) trigger(EV_tentative_evasion, false);
    }
    if (moodDirty && now - lastMoodSave > 60000) saveMood();
  }

  // écran : veille réglable après x minutes sans interaction ; quand il dort, il s'éteint au bout de 8 secondes
  uint32_t limit = asleep ? 8000u : SLEEPS[sleepIdx] * 60000u;
  bool want = menu || game.kind || !limit || now - lastActivity < limit || (int32_t)(screenUntil - now) > 0;
  netHomeWatch(menu && page == P_HOME);
  if (want != screenOn) setScreen(want);
  if (!screenOn) { delay(30); return; }

  if (menu) { if (now - lastActivity > 20000) menu = false; drawMenu(); canvas->flush(); delay(30); return; }

  static std::string tipsy;
  if (!asleep && !aiBusy() && !game.kind && now > nextChatter && (int32_t)(now - shownUntil) > 0) {
    if (needs.drunk || needs.high) {                    // il a trop bu ou il plane : beaucoup plus bavard
      nextChatter = now + 6000 + esp_random() % 6000;
      tipsy = stateLine(); say(tipsy.c_str(), restExpr(needs, now), now);
    } else {
      nextChatter = now + chatterDelayMs(TALKS[talk]);
      const char *t = needs.faim >= 80 ? "J'ai une de ces faims..." : needs.soif >= 80 ? "J'ai soif !" : pickChatter(comp, hourNow, mood.g[0], esp_random());
      if (t) say(t, "neutre", now);
    }
  }
  if (game.kind) {
    lastActivity = now;
    gameUpdate(game, now, esp_random());
    if (game.over) {
      gameReward(game, needs, mood); saveMood();
      say(game.text.c_str(), "content", now); soundPlay("melodie", volume); game = Game();
    }
  }
  bool reacting = (int32_t)(shownUntil - now) > 0;
  const char *state = restExpr(needs, now);
  std::string e = asleep ? "endormi" : reacting ? shownExpr : state ? state : "neutre";
  bool late = hourNow >= 23 || (hourNow >= 0 && hourNow < 6);
  if (e == "neutre" && !reacting && late && now / 7000 % 3 == 0) e = "mi_clos";      // tard : les paupières tombent
  stage = Stage();
  if (!game.kind && !asleep) stage.woozy = e == "rire" ? 3 : needs.high && needs.herbe >= needs.alcool ? 2 : needs.drunk ? 1 : needs.high ? 2 : 0;
  if (game.kind) {
    stage.on = true; stage.x = game.x; stage.y = game.y; stage.zoom = game.kind == GAME_CATCH ? 0.55f : 0.85f;
    if (game.kind == GAME_GUESS) e = game.look ? (game.look < 0 ? "regard_gauche" : "regard_droite") : "concentres";
    else if (!reacting) e = "content";
  }
  if (e == "neutre") {
    Life life = lifeAt(now);
    const Expr *talking = comp.expr("parle");
    bool mouths = talking && talking->frames.size() >= 3;
    if (reacting && !shownText.empty() && (mouths || (now / 220) % 2)) e = "parle";
    else if (life.blink) e = "clignement";
    else if (life.glance) e = life.glance < 0 ? "regard_gauche" : "regard_droite";
  }
  canvas->fillScreen(comp.bg);
  if (!asleep && !game.kind) { Weather w = netWeather(); if (w.known) drawSky(w.sky, now); }
  bool hop = !asleep && !reacting && !game.kind && needs.boost == BOOST_ENERGIE && now % 3000 < 900;    // surexcité : il sautille
  drawFace(comp, e, now, hop ? "saute" : shownMove, hop ? now % 3000 : now - shownFrom, hop || (reacting && !(shownExpr == "neutre" && shownMove == "immobile")));
  if (!game.kind && !asleep) drawAmbiance(comp, e, now);
  if (asleep) drawSleep(comp.accent, now);
  int percent = comp.home && !game.kind && !comp.progress.id.empty() ? haPercent(netHomeProgress()) : -1;
  if (percent > 0 && percent < 100) drawRing(percent, comp.progress.name.c_str(), comp.accent);
  if (reacting && !shownItem.empty()) {               // ce qu'il consomme, qu'il porte à sa bouche
    int lift = (int)(fabsf(sinf(now / 380.0f)) * 30);
    drawIcon("i_" + shownItem, 345 - lift / 2, 290 - lift, 112);
  }
  if (game.kind) drawText(game.text.c_str(), RGB565_WHITE, comp.view != "visage");
  else if (reacting && !shownText.empty()) drawText(shownText.c_str(), RGB565_WHITE, comp.view != "visage");
  canvas->flush();
  delay(5);
}
