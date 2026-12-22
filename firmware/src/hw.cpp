// Son (codec ES8311 + I2S) et batterie (PMU AXP2101). Repris du firmware du Tamagotchi ; non testé sur carte.
#include <Wire.h>
#include <ESP_I2S.h>
#include "app.h"

static I2SClass i2s;
static QueueHandle_t queue;
static const int FS = 16000;

static bool wr(uint8_t reg, uint8_t v) { Wire.beginTransmission(ADDR_CODEC); Wire.write(reg); Wire.write(v); return Wire.endTransmission() == 0; }

static bool codecInit() {
  Wire.beginTransmission(ADDR_CODEC); if (Wire.endTransmission() != 0) return false;
  // séquence type esp-adf / pilote es8311 : MCLK = 256 x fs (4,096 MHz), I2S 16 bits, esclave
  wr(0x00, 0x1F); delay(20); wr(0x00, 0x00); wr(0x00, 0x80);
  wr(0x01, 0x3F);                      // toutes les horloges, MCLK sur la broche
  wr(0x02, 0x00); wr(0x03, 0x10); wr(0x04, 0x10); wr(0x05, 0x00);
  wr(0x06, 0x03); wr(0x07, 0x00); wr(0x08, 0xFF);
  wr(0x09, 0x0C); wr(0x0A, 0x0C);      // format I2S 16 bits (entrée DAC / sortie ADC)
  wr(0x0D, 0x01); wr(0x0E, 0x02); wr(0x12, 0x00); wr(0x13, 0x10); wr(0x1C, 0x6A); wr(0x37, 0x08);
  wr(0x31, 0x00);                      // DAC non muet
  wr(0x32, 0x90);                      // volume numérique
  return true;
}

struct Note { uint8_t wave; float f0, f1; uint16_t at, dur; float vol; };   // 0 scie, 1 triangle, 2 ronron
struct Sound { const char *name; uint8_t n; Note notes[3]; };
static const Sound SOUNDS[] = {
  {"bip", 1, {{1, 900, 900, 0, 90, .5f}}},
  {"chirp", 2, {{1, 900, 1500, 0, 120, .5f}, {1, 1300, 1800, 130, 100, .4f}}},
  {"grogne", 1, {{0, 180, 110, 0, 320, .5f}}},
  {"ronron", 1, {{2, 70, 70, 0, 1400, .6f}}},
  {"alarme", 3, {{1, 880, 660, 0, 160, .6f}, {1, 880, 660, 220, 160, .6f}, {1, 880, 660, 440, 160, .6f}}},
  {"melodie", 3, {{1, 523, 523, 0, 180, .5f}, {1, 659, 659, 200, 180, .5f}, {1, 784, 784, 400, 320, .5f}}},
};
struct Job { uint8_t sound, volume; };

static void play(const Sound &s, int pct) {
  static int16_t buf[256];
  int total = 0; for (int i = 0; i < s.n; i++) total = max(total, (int)s.notes[i].at + s.notes[i].dur);
  float ph[3] = {0, 0, 0}, lfo = 0, lp = 0;
  for (int at = 0; at < total * FS / 1000; at += 256) {
    int len = min(256, total * FS / 1000 - at);
    for (int k = 0; k < len; k++) {
      float t = (float)(at + k) * 1000.f / FS, acc = 0;
      for (int i = 0; i < s.n; i++) {
        const Note &a = s.notes[i]; if (t < a.at || t >= a.at + a.dur) continue;
        float u = (t - a.at) / a.dur; ph[i] += (a.f0 + (a.f1 - a.f0) * u) / FS; ph[i] -= (int)ph[i];
        float env = u < .2f ? u / .2f : (1 - u) / .8f, v = a.wave == 1 ? (ph[i] < .5f ? 4 * ph[i] - 1 : 3 - 4 * ph[i]) : 2 * ph[i] - 1;
        if (a.wave == 2) { lfo += 22.f / FS; lfo -= (int)lfo; v *= lfo < .5f ? 2 * lfo : 2 - 2 * lfo; }
        acc += v * a.vol * env;
      }
      lp += 0.35f * (acc - lp);
      buf[k] = (int16_t)constrain((int)(lp * 9000 * pct / 100), -20000, 20000);
    }
    i2s.write((uint8_t *)buf, len * 2);
  }
  memset(buf, 0, sizeof buf); i2s.write((uint8_t *)buf, 512);
}

