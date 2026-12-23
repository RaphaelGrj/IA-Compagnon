#include "../firmware/src/core.h"
#include <assert.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <fstream>
#include <sstream>

static int run(Motion &m, float x, float y, float z, uint32_t &t, int ms) {
  int got = -1;
  for (int i = 0; i < ms; i += 20) { t += 20; int e = m.feed(x, y, z, t); if (e >= 0) got = e; }
  return got;
}
struct MemSink : CpkSink {
  std::string log, cur;
  bool open(const std::string &n, uint32_t) override { cur = n + "="; return true; }
  bool write(const uint8_t *d, size_t n) override { cur.append((const char *)d, n); return true; }
  bool close() override { log += cur + ";"; return true; }
};
static void testEars() {
  auto run = [](Ears &e, float rms, uint32_t &t, uint32_t ms) { int got = -1; for (uint32_t i = 0; i < ms; i += 20) { t += 20; int v = e.feed(rms, t); if (v >= 0) got = v; } return got; };
  { Ears e; uint32_t t = 0; assert(run(e, 100, t, 5000) == -1); assert(run(e, 9000, t, 20) == EV_bruit_fort); assert(run(e, 9000, t, 200) == -1); }
  { Ears e; uint32_t t = 0; run(e, 100, t, 5000); assert(run(e, 900, t, 3000) == EV_on_parle); assert(run(e, 900, t, 10000) == -1); }
  { Ears e; uint32_t t = 0; assert(run(e, 100, t, 119000) == -1); assert(run(e, 100, t, 3000) == EV_calme); assert(run(e, 100, t, 200000) == -1); }
  { Ears e; uint32_t t = 0; run(e, 100, t, 1000); run(e, 1500, t, 30000); assert(run(e, 1500, t, 60000) == -1); }   // un bruit constant devient le fond
}
static void testCpk() {
  std::string p = std::string("CPK1") + '\x0c' + "/s/neutre.spr" + std::string("\x03\0\0\0", 4) + "abc" + '\x06' + "/c.txt" + std::string("\x02\0\0\0", 4) + "hi" + std::string("\0", 1);
  p[4] = (char)strlen("/s/neutre.spr");
  for (size_t step = 1; step <= p.size(); step++) {          // quel que soit le découpage réseau
    CpkReader r; MemSink s;
    for (size_t i = 0; i < p.size(); i += step) assert(r.feed((const uint8_t *)p.data() + i, std::min(step, p.size() - i), s));
    assert(r.done() && r.files == 2 && s.log == "/s/neutre.spr=abc;/c.txt=hi;");
  }
  assert(!cpkNameOk("/s/../x.spr") && !cpkNameOk("/x") && !cpkNameOk("/s/A.spr") && cpkNameOk("/s/c_marche_2.spr"));
  CpkReader bad; MemSink s; assert(!bad.feed((const uint8_t *)"PK\x03\x04....", 8, s) && s.log.empty());
  CpkReader cutOff; assert(cutOff.feed((const uint8_t *)p.data(), p.size() - 3, s) && !cutOff.done());
}

