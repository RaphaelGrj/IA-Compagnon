// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Matériel de la Porthole Watch : écran, tactile, batterie, bouton, cadran. Ni son, ni micro, ni GPS, ni microSD.
#include <Wire.h>
#include <esp_heap_caps.h>
#include <esp_sleep.h>
#include <math.h>
#include <U8g2lib.h>
#include "app.h"

// ---------- écran ----------
void WatchPanel::setBrightness(uint8_t v) { analogWrite(PIN_LCD_BL, v); }

static int sHour = -1, sMinute = 0, sBattery = -1;
static bool sTime = true;
void watchStatus(int hour, int minute, bool smallTime, int battery) { sHour = hour; sMinute = minute; sTime = smallTime; sBattery = battery; }

bool WatchCanvas::begin(int32_t) {
  if (!panel->begin(80000000)) return false;
  panel->setBrightness(0);
  all = (uint16_t *)ps_calloc(466 * 544, 2);
  out = (uint16_t *)ps_malloc(240 * 280 * 2);
  if (!all || !out) return false;
  band(false);
  return true;
}

// Un fond sur toute la scène couvre aussi les deux bandes.
void WatchCanvas::writeFillRectPreclipped(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  if (x == 0 && y == 0 && w == 466 && h == 466 && _framebuffer != all) {
    for (size_t i = 0; i < 466 * 544; i++) all[i] = color;
    return;
  }
  Arduino_Canvas::writeFillRectPreclipped(x, y, w, h, color);
}

void WatchCanvas::flush(bool) {
  band(true);
  if (sTime && sHour >= 0) {
    char t[8]; snprintf(t, sizeof t, "%02d:%02d", sHour, sMinute);
    drawCentered(t, 30, RGB565_WHITE);
  }
  if (sBattery >= 0) {
    drawRect(338, 11, 34, 18, RGB565_WHITE); fillRect(373, 16, 4, 8, RGB565_WHITE);
    fillRect(341, 14, max(1, 28 * sBattery / 100), 12, sBattery <= 15 ? RGB565(255, 80, 70) : RGB565_WHITE);
  }
  band(false);
  // réduction : moyenne de quatre points par pixel
  static uint16_t xa[240], xb[240];
  if (!xb[239]) for (int x = 0; x < 240; x++) { xa[x] = (x * 466 + 116) / 240; xb[x] = (x * 466 + 350) / 240; }
  for (int y = 0; y < 280; y++) {
    const uint16_t *r0 = all + (size_t)((y * 544 + 136) / 280) * 466, *r1 = all + (size_t)((y * 544 + 408) / 280) * 466;
    uint16_t *d = out + y * 240;
    for (int x = 0; x < 240; x++) {
      uint32_t a = r0[xa[x]], b = r0[xb[x]], c = r1[xa[x]], e = r1[xb[x]];
      uint32_t rb = ((a & 0xF81F) + (b & 0xF81F) + (c & 0xF81F) + (e & 0xF81F)) >> 2, g = ((a & 0x07E0) + (b & 0x07E0) + (c & 0x07E0) + (e & 0x07E0)) >> 2;
      d[x] = (rb & 0xF81F) | (g & 0x07E0);
    }
  }
  panel->draw16bitRGBBitmap(0, 0, out, 240, 280);
}

// ---------- tactile ----------
bool WatchTouch::begin(TwoWire &w, uint8_t address, int, int) {
  wire = &w; addr = address;
  pinMode(pinRst, OUTPUT); digitalWrite(pinRst, LOW); delay(10); digitalWrite(pinRst, HIGH); delay(100);
  w.beginTransmission(addr); w.write((uint8_t)0xFE); w.write((uint8_t)0x01);    // ne s'endort pas
  return w.endTransmission() == 0;
}
uint8_t WatchTouch::getPoint(int16_t *x, int16_t *y, uint8_t) {
  wire->beginTransmission(addr); wire->write((uint8_t)0x02);
  if (wire->endTransmission(false) != 0 || wire->requestFrom(addr, (uint8_t)5) != 5) return 0;
  uint8_t d[5]; for (int i = 0; i < 5; i++) d[i] = wire->read();
  if (!(d[0] & 0x0F)) return 0;
  int tx = ((d[1] & 0x0F) << 8) | d[2], ty = ((d[3] & 0x0F) << 8) | d[4];
  x[0] = tx * 466 / 240; y[0] = ty * 544 / 280 - WATCH_BAND;
  return 1;
}

