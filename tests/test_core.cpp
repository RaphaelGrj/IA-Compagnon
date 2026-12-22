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
  for (int i = 1; i < argc; i++) {                      // fichiers générés par le Studio
    std::ifstream f(argv[i], std::ios::binary); std::stringstream ss; ss << f.rdbuf();
    assert(companionParse(ss.str(), c) && c.exprs.size() >= 10);
    for (int e = 0; e < EV_COUNT; e++) assert(pickLine(c, e, 0, 1) && c.expr(c.react[e].expression));
    printf("  %s : %zu expressions, lecture OK\n", c.name.c_str(), c.exprs.size());
  }
  puts("coeur : OK");
}
