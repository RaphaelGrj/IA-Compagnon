// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <WebServer.h>
#include <map>
#include "board_pins.h"
#include "core.h"

#define W LCD_WIDTH
#define H LCD_HEIGHT
#ifdef BOARD_WATCH
#include "watch.h"
extern WatchPanel *panel;
extern WatchCanvas *canvas;
#else
extern Arduino_CO5300 *panel;
extern Arduino_Canvas *canvas;
#endif

// matériel (hw.cpp)
struct Power { bool present = false, battery = false, usb = false, charging = false; int pct = -1; };
extern Power gPow;
void powerInit();
void powerOff();                                          // coupe l'appareil ; ne revient pas
void powerPoll(bool force = false);
void audioInit();
const char *audioState();                              // « ok », « absent »...
void soundPlay(const std::string &name, int volume);   // volume 0 (muet) à 5 (très fort)

// écoute (hw.cpp) : niveau sonore du dernier bloc lu, -1 s'il n'y a rien de nouveau ; -2 pendant que la carte joue un son
float micLevel();
size_t micRecord(int16_t *out, size_t max);                        // bloquant : depuis la tâche de conversation
void soundPcm(int16_t *pcm, size_t n, int rate, int volume);       // libère le tampon
bool micReady();
int micPeak();
enum { REC_NONE, REC_BUSY, REC_DONE };
bool recordStart(const char *path);                                // en tâche de fond ; nullptr : en mémoire
int recordPoll(int16_t *&pcm, size_t &n);                          // REC_DONE une fois ; n = 0 si personne n'a parlé

// conversation (ai.cpp)
enum { AI_LISTENING, AI_THINKING, AI_REPLY, AI_ERROR, AI_COMMAND };
void aiSaveForm(WebServer &web);
void aiSaveFields(const std::map<std::string, String> &in);   // réglages reçus par le câble
bool aiReady();
bool aiCanListen();                            // la transcription de la voix est réglée
void aiLocal(bool (*understood)(const std::string &));   // phrases que la carte comprend seule, sans IA
bool aiBusy();
bool aiAsk(const std::string &system, const std::string &text, int volume);   // text vide = écouter au micro
bool aiPoll(int &state, std::string &text);
bool aiSpeak(const std::string &text, int volume);   // dit ce texte avec la voix réglée ; false sans voix ni Wi-Fi

// fichiers envoyés par le téléphone (sync.cpp)
void uploadChunk(HTTPUpload &u);
bool uploadDone();
void attachSync(WebServer &web, void (*status)(const char *));
bool usbCommand(const std::string &line, void (*status)(const char *));   // envoi par le câble

// la maison (net.cpp) : Wi-Fi domestique et Home Assistant
void netInit(int (*event)(const std::string &, const char *), std::string (*state)(), void (*setLocal)(const struct tm &),
             bool (*talk)(const std::string &), std::string (*reply)(), void (*status)(const char *));
bool netAllowed(WebServer &web);     // clé de la carte correcte ? (ajoute aussi l'autorisation pour l'appli)
void netPoll();
void netToggle();
void netStop();
void netSave(const String &ssid, const String &pass, const String &ssid2, const String &pass2, const String &city);
void netSaveToken(const String &token);      // jeton d'accès Home Assistant (reste dans la carte)
bool netHasToken();
// entités Home Assistant : lues en tâche de fond, toutes les 5 s quand le panneau est ouvert
void netHomeSetup(const Companion &c);
HaState netHomeWatched(size_t index);        // état d'une entité surveillée
Appointment netAppointment();                // événement en cours ou prochain de l'agenda
void netTodo(const std::string &item);       // ajoute à la liste de courses
bool netTodoFailed();                        // vrai une fois si Home Assistant a refusé
void netMeet(const std::string &name);       // annonce ce compagnon aux voisins (ESP-NOW)
std::string netPeer();                       // nom d'un voisin entendu, "" sinon
HaState netHomePerson();                     // présence dans Home Assistant
HaState netHomeNight();                      // lumière du soir
bool netConnected();                         // sur le Wi-Fi de la maison (ou le partage du téléphone)
void netNotes(bool (*note)(const std::string &));   // mots laissés par la page /mot
void netHomeWatch(bool open);
void netHomeShow(size_t first, size_t count);   // les seules entités relues pendant que l'écran est ouvert
void netHomeCall(size_t index);              // touche une entité (allumer, éteindre...)
HaState netHomeState(size_t index);
HaState netHomeProgress();
HaState netHomeJob();                        // état de l'imprimante
HaState netHomeTime();                       // temps restant
HaState netHomeRoom();                       // température de la pièce
void netHomeSet(size_t index, bool on);      // allumer ou éteindre (commande à la voix)
const char *netHomeError();                  // "" si tout va bien
void netSetPosition(float lat, float lon);   // position du GPS, pour la météo
Weather netWeather();                        // dernière météo reçue (Open-Meteo), known = false tant qu'il n'y en a pas
String netKey();
std::string netLabel();
void netAction(const std::string &url, const std::string &body);   // appel d'un webhook, sans bloquer

// mise à jour du programme (ota.cpp) : nullptr = réussie, sinon la raison à afficher
const char *otaRun(void (*status)(const char *));

// réception Wi-Fi (wifi.cpp)
struct QrCard { std::string name, data; };
std::vector<QrCard> qrCards();               // QR codes enregistrés par la page de la carte
void drawQrCode(const char *text);
void receiveMode(bool hasCompanion, bool (*held)(), void (*setTime)(time_t));

// dessin (draw.cpp)
struct Stage { bool on = false; float x = 0, y = 0, zoom = 1; int woozy = 0; float px = 0, py = 0; int rest = 0; bool alive = false; Wander w = {0, false, false, ""}; };   // px, py : il glisse quand on penche la carte   // place imposée (jeux) ; 1 ivre, 2 planant, 3 fou rire
extern Stage stage;
bool drawIcon(const std::string &name, int cx, int cy, int size);   // image d'objet, de menu ou de jauge
void drawAmbiance(const Companion &c, const std::string &expression, uint32_t now);   // fumée, rires
extern bool bustOn;                 // portrait tiré du corps entier (Réglages sur la carte)
void perfTick();
void preloadSprites(const Companion &c);
// move : mouvement de la réaction en cours (ou "immobile"), since : ms depuis son début, reacting : sinon il vit sa vie
void drawFace(const Companion &c, const std::string &expression, uint32_t now, const std::string &move, uint32_t since, bool reacting);
void drawText(const char *s, uint16_t color, bool boxed);
void drawCentered(const char *s, int y, uint16_t color);
void drawBubble(const Spot &at, const std::string &icon, const char *mark, const std::string &label, int maxLabel, uint16_t accent, float grow, bool lit = false);
void drawRing(int percent, const char *label, uint16_t accent);   // progression autour de l'écran
void drawPill(const char *label, int y, uint16_t accent);
bool drawPhoto(const std::string &name);      // image d'une pièce, centrée sur tout l'écran
void drawSky(int sky, uint32_t now);                  // pluie, neige, orage, soleil ou nuage derrière lui
void drawSleep(uint16_t color, uint32_t now);         // « Zzz » quand il dort
void drawSeason(int season, uint32_t now);            // décor de décembre ou de fin octobre
void drawConfetti(uint32_t now);
void drawEnvelope(int x, int y, uint16_t color);      // un mot l'attend
void drawStar(int x, int y, int r);
void drawBig(const char *s, int y, uint16_t color);   // grands chiffres
