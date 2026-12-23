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
static int volume = 2, bright = 3, talk = 1;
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
  panel->setBrightness(on ? 50 + bright * 41 : 0);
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
  if (ev < 0 || ev >= EV_COUNT || aiBusy() || game.kind) return;      // une conversation en cours n'est pas interrompue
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

// ---------- heure et réception d'un compagnon par le téléphone ----------
static void setClock(time_t t) {
  struct tm u; gmtime_r(&t, &u);                  // heure locale déjà appliquée par l'envoyeur
  if (hasRtc && t > 1700000000) rtc.setDateTime(u.tm_year + 1900, u.tm_mon + 1, u.tm_mday, u.tm_hour, u.tm_min, u.tm_sec);
  readClock();
}
// ---------- la maison : ce que Home Assistant envoie et lit ----------
static int homeEvent(const std::string &name, const char *text) {
  if (!comp.home) return 403;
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
// ---------- conversation ----------
static std::string lastReply;
static bool talkTo(const std::string &text) {
  if (!comp.chat) return false;
  if (!aiAsk(aiSystemPrompt(comp, mood, &needs), text, volume)) return false;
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

// ---------- menu caché (appui long) : activités, manger, boire, fumer, jauges, réglages ----------
enum { P_ROOT, P_LIST, P_GAUGES, P_SETTINGS };
static int page = P_ROOT, part = 0;
static std::string listCat;
static bool homeMenu = false;
struct Row { std::string label, icon, act; const Care *care; };
static std::vector<const Care *> careList(const std::string &cat) {
  std::vector<const Care *> v;
  for (const Care &c : comp.care) if (c.cat == cat) v.push_back(&c);
  return v;
}
static bool canTalk() { return comp.chat && aiReady(); }
static std::vector<Row> menuList() {
  std::vector<Row> r;
  if (page == P_ROOT) {
    if (canTalk()) r.push_back({"Parler", "m_parler", "parler", nullptr});
    r.push_back({"Activités", "m_activites", "jeu", nullptr});
    r.push_back({"Manger", "m_manger", "manger", nullptr});
    r.push_back({"Boire", "m_boire", "boire", nullptr});
    if (!careList("fumer").empty()) r.push_back({"Fumer", "m_fumer", "fumer", nullptr});
    r.push_back({"Jauges", "m_jauges", "jauges", nullptr});
    r.push_back({"Réglages", "m_reglages", "reglages", nullptr});
    r.push_back({"Fermer", "", "fermer", nullptr});
    return r;
  }
  auto list = careList(listCat);                        // quatre par page
  if ((size_t)part * 4 >= list.size()) part = 0;
  for (size_t i = part * 4; i < list.size() && i < (size_t)part * 4 + 4; i++) r.push_back({list[i]->name, "i_" + list[i]->id, "objet", list[i]});
  if (list.size() > 4) r.push_back({"Suite " + std::to_string(part + 1) + "/" + std::to_string((list.size() + 3) / 4), "", "suite", nullptr});
  r.push_back({"Retour", "", "retour", nullptr});
  return r;
}
static int rowStep(int n) { return n > 0 && 392 / n < 62 ? 392 / n : 62; }
static void drawRows(const std::vector<Row> &rows) {
  canvas->fillScreen(RGB565_BLACK);
  int n = rows.size(), step = rowStep(n), top = H / 2 - n * step / 2, h = step - 8;
  for (int i = 0; i < n; i++) {
    int y = top + i * step;
    canvas->drawRoundRect(88, y, 290, h, h / 2, comp.accent);
    if (!rows[i].icon.empty()) drawIcon(rows[i].icon, 118, y + h / 2, h - 8);
    drawCentered(rows[i].label.c_str(), y + h / 2 + 7, RGB565_WHITE);
  }
}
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
static std::vector<const HomeAction *> menuActions() {
  std::vector<const HomeAction *> v;
  if (comp.home) for (const HomeAction &a : comp.homeActions) if (a.on == "menu" && v.size() < 4) v.push_back(&a);
  return v;
}
static void drawRows(const std::vector<std::string> &rows) {
  canvas->fillScreen(RGB565_BLACK);
  for (size_t i = 0; i < rows.size(); i++) {
    canvas->drawRoundRect(88, 62 + i * 62, 290, 52, 26, comp.accent);
    drawCentered(rows[i].c_str(), 95 + i * 62, RGB565_WHITE);
  }
}
static void drawMenu() {
  if (page == P_GAUGES) { drawGauges(); return; }
  if (page != P_SETTINGS) { drawRows(menuList()); return; }
  if (homeMenu) {
    std::vector<std::string> rows;
    for (const HomeAction *a : menuActions()) rows.push_back(a->label);
    rows.push_back(netLabel()); rows.push_back("Retour");
    std::vector<Row> list; for (const std::string &t : rows) list.push_back({t, "", "", nullptr});
    drawRows(list); return;
  }
  if (canTalk()) {
    std::vector<std::string> rows = {"Parler", std::string("Bavardage : ") + TALKS[talk], volume ? "Son : " + std::to_string(volume) : "Son : coupé",
                                     "Lumière : " + std::to_string(bright), netLabel(), "Recevoir (Wi-Fi)", "Retour"};
    canvas->fillScreen(RGB565_BLACK);
    for (int i = 0; i < 7; i++) {
      canvas->drawRoundRect(88, 62 + i * 54, 290, 46, 23, comp.accent);
      drawCentered(rows[i].c_str(), 92 + i * 54, RGB565_WHITE);
    }
    if (gPow.pct >= 0) { char p[16]; snprintf(p, sizeof p, "%d %%", gPow.pct); drawCentered(p, 45, RGB565_WHITE); }
    return;
  }
  char a[40], b[40], c[40];
  snprintf(a, sizeof a, "Bavardage : %s", TALKS[talk]);
  snprintf(b, sizeof b, volume ? "Son : %d" : "Son : coupé", volume);
  snprintf(c, sizeof c, "Lumière : %d", bright);
  std::string home = netLabel();
  const char *rows[] = {a, b, c, home.c_str(), "Recevoir (Wi-Fi)", "Retour"};
  canvas->fillScreen(RGB565_BLACK);
  for (int i = 0; i < 6; i++) {
    canvas->drawRoundRect(88, 62 + i * 62, 290, 52, 26, comp.accent);
    drawCentered(rows[i], 95 + i * 62, RGB565_WHITE);
  }
  if (gPow.pct >= 0) { char p[16]; snprintf(p, sizeof p, "%d %%", gPow.pct); drawCentered(p, 45, RGB565_WHITE); }
}
static void menuTap(int y) {
  int i = (y - 62) / 62;
  if (page == P_GAUGES) { page = P_ROOT; return; }
  if (page != P_SETTINGS) {
    auto rows = menuList();
    int n = rows.size(), step = rowStep(n), top = H / 2 - n * step / 2, k = (y - top) / step;
    if (y < top || k >= n) return;
    const std::string act = rows[k].act;
    if (act == "objet") give(*rows[k].care);
    else if (act == "suite") part++;
    else if (act == "retour") page = P_ROOT;
    else if (act == "fermer") menu = false;
    else if (act == "jauges") page = P_GAUGES;
    else if (act == "reglages") page = P_SETTINGS;
    else if (act == "parler") {
      menu = false;
      if (!talkTo("")) say(WiFi.status() == WL_CONNECTED ? "Mes oreilles ne sont pas réglées." : "Je n'ai pas de Wi-Fi.", "neutre", millis());
    } else { page = P_LIST; listCat = act; part = 0; }
    return;
  }
  if (!homeMenu && canTalk()) {                   // une ligne de plus, en tête : « Parler »
    i = (y - 62) / 54 - 1;
    if (y < 62 || i > 5) return;
    if (i < 0) {
      menu = false;
      if (!talkTo("")) say(WiFi.status() == WL_CONNECTED ? "Mes oreilles ne sont pas réglées." : "Je n'ai pas de Wi-Fi.", "neutre", millis());
      return;
    }
  } else if (y < 62 || i > 5) return;
  if (homeMenu) {
    auto list = menuActions();
    if (i < (int)list.size()) {
      if (!comp.homeUrl.empty()) { netAction(comp.homeUrl + "/api/webhook/" + list[i]->webhook, "{\"evenement\":\"menu\"}"); soundPlay("bip", volume); }
    } else if (i == (int)list.size()) netToggle();
    else if (i == (int)list.size() + 1) homeMenu = false;
    return;
  }
  if (i == 0) { talk = (talk + 1) % 3; prefs.putUChar("talk", talk); }
  if (i == 1) { volume = (volume + 1) % 4; prefs.putUChar("vol", volume); soundPlay("bip", volume); }
  if (i == 2) { bright = bright % 5 + 1; prefs.putUChar("bright", bright); setScreen(true); }
  if (i == 3) { if (menuActions().empty()) netToggle(); else homeMenu = true; }
  if (i == 4 && !aiBusy()) { if (moodDirty) saveMood(); netStop(); receiveMode(true, longPress, setClock); }
  if (i == 5) page = P_ROOT;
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
    if (swallow) trigger(EV_reveil, true);
  }
  if (down && (abs(lx - sx) > 60 || abs(ly - sy) > 60)) moved = true;
  if (down && !swallow && !moved && !longDone && now - since > 1200) {
    longDone = true; homeMenu = false; page = P_ROOT;
    if (game.kind) { game = Game(); }                  // appui long pendant un jeu : on arrête
    else menu = !menu;
  }
  if (!down && was && !swallow && !longDone) {
    if (menu) menuTap(ly);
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
  volume = prefs.getUChar("vol", 2); bright = constrain(prefs.getUChar("bright", 3), 1, 5);
  talk = prefs.getUChar("talk", comp.talk == "bavard" ? 2 : comp.talk == "discret" ? 0 : 1) % 3;

  powerInit();
  audioInit();
  Serial1.begin(9600, SERIAL_8N1, PIN_GPS_RX, PIN_GPS_TX);
  readClock();
  netInit(homeEvent, homeState, homeTime, talkTo, replyText, showStatus);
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
  if (now - lastNeed >= 1000) { uint32_t s = (now - lastNeed) / 1000; needsTick(needs, mood, s); lastNeed += s * 1000; moodDirty = true; }

  if (now - lastSlow > 2000) {
    lastSlow = now;
    powerPoll(); readClock();
    if (gPow.usb && !usbWas) trigger(EV_en_charge, false);
    usbWas = gPow.usb;
    if (gPow.usb || gPow.pct > 25) lowDone = false;
    else if (gPow.battery && gPow.pct >= 0 && gPow.pct <= 15 && !lowDone) { lowDone = true; trigger(EV_batterie_faible, false); }
    if (hourNow == 22 && minuteNow >= 30 && nightDay != dayNow) { nightDay = dayNow; trigger(EV_bonne_nuit, false); }
    uint32_t wait = ignoreDelayMs(TALKS[talk]);
    if (now - lastActivity > wait && now - lastIgnore > wait) { lastIgnore = now; trigger(EV_ignore_longtemps, false); }
    if (screenOn && now - lastEscape > 120000) {          // une envie de s'évader de temps en temps
      lastEscape = now;
      if ((int)(esp_random() % 400) < mood.g[2]) trigger(EV_tentative_evasion, false);
    }
    if (moodDirty && now - lastMoodSave > 60000) saveMood();
  }

  // écran : éteint après 3 min sans interaction sur batterie (15 min sur USB)
  uint32_t limit = gPow.usb ? 900000u : 180000u;
  bool want = menu || game.kind || now - lastActivity < limit || (int32_t)(screenUntil - now) > 0;
  if (want != screenOn) setScreen(want);
  if (!screenOn) { delay(30); return; }

  if (menu) { if (now - lastActivity > 15000) menu = false; drawMenu(); canvas->flush(); delay(30); return; }

  static std::string tipsy;
  if (!aiBusy() && !game.kind && now > nextChatter && (int32_t)(now - shownUntil) > 0) {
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
  std::string e = reacting ? shownExpr : state ? state : "neutre";
  stage = Stage();
  if (!game.kind) stage.woozy = e == "rire" ? 3 : needs.high && needs.herbe >= needs.alcool ? 2 : needs.drunk ? 1 : needs.high ? 2 : 0;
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
  bool hop = !reacting && !game.kind && needs.boost == BOOST_ENERGIE && now % 3000 < 900;    // surexcité : il sautille
  drawFace(comp, e, now, hop ? "saute" : shownMove, hop ? now % 3000 : now - shownFrom, hop || (reacting && !(shownExpr == "neutre" && shownMove == "immobile")));
  if (!game.kind) drawAmbiance(comp, e, now);
  if (reacting && !shownItem.empty()) {               // ce qu'il consomme, qu'il porte à sa bouche
    int lift = (int)(fabsf(sinf(now / 380.0f)) * 30);
    drawIcon("i_" + shownItem, 345 - lift / 2, 290 - lift, 112);
  }
  if (game.kind) drawText(game.text.c_str(), RGB565_WHITE, comp.view != "visage");
  else if (reacting && !shownText.empty()) drawText(shownText.c_str(), RGB565_WHITE, comp.view != "visage");
  canvas->flush();
  delay(5);
}
