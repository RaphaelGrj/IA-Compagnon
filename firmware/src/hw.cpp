// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Son (codec ES8311 + I2S) et batterie (PMU AXP2101). Repris du firmware du Tamagotchi ; non testé sur carte.
#include <Wire.h>
#include <ESP_I2S.h>
#include <LittleFS.h>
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
  wr(0x32, 0xBF);                      // volume numérique : 0 dB (0x90 valait -23 dB, presque inaudible)
  return true;
}

// Micros : ES7210 en I2S standard (MIC1 et MIC2), mêmes horloges que le haut-parleur. Séquence du pilote
// espressif/es7210 (esp-bsp) pour 16 kHz avec MCLK = 4,096 MHz. Non testé sur carte.
static bool micInit() {
  auto w = [](uint8_t reg, uint8_t v) { Wire.beginTransmission(ADDR_MIC); Wire.write(reg); Wire.write(v); return Wire.endTransmission() == 0; };
  if (!w(0x00, 0xFF)) return false;
  w(0x00, 0x32); w(0x09, 0x30); w(0x0A, 0x30);
  w(0x23, 0x2A); w(0x22, 0x0A); w(0x21, 0x2A); w(0x20, 0x0A);   // filtres passe-haut
  w(0x11, 0x60); w(0x12, 0x00);                                 // I2S 16 bits, sans TDM
  w(0x40, 0xC3); w(0x41, 0x70); w(0x42, 0x70);                  // alimentation et polarisation
  for (uint8_t r = 0x43; r <= 0x46; r++) w(r, 0x1A);            // gain 30 dB
  for (uint8_t r = 0x47; r <= 0x4A; r++) w(r, 0x08);
  w(0x07, 0x20); w(0x02, 0xC1); w(0x04, 0x01); w(0x05, 0x00);   // horloges 16 kHz
  w(0x06, 0x04); w(0x4B, 0x0F); w(0x4C, 0x0F);
  w(0x00, 0x71); w(0x00, 0x41);
  return true;
}
static volatile float micRms = -1;
static volatile uint32_t playedAt = 0;
static volatile bool playing = false;
static int16_t *volatile rec = nullptr;
static volatile size_t recLen = 0, recMax = 0;
static bool hasMic = false;
static void micTask(void *) {
  static int16_t buf[640];
  for (;;) {
    size_t n = i2s.readBytes((char *)buf, sizeof buf) / 2;
    if (n < 2) { vTaskDelay(10); continue; }
    float mean = 0, sum = 0;
    for (size_t i = 0; i < n; i++) mean += buf[i];
    mean /= n;
    for (size_t i = 0; i < n; i++) sum += (buf[i] - mean) * (buf[i] - mean);
    micRms = sqrtf(sum / n);
    int16_t *to = rec;
    if (to) { size_t k = min(n, (size_t)(recMax - recLen)); memcpy(to + recLen, buf, k * 2); recLen += k; }
  }
}
float micLevel() {
  if (rec) return -2;
  if (playing || (playedAt && millis() - playedAt < 600)) { micRms = -1; return -2; }
  float v = micRms; micRms = -1;
  return v;
}

// Enregistre jusqu'à un silence après la parole (8 s au plus). Renvoie 0 si personne n'a parlé.
static volatile int lastPeak = -1;
int micPeak() { return lastPeak; }           // -1 : le micro n'a rien fourni
size_t micRecord(int16_t *out, size_t room) {
  if (!hasMic) return 0;
  while (playing || (playedAt && millis() - playedAt < 300)) delay(20);
  recLen = 0; recMax = room; rec = out;
  uint32_t start = millis(), lastVoice = 0;
  float floor = 0, peak = 0; int blocks = 0; size_t seen = 0;
  while (recLen < room && millis() - start < 9000) {
    delay(100);
    if (recLen <= seen) continue;
    float sum = 0;
    for (size_t i = seen; i < recLen; i++) sum += (float)out[i] * out[i];
    float rms = sqrtf(sum / (recLen - seen)); seen = recLen;
    // bruit de fond = le bloc le plus calme entendu jusqu'ici : parler tout de suite ne fausse plus la mesure
    floor = ++blocks == 1 ? rms : min(floor, rms);
    peak = max(peak, rms);
    if (blocks > 2 && rms > constrain(floor * 2.2f, 120.f, 900.f)) lastVoice = millis();
    if (lastVoice && millis() - lastVoice > 1200) break;
    if (!lastVoice && millis() - start > 5000) break;
  }
  rec = nullptr;
  delay(60);                                    // le temps que la tâche du micro finisse son bloc
  size_t n = recLen;
  lastPeak = n ? (int)peak : -1;
  Serial.printf("micro : %u echantillons, bruit de fond %d, crete %d, voix %s\n", (unsigned)n, (int)floor, (int)peak, lastVoice ? "oui" : "non");
  return lastVoice || peak > 600 ? n : 0;          // un son fort sans pause : on l'envoie quand même
}

bool micReady() { return hasMic; }

