// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Brochage Waveshare ESP32-S3-Touch-AMOLED-1.75.
// Vérifié (17/12/2026) sur le dépôt officiel waveshareteam/ESP32-S3-Touch-AMOLED-1.75 :
//   HARDWARE_REFERENCE.md et examples/arduino/libraries/Mylibrary/pin_config.h.
//   Le programme "bringup" affiche aussi les adresses I2C trouvées sur la carte.
#pragma once
#ifdef BOARD_WATCH
// Porthole Watch : Waveshare ESP32-S3-Touch-LCD-1.69 (brochage de docs.waveshare.com, non testé sur carte).
#define LCD_WIDTH 466        // dimensions de la scène dessinée ; l'écran réel fait 240 x 280
#define LCD_HEIGHT 466
#define PIN_LCD_DC 4
#define PIN_LCD_CS 5
#define PIN_LCD_SCLK 6
#define PIN_LCD_MOSI 7
#define PIN_LCD_RST 8
#define PIN_LCD_BL 15
#define PIN_I2C_SDA 11
#define PIN_I2C_SCL 10
#define PIN_TP_RST 13
#define PIN_TP_INT 14
#define ADDR_TOUCH 0x15      // CST816T
#define ADDR_RTC 0x51
#define ADDR_IMU 0x6B
#define PIN_BAT_ADC 1
#define PIN_KEY 40           // bouton PWR
#define PIN_SYS_EN 41        // maintient l'alimentation sur batterie
#define PIN_BUZZER 42
#else
#define LCD_WIDTH 466
#define LCD_HEIGHT 466
#define PIN_LCD_CS 12
#define PIN_LCD_SCLK 38
#define PIN_LCD_D0 4
#define PIN_LCD_D1 5
#define PIN_LCD_D2 6
#define PIN_LCD_D3 7
#define PIN_LCD_RST 39
#define PIN_I2C_SDA 15
#define PIN_I2C_SCL 14
#define PIN_TP_INT 11
#define PIN_TP_RST 40        // reset du tactile CST9217 (GPIO direct)
#define ADDR_TOUCH 0x5A      // CST9217
#define ADDR_RTC 0x51        // PCF85063
#define ADDR_EXPANDER 0x20   // TCA9554
#define ADDR_PMU 0x34        // AXP2101
#define ADDR_CODEC 0x18      // ES8311 (haut-parleur)
#define ADDR_MIC 0x40        // ES7210 (micros), HARDWARE_REFERENCE.md du dépôt officiel Waveshare
#define ADDR_IMU 0x6B        // QMI8658
#define LCD_COL_OFFSET 6     // décalage de colonne de l'AMOLED rond (exemples Waveshare)
// Audio (codec ES8311 + ampli). À VÉRIFIER sur la vraie carte : relevés d'une source communautaire (ESPHome),
// pas du dépôt officiel Waveshare. Test : « audioTest » (onglet Carte du Studio / bringup) émet une tonalité.
#define PIN_I2S_MCLK 42
#define PIN_I2S_BCLK 9
#define PIN_I2S_WS 45
#define PIN_I2S_DOUT 8
#define PIN_I2S_DIN 10
#define PIN_PA_EN 46         // ampli du haut-parleur (niveau haut = actif)
#define AUDIO_ENABLED 1      // mettre 0 si le son pose problème : le jeu fonctionne sans
// GPS LC76G (variante -G uniquement), d'après HARDWARE_REFERENCE.md du dépôt officiel Waveshare
#define PIN_GPS_TX 17        // carte -> GPS
#define PIN_GPS_RX 18        // GPS -> carte
// Carte microSD (SDMMC, une ligne de données), d'après HARDWARE_REFERENCE.md du dépôt officiel Waveshare
#define PIN_SD_CMD 1
#define PIN_SD_CLK 2
#define PIN_SD_D0 3
#endif