static void task(void *) {
  Job j;
  for (;;) if (xQueueReceive(queue, &j, portMAX_DELAY)) {
    digitalWrite(PIN_PA_EN, HIGH);
    play(SOUNDS[j.sound], j.volume == 1 ? 25 : j.volume == 2 ? 55 : 100);
    delay(30); digitalWrite(PIN_PA_EN, LOW);
  }
}

void audioInit() {
#if AUDIO_ENABLED
  pinMode(PIN_PA_EN, OUTPUT); digitalWrite(PIN_PA_EN, LOW);
  if (!codecInit()) { Serial.println("audio: codec absent"); return; }
  i2s.setPins(PIN_I2S_BCLK, PIN_I2S_WS, PIN_I2S_DOUT, PIN_I2S_DIN, PIN_I2S_MCLK);
  if (!i2s.begin(I2S_MODE_STD, FS, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_BOTH)) { Serial.println("audio: I2S en echec"); return; }
  queue = xQueueCreate(3, sizeof(Job));
  xTaskCreatePinnedToCore(task, "audio", 4096, nullptr, 1, nullptr, 0);
#endif
}
void soundPlay(const std::string &name, int volume) {
  if (!queue || volume <= 0) return;
  for (uint8_t i = 0; i < sizeof SOUNDS / sizeof *SOUNDS; i++)
    if (name == SOUNDS[i].name) { Job j = {i, (uint8_t)volume}; xQueueSend(queue, &j, 0); return; }
}

Power gPow;
static bool hasPmu = false;
static uint32_t lastPoll = 0;
static int rd(uint8_t reg) { Wire.beginTransmission(ADDR_PMU); Wire.write(reg); if (Wire.endTransmission(false) != 0) return -1; if (Wire.requestFrom((uint8_t)ADDR_PMU, (uint8_t)1) != 1) return -1; return Wire.read(); }
static void pwr(uint8_t reg, uint8_t v) { Wire.beginTransmission(ADDR_PMU); Wire.write(reg); Wire.write(v); Wire.endTransmission(); }

void powerInit() {
  Wire.beginTransmission(ADDR_PMU); hasPmu = Wire.endTransmission() == 0;
  if (!hasPmu) return;
  int a = rd(0x30); if (a >= 0) pwr(0x30, a | 0x01);      // mesure de la tension batterie
  int g = rd(0x18); if (g >= 0) pwr(0x18, g | 0x08);      // jauge de batterie
  powerPoll(true);
}
void powerPoll(bool force) {
  uint32_t now = millis();
  if (!hasPmu || (!force && now - lastPoll < 10000)) return;
  lastPoll = now;
  int s1 = rd(0x00), s2 = rd(0x01); if (s1 < 0 || s2 < 0) return;
  gPow.present = true; gPow.battery = (s1 & 0x08) != 0; gPow.usb = (s1 & 0x20) != 0;
  gPow.charging = ((s2 >> 5) & 3) == 1;
  int pct = rd(0xA4), hi = rd(0x34), lo = rd(0x35), mvNow = 0;
  if (hi >= 0 && lo >= 0) mvNow = ((hi & 0x3F) << 8) | lo;
  if (pct < 0 || pct > 100 || (pct == 0 && mvNow > 3500)) {          // jauge muette : estimation d'après la tension
    int mv = mvNow; pct = mv <= 3300 ? 0 : mv >= 4200 ? 100 : mv < 3700 ? (mv - 3300) * 50 / 400 : 50 + (mv - 3700) * 50 / 500;
    if (mv < 2500) pct = -1;
  }
  gPow.pct = gPow.battery ? pct : -1;
}