int main(int argc, char **argv) {
  testCpk();
  testEars();
  { assert(crc32((const uint8_t *)"123456789", 9) == 0xCBF43926u && crc32((const uint8_t *)"6789", 4, crc32((const uint8_t *)"12345", 5)) == 0xCBF43926u);
    assert(keptBy("lumo\n/s/a.spr\n/c.txt", "/s/a.spr") && !keptBy("lumo\n/s/a.spr", "/s/a"));
    assert(jsonString("{\"content\":[{\"type\":\"text\",\"text\":\"a \\\"b\\\" \\u00e9\\n\"}]}", "text") == "a \"b\" \xc3\xa9 ");
    assert(jsonString("{\"message\":{\"content\": \"ok\"}}", "content") == "ok" && jsonString("{}", "text") == "");
    Companion c; c.name = "Lumo"; c.persona = "Curieux \"et\" vif."; Mood m;
    std::string sys = aiSystemPrompt(c, m), a = aiBody(true, "m", sys, {{"u", "r"}}, "salut"), o = aiBody(false, "m", sys, {}, "salut");
    assert(a.find("\"system\":\"Tu es Lumo") != std::string::npos && a.find("max_tokens") != std::string::npos && a.find("\\\"et\\\"") != std::string::npos);
    assert(o.find("\"role\":\"system\"") != std::string::npos && o.find("max_tokens") == std::string::npos);
    uint8_t w[48]; wavHeader(w, 2, 24000); size_t from = 0; assert(wavData(w, 48, from) == 24000 && from == 44 && wavData(w, 10, from) == 0);
    Companion k; assert(companionParse("V\t1\nI\tabc\tAbc\nA\t1\tgai\n", k) && k.chat && k.persona == "gai" && cpkNameOk("/sync.txt")); }
  { Companion h; assert(companionParse("V\t1\nI\tabc\tAbc\nH\t1\thttp://ha:8123\nHR\tlave\tcontent\tbip\tsaute\tFini !\nHA\tmenu\tlampe\tLampe\n", h));
    assert(h.home && h.homeUrl == "http://ha:8123" && h.homeReaction("lave")->text == "Fini !" && !h.homeReaction("x") && h.homeActions[0].webhook == "lampe");
    assert(cpkNameOk("/h.txt")); }
  assert(cleanText("L\u2019\u0153uf est cuit\u2026\n\U0001F600 ok", 90) == "L'oeuf est cuit...  ok" && cleanText("\u00e9t\u00e9 \u00e9t\u00e9", 3) == "\u00e9t\u00e9");
  Companion c;
  assert(!companionParse("n'importe quoi", c));
  const char *src = "V\t1\nI\tabc\tAbc\nG\t10\t20\t30\nD\t5\nE\ttape_douce\t4\t2\t0\nR\ttape_douce\tcontent\tchirp\n"
                    "P\ttape_douce\t0\tun\nP\ttape_douce\t0\tdeux\nP\ttape_douce\t50\ttrois\nB\tmatin\t0\tbonjour\nX\tneutre\t600\trespire\ta,b\n";
  assert(companionParse(src, c) && c.id == "abc" && c.start[2] == 30 && c.expr("neutre")->frames.size() == 2);
  for (uint32_t r = 0; r < 20; r++) assert(std::string(pickLine(c, EV_tape_douce, 0, r)) != "trois");
  std::string a = pickLine(c, EV_tape_douce, 0, 0), b = pickLine(c, EV_tape_douce, 0, 0); assert(a != b);
  assert(pickLine(c, EV_secoue, 100, 1) == nullptr);
  assert(pickChatter(c, 9, 0, 0) && !pickChatter(c, 15, 0, 0) && !pickChatter(c, -1, 0, 0));
  Mood m; m.g[0] = 10; m.g[1] = 99;
  moodApply(m, c, EV_tape_douce, 1); moodApply(m, c, EV_tape_douce, 1); moodApply(m, c, EV_tape_douce, 1);
  assert(m.g[0] == 15 && m.g[1] == 100);             // plafond de confiance par jour
  moodApply(m, c, EV_tape_douce, 2); assert(m.g[0] == 19);
  { Motion mo; uint32_t t = 0; assert(run(mo, 0, 0, 1, t, 3000) == -1);
    assert(run(mo, 0, 0, -1, t, 3000) == EV_face_contre_table);
    assert(run(mo, 0, 0, -1, t, 3000) == -1); }
  { Motion mo; uint32_t t = 0; run(mo, 0, 0, 1, t, 2000);
    assert(run(mo, 0, 0.707f, 0.707f, t, 8000) == EV_pose_45); }
  { Motion mo; uint32_t t = 0; run(mo, 0, 0, 1, t, 2000); assert(run(mo, 0, 1, 0, t, 3000) == EV_incline); }
  { Motion mo; uint32_t t = 0; int got = -1; run(mo, 0, 0, 1, t, 1000);
    for (int i = 0; i < 60; i++) { t += 40; int e = mo.feed(0, 0, (i / 3) % 2 ? 2.4f : 0.1f, t); if (e >= 0) got = e; }
    assert(got == EV_secoue); }
  auto nmea = [](const std::string &body) { unsigned s = 0; for (char ch : body) s ^= (unsigned char)ch; char x[8]; snprintf(x, sizeof x, "*%02X", s); return "$" + body + x; };
  assert(fabsf(nmeaSpeedKmh(nmea("GNRMC,120000.00,A,0000.0,N,00000.0,E,10.0,0,010126,,")) - 18.52f) < 0.01f);
  assert(nmeaSpeedKmh(nmea("GNRMC,120000.00,V,,,,,,,010126,,")) == -1 && nmeaSpeedKmh("$GNRMC,1,A,,,,,10*00") == -1);
  { int blink = 0, left = 0, right = 0; float lo = 2, hi = 0;      // jamais immobile
    for (uint32_t t = 0; t < 120000; t += 40) { Life l = lifeAt(t), n = lifeAt(t + 1000);
      blink += l.blink; left += l.glance < 0; right += l.glance > 0; lo = fminf(lo, l.sy); hi = fmaxf(hi, l.sy);
      assert(l.sy != n.sy || l.dx != n.dx); }
    assert(blink > 20 && left > 0 && right > 0 && hi - lo > 0.04f); }
  { float minx = 0, maxx = 0, px = 0; int walk = 0;                // il se promène sans se téléporter
    for (uint32_t t = 9000; t < 400000; t += 40) { Wander w = wanderAt("corps", t); assert(t == 9000 || fabsf(w.x - px) < 4); px = w.x;
      minx = fminf(minx, w.x); maxx = fmaxf(maxx, w.x); walk += w.walking; }
    assert(minx < -60 && maxx > 60 && walk > 100);
    assert(wanderAt("visage", 1234).x == 0);
    assert(moveAt("saute", 120).y < -20 && moveAt("approche", 2000).zoom > 1.2f && moveAt("tombe", 10).y < -250 && moveAt("assis", 0).pose == "assis"); }
  { Needs n; Mood m;                                             // besoins : faim, soif, bière
    needsTick(n, m, 4 * 3600); assert(n.faim > 60 && n.soif > 90 && m.g[1] < 60);
    Care food{"repas", "manger", "Repas", "mange", "", "Miam", -45, 0, 5, 0, 0};
    int f = n.faim; assert(needsGive(n, m, food) && n.faim == f - 45);
    n.faim = 0; assert(!needsGive(n, m, food));
    Care beer{"biere", "boire", "Bière", "biere", "", "Santé", 0, -15, 10, 8, 25};
    assert(needsGive(n, m, beer) && !n.drunk && needsGive(n, m, beer) && !n.drunk && needsGive(n, m, beer) && n.drunk);
    needsTick(n, m, 16 * 60); assert(!n.drunk);
    for (uint32_t t = 0; t < 40000; t += 500) assert(drunkExpr(t) && highExpr(t)); }
  { Needs n; Mood m;                                             // joint et effets passagers
    assert(!restExpr(n, 0));
    Care joint{"joint", "fumer", "Joint", "fume", "", "Oh", 20, 15, 10, 10, 0, 40, ""};
    assert(needsGive(n, m, joint) && n.high && !n.drunk && std::string(restExpr(n, 0)) == "plane");
    needsTick(n, m, 9 * 60); assert(!n.high && !restExpr(n, 0));
    Care coffee{"cafe", "boire", "Café", "boit", "", "Ah", 0, -15, 0, 6, 0, 0, "energie"};
    n.soif = 50; assert(needsGive(n, m, coffee) && n.boost == BOOST_ENERGIE); needsTick(n, m, 91); assert(n.boost == BOOST_NONE); }
  { Game g; Needs n; Mood m;                                     // jeux
    gameStart(g, GAME_CATCH, 0, 1);
    for (int i = 0; i < 5; i++) gameTap(g, 233 + g.x, 233 + g.y, 100 * i, i * 7);
    assert(g.over && g.score == 5); int b = n.bonheur; gameReward(g, n, m); assert(n.bonheur > b);
    gameStart(g, GAME_GUESS, 0, 0); uint32_t t = 0;
    for (int i = 0; i < 5 && !g.over; i++) { gameTap(g, 100, 200, t, 8); t += 2000; gameUpdate(g, t, 0); }
    assert(g.over && g.score == 0);
    gameStart(g, GAME_DANCE, 0, 0); gameTap(g, 200, 200, 10, 2); assert(g.move == "salut"); gameUpdate(g, 30000, 0); assert(g.over);
    gameStart(g, GAME_CATCH, 0, 0); for (uint32_t x = 0; x < 20000; x += 100) gameUpdate(g, x, x); assert(g.over && g.score == 0); }
  { for (int n = 1; n <= 9; n++) {                      // bulles : dans l'écran rond, sans se chevaucher
      auto s = bubbleLayout(n); assert((int)s.size() == n);
      for (int i = 0; i < n; i++) {
        float d = sqrtf((s[i].x - 233.f) * (s[i].x - 233) + (s[i].y - 233.f) * (s[i].y - 233));
        assert(d + 44 <= 233 && bubbleHit(s, s[i].x, s[i].y) == i);
        for (int j = i + 1; j < n; j++) assert((s[i].x - s[j].x) * (s[i].x - s[j].x) + (s[i].y - s[j].y) * (s[i].y - s[j].y) >= 100 * 100);
      }
    }
    assert(periodEvent(7) == EV_bonjour && periodEvent(12) == EV_midi && periodEvent(19) == EV_bonsoir && periodEvent(3) == -1);
    Weather w = weatherParse("{\"current_units\":{\"temperature_2m\":\"C\",\"weather_code\":\"wmo\"},\"current\":{\"temperature_2m\":1.5,\"weather_code\":3}}");
    assert(w.known && w.sky == SKY_CLOUD && weatherEvent(w) == EV_froid);
    w.sky = SKY_RAIN; assert(weatherEvent(w) == EV_pluie);
    assert(!weatherParse("{\"error\":true}").known);
    float la, lo; assert(nmeaPosition("$GPRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W*6A", la, lo) && fabsf(la - 48.1173f) < .001f && fabsf(lo - 11.5167f) < .001f); }
  { Companion h; assert(companionParse("V\t1\nI\tabc\tAbc\nH\t1\thttp://ha:8123\nHE\tlight.salon\tSalon\nHP\tsensor.x_progress\tImpression\n", h));
    assert(h.entities.size() == 1 && h.entities[0].name == "Salon" && h.progress.id == "sensor.x_progress");
    HaState s = haParse("{\"entity_id\":\"light.salon\",\"state\":\"on\",\"attributes\":{\"friendly_name\":\"Salon\"}}");
    assert(s.known && haOn(s) && std::string(haService("light.salon")) == "homeassistant/toggle" && haShort(s) == "oui");
    s = haParse("{\"state\": \"21.46\", \"attributes\": {\"state_class\":\"measurement\",\"unit_of_measurement\":\"\\u00b0C\"}}");
    assert(haShort(s) == "21.5°" && !haOn(s) && !*haService("sensor.t") && !*haService("lock.porte") && !*haService("alarm_control_panel.a"));
    s = haParse("{\"state\":\"47.6\",\"attributes\":{\"unit_of_measurement\":\"%\"}}"); assert(haPercent(s) == 48 && haShort(s) == "48%");
    assert(haShort(haParse("{\"state\":\"unavailable\"}")) == "?" && haPercent(haParse("{\"message\":\"Entity not found.\"}")) == -1);
    Progress p; assert(!p.feed(100) && !p.feed(0) && !p.feed(40) && !p.feed(-1) && p.feed(100) && !p.feed(100));
    Progress q; q.feed(99); assert(q.feed(0)); }
  for (int i = 1; i < argc; i++) {                      // fichiers générés par le Studio
    std::ifstream f(argv[i], std::ios::binary); std::stringstream ss; ss << f.rdbuf();
    assert(companionParse(ss.str(), c) && c.exprs.size() >= 10 && c.care.size() >= 3 && !c.drunk.empty() && !c.high.empty() && c.menu.size() == 9 && gameByName(c.care.back().game) != GAME_NONE);
    for (int e = 0; e < EV_COUNT; e++) assert(pickLine(c, e, 0, 1) && c.expr(c.react[e].expression));
    printf("  %s : %zu expressions, lecture OK\n", c.name.c_str(), c.exprs.size());
  }
  puts("coeur : OK");
}