// Enregistrement en tâche de fond (perroquet, message vocal) : path = fichier à écrire, nullptr = garder en mémoire.
static volatile int recState = REC_NONE;
static int16_t *recPcm = nullptr;
static size_t recCount = 0;
static void recTask(void *arg) {
  const char *path = (const char *)arg;
  const size_t max = 16000 * 8;
  int16_t *pcm = (int16_t *)ps_malloc(max * 2);
  size_t n = pcm ? micRecord(pcm, max) : 0;
  if (n) { size_t from = voiceStart(pcm, n); n -= from; memmove(pcm, pcm + from, n * 2); }
  if (path && n) {
    File f = LittleFS.open(path, "w");
    if (!f || f.write((uint8_t *)pcm, n * 2) != n * 2) n = 0;          // mémoire pleine
    if (f) f.close();
    if (!n) LittleFS.remove(path);
  }
  if (path || !n) { free(pcm); pcm = nullptr; }
  recPcm = pcm; recCount = n; recState = REC_DONE;
  vTaskDelete(nullptr);
}
bool recordStart(const char *path) {
  if (!hasMic || recState != REC_NONE) return false;
  recState = REC_BUSY;
  if (xTaskCreatePinnedToCore(recTask, "enreg", 6144, (void *)path, 1, nullptr, 0) != pdPASS) { recState = REC_NONE; return false; }
  return true;
}
int recordPoll(int16_t *&pcm, size_t &n) {
  if (recState != REC_DONE) return recState;
  pcm = recPcm; n = recCount; recPcm = nullptr; recState = REC_NONE;
  return REC_DONE;
}

struct Note { uint8_t wave; float f0, f1; uint16_t at, dur; float vol; };   // 0 scie, 1 triangle, 2 ronron, 3 bruit (croquer, mâcher, aspirer...)
struct Sound { const char *name; uint8_t n; Note notes[7]; };
static const Sound SOUNDS[] = {
  {"croque", 6, {{3, 7000, 3000, 0, 80, .9f}, {3, 9000, 4000, 100, 50, .6f}, {3, 6000, 2500, 290, 90, .9f}, {3, 8000, 3000, 400, 50, .55f}, {3, 6500, 2800, 610, 100, .8f}, {3, 8000, 3500, 730, 40, .5f}}},
  {"mache", 7, {{3, 1400, 600, 0, 140, .8f}, {1, 140, 90, 0, 140, .4f}, {3, 1100, 500, 270, 150, .8f}, {1, 130, 85, 270, 150, .4f}, {3, 1500, 650, 560, 140, .75f}, {1, 145, 90, 560, 140, .35f}, {3, 1200, 500, 840, 170, .7f}}},
  {"leche", 7, {{3, 2500, 6000, 0, 230, .45f}, {1, 300, 750, 40, 180, .2f}, {3, 2500, 6000, 380, 230, .45f}, {1, 300, 750, 420, 180, .2f}, {3, 2200, 5500, 760, 260, .45f}, {1, 320, 800, 800, 200, .2f}, {1, 900, 350, 1100, 60, .45f}}},
  {"glouglou", 4, {{1, 220, 540, 0, 120, .7f}, {1, 200, 500, 200, 120, .7f}, {1, 215, 520, 400, 120, .7f}, {3, 2200, 1200, 640, 300, .3f}}},
  {"soda", 4, {{1, 240, 560, 0, 110, .65f}, {1, 220, 520, 180, 110, .65f}, {3, 13000, 9000, 300, 700, .3f}, {3, 2200, 1200, 720, 280, .3f}}},
  {"biere", 6, {{3, 12000, 7000, 0, 230, .55f}, {1, 180, 420, 330, 140, .75f}, {1, 170, 400, 530, 140, .75f}, {1, 175, 410, 730, 140, .75f}, {0, 200, 120, 990, 420, .3f}, {3, 2000, 900, 990, 420, .2f}}},
  {"sirote", 4, {{3, 3000, 7000, 0, 380, .4f}, {1, 500, 950, 60, 300, .18f}, {1, 240, 430, 470, 110, .5f}, {3, 1800, 900, 660, 330, .25f}}},
  {"aspire", 4, {{3, 1500, 5000, 0, 850, .45f}, {3, 800, 600, 180, 60, .35f}, {3, 900, 700, 430, 50, .3f}, {3, 3500, 900, 1050, 750, .3f}}},
  {"bip", 1, {{1, 900, 900, 0, 90, .5f}}},
  {"chirp", 2, {{1, 900, 1500, 0, 120, .5f}, {1, 1300, 1800, 130, 100, .4f}}},
  {"grogne", 1, {{0, 180, 110, 0, 320, .5f}}},
  {"ronron", 1, {{2, 70, 70, 0, 1400, .6f}}},
  {"alarme", 3, {{1, 880, 660, 0, 160, .6f}, {1, 880, 660, 220, 160, .6f}, {1, 880, 660, 440, 160, .6f}}},
  {"melodie", 3, {{1, 523, 523, 0, 180, .5f}, {1, 659, 659, 200, 180, .5f}, {1, 784, 784, 400, 320, .5f}}},
  {"ton1", 1, {{1, 392, 392, 0, 260, .6f}}},          // les quatre zones de Simon
  {"ton2", 1, {{1, 523, 523, 0, 260, .6f}}},
  {"ton3", 1, {{1, 659, 659, 0, 260, .6f}}},
  {"ton4", 1, {{1, 784, 784, 0, 260, .6f}}},
};
struct Job { uint8_t sound, volume; int16_t *pcm; size_t n; int rate; };

