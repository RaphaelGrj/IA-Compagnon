// Compagnon — capteurs, écran tactile, batterie et GPS déclenchent des événements ; le compagnon réagit
// avec une expression, un son et une réplique. Tout son contenu vient de /c.txt et /s/*.spr (Studio).
#include <Wire.h>
#include <LittleFS.h>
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
  shownText = text ? text : "";
  shownExpr = expression;
  shownMove = "immobile"; shownFrom = now;
  shownUntil = now + 2500 + shownText.size() * 60;
}

// user : l'événement vient de la personne (réveille l'écran et remet le compteur d'inactivité à zéro)
static void trigger(int ev, bool user) {
  uint32_t now = millis();
  if (ev < 0 || ev >= EV_COUNT) return;
  if (user) lastActivity = now;
  moodApply(mood, comp, ev, dayNow); moodDirty = true;
  const Reaction &r = comp.react[ev];
  say(pickLine(comp, ev, mood.g[0], esp_random()), r.expression, now);
  shownMove = r.move;
  soundPlay(r.sound, volume);
  screenUntil = now + 12000;
  if (!screenOn) setScreen(true);
  nextChatter = now + chatterDelayMs(TALKS[talk]);
  Serial.printf("evenement %s\n", EVENT_NAMES[ev]);
}

static void saveMood() {
  prefs.putBytes("mood", &mood, sizeof mood);
  moodDirty = false; lastMoodSave = millis();
}

// ---------- heure et réception d'un compagnon par le téléphone ----------
static void setClock(time_t t) {
  struct tm u; gmtime_r(&t, &u);                  // heure locale déjà appliquée par l'envoyeur
  if (hasRtc && t > 1700000000) rtc.setDateTime(u.tm_year + 1900, u.tm_mon + 1, u.tm_mday, u.tm_hour, u.tm_min, u.tm_sec);
  readClock();
}
static bool longPress() {
  static uint32_t since = 0;
  static bool released = false;                   // le doigt qui a ouvert ce mode doit d'abord se lever
  int16_t x[1], y[1];
  if (!hasTouch || touch.getPoint(x, y, 1) <= 0) { since = 0; released = true; return false; }
  if (!since) since = millis();
  return released && millis() - since > 1500;
}

// ---------- menu (appui long) ----------
static void drawMenu() {
  char a[40], b[40], c[40];
  snprintf(a, sizeof a, "Bavardage : %s", TALKS[talk]);
  snprintf(b, sizeof b, volume ? "Son : %d" : "Son : coupé", volume);
  snprintf(c, sizeof c, "Lumière : %d", bright);
  const char *rows[] = {a, b, c, "Recevoir (Wi-Fi)", "Retour"};
  canvas->fillScreen(RGB565_BLACK);
  for (int i = 0; i < 5; i++) {
    canvas->drawRoundRect(83, 68 + i * 70, 300, 58, 29, comp.accent);
    drawCentered(rows[i], 104 + i * 70, RGB565_WHITE);
  }
  if (gPow.pct >= 0) { char p[16]; snprintf(p, sizeof p, "%d %%", gPow.pct); drawCentered(p, 45, RGB565_WHITE); }
}
static void menuTap(int y) {
  int i = (y - 68) / 70;
  if (y < 68 || i > 4) return;
  if (i == 0) { talk = (talk + 1) % 3; prefs.putUChar("talk", talk); }
  if (i == 1) { volume = (volume + 1) % 4; prefs.putUChar("vol", volume); soundPlay("bip", volume); }
  if (i == 2) { bright = bright % 5 + 1; prefs.putUChar("bright", bright); setScreen(true); }
  if (i == 3) { if (moodDirty) saveMood(); receiveMode(true, longPress, setClock); }
  if (i == 4) menu = false;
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
  if (down && !swallow && !moved && !longDone && now - since > 1200) { longDone = true; menu = !menu; }
  if (!down && was && !swallow && !longDone) {
    if (menu) menuTap(ly);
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
  if (text.empty() || !companionParse(text, comp)) { setScreen(true); receiveMode(false, longPress, setClock); }   // pas encore de compagnon

  prefs.begin(comp.id.substr(0, 15).c_str(), false);
  for (int i = 0; i < 3; i++) mood.g[i] = comp.start[i];
  Mood saved;
  if (prefs.getBytes("mood", &saved, sizeof saved) == sizeof saved) mood = saved;
  prefs.getBytes("up", motion.up, sizeof motion.up);
  volume = prefs.getUChar("vol", 2); bright = constrain(prefs.getUChar("bright", 3), 1, 5);
  talk = prefs.getUChar("talk", comp.talk == "bavard" ? 2 : comp.talk == "discret" ? 0 : 1) % 3;

  powerInit();
  audioInit();
  Serial1.begin(9600, SERIAL_8N1, PIN_GPS_RX, PIN_GPS_TX);
  readClock();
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
  handleGps(now);
  handleSerial();
  now = millis();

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
  bool want = menu || now - lastActivity < limit || (int32_t)(screenUntil - now) > 0;
  if (want != screenOn) setScreen(want);
  if (!screenOn) { delay(30); return; }

  if (menu) { if (now - lastActivity > 15000) menu = false; drawMenu(); canvas->flush(); delay(30); return; }

  if (now > nextChatter && (int32_t)(now - shownUntil) > 0) {
    nextChatter = now + chatterDelayMs(TALKS[talk]);
    const char *t = pickChatter(comp, hourNow, mood.g[0], esp_random());
    if (t) say(t, "neutre", now);
  }
  bool reacting = (int32_t)(shownUntil - now) > 0;
  std::string e = reacting ? shownExpr : "neutre";
  if (e == "neutre") {
    Life life = lifeAt(now);
    const Expr *talking = comp.expr("parle");
    bool mouths = talking && talking->frames.size() >= 3;
    if (reacting && !shownText.empty() && (mouths || (now / 220) % 2)) e = "parle";
    else if (life.blink) e = "clignement";
    else if (life.glance) e = life.glance < 0 ? "regard_gauche" : "regard_droite";
  }
  canvas->fillScreen(comp.bg);
  drawFace(comp, e, now, shownMove, now - shownFrom, reacting && !(shownExpr == "neutre" && shownMove == "immobile"));
  if (reacting && !shownText.empty()) drawText(shownText.c_str(), RGB565_WHITE, comp.view != "visage");
  canvas->flush();
  delay(5);
}
