#include "sim.h"
#include <cstdio>
#include <map>
static int bad = 0;
#define CHECK(c, ...) do { bool ok_ = (c); printf("%s ", ok_ ? "ok  " : "FEIL"); printf(__VA_ARGS__); puts(""); if (!ok_) bad++; } while (0)
World base() { World w; w.mons = {{{0,0,1920,1080},{0,0,1920,1032}}}; w.wins = {{1,{300,500,1000,900}},{2,{900,300,1600,700}}}; return w; }
Sim on(World& w, intptr_t id, double x) { Sim s; s.rng.seed(7); s.x = x; auto k = Sim::find(w, id); s.y = k->r.t; s.attach(w, TOP, id); s.go(SIT, 1e9); return s; }
const double D = 1/60.;
int main() {
    { World w = base(); Sim s; s.rng.seed(1); s.x = 500; s.y = 100; for (int i = 0; i < 120 && s.gr != TOP; i++) s.step(D, w, -999, -999, 0); CHECK(s.gr == TOP && s.win == 1 && s.y == 500, "faller og lander paa vindu"); }
    { World w = base(); Sim s = on(w, 1, 500); for (int i = 0; i < 90; i++) { w.wins[0].r.l += 5; w.wins[0].r.r += 5; s.step(D, w, -999, -999, 0); } CHECK(s.gr == TOP && std::fabs(s.x - 950) < 1, "rolig flytting (300 px/s): blir med, x=%.0f", s.x); }
    { World w = base(); Sim s = on(w, 1, 500); int n = 0; for (; n < 30 && s.gr == TOP; n++) { w.wins[0].r.l += 40; w.wins[0].r.r += 40; s.step(D, w, -999, -999, 0); } CHECK(s.reason == "fast-move", "rask flytting (2400 px/s): faller etter %d bilder", n); for (int i = 0; i < 200; i++) s.step(D, w, -999, -999, 0); CHECK(s.gr != AIR, "lander etterpaa (%s)", s.gr == FLOOR ? "gulv" : "vindu"); }
    { World w = base(); Sim s = on(w, 1, 500); w.wins.erase(w.wins.begin()); s.step(D, w, -999, -999, 0); CHECK(s.reason == "window-gone" && s.st == FALL, "vindu lukkes: faller"); }
    { World w = base(); Sim s = on(w, 1, 350); int n = 0; for (; n < 600 && s.gr == TOP; n++) { w.wins[0].r.l -= 5; w.wins[0].r.r -= 5; s.step(D, w, -999, -999, 0); } CHECK(s.reason == "no-room", "vindu dras ut til venstre: faller"); for (int i = 0; i < 200; i++) s.step(D, w, -999, -999, 0); CHECK(s.x > 0 && s.gr != AIR, "og lander inne paa skjermen, x=%.0f", s.x); }
    { World w = base(); Sim s = on(w, 1, 500); for (int i = 0; i < 300 && s.gr == TOP; i++) { w.wins[0].r.t -= 4; w.wins[0].r.b -= 4; s.step(D, w, -999, -999, 0); } CHECK(s.reason == "no-room", "vindu dras opp over kanten: faller"); }
    { World w = base(); Sim s = on(w, 1, 500); for (int i = 0; i < 40 && s.gr == TOP; i++) s.step(D, w, 300 + i * 20, 470, 0); CHECK(s.reason == "pushed" && s.vx > 0, "dyttes av musa"); }
    { World w = base(); Sim s = on(w, 1, 500); for (int i = 0; i < 40; i++) s.step(D, w, 480 + i, 470, 0); CHECK(s.gr == TOP, "rolig mus dytter ikke"); }
    { World w = base(); w.wins.insert(w.wins.begin(), {3,{400,400,700,800}}); Sim s; auto sg = s.segs(w); bool ok = true; for (auto& k : sg) if (k.id == 1 && k.l < 690 && k.r > 410) ok = false; CHECK(ok, "skjult kant brukes ikke"); }
    { int got = 0; for (int r = 0; r < 40; r++) { World w = base(); Sim s = on(w, 1, 500); s.rng.seed(r); s.coolMouse = 0; for (int i = 0; i < 300; i++) { s.step(D, w, 640, 330, 0); if (s.st == HANG) { got++; break; } } } CHECK(got > 10 && got < 38, "fanger musa i %d av 40 forsoek (resten vinker)", got); }
    { World w = base(); Sim s = on(w, 1, 500); s.dur = 1; for (int i = 0; i < 60*60; i++) s.step(D, w, -999, -999, 400); CHECK(s.st == SLEEP, "sovner naar PC-en er stille"); for (int i = 0; i < 20; i++) s.step(D, w, -999, -999, 0); CHECK(s.st != SLEEP, "vaakner igjen"); }
    // long random run, two screens of different height, windows moving about
    std::map<std::string,int> seen; std::map<std::string,int> why; bool sane = true;
    for (int seed = 0; seed < 20; seed++) {
        World w = base(); w.mons.push_back({{1920,-200,4480,1240},{1920,-200,4480,1192}}); w.wins.push_back({4,{2100,300,3000,1000}});
        Sim s; s.rng.seed(seed); std::mt19937 g(seed); double air = 0;
        for (int i = 0; i < 60 * 1200; i++) {
            if (g() % 3000 == 0) { int k = g() % 3; double dx = (int)(g() % 600) - 300, dy = (int)(g() % 400) - 200; Rc& r = w.wins[k].r; r.l += dx; r.r += dx; r.t += dy; r.b += dy; }
            int m = i / 60 % 400; double idle = m < 100 ? 0 : m - 100;
            double a = i * .004; s.step(D, w, 960 + 900 * sin(a), 540 + 480 * sin(a * 1.7), idle);
            seen[stName[s.st]]++; why[s.reason]++;
            air = s.gr == AIR ? air + D : 0;
            if (!(s.x > -100 && s.x < 4600 && s.y < 1400 && s.y > -1500) || air > 5) { if (sane) printf("  seed %d i %d x %.0f y %.0f air %.1f %s\n", seed, i, s.x, s.y, air, stName[s.st]); sane = false; }
        }
    }
    CHECK(sane, "6,7 timer simulert uten at han forsvinner eller henger fast i lufta");
    CHECK(seen.size() == 13, "alle %zu tilstander er brukt", seen.size());
    for (auto& k : seen) printf("  %s %.1f%%", k.first.c_str(), k.second / (60. * 1200 * 20) * 100); puts("");
    for (auto& k : why) printf("  %s", k.first.c_str()); puts("");
    return bad;
}