static void play(const Sound &s, int pct) {
  static int16_t buf[256];
  int total = 0; for (int i = 0; i < s.n; i++) total = max(total, (int)s.notes[i].at + s.notes[i].dur);
  float ph[7] = {0}, held[7] = {0}, lfo = 0, lp = 0;
  uint32_t rnd = 1;
  for (int at = 0; at < total * FS / 1000; at += 256) {
    int len = min(256, total * FS / 1000 - at);
    for (int k = 0; k < len; k++) {
      float t = (float)(at + k) * 1000.f / FS, acc = 0;
      for (int i = 0; i < s.n; i++) {
        const Note &a = s.notes[i]; if (t < a.at || t >= a.at + a.dur) continue;
        float u = (t - a.at) / a.dur; ph[i] += (a.f0 + (a.f1 - a.f0) * u) / FS;
        if (a.wave == 3 && (ph[i] >= 1 || held[i] == 0)) { rnd = rnd * 1664525u + 1013904223u; held[i] = (int)(rnd >> 16) / 32768.f - 1.f; }
        ph[i] -= (int)ph[i];
        float env = u < .2f ? u / .2f : (1 - u) / .8f, v = a.wave == 1 ? (ph[i] < .5f ? 4 * ph[i] - 1 : 3 - 4 * ph[i]) : 2 * ph[i] - 1;
        if (a.wave == 3) v = held[i];
        if (a.wave == 2) { lfo += 22.f / FS; lfo -= (int)lfo; v *= lfo < .5f ? 2 * lfo : 2 - 2 * lfo; }
        acc += v * a.vol * env;
      }
      lp += 0.35f * (acc - lp);
      buf[k] = (int16_t)constrain((int)(lp * 22000 * pct / 100), -30000, 30000);
    }
    i2s.write((uint8_t *)buf, len * 2);
  }
  memset(buf, 0, sizeof buf); i2s.write((uint8_t *)buf, 512);
}

// voix venue du réseau : ramenée à 16 kHz
static void playPcm(const int16_t *s, size_t n, int rate, int pct) {
  static int16_t buf[256];
  float step = (float)rate / FS;
  size_t len = 0;
  for (float at = 0; at + 1 < n; at += step) {
    size_t i = (size_t)at; float u = at - i;
    buf[len++] = (int16_t)((s[i] + (s[i + 1] - s[i]) * u) * pct / 100);
    if (len == 256) { i2s.write((uint8_t *)buf, sizeof buf); len = 0; }
  }
  memset(buf + len, 0, (256 - len) * 2); i2s.write((uint8_t *)buf, sizeof buf);
}

static void task(void *) {
  Job j;
  for (;;) if (xQueueReceive(queue, &j, portMAX_DELAY)) {
    playing = true;
    digitalWrite(PIN_PA_EN, HIGH);
    static const int LEVELS[] = {0, 12, 25, 45, 70, 100};
    int pct = LEVELS[j.volume > 5 ? 5 : j.volume];
    if (j.pcm) { playPcm(j.pcm, j.n, j.rate, pct); free(j.pcm); }
    else play(SOUNDS[j.sound], pct);
    delay(30); digitalWrite(PIN_PA_EN, LOW);
    playedAt = millis(); playing = false;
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
  hasMic = micInit();
  if (hasMic) xTaskCreatePinnedToCore(micTask, "micro", 4096, nullptr, 1, nullptr, 0);
  else Serial.println("audio: micro absent");
#endif
}
const char *audioState() { return !AUDIO_ENABLED ? "coupe" : queue ? "ok" : "absent"; }
void soundPlay(const std::string &name, int volume) {
  if (!queue || volume <= 0) return;
  for (uint8_t i = 0; i < sizeof SOUNDS / sizeof *SOUNDS; i++)
    if (name == SOUNDS[i].name) { Job j = {i, (uint8_t)volume, nullptr, 0, 0}; xQueueSend(queue, &j, 0); return; }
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
// Coupure par le PMU : on rallume avec le bouton PWR. Si la carte reste alimentée (câble, pas de PMU),
// sommeil profond, dont le bouton BOOT la sort.
void powerOff() {
  digitalWrite(PIN_PA_EN, LOW);
  if (hasPmu) { int v = rd(0x10); if (v >= 0) pwr(0x10, v | 0x01); delay(1500); }
  esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0);
  esp_deep_sleep_start();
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
void soundPcm(int16_t *pcm, size_t n, int rate, int volume) {
  Job j = {0, (uint8_t)volume, pcm, n, rate};
  if (!queue || volume <= 0 || xQueueSend(queue, &j, 0) != pdTRUE) free(pcm);
}
