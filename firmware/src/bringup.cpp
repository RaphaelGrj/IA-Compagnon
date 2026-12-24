// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Test matériel : scan I2C, couleurs sur l'écran, coordonnées du doigt, lecture de la RTC.
// Lancer le moniteur série (115200) et coller la sortie à Claude.
#include <Arduino.h>
#include <Wire.h>
#include <Arduino_GFX_Library.h>
#include "TouchDrvCSTXXX.hpp"
#include "SensorPCF85063.hpp"
#include "board_pins.h"

Arduino_DataBus *bus = new Arduino_ESP32QSPI(PIN_LCD_CS, PIN_LCD_SCLK, PIN_LCD_D0, PIN_LCD_D1, PIN_LCD_D2, PIN_LCD_D3);
Arduino_CO5300 *gfx = new Arduino_CO5300(bus, PIN_LCD_RST, 0, LCD_WIDTH, LCD_HEIGHT, LCD_COL_OFFSET, 0, 0, 0);

TouchDrvCST92xx touch;
SensorPCF85063 rtc;
static bool hasTouch = false, hasRtc = false;

static void scan() {
  Serial.println("--- scan I2C ---");
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) Serial.printf("  0x%02X\n", a);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.printf("PSRAM: %u octets, flash: %u octets\n", (unsigned)ESP.getPsramSize(), (unsigned)ESP.getFlashChipSize());
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  scan();
  delay(100);
  if (!gfx->begin()) Serial.println("ECHEC gfx->begin()");
  gfx->setBrightness(180);
  const uint16_t cols[] = {RGB565_RED, RGB565_GREEN, RGB565_BLUE, RGB565_WHITE};
  for (uint16_t c : cols) { gfx->fillScreen(c); delay(700); }
  gfx->fillScreen(RGB565_BLACK);
  gfx->setTextColor(RGB565_WHITE); gfx->setTextSize(3);
  gfx->setCursor(110, 200); gfx->println("Ecran OK");
  Serial.println("Ecran : vous devez avoir vu rouge, vert, bleu, blanc puis 'Ecran OK'.");
  touch.setPins(PIN_TP_RST, PIN_TP_INT);
  hasTouch = touch.begin(Wire, ADDR_TOUCH, PIN_I2C_SDA, PIN_I2C_SCL);
  if (hasTouch) { touch.setMaxCoordinates(LCD_WIDTH, LCD_HEIGHT); touch.setMirrorXY(true, true); }
  hasRtc = rtc.begin(Wire, PIN_I2C_SDA, PIN_I2C_SCL);
  Serial.printf("tactile=%s rtc=%s\n", hasTouch ? "OK" : "ECHEC", hasRtc ? "OK" : "ECHEC");
  if (hasRtc) { RTC_DateTime d = rtc.getDateTime(); Serial.printf("RTC: %04d-%02d-%02d %02d:%02d:%02d (annee < 2025 = non reglee, normal sans pile)\n", d.getYear(), d.getMonth(), d.getDay(), d.getHour(), d.getMinute(), d.getSecond()); }
  Serial.println("Touchez l'ecran : une croix suit le doigt. Notez si les coins haut-gauche/bas-droite sont inverses.");
}

void loop() {
  static int lx = -1, ly = -1; static uint32_t lastLog = 0;
  int16_t x[1], y[1];
  if (hasTouch && touch.getPoint(x, y, 1) > 0) {
    if (lx >= 0) { gfx->drawFastHLine(lx - 14, ly, 29, RGB565_BLACK); gfx->drawFastVLine(lx, ly - 14, 29, RGB565_BLACK); }
    lx = x[0]; ly = y[0];
    gfx->drawFastHLine(lx - 14, ly, 29, RGB565_GREEN); gfx->drawFastVLine(lx, ly - 14, 29, RGB565_GREEN);
    if (millis() - lastLog > 150) { lastLog = millis(); Serial.printf("touch x=%d y=%d\n", lx, ly); }
  }
  delay(10);
}
