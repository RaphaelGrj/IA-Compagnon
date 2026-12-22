#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include "board_pins.h"
#include "core.h"

#define W LCD_WIDTH
#define H LCD_HEIGHT
extern Arduino_CO5300 *panel;
extern Arduino_Canvas *canvas;

// matériel (hw.cpp)
struct Power { bool present = false, battery = false, usb = false, charging = false; int pct = -1; };
extern Power gPow;
void powerInit();
void powerPoll(bool force = false);
void audioInit();
void soundPlay(const std::string &name, int volume);   // volume 0..3

// réception Wi-Fi (wifi.cpp)
void receiveMode(bool hasCompanion, bool (*held)(), void (*setTime)(time_t));

// dessin (draw.cpp)
void preloadSprites(const Companion &c);
// move : mouvement de la réaction en cours (ou "immobile"), since : ms depuis son début, reacting : sinon il vit sa vie
void drawFace(const Companion &c, const std::string &expression, uint32_t now, const std::string &move, uint32_t since, bool reacting);
void drawText(const char *s, uint16_t color, bool boxed);
void drawCentered(const char *s, int y, uint16_t color);