// ---------- alimentation ----------
Power gPow;
static int keyRest = HIGH;
void watchBoot() {
  pinMode(PIN_SYS_EN, OUTPUT); digitalWrite(PIN_SYS_EN, HIGH);
  pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);
  pinMode(PIN_KEY, INPUT);
}
bool watchButtonHeld() {
  static uint32_t since = 0;
  static bool ready = false;
  if (!ready) { if (millis() > 5000) { keyRest = digitalRead(PIN_KEY); ready = true; } return false; }   // bouton relâché depuis l'allumage
  if (digitalRead(PIN_KEY) == keyRest) { since = 0; return false; }
  if (!since) since = millis();
  return millis() - since > 2500;
}
void powerInit() { powerPoll(true); }
void powerOff() {
  analogWrite(PIN_LCD_BL, 0);
  delay(400);
  digitalWrite(PIN_SYS_EN, LOW);                                  // sur batterie : tout s'éteint ici
  delay(1500);
  esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0);                    // sur USB : veille profonde, BOOT pour rallumer
  esp_deep_sleep_start();
}
void powerPoll(bool) {
  float v = analogReadMilliVolts(PIN_BAT_ADC) * 3 / 1000.0f;
  gPow.present = gPow.battery = v > 3.0f;
  gPow.usb = gPow.charging = false;
  int pct = constrain((int)((v - 3.3f) * 100 / 0.85f), 0, 100);
  gPow.pct = !gPow.battery ? -1 : gPow.pct < 0 ? pct : (gPow.pct * 3 + pct) / 4;
}

// ---------- ni son ni micro ----------
void audioInit() {}
const char *audioState() { return "aucun"; }
void soundPlay(const std::string &, int) {}
float micLevel() { return -1; }
size_t micRecord(int16_t *, size_t) { return 0; }
int micPeak() { return -1; }
void soundPcm(int16_t *pcm, size_t, int, int) { free(pcm); }
bool micReady() { return false; }
bool recordStart(const char *) { return false; }
int recordPoll(int16_t *&pcm, size_t &n) { pcm = nullptr; n = 0; return REC_NONE; }

// ---------- poignet ----------
// Écran qui revient face à soi après avoir été de côté (bras le long du corps, ou bras qui bouge).
bool watchRaised(float x, float y, float z, uint32_t now) {
  static uint32_t away = 0, flat = 0;
  float facing = fabsf(z) / (sqrtf(x * x + y * y + z * z) + 0.001f);
  if (facing < 0.45f) { away = now; flat = 0; return false; }
  if (facing < 0.72f) { flat = 0; return false; }
  if (!flat) flat = now;
  if (!away || now - away > 1200 || now - flat < 120) return false;
  away = 0;
  return true;
}

// ---------- l'heure en grand : chiffres dessinés, à n'importe quelle taille ----------
// Chaque chiffre : des traits dans une case de 10 x 16, « | » sépare les traits.
static const char *const DIGITS[10] = {
  "30 70 A3 AD 7G 3G 0D 03 30", "24 60 6G", "03 30 70 A3 A5 0G AG", "03 30 70 A3 A5 78 48|78 AB AD 7G 3G 0D",
  "70 0B AB|70 7G", "90 10 07 67 A9 AD 7G 2G 0E", "80 40 05 0D 3G 7G AD AB 78 38 0B", "00 A0 3G",
  "30 70 A2 A5 78 38 05 02 30|38 0B 0D 3G 7G AD AB 78", "A5 78 38 05 03 30 70 A3 AB 6G 2G"};
static float val(char c) { return c >= 'A' ? c - 'A' + 10 : c - '0'; }

