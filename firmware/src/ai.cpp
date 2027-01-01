// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Conversation avec l'IA choisie : la carte appelle elle-même le service, en Wi-Fi (maison ou partage du téléphone).
// Les clés sont saisies sur la page de la carte (wifi.cpp) et ne sortent pas de la mémoire NVS.
//   cerveau : API Anthropic, ou toute API « compatible OpenAI » (/chat/completions)
//   oreilles : /audio/transcriptions (compatible OpenAI)
//   voix : ElevenLabs, ou /audio/speech (compatible OpenAI), ou aucune
#include <WiFi.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Preferences.h>
#include <WebServer.h>
#include <functional>
#include "app.h"

extern const uint8_t bundleStart[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t bundleEnd[] asm("_binary_x509_crt_bundle_end");

struct Cfg { String type, url, model, key, sttUrl, sttModel, sttKey, voice, ttsUrl, ttsModel, ttsVoice, ttsKey; };
static const struct { const char *id; String Cfg::*v; bool secret; } FIELDS[] = {
  {"type", &Cfg::type, false}, {"url", &Cfg::url, false}, {"mod", &Cfg::model, false}, {"cle", &Cfg::key, true},
  {"surl", &Cfg::sttUrl, false}, {"smod", &Cfg::sttModel, false}, {"scle", &Cfg::sttKey, true},
  {"voix", &Cfg::voice, false}, {"turl", &Cfg::ttsUrl, false}, {"tmod", &Cfg::ttsModel, false}, {"tvoix", &Cfg::ttsVoice, false}, {"tcle", &Cfg::ttsKey, true},
};
static Cfg cfg;
static bool loaded = false;
// lu une fois : la tâche de conversation utilise ces textes, on ne les réécrit pas sous ses pieds
static void load() {
  loaded = true;
  Preferences p; p.begin("ia", false);
  for (auto &f : FIELDS) cfg.*f.v = p.getString(f.id, "");
  p.end();
}
// Page de la carte : un champ de clé laissé vide garde la clé enregistrée, sauf si l'adresse change.
static void save(const std::function<String(const char *)> &arg) {
  if (aiBusy()) return;
  load();
  Cfg old = cfg;
  Preferences p; p.begin("ia", false);
  for (auto &f : FIELDS) {
    String v = arg(f.id); v.trim();
    if (f.secret && !v.length()) {
      String Cfg::*u = f.v == &Cfg::key ? &Cfg::url : f.v == &Cfg::sttKey ? &Cfg::sttUrl : &Cfg::ttsUrl;
      const char *uid = f.v == &Cfg::key ? "url" : f.v == &Cfg::sttKey ? "surl" : "turl";
      String now = arg(uid); now.trim();
      if (now == old.*u) continue;                  // jamais une ancienne clé envoyée à un nouveau service
    }
    p.putString(f.id, v);
  }
  p.end();
  load();
}
void aiSaveForm(WebServer &web) { save([&web](const char *id) { return web.arg(id); }); }
// Par le câble : seuls les champs fournis changent ; une clé absente est gardée (sauf si l'adresse change).
void aiSaveFields(const std::map<std::string, String> &in) {
  load();
  Cfg old = cfg;
  save([&](const char *id) {
    auto it = in.find(id);
    if (it != in.end()) return it->second;
    for (auto &f : FIELDS) if (!strcmp(f.id, id)) return f.secret ? String() : old.*f.v;
    return String();
  });
}
bool aiReady() { if (!loaded) load(); return cfg.url.length() && cfg.model.length(); }
bool aiCanListen() { if (!loaded) load(); return cfg.sttUrl.length(); }
static bool (*local)(const std::string &);
void aiLocal(bool (*understood)(const std::string &)) { local = understood; }

// ---------- HTTP ----------
struct Buf : Stream {                            // réponse gardée en PSRAM (le son est volumineux)
  uint8_t *d = nullptr; size_t n = 0, cap = 1500000;
  Buf() { d = (uint8_t *)ps_malloc(cap + 1); }
  ~Buf() { free(d); }
  size_t write(const uint8_t *b, size_t len) override { if (!d || n + len > cap) return 0; memcpy(d + n, b, len); n += len; return len; }
  size_t write(uint8_t c) override { return write(&c, 1); }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  std::string str() const { return d ? std::string((const char *)d, n) : std::string(); }
};
static int post(const String &url, const char *type, const String &auth, const uint8_t *body, size_t len, Buf &out) {
  NetworkClientSecure tls; NetworkClient plain;
  HTTPClient http;
  bool secure = url.startsWith("https://");
  if (secure) tls.setCACertBundle(bundleStart, bundleEnd - bundleStart);   // certificat toujours vérifié
  if (!http.begin(secure ? (NetworkClient &)tls : plain, url)) return -1;
  http.setConnectTimeout(8000); http.setTimeout(30000);
  http.addHeader("Content-Type", type);
  if (auth.length()) {
    int colon = auth.indexOf(':');
    http.addHeader(auth.substring(0, colon), auth.substring(colon + 1));
  }
  if (auth.startsWith("x-api-key:")) http.addHeader("anthropic-version", "2023-06-01");
  int code = http.POST((uint8_t *)body, len);
  if (code == 200 && http.writeToStream(&out) < 0) code = -2;
  else if (code != 200) Serial.printf("ia: HTTP %d %s\n", code, http.getString().substring(0, 200).c_str());
  http.end();
  return code;
}
static String trimmed(String u) { while (u.endsWith("/")) u.remove(u.length() - 1); return u; }
static String bearer(const String &k) { return k.length() ? "Authorization:Bearer " + k : String(); }

// ---------- une demande à la fois, dans sa propre tâche ----------
struct Job { std::string system, text; int volume; bool only; };   // only : juste dire le texte
static QueueHandle_t jobs, results;
struct Result { int state; char text[400]; };
static volatile bool busy = false;
static std::vector<std::pair<std::string, std::string>> history;

static void report(int state, const std::string &text = "") {
  Result r; r.state = state; snprintf(r.text, sizeof r.text, "%s", text.c_str());
  xQueueSend(results, &r, portMAX_DELAY);
}
static std::string deaf;                          // pourquoi la dernière écoute n'a rien donné
static std::string listen() {
  deaf = TR("Je n'ai rien entendu.", "I heard nothing.");
  const size_t max = 16000 * 8;
  static const char *B = "----compagnon7d1f";
  String head = String("--") + B + "\r\nContent-Disposition: form-data; name=\"model\"\r\n\r\n" + cfg.sttModel +
                "\r\n--" + B + "\r\nContent-Disposition: form-data; name=\"language\"\r\n\r\n" + TR("fr", "en") +
                "\r\n--" + B + "\r\nContent-Disposition: form-data; name=\"file\"; filename=\"voix.wav\"\r\nContent-Type: audio/wav\r\n\r\n";
  uint8_t *mp = (uint8_t *)ps_malloc(max * 2 + head.length() + 200);
  if (!mp) return "";
  size_t at = head.length();
  memcpy(mp, head.c_str(), at);
  int16_t *pcm = (int16_t *)ps_malloc(max * 2);
  size_t n = pcm ? micRecord(pcm, max) : 0;
  std::string text;
  if (n) {
    report(AI_THINKING);
    wavHeader(mp + at, n, 16000); at += 44;
    memcpy(mp + at, pcm, n * 2); at += n * 2;
    String tail = String("\r\n--") + B + "--\r\n";
    memcpy(mp + at, tail.c_str(), tail.length()); at += tail.length();
    Buf out;
    String type = String("multipart/form-data; boundary=") + B;
    int code = post(trimmed(cfg.sttUrl) + "/audio/transcriptions", type.c_str(), bearer(cfg.sttKey), mp, at, out);
    if (code == 200) text = jsonString(out.str(), "text");
    else if (code == 401 || code == 403) deaf = TR("Ma clé d'écoute est refusée.", "My hearing key is refused.");
    else deaf = std::string(TR("Service d'écoute en erreur ", "Hearing service error ")) + std::to_string(code) + ".";
  } else if (micPeak() < 20) deaf = TR("Mon micro ne capte rien.", "My mic picks up nothing.");
  free(pcm); free(mp);
  return text;
}
static void speak(const std::string &text, int volume) {
  if (volume <= 0 || !cfg.voice.length() || cfg.voice == "0") return;
  Buf out;
  std::string body;
  int rate = 16000; size_t from = 0;
  if (cfg.voice == "11") {                         // ElevenLabs : son brut 16 kHz
    body = "{\"text\":\"" + jsonEscape(text) + "\",\"model_id\":\"" + jsonEscape(cfg.ttsModel.c_str()) + "\"}";
    String url = trimmed(cfg.ttsUrl) + "/text-to-speech/" + cfg.ttsVoice + "?output_format=pcm_16000";
    if (post(url, "application/json", "xi-api-key:" + cfg.ttsKey, (const uint8_t *)body.data(), body.size(), out) != 200) return;
  } else {
    body = "{\"model\":\"" + jsonEscape(cfg.ttsModel.c_str()) + "\",\"voice\":\"" + jsonEscape(cfg.ttsVoice.c_str()) +
           "\",\"input\":\"" + jsonEscape(text) + "\",\"response_format\":\"wav\"}";
    if (post(trimmed(cfg.ttsUrl) + "/audio/speech", "application/json", bearer(cfg.ttsKey), (const uint8_t *)body.data(), body.size(), out) != 200) return;
    rate = wavData(out.d, out.n, from);
    if (!rate) return;
  }
  size_t n = (out.n - from) / 2;
  int16_t *pcm = (int16_t *)ps_malloc(n * 2 + 2);
  if (!pcm) return;
  memcpy(pcm, out.d + from, n * 2);
  soundPcm(pcm, n, rate, volume);                  // hw.cpp libère le tampon
}
static void task(void *) {
  Job *j;
  for (;;) if (xQueueReceive(jobs, &j, portMAX_DELAY)) {
    if (j->only) { speak(j->text, j->volume); delete j; busy = false; continue; }
    std::string said = j->text;
    if (said.empty()) { report(AI_LISTENING); said = listen(); }
    else report(AI_THINKING);
    if (said.empty()) report(AI_ERROR, deaf);
    else if (local && local(said)) { delete j; busy = false; report(AI_COMMAND, said); continue; }   // ordre compris : pas d'IA
    else if (j->system.empty() || !aiReady()) report(AI_ERROR, TR("Je n'ai pas compris.", "I didn't understand."));
    else {
      bool claude = cfg.type == "anthropic";
      std::string body = aiBody(claude, cfg.model.c_str(), j->system, history, said);
      Buf out;
      String url = trimmed(cfg.url) + (claude ? "/messages" : "/chat/completions");
      String auth = claude ? "x-api-key:" + cfg.key : bearer(cfg.key);
      int code = post(url, "application/json", auth, (const uint8_t *)body.data(), body.size(), out);
      std::string reply = code == 200 ? cleanText(jsonString(out.str(), claude ? "text" : "content"), 100) : "";
      if (reply.empty()) report(AI_ERROR, code == 401 || code == 403 ? TR("Ma clé est refusée.", "My key is refused.") : TR("Je n'arrive pas à réfléchir.", "I can't think right now."));
      else {
        history.push_back({said, reply});
        if (history.size() > 4) history.erase(history.begin());
        report(AI_REPLY, reply);
        speak(reply, j->volume);
      }
    }
    delete j;
    busy = false;
  }
}
static void send(Job *j) {
  if (!jobs) {
    jobs = xQueueCreate(1, sizeof(Job *)); results = xQueueCreate(4, sizeof(Result));
    xTaskCreatePinnedToCore(task, "ia", 12288, nullptr, 1, nullptr, 0);
  }
  busy = true;
  xQueueSend(jobs, &j, 0);
}
bool aiSpeak(const std::string &text, int volume) {
  if (!loaded) load();
  if (busy || volume <= 0 || text.empty() || WiFi.status() != WL_CONNECTED || !cfg.voice.length() || cfg.voice == "0" || !cfg.ttsUrl.length()) return false;
  send(new Job{"", text, volume, true});
  return true;
}
bool aiAsk(const std::string &system, const std::string &text, int volume) {
  if (!loaded) load();
  if (busy || WiFi.status() != WL_CONNECTED || (text.empty() ? !cfg.sttUrl.length() : !aiReady())) return false;
  send(new Job{system, text, volume, false});
  return true;
}
bool aiBusy() { return busy; }
bool aiPoll(int &state, std::string &text) {
  static Result r;
  if (!results || !xQueueReceive(results, &r, 0)) return false;
  state = r.state; text = r.text;
  return true;
}
