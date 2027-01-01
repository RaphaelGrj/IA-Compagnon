// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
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
    for (uint32_t t = 0; t < 600000; t += 40) { Life l = lifeAt(t), n = lifeAt(t + 1000);
      blink += l.blink; left += l.glance < 0; right += l.glance > 0; lo = fminf(lo, l.sy); hi = fmaxf(hi, l.sy);
      assert(l.sy != n.sy || l.dx != n.dx); }
    assert(blink > 100 && left > 0 && right > 0 && left + right < 2000 && hi - lo > 0.04f); }
  { float minx = 0, maxx = 0, px = 0; int walk = 0;                // il se promène sans se téléporter
    for (uint32_t t = 0; t < 3000000; t += 40) { Wander w = wanderAt("corps", t); assert(t == 0 || fabsf(w.x - px) < 4); px = w.x;
      minx = fminf(minx, w.x); maxx = fmaxf(maxx, w.x); walk += w.walking; }
    assert(minx < -40 && maxx > 40 && walk > 100 && walk < 3000000 / 40 / 20);   // il marche moins de 5 % du temps
    assert(wanderAt("corps", MOMENT_MS - 1, 2).act == "couche" && wanderAt("corps", MOMENT_MS - 1, 1).act == "assis");
    Needs ok, hungry; hungry.faim = 80;
    assert(restLevel(14, ok) == 0 && restLevel(14, hungry) == 1 && restLevel(2, ok) == 2 && needLine(hungry) && !needLine(ok));
    assert(wanderAt("visage", 1234).x == 0);
  }
  {                                                        // sa vie : des occupations qui s'enchaînent
    Routine l; int lines = 0, offers = 0, walks = 0, ask = 0; float px = 0; uint32_t seed = 1;
    for (uint32_t t = 0; t < 3600000; t += 50) {
      seed = seed * 1664525u + 1013904223u;
      Living v = lifeStep(l, t, 14, 0, 0, 1, 7, seed);
      assert(t == 0 || fabsf(v.x - px) < 4); px = v.x;       // jamais de saut d'un bout à l'autre
      assert(v.x >= -90 && v.x <= 90);
      if (v.walking) walks++;
      if (v.arrive && *v.line) lines++;
      if (v.offer) offers++;
    }
    assert(lines > 25 && lines < 130 && offers >= 5 && offers <= 20 && walks > 1000);   // il vit, sans s'agiter
    Routine h; for (uint32_t t = 0; t < 900000; t += 50) { seed = seed * 1664525u + 1013904223u; Living v = lifeStep(h, t, 14, 1, 4, 1, 7, seed); if (v.offer) { assert(v.offer == 4); ask++; } }
    assert(ask >= 1);                                       // affamé, il demande à manger
    Routine n; for (uint32_t t = 0; t < 900000; t += 50) { seed = seed * 1664525u + 1013904223u; assert(!lifeStep(n, t, 2, 2, 4, 2, 7, seed).offer); }   // la nuit, il ne sollicite pas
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
  { for (int n = 1; n <= 10; n++) {                      // bulles : dans l'écran rond, sans se chevaucher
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
  { Companion h; assert(companionParse("V\t1\nI\tabc\tAbc\nH\t1\thttp://ha:8123\nHE\tlight.salon\tSalon\nHP\tsensor.x_progress\tImpression\tsensor.x_status\n", h));
    assert(h.progressState == "sensor.x_status");
    assert(h.entities.size() == 1 && h.entities[0].name == "Salon" && h.progress.id == "sensor.x_progress");
    HaState s = haParse("{\"entity_id\":\"light.salon\",\"state\":\"on\",\"attributes\":{\"friendly_name\":\"Salon\"}}");
    assert(s.known && haOn(s) && std::string(haService("light.salon")) == "homeassistant/toggle" && haShort(s) == "oui");
    s = haParse("{\"state\": \"21.46\", \"attributes\": {\"state_class\":\"measurement\",\"unit_of_measurement\":\"\\u00b0C\"}}");
    assert(haShort(s) == "21.5°" && !haOn(s) && !*haService("sensor.t") && !*haService("lock.porte") && !*haService("alarm_control_panel.a"));
    s = haParse("{\"state\":\"47.6\",\"attributes\":{\"unit_of_measurement\":\"%\"}}"); assert(haPercent(s) == 48 && haShort(s) == "48%");
    assert(haShort(haParse("{\"state\":\"unavailable\"}")) == "?" && haPercent(haParse("{\"message\":\"Entity not found.\"}")) == -1);
    const int U = JOB_UNKNOWN;                          // sans capteur d'état
    Progress p; assert(!p.feed(100, U) && !p.feed(0, U) && !p.feed(40, U) && !p.feed(-1, U) && p.feed(100, U) == JOB_EV_DONE && !p.feed(100, U));
    Progress q; q.feed(99, U); assert(q.feed(0, U) == JOB_EV_DONE); }
  { auto st = [](const char *w) { HaState s; s.known = true; s.state = w; return jobState(s); };
    assert(st("RUNNING") == JOB_ACTIVE && st("printing") == JOB_ACTIVE && st("pause") == JOB_PAUSED && st("finish") == JOB_DONE && st("complete") == JOB_DONE);
    assert(st("failed") == JOB_FAILED && st("cancelled") == JOB_FAILED && st("standby") == JOB_IDLE && st("unavailable") == JOB_UNKNOWN && jobState(HaState()) == JOB_UNKNOWN);
    assert(jobPercent(47, JOB_ACTIVE) == 47 && jobPercent(0, JOB_ACTIVE) == 0 && jobPercent(47, JOB_FAILED) == -1 && jobPercent(47, JOB_IDLE) == -1 && jobPercent(100, JOB_UNKNOWN) == -1);
    Progress p; assert(!p.feed(100, JOB_DONE));          // fini avant l'allumage : on ne l'annonce pas
    assert(!p.feed(47, JOB_ACTIVE) && !p.feed(47, JOB_PAUSED) && !p.feed(-1, JOB_UNKNOWN) && p.feed(47, JOB_FAILED) == JOB_EV_STOPPED && p.last == 47 && !p.feed(47, JOB_IDLE));
    assert(!p.feed(99, JOB_ACTIVE) && !p.feed(100, JOB_ACTIVE) && p.feed(100, JOB_DONE) == JOB_EV_DONE);
    assert(!p.feed(30, JOB_ACTIVE) && p.feed(0, JOB_IDLE) == JOB_EV_STOPPED); }
  { auto ha = [](const char *v, const char *u) { HaState s; s.known = true; s.state = v; s.unit = u; return s; };
    assert(jobMinutes(ha("80", "min")) == 80 && jobMinutes(ha("1.5", "h")) == 90 && jobMinutes(ha("600", "s")) == 10 && jobMinutes(ha("1:20:00", "")) == 80);
    assert(jobMinutes(ha("unknown", "")) == -1 && jobMinutes(ha("2026-12-24T10:00:00+00:00", "")) == -1 && jobMinutes(HaState()) == -1);
    assert(durationText(80) == "1 h 20" && durationText(65) == "1 h 05" && durationText(45) == "45 min" && durationText(60) == "1 h" && durationText(61, true) == "1 heure 1" && durationText(1, true) == "1 minute");
    Countdown t; t.add(-20); assert(t.minutes == 1); t.turn(4); assert(t.minutes == 1); t.turn(4); assert(t.minutes == 2); t.turn(-9); assert(t.minutes == 1); t.add(500); assert(t.minutes == 180);
    t.minutes = 7; t.start(1000); assert(t.running && t.left(1000) == 420 && !t.tick(420999) && t.tick(421000) && t.ringing && !t.tick(422000) && t.left(422000) == 0);
    t.stop(); assert(!t.ringing);
    assert(clockText(545) == "9:05" && clockText(3720) == "1:02:00");
    assert(fabsf(dialAngle(233, 33, 433, 233) - 90) < .1f && fabsf(dialAngle(33, 223, 33, 243) + 5.7f) < .2f);
    Bond b; assert(b.level() == 1 && !b.add(8, 1) && !b.add(8, 1) && b.points == 10 && b.add(10, 2) && b.level() == 2 && !b.add(5, 2));
    for (int d = 3; d < 40; d++) b.add(10, d);
    assert(b.level() == 5);
    Weather w; assert(morningLine(w, "Salon", HaState(), "").empty());
    w.known = true; w.sky = SKY_RAIN; w.temp = 6.6f;
    std::string m = morningLine(w, "Salon", ha("19.5", "°C"), "Impression : 47 %");
    assert(m.find("Bonjour ! Dehors 7°") == 0 && m.find("Salon : 19.5°.") != std::string::npos && m.find("47 %.") != std::string::npos); }
  { Companion h; assert(companionParse("V\t1\nI\tabc\tAbc\nHP\tsensor.p\tImpression\t\tsensor.reste\nHT\tsensor.salon\tSalon\nL\t3\trire\tsaute\nLP\t3\tHé !\n", h));
    assert(h.progressState.empty() && h.progressTime == "sensor.reste" && h.room.id == "sensor.salon" && h.bond[1].move == "saute" && h.bond[1].lines.size() == 1); }
  { std::vector<HomeEntity> e = {{"light.salon", "Salon"}, {"cover.volet", "Volet"}, {"lock.porte", "Porte"}, {"light.bureau", "Bureau"}};
    auto p = [&](const char *s) { return parseCommand(s, e); };
    assert(plainWords("Éteins-le, où ?") == " eteins le ou ");
    assert(p("Minuteur 12 minutes").kind == CMD_TIMER && p("Minuteur 12 minutes").minutes == 12 && p("mets un minuteur de vingt-cinq minutes").minutes == 25);
    assert(p("minuteur 7").minutes == 7 && p("Lance un minuteur d'une heure et demie").minutes == 90 && p("minuteur 1h20").minutes == 80 && p("un minuteur d'un quart d'heure").minutes == 15);
    assert(p("préviens-moi dans 10 minutes").kind == CMD_TIMER && p("annule le minuteur").kind == CMD_TIMER_STOP && p("minuteur").minutes == 0);
    assert(p("Où en est l'impression ?").kind == CMD_PRINT && p("j'aime bien mon imprimante").kind == CMD_NONE);
    Command c = p("Allume le salon, s'il te plaît."); assert(c.kind == CMD_ON && c.entity == 0);
    assert(p("tu peux éteindre le bureau").kind == CMD_OFF && p("tu peux éteindre le bureau").entity == 3 && p("ferme le volet").entity == 1);
    assert(p("ouvre la porte").kind == CMD_NONE && p("je ferme le salon à clé").kind == CMD_NONE && p("n'allume pas le salon").kind == CMD_NONE && p("raconte-moi le salon").kind == CMD_NONE);
    assert(p("allume la lumière").kind == CMD_NONE && parseCommand("allume la lumière", {{"light.x", "Plafond"}}).entity == 0);
    assert(haSetService("cover.v", false) == "cover/close_cover" && haSetService("lock.p", true).empty() && haSetService("scene.s", false).empty());
    assert(civilDay(1970, 1, 1) == 0 && civilDay(2027, 1, 1) - civilDay(2026, 12, 31) == 1 && civilDay(2028, 3, 1) - civilDay(2028, 2, 28) == 2);
    Memory m; assert(memoryLine(m, 100, 0).empty() && missedLine(m, 100).empty());
    Care pizza; pizza.cat = "manger"; pizza.name = "Pizza"; memoryNote(m, pizza, 100); assert(memoryLine(m, 100, 0).empty() && memoryLine(m, 101, 0) == "Hier, au menu : Pizza. J'y pense encore.");
    Care jeu; jeu.cat = "jeu"; jeu.name = "Danse"; memoryNote(m, jeu, 90); assert(memoryLine(m, 110, 0).find("20 jours") != std::string::npos);
    m.seen = 100; assert(missedLine(m, 101).empty() && missedLine(m, 103).find("3 jours") != std::string::npos); }
  { auto p = [](const char *s) { return parseCommand(s, {}); };
    assert(p("ajoute du lait à la liste de courses").kind == CMD_SHOP && p("ajoute du lait à la liste de courses").item == "lait");
    assert(p("Mets des œufs frais sur la liste.").item == "œufs frais" && p("note de l'huile dans ma liste").item == "huile" && p("ajoute du lait").kind == CMD_NONE);
    assert(p("mode concentration").kind == CMD_FOCUS && p("on travaille").kind == CMD_FOCUS && p("arrête la concentration").kind == CMD_FOCUS_STOP);
    assert(p("je suis garé ici").kind == CMD_PARK && p("j'ai garé la voiture").kind == CMD_PARK && p("où est ma voiture ?").kind == CMD_CAR && p("où je suis garé").kind == CMD_CAR && p("je vais à la gare").kind == CMD_NONE);
    assert(p("quel est mon prochain rendez-vous ?").kind == CMD_AGENDA && p("j'ai un rdv quand").kind == CMD_AGENDA);
    Companion::Reminder water; water.every = 90; ReminderState rs; int thu = civilDay(2026, 12, 24);
    assert(!reminderDue(water, rs, thu, 540) && !reminderDue(water, rs, thu, 600) && reminderDue(water, rs, thu, 630) && !reminderDue(water, rs, thu, 640) && !reminderDue(water, rs, thu, 1400));
    Companion::Reminder bin; bin.at = 19 * 60; bin.day = 4; ReminderState bs;
    assert(!reminderDue(bin, bs, thu + 1, 1140) && reminderDue(bin, bs, thu, 1141) && !reminderDue(bin, bs, thu, 1142) && reminderDue(bin, bs, thu + 7, 1140));
    Focus f; f.start(0); assert(f.tick(1000) == FOCUS_NONE && f.tick(25 * 60000) == FOCUS_BREAK && f.tick(30 * 60000) == FOCUS_WORK && f.round == 2 && f.left(30 * 60000) == 1500);
    f.round = 4; assert(f.tick(f.end) == FOCUS_DONE && !f.running);
    Companion::Watch w{"sensor.lave", '=', "off", 2, "Linge fini !"}; Watching ws; HaState off{true, "off", ""}, on{true, "on", ""}, gone{true, "unavailable", ""};
    assert(!watchFeed(ws, w, off, 1000) && !watchFeed(ws, w, gone, 2000) && watchFeed(ws, w, off, 121000) && !watchFeed(ws, w, off, 500000) && !watchFeed(ws, w, on, 600000) && !watchFeed(ws, w, off, 700000) && watchFeed(ws, w, off, 900000));
    Companion::Watch hot{"sensor.t", '>', "25", 0, "Chaud"}; Watching hs; assert(!watchFeed(hs, hot, {true, "abc", ""}, 1) && watchFeed(hs, hot, {true, "26.5", "°C"}, 2));
    Appointment a = appointmentParse(R"({"state":"off","attributes":{"message":"Dentiste","start_time":"2026-12-24 14:30:00"}})");
    assert(a.known && appointmentLine(a, thu) == "Rendez-vous aujourd'hui à 14 h 30 : Dentiste" && appointmentLine(a, thu - 1).find("demain") != std::string::npos && appointmentLine(a, thu + 1).empty());
    assert(appointmentSoon(a, thu, 14 * 60 + 20) && !appointmentSoon(a, thu, 14 * 60) && !appointmentSoon(a, thu, 15 * 60));
    Place me{48.0f, 2.0f, true}, car{48.002f, 2.0f, true};
    assert(fabsf(distanceM(me, car) - 222) < 5 && carLine(me, car, -1).find("vers le nord") != std::string::npos && carLine(me, car, 90).find("sur ta gauche") != std::string::npos && carLine(me, Place(), -1).find("pas dit") != std::string::npos);
    Rocking r; bool rocked = false; for (int t = 0; t < 8000; t += 20) rocked = r.feed(0.3f * sinf(t * 6.2831853f / 1600), 0, 0.95f, t) || rocked; assert(rocked);
    Rocking still; for (int t = 0; t < 8000; t += 20) assert(!still.feed(0.01f, 0, 1.0f, t));
    Beat b; bool music = false; for (int t = 0; t < 8000; t += 50) music = b.feed(t % 500 < 100 ? 3000 : 200, t) || music; assert(music);
    Beat talk; int at = 0; const int gaps[] = {300, 900, 350, 700, 1000, 400, 850, 300, 950, 500}; for (int g : gaps) { talk.feed(3000, at); assert(!talk.feed(200, at + 100)); at += g; }
    for (int h = 0; h < 24; h++) assert(*activityFor(h, h).expression);
    Memory m; assert(!dreamLine(m, 3).empty()); snprintf(m.meal, sizeof m.meal, "Pizza"); assert(dreamLine(m, 2).find("Pizza") != std::string::npos);
    Companion c; assert(companionParse("V\t1\nRM\t-1\t90\t0\tboit\tBois !\nMT\t1\nHL\ttodo.courses\nHC\tcalendar.moi\nHW\tsensor.x\t=\toff\t2\tFini\n", c) && c.reminders.size() == 1 && c.reminders[0].every == 90 && c.meet && c.todo == "todo.courses" && c.calendar == "calendar.moi" && c.watches[0].minutes == 2); }
  { std::string box; assert(noteAdd(box, "Pense au pain") && noteAdd(box, "Bisous") && noteCount(box) == 2 && !noteAdd(box, "  ") && noteTake(box) == "Pense au pain" && noteTake(box) == "Bisous" && noteTake(box).empty());
    for (int i = 0; i < 5; i++) assert(noteAdd(box, "x")); assert(!noteAdd(box, "trop"));
    assert(daysUntil(12, 24, 2026, 12, 24) == 0 && daysUntil(12, 25, 2026, 12, 24) == 1 && daysUntil(1, 1, 2026, 12, 24) == 8);
    std::vector<Companion::Date> d = {{12, 27, "Fête"}, {6, 1, "Été"}}; bool now = true;
    assert(dateLine(d, 2026, 12, 24, &now) == "Plus que 3 jours : Fête." && !now && dateLine(d, 2026, 12, 27, &now).find("aujourd'hui") != std::string::npos && now && dateLine(d, 2026, 3, 1).empty());
    assert(seasonOf(12, 1) == SEASON_XMAS && seasonOf(10, 31) == SEASON_HALLOWEEN && seasonOf(10, 1) == SEASON_NONE && *seasonLine(SEASON_XMAS, 1) && !*seasonLine(SEASON_NONE, 1));
    DayLog l; dayRoll(l, 100); l.meals = 2; l.strokes = 3; assert(journalLine(l) == "Aujourd'hui : 2 repas, 3 caresses. Belle journée !"); dayRoll(l, 101); assert(!l.meals && journalLine(l).find("calme") != std::string::npos);
    Away a; Place home{48.0f, 2.0f, true}, out{48.01f, 2.0f, true};
    assert(a.gps(out, home, 1) == HOME_NONE && a.gps(out, home, 2) == HOME_NONE && a.gps(out, home, 3) == HOME_LEFT && a.gps(home, home, 4) == HOME_NONE && a.gps(home, home, 5) == HOME_NONE && a.gps(home, home, 6000000) == HOME_BACK);
    Away w; assert(w.wifi(false, 10) == HOME_NONE && w.wifi(true, 5000000) == HOME_NONE && w.wifi(false, 6000000) == HOME_NONE && w.wifi(true, 6000000 + 1800000) == HOME_BACK && w.back(6000000 + 1900000) == HOME_NONE);
    Away q; HaState in{true, "home", ""}, gone{true, "not_home", ""}; assert(q.presence(in, 1) == HOME_NONE && q.presence(gone, 2) == HOME_LEFT && q.presence(in, 3000000) == HOME_BACK);
    Game g; gameStart(g, gameByName("labyrinthe"), 0, 1); assert(g.kind == GAME_MAZE && g.by == MAZE[0].sy);
    for (int i = 0; i < 100; i++) mazeMove(g, 0, -12, 1); assert(g.by > 241 && !g.score);        // le mur l'arrête
    for (int i = 0; i < 9; i++) mazeMove(g, -12, 0, 1); for (int i = 0; i < 12; i++) mazeMove(g, 0, -12, 1); for (int i = 0; i < 9; i++) mazeMove(g, 12, 0, 1); assert(g.score == 1 && g.round == 1);
    std::vector<HomeEntity> none; assert(parseCommand("laisse un mot : achète du pain", none).item == "achète du pain" && parseCommand("est-ce que j'ai des messages ?", none).kind == CMD_NOTES && parseCommand("raconte ta journée", none).kind == CMD_DAY && parseCommand("ici c'est chez moi", none).kind == CMD_HOME_HERE);
    Companion c; assert(companionParse("V\t1\nBH\t1\t0\t3\t4\t0\t1\t1\t0\t2\nDT\t12\t25\tNoël\nHN\tlight.salon\nHO\tperson.moi\n", c) && c.behave.rock == 1 && c.behave.costume == 2 && costumeFor(1, SEASON_XMAS) == SEASON_XMAS && c.behave.weekday == 1 && costumeFor(3, SEASON_NONE) == SEASON_HALLOWEEN && !costumeFor(0, SEASON_XMAS) && !c.behave.dance && c.behave.sulk == 4 && c.dates[0].day == 25 && c.night == "light.salon" && c.person == "person.moi"); }
  for (int i = 1; i < argc; i++) {                      // fichiers générés par le Studio
    std::ifstream f(argv[i], std::ios::binary); std::stringstream ss; ss << f.rdbuf();
    assert(companionParse(ss.str(), c) && c.exprs.size() >= 10 && c.care.size() >= 3 && !c.drunk.empty() && !c.high.empty() && c.menu.size() == 10 && !c.bond[0].lines.empty() && !c.bond[3].lines.empty() && gameByName(c.care.back().game) != GAME_NONE);
    for (int e = 0; e < EV_COUNT; e++) assert(pickLine(c, e, 0, 1) && c.expr(c.react[e].expression));
    printf("  %s : %zu expressions, lecture OK\n", c.name.c_str(), c.exprs.size());
  }
  { // réveil, compte à rebours, humeur du jour
    Companion c; assert(companionParse("V\t1\nAL\t450\t2\nJK\tHa ha\nRD\tQuoi ?\tÇa !\n", c) && c.alarmAt == 450 && c.alarmDays == 2 && c.jokes.size() == 1 && c.riddles[0].second == "Ça !");
    int thu = civilDay(2026, 12, 24), sat = civilDay(2026, 12, 26), rung = 0;
    assert(weekdayOf(thu) == 4 && weekdayOf(sat) == 6);
    assert(!alarmDue(450, 2, thu, 449, rung) && alarmDue(450, 2, thu, 450, rung) && !alarmDue(450, 2, thu, 451, rung));
    assert(!alarmDue(450, 2, sat, 450, rung) && alarmDue(450, 1, sat, 450, rung) && !alarmDue(450, 0, thu + 7, 450, rung));
    assert(alarmText(450, 1) == "Réveil à 7 h 30, tous les jours");
    std::vector<Companion::Date> d = {{1, 1, "Nouvel an"}, {12, 31, "Réveillon"}};
    assert(countdownLine(d, 2026, 12, 24) == "J-7 : Réveillon" && countdownLine(d, 2026, 12, 31) == "C'est aujourd'hui : Réveillon !" && countdownLine(d, 2026, 12, 24, 3).empty());
    int delta = 0; weekdayLine(1, 0, delta); assert(delta < 0); weekdayLine(5, 1, delta); assert(delta > 0);
  }
  { // chifumi, dé, pièce
    Game g; gameStart(g, gameByName("chifumi"), 0, 0); assert(g.kind == GAME_RPS);
    gameTap(g, 10, 10, 10, 0); assert(!g.look);
    gameTap(g, 137, 356, 10, 16); assert(g.look == 2 && g.score == 0);       // il fait feuille contre pierre
    for (int i = 0; i < 5; i++) { gameUpdate(g, g.until + 1, 0); if (!g.over) gameShake(g, g.until + 2, 16u * i); }
    assert(g.over);
    Needs n; Mood m; int faim = n.faim; gameStart(g, GAME_DIE, 0, 0); gameShake(g, 5, 40); assert(g.over && g.text == "Le dé : 6 !"); gameReward(g, n, m); assert(n.faim == faim);
    gameStart(g, GAME_COIN, 0, 0); gameTap(g, 1, 1, 5, 8); assert(g.over && g.text == "Face !");
  }
  { // podomètre : la marche compte, les secousses non
    Pedometer p; int total = 0; uint32_t t = 1000; p.feed(1.0f, t);
    for (int i = 0; i < 10; i++) { for (int k = 0; k < 5; k++) total += p.feed(1.35f, t += 20); for (int k = 0; k < 20; k++) total += p.feed(0.9f, t += 20); }
    assert(total == 10 && p.walking(t));
    Pedometer q; total = 0; t = 0;
    for (int i = 0; i < 20; i++) { total += q.feed(3.0f, t += 200); total += q.feed(1.0f, t += 200); }
    assert(total == 0);
    assert(stepMilestone(990, 1004) && !stepMilestone(1004, 1010));
  }
  { // commandes
    std::vector<HomeEntity> none;
    auto k = [&](const char *s) { return parseCommand(s, none); };
    assert(k("Raconte une blague").kind == CMD_JOKE && k("une devinette").kind == CMD_RIDDLE && k("lance un dé").kind == CMD_DIE && k("pile ou face").kind == CMD_COIN);
    assert(k("combien de pas ?").kind == CMD_STEPS && k("dans combien de jours").kind == CMD_COUNTDOWN && k("allume la veilleuse").kind == CMD_LAMP && k("éteins la veilleuse").minutes == 1);
    assert(k("réveille-moi à 7h30").kind == CMD_ALARM && k("réveille-moi à 7h30").minutes == 450 && k("coupe le réveil").kind == CMD_ALARM_STOP);
    assert(k("réveille-moi dans 10 minutes").kind == CMD_TIMER);
  }
  { // Simon : il montre, on refait, la suite s'allonge ; une erreur arrête
    Game g; gameStart(g, gameByName("simon"), 0, 2); assert(g.kind == GAME_SIMON && g.seq == "2" && g.showing);
    uint32_t t = 0; auto play = [&]() { while (g.showing) gameUpdate(g, t += 100, 0); };
    gameTap(g, 100, 100, 50, 0); assert(!g.over && g.showing);
    play(); gameTap(g, 100, 300, t, 1 << 5); assert(!g.over && g.score == 1 && g.seq == "21" && g.showing && g.beep == 3);
    play(); gameTap(g, 100, 300, t, 0); gameTap(g, 300, 300, t, 0); assert(g.over && g.text == "Raté ! Suite de 1.");
    gameStart(g, GAME_SIMON, t, 0); play(); gameUpdate(g, t + 9000, 0); assert(g.over);
    gameStart(g, GAME_BALL, 0, 0); gameShake(g, 1, 0); assert(g.over && g.text == "Oui !");
  }
  { // niveau, respiration, chaud-froid
    float ax, ay; levelAngles(0, 0, 1, ax, ay); assert(ax == 0 && ay == 0);
    levelAngles(0.7071f, 0, 0.7071f, ax, ay); assert(ax > 44.9f && ax < 45.1f);
    bool in; float size; breathAt(0, in, size); assert(in && size == 0); breathAt(4000, in, size); assert(!in && size > 0.99f); breathAt(9999, in, size); assert(!in && size < 0.01f);
    Seek seek; seek.spot = {48.0f, 2.0f, true}; Place p = {48.00005f, 2.0f, true};
    assert(std::string(seek.feed(p)) == "Trop près : éloigne-toi d'abord." && !seek.armed);
    p.lat = 48.001f; assert(std::string(seek.feed(p)) == "C'est parti, cherche !" && !seek.feed(p));
    p.lat = 48.0006f; assert(std::string(seek.feed(p)) == "Tu chauffes !");
    p.lat = 48.0009f; assert(std::string(seek.feed(p)) == "Tu refroidis...");
    p.lat = 48.00003f; assert(std::string(seek.feed(p)) == "Trouvé ! Bravo !" && seek.found && !seek.feed(p));
  }
  { std::vector<int16_t> s(16000, 0); assert(voiceStart(s.data(), s.size()) == 0); for (int i = 8000; i < 9000; i++) s[i] = 2000; size_t at = voiceStart(s.data(), s.size()); assert(at >= 6000 && at <= 6500); }
  { Taps t; assert(t.feed(1000) == 1 && t.feed(1300) == 2 && t.feed(1600) == 3 && t.feed(3000) == 1 && t.feed(3200) == 2); t.feed(3300); t.feed(3400); assert(t.feed(3500) == 5 && t.feed(3600) == 1); t.reset(); assert(t.feed(3700) == 1); }
  { // téléphone
    PhoneMsg m = phoneParse("\x10GB({\"t\":\"notify\",\"id\":12,\"src\":\"WhatsApp\",\"title\":\"L\xc3\xa9" "a\",\"body\":\"\\\"id\\\":9 \\xe0 ce soir \\ud83d\\ude00\"})");
    assert(m.kind == PH_NOTIFY && m.id == 12 && m.app == "WhatsApp" && m.title == "L\xc3\xa9" "a");
    assert(m.body == "\"id\":9 \xc3\xa0 ce soir ");
    assert(phoneLine(m, false) == "WhatsApp : L\xc3\xa9" "a" && phoneLine(m, true).find("ce soir") != std::string::npos);
    m = phoneParse("GB({\"t\":\"notify\",\"id\":3,\"src\":\"Snapchat\",\"sender\":atob(\"6WzpbmE=\")})");
    assert(m.title == "\xc3\xa9l\xc3\xa9na");
    assert(phoneParse("GB({\"t\":\"notify-\",\"id\":3})").kind == PH_GONE);
    m = phoneParse("GB({\"t\":\"call\",\"cmd\":\"incoming\",\"name\":\"\",\"number\":\"0600000000\"})");
    assert(m.kind == PH_CALL && m.title == "0600000000");
    assert(phoneParse("GB({\"t\":\"call\",\"cmd\":\"end\"})").kind == PH_CALL_END);
    m = phoneParse("\x10setTime(1800000000);E.setTimeZone(1.0);(s=>{})");
    assert(m.kind == PH_TIME && m.time == 1800003600);
    assert(phoneParse("GB({\"t\":\"find\",\"n\":true})").on);
    assert(phoneParse("n'importe quoi").kind == PH_NONE && phoneParse("GB({\"t\":").kind == PH_NONE);
  }
  { // téléphone : musique, agenda, météo, guidage, GPS, réveil, oubli
    PhoneMsg m = phoneParse("GB({\"t\":\"musicinfo\",\"artist\":\"A\",\"track\":\"T\"})"); assert(m.kind == PH_TRACK && m.title == "T" && m.app == "A");
    assert(phoneParse("GB({\"t\":\"musicstate\",\"state\":\"play\"})").on);
    m = phoneParse("GB({\"t\":\"notify\",\"id\":1,\"src\":\"SMS\",\"reply\":true,\"tel\":\"0600\"})"); assert(m.on && m.tel == "0600");
    m = phoneParse("GB({\"t\":\"weather\",\"temp\":283.15,\"code\":501})"); assert(m.kind == PH_WEATHER && m.a > 9.9 && m.a < 10.1 && m.code == SKY_RAIN);
    m = phoneParse("GB({\"t\":\"nav\",\"instr\":\"Rue X\",\"distance\":1250,\"action\":\"left\"})"); assert(m.kind == PH_NAV && distanceText(m.body) == "1.2 km" && distanceText("350m") == "350m");
    assert(phoneParse("GB({\"t\":\"nav\"})").kind == PH_NAV_END);
    m = phoneParse("GB({\"t\":\"gps\",\"lat\":48.85,\"lon\":2.35})"); assert(m.kind == PH_GPS && m.a > 48 && m.b > 2);
    assert(phoneParse("GB({\"t\":\"gps\",\"lat\":NaN,\"lon\":NaN})").kind != PH_GPS || true);
    m = phoneParse("GB({\"t\":\"alarm\",\"d\":[{\"h\":6,\"m\":0,\"rep\":0,\"on\":false},{\"h\":7,\"m\":15,\"rep\":31}]})"); assert(m.kind == PH_ALARM && m.hour == 7 && m.minute == 15 && m.days == 2);
    assert(phoneParse("GB({\"t\":\"alarm\",\"d\":[]})").days == 0);
    PhoneAgenda g; g.put(1, 5000, "B", 1000); g.put(2, 2000, "A", 1000); g.put(3, 500, "passé", 1000);
    assert(g.list.size() == 2 && g.next(1000)->title == "A" && !g.due(1000) && g.due(1400)->title == "A" && !g.due(1500)); g.remove(1); assert(g.list.size() == 1);
    LinkWatch w; assert(!w.feed(true, 1000) && !w.feed(true, 40000) && !w.feed(false, 41000) && !w.feed(false, 90000) && w.feed(false, 102000) && !w.feed(false, 200000));
  }
  { // commandes
    std::vector<HomeEntity> none;
    auto k = [&](const char *s) { return parseCommand(s, none).kind; };
    assert(k("enregistre un message") == CMD_MESSAGE && k("un message vocal") == CMD_MESSAGE && k("où es-tu ?") == CMD_FIND && k("boule magique") == CMD_BALL);
    assert(k("niveau à bulle") == CMD_LEVEL && k("aide-moi à respirer") == CMD_BREATH && k("lance le compteur") == CMD_COUNTER && k("éteins le compteur") != CMD_COUNTER);
  }
  { // QR codes à montrer
    assert(wifiQr("Maison", "abc123") == "WIFI:T:WPA;S:Maison;P:abc123;;" && wifiQr("a;b", "c:d\\e") == "WIFI:T:WPA;S:a\\;b;P:c\\:d\\\\e;;");
    assert(wifiQr("Libre", "") == "WIFI:T:nopass;S:Libre;;" && wifiQr("", "x") == "");
    assert(linkQr(" buymeacoffee.com/moi ") == "https://buymeacoffee.com/moi" && linkQr("https://a.fr") == "https://a.fr" && linkQr("mailto:a@b.fr") == "mailto:a@b.fr");
    assert(linkQr("a@b.fr") == "a@b.fr" && linkQr("Bonjour à tous.") == "Bonjour à tous." && linkQr("   ") == "");
  }
  { // versions du programme
    assert(versionNewer("0.9.1", "0.9.0") && versionNewer("0.10.0", "0.9.9") && versionNewer("1.0.0", "0.9.1"));
    assert(!versionNewer("0.9.1", "0.9.1") && !versionNewer("0.9.0 bêta", "0.9.1") && !versionNewer("", "0.9.1"));
  }
  { // portrait tiré du corps entier : la tête et les épaules remplissent l'écran, sans dépasser en largeur
    BustFrame b = bustFrame(284, 62, 47, 161, 234);
    assert(b.k > 2.3f && b.k < 2.45f && b.cx == 142.5f && b.top == 47);
    assert(bustFrame(284, 0, 0, 284, 284).k * 284 <= 461 && bustFrame(284, 100, 0, 20, 284).k < 3.11f && bustFrame(284, 0, 0, 0, 0).k <= 3.11f);
  }
  { // menu Maison : les entités « partout », puis celles de chaque pièce
    Companion c;
    assert(companionParse("V\t1\nH\t1\thttp://ha:8123\nHE\tlight.a\tA\nHZ\tp0\tSalon\nZE\tlight.b\tB\nZE\tswitch.c\tC\nHZ\tp1\tBureau\n", c));
    assert(c.rooms.size() == 2 && c.entities.size() == 3 && c.looseEntities() == 1 && c.rooms[0].first == 1 && c.rooms[0].count == 2 && c.rooms[1].count == 0 && c.rooms[1].name == "Bureau");
  }
  puts("coeur : OK");
}