static void stroke(uint8_t *m, float ax, float ay, float bx, float by, float r) {
  int x0 = max(0, (int)(min(ax, bx) - r - 1)), x1 = min(465, (int)(max(ax, bx) + r + 1));
  int y0 = max(0, (int)(min(ay, by) - r - 1)), y1 = min(543, (int)(max(ay, by) + r + 1));
  float dx = bx - ax, dy = by - ay, len = dx * dx + dy * dy + 0.0001f;
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++) {
      float t = constrain(((x - ax) * dx + (y - ay) * dy) / len, 0.0f, 1.0f), ex = x - ax - t * dx, ey = y - ay - t * dy;
      if (ex * ex + ey * ey <= r * r) m[y * 466 + x] = 1;
    }
}
static void digit(uint8_t *m, int d, float left, float top, float w, float h, float r) {
  const char *p = DIGITS[d];
  bool pen = false; float lx = 0, ly = 0;
  while (*p) {
    if (*p == ' ') { p++; continue; }
    if (*p == '|') { pen = false; p++; continue; }
    float x = left + val(p[0]) * w / 10, y = top + val(p[1]) * h / 16;
    if (pen) stroke(m, lx, ly, x, y, r);
    lx = x; ly = y; pen = true; p += 2;
  }
}

void watchClock(WatchCanvas *c, const Companion::Face &f, int hour, int minute, float aside) {
  static uint8_t *mask = nullptr;
  static int drawn = -1, x0 = 0, y0 = 0, x1 = 0, y1 = 0;
  if (hour < 0) return;
  if (!mask) { mask = (uint8_t *)ps_malloc(466 * 544); if (!mask) return; }
  int key = hour * 60 + minute;
  if (key != drawn) {
    drawn = key;
    memset(mask, 0, 466 * 544);
    float h = f.size * 0.72f, w = h * 0.62f, r = h * 0.085f, gap = r * 2 + h * 0.08f, pair = 2 * w + gap;
    int d[4] = {hour / 10, hour % 10, minute / 10, minute % 10};
    if (f.pile) {
      float left = f.x - pair / 2, top = f.y - f.size * 0.4f - h / 2, low = f.y + f.size * 0.4f - h / 2;
      digit(mask, d[0], left, top, w, h, r); digit(mask, d[1], left + w + gap, top, w, h, r);
      digit(mask, d[2], left, low, w, h, r); digit(mask, d[3], left + w + gap, low, w, h, r);
    } else {
      float colon = gap * 1.6f, left = f.x - (2 * pair + colon) / 2, top = f.y - h / 2;
      digit(mask, d[0], left, top, w, h, r); digit(mask, d[1], left + w + gap, top, w, h, r);
      float cx = left + pair + colon / 2;
      stroke(mask, cx, f.y - h * 0.18f, cx, f.y - h * 0.18f, r * 1.15f); stroke(mask, cx, f.y + h * 0.18f, cx, f.y + h * 0.18f, r * 1.15f);
      float second = left + pair + colon;
      digit(mask, d[2], second, top, w, h, r); digit(mask, d[3], second + w + gap, top, w, h, r);
    }
    x0 = 466; y0 = 544; x1 = y1 = 0;
    for (int y = 0; y < 544; y++) for (int x = 0; x < 466; x++) if (mask[y * 466 + x]) { x0 = min(x0, x); x1 = max(x1, x); y0 = min(y0, y); y1 = max(y1, y); }
  }
  float k = f.opacity / 100.0f + (1 - f.opacity / 100.0f) * aside;
  uint32_t a = constrain((int)(k * 32 + 0.5f), 0, 32), fg = ((uint32_t)f.color | ((uint32_t)f.color << 16)) & 0x07E0F81Fu;
  uint16_t *fb = c->full();
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++) {
      size_t i = (size_t)y * 466 + x;
      if (!mask[i]) continue;
      uint32_t bg = ((uint32_t)fb[i] | ((uint32_t)fb[i] << 16)) & 0x07E0F81Fu, mix = ((((fg - bg) * a) >> 5) + bg) & 0x07E0F81Fu;
      fb[i] = (uint16_t)(mix | (mix >> 16));
    }
}
