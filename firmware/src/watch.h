// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Porthole Watch (Waveshare ESP32-S3-Touch-LCD-1.69) : le programme dessine comme pour le Porthole Pal (466 x 466),
// avec une bande en plus en haut et en bas (466 x 544), puis réduit le tout à l'écran de 240 x 280.
#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include "core.h"

#define WATCH_BAND 39

class WatchPanel : public Arduino_ST7789 {
public:
  using Arduino_ST7789::Arduino_ST7789;
  void setBrightness(uint8_t v);
};

class WatchCanvas : public Arduino_Canvas {
public:
  explicit WatchCanvas(WatchPanel *p) : Arduino_Canvas(466, 466, p), panel(p) {}
  bool begin(int32_t speed = GFX_NOT_DEFINED) override;
  void flush(bool force = false) override;
  void writeFillRectPreclipped(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) override;
  uint16_t *full() { return all; }          // 466 x 544, bandes comprises
  void band(bool on) { _framebuffer = all + (on ? 0 : WATCH_BAND * 466); HEIGHT = _height = on ? 544 : 466; _max_y = _height - 1; }
private:
  WatchPanel *panel;
  uint16_t *all = nullptr, *out = nullptr;
};

// Tactile CST816T, avec les mêmes fonctions que la bibliothèque du Porthole Pal.
class WatchTouch {
public:
  void setPins(int rst, int irq) { pinRst = rst; (void)irq; }
  bool begin(TwoWire &w, uint8_t address, int sda, int scl);
  void setMaxCoordinates(int, int) {}
  void setMirrorXY(bool, bool) {}
  uint8_t getPoint(int16_t *x, int16_t *y, uint8_t n);
private:
  TwoWire *wire = nullptr;
  uint8_t addr = 0x15;
  int pinRst = -1;
};

void watchBoot();                                   // à appeler tout de suite : garde l'alimentation sur batterie
bool watchButtonHeld();                             // bouton PWR tenu plus de 2,5 s
bool watchRaised(float x, float y, float z, uint32_t now);   // on tourne le poignet vers soi
void watchClock(WatchCanvas *c, const Companion::Face &f, int hour, int minute, float aside);
void watchStatus(int hour, int minute, bool smallTime, int battery);   // lu au moment d'afficher
