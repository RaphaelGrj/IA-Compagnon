// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Réception d'un compagnon envoyé par le téléphone : la carte crée son réseau Wi-Fi et sert une petite page.
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Update.h>
#include "version.h"
#include "qrcode.h"
#include "app.h"

static const char PAGE[] PROGMEM = R"HTML(<!doctype html><html lang="fr"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Compagnon</title><body style="font:18px system-ui;max-width:420px;margin:30px auto;padding:0 16px;background:#f6efe4;color:#4a3a2c">
<h2>Envoyer un compagnon</h2><p>Choisis le fichier <b>.cpk</b> créé par le Studio (dans Téléchargements).</p>
<input type="file" id="f" style="font:inherit;width:100%"><p><button id="b" style="font:inherit;padding:12px 22px;border:0;border-radius:12px;background:#e39a5b;color:#fff">Envoyer</button></p>
<progress id="p" max="100" value="0" style="width:100%"></progress><p id="m"></p>
<hr><h2>Programme (version %ver%)</h2><p>Pour le mettre à jour sans passer par Internet : choisis le fichier <b>firmware.bin</b> téléchargé sur le site. Le compagnon est conservé.</p>
<form method="post" action="/maj" enctype="multipart/form-data"><p><input type="file" name="bin" accept=".bin" required style="font:inherit;width:100%"><p><button class="g">Mettre à jour le programme</button></form>
<hr><h2>QR codes à montrer</h2><p>Menu Outils de la carte. Restent dans la carte.</p>
<form method="post" action="/qr"><p><input name="wssid" placeholder="Wi-Fi des invités : nom du réseau" maxlength="32" value="%q_ws%" style="font:inherit;width:100%"><p><input name="wpass" type="password" placeholder="Mot de passe" maxlength="63" style="font:inherit;width:100%">
<p><input name="n1" placeholder="Titre 1" maxlength="24" value="%q_n1%" style="font:inherit;width:100%"><input name="u1" placeholder="Lien ou texte 1" maxlength="200" value="%q_u1%" style="font:inherit;width:100%">
<p><input name="n2" placeholder="Titre 2" maxlength="24" value="%q_n2%" style="font:inherit;width:100%"><input name="u2" placeholder="Lien ou texte 2" maxlength="200" value="%q_u2%" style="font:inherit;width:100%">
<p><input name="n3" placeholder="Titre 3" maxlength="24" value="%q_n3%" style="font:inherit;width:100%"><input name="u3" placeholder="Lien ou texte 3" maxlength="200" value="%q_u3%" style="font:inherit;width:100%">
<p><button class="g">Enregistrer les QR codes</button></form>
<hr><h2>Wi-Fi de la maison</h2><p>Pour l'heure et Home Assistant (réseau 2,4 GHz). Reste dans la carte.</p>
<form method="post" action="/maison"><p><input name="ssid" placeholder="Nom du réseau" maxlength="32" required style="font:inherit;width:100%"><p><input name="pass" type="password" placeholder="Mot de passe" maxlength="63" style="font:inherit;width:100%">
<p>Deuxième réseau, facultatif (partage de connexion du téléphone) :</p>
<p><input name="ssid2" placeholder="Nom du partage" maxlength="32" style="font:inherit;width:100%"><p><input name="pass2" type="password" placeholder="Mot de passe" maxlength="63" style="font:inherit;width:100%">
<p>Ville pour la météo, facultatif (avec le GPS, sa position est utilisée) :</p><p><input name="ville" placeholder="Ex. : Rouen" maxlength="40" value="%ville%" style="font:inherit;width:100%">
<p><button class="g">Enregistrer</button></form>
<p>Clé de la carte (pour l'appli et Home Assistant) : <b style="user-select:all">%CLE%</b></p>
<h3>Panneau « Maison » (entités)</h3><p>Colle un jeton d'accès longue durée de Home Assistant (ton profil, onglet Sécurité). Il reste dans la carte. %jeton%</p>
<form method="post" action="/jeton"><p><input name="jeton" type="password" placeholder="Jeton (vide : effacer)" maxlength="400" style="font:inherit;width:100%"><p><button class="g">Enregistrer le jeton</button></form>
<hr><h2>IA (conversation)</h2><p>Les clés restent dans la carte. Une clé laissée vide est conservée tant que l'adresse ne change pas.</p>
<form method="post" action="/ia">
<h3>Cerveau</h3><p><select id="pre"><option value="">Choisir un service...</option></select>
<p><select name="type" id="type"><option value="openai">API compatible OpenAI</option><option value="anthropic">API Anthropic (Claude)</option></select>
<p><input name="url" id="url" placeholder="Adresse de l'API" value="%url%"><p><input name="mod" id="mod" placeholder="Nom du modèle" value="%mod%"><p><input name="cle" type="password" placeholder="Clé d'API">
<h3>Oreilles (ta voix en texte)</h3><p><input name="surl" id="surl" placeholder="Adresse (compatible OpenAI)" value="%surl%"><p><input name="smod" id="smod" placeholder="Modèle" value="%smod%"><p><input name="scle" type="password" placeholder="Clé d'API">
<h3>Voix du compagnon</h3><p><select name="voix" id="voix"><option value="0">Texte seulement</option><option value="11">ElevenLabs</option><option value="1">API compatible OpenAI</option></select>
<p><input name="turl" id="turl" placeholder="Adresse" value="%turl%"><p><input name="tmod" id="tmod" placeholder="Modèle" value="%tmod%"><p><input name="tvoix" placeholder="Identifiant de la voix" value="%tvoix%"><p><input name="tcle" type="password" placeholder="Clé d'API">
<p><button class="g">Enregistrer l'IA</button></form>
<style>input,select,button.g{font:inherit;width:100%;box-sizing:border-box;padding:6px}button.g{padding:12px;border:0;border-radius:12px;background:#e39a5b;color:#fff}</style>
<script>type.value="%type%"||"openai";voix.value="%voix%"||"0";
const P={"Claude (Anthropic)":["anthropic","https://api.anthropic.com/v1","claude-haiku-5-5"],"OpenAI":["openai","https://api.openai.com/v1",""],"Mistral":["openai","https://api.mistral.ai/v1","mistral-small-latest"],
"Gemini (Google)":["openai","https://generativelanguage.googleapis.com/v1beta/openai",""],"Groq":["openai","https://api.groq.com/openai/v1","openai/gpt-oss-20b"],"OpenRouter":["openai","https://openrouter.ai/api/v1",""],"Sur mon PC (Ollama)":["openai","http://192.168.1.10:11434/v1",""]};
for(const n in P)pre.add(new Option(n));pre.onchange=()=>{const v=P[pre.value];if(v){type.value=v[0];url.value=v[1];mod.value=v[2]}};
surl.onfocus=()=>{if(!surl.value){surl.value="https://api.groq.com/openai/v1";smod.value="whisper-large-v3-turbo"}};
voix.onchange=()=>{if(voix.value=="11"){turl.value="https://api.elevenlabs.io/v1";tmod.value="eleven_flash_v2_5"}};
b.onclick=()=>{const file=f.files[0];if(!file){m.textContent="Choisis d'abord le fichier.";return}
const d=new FormData();d.append("cpk",file,"compagnon.cpk");const x=new XMLHttpRequest();
x.open("POST","/upload?t="+Math.floor(Date.now()/1000-new Date().getTimezoneOffset()*60));b.disabled=true;m.textContent="Envoi en cours, ne ferme pas la page.";
x.upload.onprogress=e=>{p.value=100*e.loaded/e.total};x.onload=()=>{m.textContent=x.responseText;b.disabled=x.status==200};
x.onerror=()=>{m.textContent="Connexion perdue : vérifie le Wi-Fi puis recommence.";b.disabled=false};x.send(d)}</script><p style="text-align:center;font-size:13px;opacity:.7">© 2026 RaphaelGrj - R-Bot · Tous droits réservés</p></body></html>)HTML";

static const char PAGE_EN[] PROGMEM = R"HTML(<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Companion</title><body style="font:18px system-ui;max-width:420px;margin:30px auto;padding:0 16px;background:#f6efe4;color:#4a3a2c">
<h2>Send a companion</h2><p>Choose the <b>.cpk</b> file made by the Studio (in Downloads).</p>
<input type="file" id="f" style="font:inherit;width:100%"><p><button id="b" style="font:inherit;padding:12px 22px;border:0;border-radius:12px;background:#e39a5b;color:#fff">Send</button></p>
<progress id="p" max="100" value="0" style="width:100%"></progress><p id="m"></p>
<hr><h2>Firmware (version %ver%)</h2><p>To update it without the Internet: choose the <b>firmware.bin</b> file downloaded from the website. Your companion is kept.</p>
<form method="post" action="/maj" enctype="multipart/form-data"><p><input type="file" name="bin" accept=".bin" required style="font:inherit;width:100%"><p><button class="g">Update the firmware</button></form>
<hr><h2>QR codes to show</h2><p>Tools menu on the board. They stay on the board.</p>
<form method="post" action="/qr"><p><input name="wssid" placeholder="Guest Wi-Fi: network name" maxlength="32" value="%q_ws%" style="font:inherit;width:100%"><p><input name="wpass" type="password" placeholder="Password" maxlength="63" style="font:inherit;width:100%">
<p><input name="n1" placeholder="Title 1" maxlength="24" value="%q_n1%" style="font:inherit;width:100%"><input name="u1" placeholder="Link or text 1" maxlength="200" value="%q_u1%" style="font:inherit;width:100%">
<p><input name="n2" placeholder="Title 2" maxlength="24" value="%q_n2%" style="font:inherit;width:100%"><input name="u2" placeholder="Link or text 2" maxlength="200" value="%q_u2%" style="font:inherit;width:100%">
<p><input name="n3" placeholder="Title 3" maxlength="24" value="%q_n3%" style="font:inherit;width:100%"><input name="u3" placeholder="Link or text 3" maxlength="200" value="%q_u3%" style="font:inherit;width:100%">
<p><button class="g">Save the QR codes</button></form>
<hr><h2>Home Wi-Fi</h2><p>For the time and Home Assistant (2.4 GHz network). Stays on the board.</p>
<form method="post" action="/maison"><p><input name="ssid" placeholder="Network name" maxlength="32" required style="font:inherit;width:100%"><p><input name="pass" type="password" placeholder="Password" maxlength="63" style="font:inherit;width:100%">
<p>Second network, optional (phone hotspot):</p>
<p><input name="ssid2" placeholder="Hotspot name" maxlength="32" style="font:inherit;width:100%"><p><input name="pass2" type="password" placeholder="Password" maxlength="63" style="font:inherit;width:100%">
<p>City for the weather, optional (with GPS, its position is used):</p><p><input name="ville" placeholder="e.g. London" maxlength="40" value="%ville%" style="font:inherit;width:100%">
<p><button class="g">Save</button></form>
<p>Board key (for the app and Home Assistant): <b style="user-select:all">%CLE%</b></p>
<h3>Home panel (entities)</h3><p>Paste a Home Assistant long-lived access token (your profile, Security tab). It stays on the board. %jeton%</p>
<form method="post" action="/jeton"><p><input name="jeton" type="password" placeholder="Token (empty: erase)" maxlength="400" style="font:inherit;width:100%"><p><button class="g">Save the token</button></form>
<hr><h2>AI (chat)</h2><p>Keys stay on the board. An empty key is kept as long as the address does not change.</p>
<form method="post" action="/ia">
<h3>Brain</h3><p><select id="pre"><option value="">Choose a service...</option></select>
<p><select name="type" id="type"><option value="openai">OpenAI-compatible API</option><option value="anthropic">Anthropic API (Claude)</option></select>
<p><input name="url" id="url" placeholder="API address" value="%url%"><p><input name="mod" id="mod" placeholder="Model name" value="%mod%"><p><input name="cle" type="password" placeholder="API key">
<h3>Ears (your voice to text)</h3><p><input name="surl" id="surl" placeholder="Address (OpenAI-compatible)" value="%surl%"><p><input name="smod" id="smod" placeholder="Model" value="%smod%"><p><input name="scle" type="password" placeholder="API key">
<h3>Companion voice</h3><p><select name="voix" id="voix"><option value="0">Text only</option><option value="11">ElevenLabs</option><option value="1">OpenAI-compatible API</option></select>
<p><input name="turl" id="turl" placeholder="Address" value="%turl%"><p><input name="tmod" id="tmod" placeholder="Model" value="%tmod%"><p><input name="tvoix" placeholder="Voice ID" value="%tvoix%"><p><input name="tcle" type="password" placeholder="API key">
<p><button class="g">Save AI settings</button></form>
<style>input,select,button.g{font:inherit;width:100%;box-sizing:border-box;padding:6px}button.g{padding:12px;border:0;border-radius:12px;background:#e39a5b;color:#fff}</style>
<script>type.value="%type%"||"openai";voix.value="%voix%"||"0";
const P={"Claude (Anthropic)":["anthropic","https://api.anthropic.com/v1","claude-haiku-5-5"],"OpenAI":["openai","https://api.openai.com/v1",""],"Mistral":["openai","https://api.mistral.ai/v1","mistral-small-latest"],
"Gemini (Google)":["openai","https://generativelanguage.googleapis.com/v1beta/openai",""],"Groq":["openai","https://api.groq.com/openai/v1","openai/gpt-oss-20b"],"OpenRouter":["openai","https://openrouter.ai/api/v1",""],"On my PC (Ollama)":["openai","http://192.168.1.10:11434/v1",""]};
for(const n in P)pre.add(new Option(n));pre.onchange=()=>{const v=P[pre.value];if(v){type.value=v[0];url.value=v[1];mod.value=v[2]}};
surl.onfocus=()=>{if(!surl.value){surl.value="https://api.groq.com/openai/v1";smod.value="whisper-large-v3-turbo"}};
voix.onchange=()=>{if(voix.value=="11"){turl.value="https://api.elevenlabs.io/v1";tmod.value="eleven_flash_v2_5"}};
b.onclick=()=>{const file=f.files[0];if(!file){m.textContent="Choose the file first.";return}
const d=new FormData();d.append("cpk",file,"compagnon.cpk");const x=new XMLHttpRequest();
x.open("POST","/upload?t="+Math.floor(Date.now()/1000-new Date().getTimezoneOffset()*60));b.disabled=true;m.textContent="Sending, keep this page open.";
x.upload.onprogress=e=>{p.value=100*e.loaded/e.total};x.onload=()=>{m.textContent=x.responseText;b.disabled=x.status==200};
x.onerror=()=>{m.textContent="Connection lost: check the Wi-Fi and try again.";b.disabled=false};x.send(d)}</script><p style="text-align:center;font-size:13px;opacity:.7">© 2026 RaphaelGrj - R-Bot · All rights reserved</p></body></html>)HTML";

static WebServer web(80);

// QR code (bibliothèque fournie avec l'ESP32) : modules noirs sur carré blanc, centré.
static void drawQr(esp_qrcode_handle_t qr) {
  int n = esp_qrcode_get_size(qr), px = 240 / n, side = n * px, x = (W - side) / 2, y = 222 - side / 2;
  canvas->fillRoundRect(x - 14, y - 14, side + 28, side + 28, 12, RGB565_WHITE);
  for (int j = 0; j < n; j++)
    for (int i = 0; i < n; i++)
      if (esp_qrcode_get_module(qr, i, j)) canvas->fillRect(x + i * px, y + j * px, px, px, RGB565_BLACK);
}
void drawQrCode(const char *text) {
  esp_qrcode_config_t cfg = ESP_QRCODE_CONFIG_DEFAULT();
  cfg.display_func = drawQr;
  esp_qrcode_generate(&cfg, text);
}

// QR codes à montrer : le Wi-Fi des invités, puis trois liens au choix. Gardés dans la carte, jamais dans le compagnon.
std::vector<QrCard> qrCards() {
  std::vector<QrCard> out;
  Preferences p; p.begin("qr", false);
  String ssid = p.getString("wssid", "");
  if (ssid.length()) out.push_back({std::string("Wi-Fi ") + ssid.c_str(), wifiQr(ssid.c_str(), p.getString("wpass", "").c_str())});
  for (int i = 1; i <= 3; i++) {
    String n = p.getString(("n" + String(i)).c_str(), ""), u = p.getString(("u" + String(i)).c_str(), "");
    std::string data = linkQr(u.c_str());
    if (!data.empty()) out.push_back({n.length() ? n.c_str() : u.c_str(), data});
  }
  p.end();
  return out;
}
static void qrSave() {
  Preferences p; p.begin("qr", false);
  String ssid = web.arg("wssid"), pass = web.arg("wpass");
  if (!ssid.length() || pass.length() || ssid != p.getString("wssid", "")) p.putString("wpass", pass);   // champ vide : on garde le mot de passe du même réseau
  p.putString("wssid", ssid);
  for (int i = 1; i <= 3; i++) {
    String n = web.arg("n" + String(i)), u = web.arg("u" + String(i));
    n.trim(); u.trim();
    p.putString(("n" + String(i)).c_str(), n);
    p.putString(("u" + String(i)).c_str(), u);
  }
  p.end();
}

static bool started = false;
// la page avec les réglages enregistrés (jamais les clés d'API)
static String page() {
  String h = FPSTR(gEnglish ? PAGE_EN : PAGE);
  Preferences pr; pr.begin("ia", false);
  for (const char *k : {"type", "url", "mod", "surl", "smod", "voix", "turl", "tmod", "tvoix"}) {
    String v = pr.getString(k, ""); v.replace("&", "&amp;"); v.replace("\"", "&quot;"); v.replace("<", "&lt;");
    h.replace(String("%") + k + "%", v);
  }
  pr.end();
  Preferences net; net.begin("net", false);
  String city = net.getString("ville", ""); city.replace("&", "&amp;"); city.replace("\"", "&quot;"); city.replace("<", "&lt;");
  net.end();
  h.replace("%ville%", city);
  Preferences t; t.begin("net", false);
  h.replace("%jeton%", t.getString("jeton", "").length() ? TR("<b>Un jeton est enregistré.</b>", "<b>A token is saved.</b>") : TR("Aucun jeton pour l'instant.", "No token yet."));
  t.end();
  Preferences q; q.begin("qr", false);
  for (const char *k : {"ws", "n1", "u1", "n2", "u2", "n3", "u3"}) {
    String v = q.getString(k[0] == 'w' ? "wssid" : k, "");
    v.replace("&", "&amp;"); v.replace("\"", "&quot;"); v.replace("<", "&lt;"); v.replace("%", "&#37;");
    h.replace(String("%q_") + k + "%", v);
  }
  q.end();
  h.replace("%CLE%", netKey());
  h.replace("%ver%", FW_VERSION);
  return h;
}

// Deux temps : un QR pour rejoindre le réseau, puis, un téléphone connecté, un QR qui ouvre la page.
static bool linked = false;
static const char *lastState = "";
static void screen(const char *ssid, const char *pass, const char *state) {
  lastState = state;
  canvas->fillScreen(RGB565_BLACK);
  drawCentered(state, 55, 0x47FF);
  if (linked) {
    drawQrCode("http://192.168.4.1");
    drawCentered(TR("Scanne : ouvre la page", "Scan: open the page"), 385, RGB565_WHITE);
    drawCentered("192.168.4.1", 417, 0x8410);
  } else {
    char join[64];
    snprintf(join, sizeof join, "WIFI:T:WPA;S:%s;P:%s;;", ssid, pass);
    drawQrCode(join);
    drawCentered(ssid, 385, RGB565_WHITE);
    drawCentered(pass, 417, 0x8410);
  }
  canvas->flush();
}

// Ne revient pas : la carte redémarre après un envoi réussi, un appui long ou 10 minutes sans rien.
void receiveMode(bool hasCompanion, bool (*held)(), void (*setTime)(time_t)) {
  char ssid[24], pass[9];
  snprintf(ssid, sizeof ssid, "Compagnon-%04X", (unsigned)(ESP.getEfuseMac() >> 32) & 0xFFFF);
  snprintf(pass, sizeof pass, "%08lu", (unsigned long)(esp_random() % 100000000UL));
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, pass, 1, 0, 1);
  static const char *s, *p;
  static void (*clockSet)(time_t);
  s = ssid; p = pass; clockSet = setTime;
  web.on("/", HTTP_GET, []() { web.send(200, "text/html; charset=utf-8", page()); });
  web.on("/upload", HTTP_POST,
    []() {
      bool ok = uploadDone();
      web.send(ok ? 200 : 400, "text/plain; charset=utf-8", ok ? TR("Bien reçu. La carte redémarre.", "Got it. The board is restarting.") : TR("Envoi refusé ou incomplet. Recrée le fichier dans le Studio et recommence.", "Upload refused or incomplete. Rebuild the file in the Studio and try again."));
      if (!ok) { screen(s, p, TR("Envoi raté", "Upload failed")); return; }
      if (web.hasArg("t")) clockSet((time_t)strtoll(web.arg("t").c_str(), nullptr, 10));
      screen(s, p, TR("Reçu !", "Received!"));
      delay(1500);
      ESP.restart();
    },
    []() {
      HTTPUpload &u = web.upload();
      if (u.status == UPLOAD_FILE_START) { started = true; screen(s, p, TR("Réception...", "Receiving...")); }
      uploadChunk(u);
    });
  web.on("/maj", HTTP_POST,
    []() {
      bool ok = Update.isFinished() && !Update.hasError();
      web.send(ok ? 200 : 400, "text/plain; charset=utf-8", ok ? TR("Programme mis à jour. La carte redémarre.", "Firmware updated. The board is restarting.") : TR("Fichier refusé. L'ancien programme est conservé.", "File refused. The previous firmware is kept."));
      if (!ok) { screen(s, p, TR("Mise à jour ratée", "Update failed")); return; }
      screen(s, p, TR("Mis à jour !", "Updated!"));
      delay(1500);
      ESP.restart();
    },
    []() {
      HTTPUpload &u = web.upload();
      if (u.status == UPLOAD_FILE_START) { started = true; screen(s, p, TR("Mise à jour...", "Updating...")); Update.begin(UPDATE_SIZE_UNKNOWN); }
      else if (u.status == UPLOAD_FILE_WRITE) Update.write(u.buf, u.currentSize);
      else if (u.status == UPLOAD_FILE_END) Update.end(true);
      else Update.abort();
    });
  attachSync(web, [](const char *m) { screen(s, p, m); });
  web.on("/qr", HTTP_POST, []() {
    qrSave();
    web.send(200, "text/plain; charset=utf-8", TR("QR codes enregistrés.\nSur la carte : Outils puis QR codes.", "QR codes saved.\nOn the board: Tools, then QR codes."));
  });
  web.on("/jeton", HTTP_POST, []() {
    String t = web.arg("jeton"); t.trim();
    netSaveToken(t);
    web.send(200, "text/plain; charset=utf-8", t.length() ? TR("Jeton enregistré.", "Token saved.") : TR("Jeton effacé.", "Token erased."));
  });
  web.on("/maison", HTTP_POST, []() {
    if (!web.arg("ssid").length()) { web.send(400, "text/plain; charset=utf-8", TR("Nom du réseau manquant.", "Network name missing.")); return; }
    netSave(web.arg("ssid"), web.arg("pass"), web.arg("ssid2"), web.arg("pass2"), web.arg("ville"));
    web.send(200, "text/plain; charset=utf-8", String(TR("Enregistré.\n\nClé de la carte (à copier) :\n", "Saved.\n\nBoard key (to copy):\n")) + netKey() +
             TR("\n\nPuis quitte par un appui long sur la carte. L'adresse de la carte s'affiche dans son menu (Réglages), ligne « Maison ».", "\n\nThen leave with a long press on the board. Its address shows in its menu (Settings), \"Home\" line."));
  });
  web.on("/ia", HTTP_POST, []() { aiSaveForm(web); web.send(200, "text/plain; charset=utf-8", TR("IA enregistrée.\nElle sert quand la carte est sur le Wi-Fi de la maison ou le partage du téléphone.", "AI saved.\nIt is used when the board is on home Wi-Fi or the phone hotspot.")); });
  web.onNotFound([]() { web.send(404, "text/plain", "?"); });
  web.begin();
  const char *waiting = hasCompanion ? TR("Appui long : quitter", "Long press: quit") : TR("Scanne-moi", "Scan me");
  linked = false;
  screen(ssid, pass, waiting);
  uint32_t idle = millis();
  while (true) {
    web.handleClient();
    static std::string line;                        // envoi par le câble, même sans compagnon
    while (Serial.available()) {
      char c = (char)Serial.read();
      if (c == '\n') {
        if (line == "i") Serial.println("COMPAGNON attente");
        else usbCommand(line, [](const char *m) { screen(s, p, m); });
        line.clear();
      } else if (c != '\r' && line.size() < 60) line += c;
    }
    bool now = WiFi.softAPgetStationNum() > 0;
    if (now != linked) { linked = now; screen(ssid, pass, started ? lastState : waiting); }
    if (WiFi.softAPgetStationNum()) idle = millis();
    if (hasCompanion && (held() || millis() - idle > 600000)) ESP.restart();
    delay(2);
  }
}
