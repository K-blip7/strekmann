#include <set>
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
    { int got = 0; for (int r = 0; r < 40; r++) { World w = base(); Sim s = on(w, 1, 500); s.rng.seed(r); s.coolMouse = 0; for (int i = 0; i < 300; i++) { s.step(D, w, 640, 330, 0); if (s.st == HANG) { got++; break; } } } CHECK(got > 35, "fanger musa i %d av 40 forsoek", got); }
    { bool all = true, past = false; for (int a = SIT; a <= STATES; a++) { St q = a == STATES ? SLEEP : (St)a; if (a != SIT && a != STATES && !Sim::playing(q)) continue;
        for (double v : {1000., 3000., 8000., 20000.}) for (double dt : {.015, .03, .06}) for (int low = 0; low < 2; low++) { World w = base(); w.wins[0].r = {100,500,1800,900}; w.wins.resize(1); Sim s = on(w, 1, 900); s.catchMouse = false; if (a == SIT) s.go(SIT, 99); else if (a == STATES) s.go(SLEEP, 99); else s.play(q);
          for (int i = 0; i < 180; i++) s.step(D, w, 200, 900, 5); double mx = s.x - 500, my = s.y - s.lift * s.H - (low ? -40 : (q == SLEEP ? .2 : .5) * s.H), end = s.x + 500; bool hit = false; for (int i = 0; i < 3; i++) s.step(dt, w, mx, my, 0);
          while (mx < end && !hit) { mx += v * dt; if (!low) my = s.y - (s.lift + (q == SLEEP ? .2 : .5)) * s.H; s.step(dt, w, mx, my, 0); hit = s.st == FALL; } if (low) past |= hit; else all &= hit; } }
      CHECK(all && !past, "musa dytter ham uansett fart og hva han gjoer, men ikke naar den gaar under ham"); }
    { int far = 0, off = 0, waves = 0; for (int r = 0; r < 40; r++) { World w = base(); w.wins[0].r = {100,500,1800,900}; w.wins.resize(1);
        for (int k = 0; k < 2; k++) { Sim s = on(w, 1, 500); s.rng.seed(r); s.setCatch(k == 0); s.coolMouse = 0; bool c = false, v = false; for (int i = 0; i < 400; i++) { s.step(D, w, k ? 640 : 1200, 330, 0); c |= s.st == CHASE || s.st == HANG; v |= s.st == WAVE; } if (k) off += c, waves += v; else far += c; } }
      CHECK(far > 35 && off == 0 && waves > 30, "jakt paa: loeper langt etter musa (%d av 40). Av: jakter aldri (%d), vinker (%d)", far, off, waves); }
    { World w = base(); Sim s = on(w, 1, 500); s.dur = 1; for (int i = 0; i < 60*60; i++) s.step(D, w, -999, -999, 400); CHECK(s.st == SLEEP, "sovner naar PC-en er stille"); for (int i = 0; i < 20; i++) s.step(D, w, -999, -999, 0); CHECK(s.st != SLEEP, "vaakner igjen"); }
    // boredom
    { World w = base(); std::map<int,int> n; for (int r = 0; r < 20; r++) { Sim s; s.rng.seed(r); s.x = 200; s.y = 1032; s.attach(w, FLOOR, 0); s.go(STAND, 1); St o = STAND; for (int i = 0; i < 60*600; i++) { s.step(D, w, -999, -999, 0); if (s.st != o && (Sim::playing(s.st) || s.st == SLEEP)) n[s.st]++; o = s.st; } }
      bool all = n.size() == 19; int sum = 0; for (auto& k : n) sum += k.second; CHECK(all, "gjoer alle 19 ting naar han kjeder seg, %.1f ganger i kvarteret mens PC-en er i bruk", sum / 20. * 1.5); }
    { World w = base(); w.wins[0].r = {300,500,345,900}; Sim s = on(w, 1, 322); s.catchMouse = false; bool ok = s.planPlay(300, 345) && s.plan != 3; while (s.things == 0 && s.clock < 30) s.step(D, w, -999, -999, 0); double a, b; ok = ok && s.things == 1 && s.win != 1 && s.span(w, a, b) && b - a > 2 * s.room(s.st) * s.H; CHECK(ok, "for smal kant: finner et sted med plass"); }
    { bool ok = true, in = true, up = true; for (int a = BALL; a < STATES; a++) for (int v = 0; v < (a == DANCE ? DANCES : a == DRAW ? 6 * BEASTS : 1); v++) {
        World w = base(); Sim s = on(w, 1, 650); if (a == DRAW) s.wishVar = v / 6; s.play((St)a); if (a == DANCE) s.var = v; if (a == DRAW) s.fin = v % 6; s.faceS = s.face;
        while (s.st == a) { s.step(D, w, -999, -999, 0); double X = s.canvasHalf() * s.H - 4, U = s.canvasUp() - 4, B = DOWN * s.H - 4; Figure f = s.figure();
            auto P = [&](double x, double y, double r) { if (std::fabs(x) + r > X || -y + r > U || y + r > B) { if (in) printf("  utenfor: %s %d t=%.2f %.0f,%.0f\n", stName[a], v, s.t, x, y); in = false; } };
            for (auto& l : f.lines) { P(l.x0, l.y0, 0); P(l.x1, l.y1, 0); } P(f.hx, f.hy, f.hr); for (auto& q : f.props) if (q.kind == Prop::OVAL) P(q.p[0].x, q.p[0].y, q.p[1].x); else for (auto& k : q.p) P(k.x, k.y, 0); }
        if (s.st != STAND || s.gr != TOP) ok = false;
        for (int i = 0; i < 40; i++) s.step(D, w, -999, -999, 0);
        if (std::fabs(s.p.v[0]) > .1 || s.lift > .01) up = false;
        s = on(w, 1, 650); s.play((St)a); for (int i = 0; i < 100; i++) s.step(D, w, -999, -999, 0); w.wins.clear(); s.step(D, w, -999, -999, 0); if (s.st != FALL) ok = false; }
      CHECK(ok, "alle aktiviteter tar slutt, og avbrytes naar vinduet lukkes"); CHECK(in, "alt han leker med holder seg inne i bildet"); CHECK(up, "staar rett opp og ned etterpaa"); }
    { double worst = 0; int n = 0; for (int r = 0; r < 20; r++) {   // working with the mouse near the bottom of a maximised window
        World w = base(); w.wins = {{1,{0,0,1920,1032}}}; Sim s; s.rng.seed(r); s.x = 600; s.y = 50; std::mt19937 g(r); double mx = 900, my = 900, tx = mx, ty = my, wait = 0; St o = FALL;
        for (int i = 0; i < 60 * 900; i++) { if (i % 240 == 0) { tx = g() % 1900; ty = 800 + g() % 275; } double d = std::hypot(tx - mx, ty - my), q = d > 12 ? 12 / d : 1; mx += (tx - mx) * q; my += (ty - my) * q;
            s.step(D, w, mx, my, 0); bool p = Sim::playing(s.st) || s.st == SLEEP; if (p && s.st != o) n++; wait = p ? 0 : wait + D; worst = std::max(worst, wait); o = s.st; } }
      CHECK(worst < 240 && n > 20 * 12, "finner paa ting selv om musa stadig er i naerheten: %.1f i kvarteret, lengste pause %.0f s", n / 20., worst); }
    { bool ok = true; for (int a = BALL; a <= STATES; a++) { World w = base(); Sim s = on(w, 1, 310); St want = a == STATES ? SLEEP : (St)a; s.ask(want, want == DANCE ? 5 : -1); bool got = false; for (int i = 0; i < 240 && !got; i++) { s.step(D, w, -999, -999, 0); got = s.st == want; } if (!got || (want == DANCE && s.var != 5)) ok = false; }
      CHECK(ok, "gjoer det han blir bedt om fra menyen");
      std::map<int,int> n; for (int r = 0; r < 150; r++) { World w = base(); Sim s = on(w, 1, 650); s.rng.seed(r); s.askAny(); for (int i = 0; i < 240 && !Sim::playing(s.st); i++) s.step(D, w, -999, -999, 0); n[s.st]++; }
      bool all = n.size() == 18; for (auto& k : n) if (!Sim::playing((St)k.first)) all = false; CHECK(all, "hurtigtasten gir alltid en aktivitet, og alle 18 kommer med"); }
    { double n[5]; for (int l = 0; l < 5; l++) { int c = 0, runs = l < 3 ? 5 : 3, len = l < 3 ? 14400 : 3600; for (int r = 0; r < runs; r++) { World w = base(); Sim s; s.rng.seed(r); s.setLevel(l); s.x = 600; s.y = 50; for (int i = 0; i < 60 * len; i++) s.step(D, w, -999, -999, 0); c += s.things; } n[l] = c * 3600. / (runs * len); }
      CHECK(n[0] == 0 && n[1] > 5 && n[1] < 7 && n[2] > 10.5 && n[2] < 13.5 && n[3] > 35 && n[3] < 45 && n[4] > 110 && n[4] < 150, "aktivitetsnivaa, paafunn i timen: stille %.0f, rolig %.1f, middels %.1f, aktiv %.0f, svaert aktiv %.0f", n[0], n[1], n[2], n[3], n[4]); }
    { bool quiet = true, back = true; double up = 0, tot = 0, T[STATES] = {}; int climbs = 0; for (int r = 0; r < 6; r++) for (double id : {0., 90.}) { World w = base(); Sim s; s.rng.seed(r); s.setLevel(0); s.x = 600; s.y = 50; St o = FALL; for (int i = 0; i < 60 * 1800; i++) { double a = i * D; s.step(D, w, s.x + 60 + 40 * std::sin(a * .7), s.y - 150 - 30 * std::sin(a), id);
          if (s.st != SIT && s.st != STAND && s.st != SLEEP && s.st != READ && s.st != CLIMB && s.st != LADDER && s.st != WALK && s.st != FALL && s.st != CROUCH && s.st != SPLAT && s.st != STUMBLE && s.st != HANG) quiet = false; if ((s.st == CLIMB || s.st == LADDER) && o != s.st) climbs++; o = s.st; T[s.st]++; tot++; if (s.gr == TOP) up++; }
        s.ask(BALL); bool did = false; for (int i = 0; i < 60 * 30; i++) { s.step(D, w, -999, -999, 0); if (s.st == BALL) did = true; } if (!did) back = false; }
      CHECK(quiet && T[SIT] > 0 && T[READ] > 0 && T[SLEEP] > 0, "stille: ingen paafunn, lar musa vaere (sitter %.0f%%, leser %.0f%%, sover %.0f%%, staar %.0f%%, paa vindu %.0f%%, %d klatreturer paa 6 timer)", 100 * T[SIT] / tot, 100 * T[READ] / tot, 100 * T[SLEEP] / tot, 100 * T[STAND] / tot, 100 * up / tot, climbs); CHECK(back, "gjoer det han blir bedt om ogsaa paa stille"); }
    { double g[5]; for (int l = 0; l < 5; l++) { int c = 0; for (int r = 0; r < 4; r++) { World w = base(); Sim s; s.rng.seed(r); s.setLevel(l); s.x = 600; s.y = 50; St o = FALL; for (int i = 0; i < 60 * 3600; i++) { s.step(D, w, 900, 300, 0); if (s.st == CHASE && o != CHASE) c++; o = s.st; } } g[l] = c / 4.; }
      CHECK(g[0] == 0 && g[1] > 2 && g[1] <= 7 && g[2] > g[1] && g[2] <= 13 && g[3] > g[2], "musejakt i timen med musa innen rekkevidde: stille %.0f, rolig %.1f, middels %.1f, aktiv %.0f, svaert aktiv %.0f", g[0], g[1], g[2], g[3], g[4]); }
    // ladder
    { bool up = true, in = true, slip = true; for (int sd : {-1, 1}) for (double b : {940., 700., 300.}) for (int move = 0; move < 2; move++) {
        World w = base(); w.wins = {{1,{600,b-200,1200,b}}}; Sim s; s.rng.seed(3); s.x = sd < 0 ? 400 : 1400; s.y = 1032; s.attach(w, FLOOR, 0);
        auto sg = s.segs(w); bool ok = false; for (int k = 0; k < 200 && !(ok && s.planSide == sd); k++) ok = s.planClimb(w, sg, 0, 1920); if (!ok || s.planSide != sd || s.plan != 4) up = false;
        bool used = false; double py = s.y, px = s.x; for (int i = 0; i < 60 * 30 && !(used && s.gr == TOP); i++) {
            if (move && s.st == LADDER && s.t > 1.8) { w.wins[0].r.l += 30; w.wins[0].r.r += 30; s.step(D, w, -999, -999, 0); if (s.st != FALL || s.reason != "ladder") slip = false; break; }
            s.coolMouse = 9; s.step(D, w, -999, -999, 0); used |= s.st == LADDER; if (used && std::hypot(s.x - px, s.y - py) > 8) { printf("  hopp i %s: %.0f,%.0f\n", stName[s.st], s.x - px, s.y - py); up = false; } py = s.y; px = s.x;
            Figure f = s.figure(); double U = s.canvasUp(), B = s.canvasHeight() - U, X = s.canvasHalf() * s.H; for (auto& q : f.props) for (auto& k : q.p) if (-k.y > U - 3 || k.y > B - 3 || std::fabs(k.x) > X - 3) in = false; if (-f.hy + f.hr > U - 3) in = false; }
        if (!move && (!used || s.gr != TOP || s.win != 1)) up = false; }
      CHECK(up, "stige: kommer opp paa hoeye vinduer fra begge sider, uten rykk"); CHECK(in, "hele stigen er med i bildet"); CHECK(slip, "stigen sklir naar vinduet flyttes"); }
    // from window to window: near enough, just short, too far
    { const char* want[] = {"lander", "tar kanten", "faller"}; for (int k = 0; k < 3; k++) for (int dir : {1, -1}) { double gap = (k == 0 ? 3.5 : k == 1 ? 5.2 : 7.5) * 72; int good = 0;
        for (int r = 0; r < 20; r++) { World w = base(); Rc a{700,500,1000,900}, b = dir > 0 ? Rc{1000 + gap,500,1300 + gap,900} : Rc{400 - gap,500,700 - gap,900}; w.wins = {{1,a},{2,b}}; if (b.l < 0) { w.mons.push_back({{-1920,0,0,1080},{-1920,0,0,1032}}); }
            Sim s = on(w, 1, 850); s.rng.seed(r); auto sg = s.segs(w); bool ok = false; for (int i = 0; i < 300 && !ok; i++) ok = s.planHop(w, sg, 700, 1000) && s.planId == 2;
            bool fell = false, caught = false; for (int i = 0; i < 60 * 12 && !(s.gr == TOP && s.win == 2) && !(fell && s.gr == FLOOR); i++) { s.coolMouse = 9; s.step(D, w, -9999, -9999, 0); fell |= s.reason == "too-far"; caught |= s.reason == "caught-edge"; }
            if (ok && (k == 0 ? s.win == 2 && !caught && !fell : k == 1 ? s.win == 2 && caught : fell && s.gr == FLOOR)) good++; }
        CHECK(good == 20, "hopper til nabovindu mot %s, avstand %.1f kroppslengder: %s (%d/20)", dir > 0 ? "hoeyre" : "venstre", gap / 72, want[k], good); } }
    // speech bubbles
    { bool shown = true, varied = true, kept = true; for (int k = 0; k < DRAW - BALLOONS; k++) { World w = base(); w.wins[0].r = {100,500,1800,900}; w.wins.resize(1); std::wstring last; std::map<std::wstring,int> seen;
        Sim s = on(w, 1, 900); for (int r = 0; r < 30; r++) { s.play((St)(BALLOONS + k)); std::wstring now; while (s.st == BALLOONS + k) { s.step(D, w, -999, -999, 0); if (s.bubble != now) { now = s.bubble; if (!now.empty()) { if (now == last) varied = false; last = now; seen[now]++; } } } if (s.gr != TOP) { s = on(w, 1, 900); } for (int i = 0; i < 30; i++) s.step(D, w, -999, -999, 0); if (!s.bubble.empty()) shown = false; s.y = 500; s.x = 900; s.attach(w, TOP, 1); }
        if (seen.size() != standardTexts(k).size()) shown = false;
        s.texts[k] = {L"bare denne"}; s.play((St)(BALLOONS + k)); for (int i = 0; i < 400 && s.bubble.empty(); i++) s.step(D, w, -999, -999, 0); if (s.bubble != L"bare denne") kept = false;
        s.texts[k].clear(); s.speak(k); if (s.bubble.empty()) kept = false; }
      CHECK(shown, "alle standardtekstene kommer, og boblen forsvinner etterpaa"); CHECK(varied, "aldri samme tekst to ganger paa rad"); CHECK(kept, "egne tekster brukes, tom liste gir standard"); }
    { World w = base(); Sim s = on(w, 1, 650); s.play(BALLOONS); while (s.t < 6) s.step(D, w, -999, -999, 0); double up = s.y - s.lift * s.H; w.wins.clear(); s.step(D, w, -999, -999, 0); CHECK(s.st == FALL && std::fabs(s.y - up) < 20 && up < 400, "slipper ballongene der han henger naar vinduet lukkes"); }
    { World w = base(); Sim s = on(w, 1, 650); s.play(CAR); while (s.bubble.empty() && s.t < 7) s.step(D, w, -999, -999, 0); bool had = !s.bubble.empty(); s.play(SKI); s.step(D, w, -999, -999, 0); CHECK(had && s.bubble.empty(), "gammel boble forsvinner naar han begynner paa noe nytt"); }
    { World w = base(); w.wins[0].r = {100,500,1800,900}; w.wins.resize(1); bool good = true; for (St a : {CAR, SKI, BOARD}) { Sim s = on(w, 1, 900); s.texts[a - BALLOONS] = {std::wstring(90, L'a'), std::wstring(90, L'b')}; s.play(a); double still = 0, far = 0; int lines = 0; bool was = false;
      while (s.st == a) { double x = s.x; s.step(D, w, -999, -999, 0); double m = std::fabs(s.x - x); bool b = !s.bubble.empty(); if (b && !was) lines++; was = b; if (b) still = std::max({still, m, s.lift * 9}); else far += m; }
        if (lines != 2 || still > .1 || far < 5 * s.H) good = false; }
      CHECK(good, "bil, ski og snowboard staar stille mens han snakker, ogsaa med lange tekster, og er i fart ellers"); }
    { int in = 0, high = 0, floor = 0, now = 0, tot = 0, asked = 0; for (int r = 0; r < 20; r++) { auto got = [&](Sim& s, World& w, double mx, double my, double sec) { for (int i = 0; i < sec * 60; i++) { s.step(D, w, mx, my, 30); if (s.st == HANG) return 1; } return 0; };
        World w = base(); w.wins[0].r = {100,500,1800,900}; w.wins.resize(1);
        { Sim s = on(w, 1, 500); s.rng.seed(r); s.coolMouse = 0; s.go(SIT, 1); in += got(s, w, 1100, 760, 8); }              // resting inside the window he sits on
        { Sim s = on(w, 1, 500); s.rng.seed(r); s.coolMouse = 0; s.go(SIT, 1); high += got(s, w, 700, 60, 8); }
        { Sim s; s.rng.seed(r); s.x = 300; s.y = 1040; s.attach(w, FLOOR, 0); s.go(SIT, 1); s.coolMouse = 0; floor += got(s, w, 900, 600, 8); }
        for (int a = BALL; a < STATES; a++) { Sim s = on(w, 1, 900); s.rng.seed(r); s.catchMouse = false; s.play((St)a); for (int i = 0; i < 200; i++) s.step(D, w, 600, 700, 30); s.setCatch(true); tot++; now += got(s, w, 600, 700, 12); }
        { Sim s = on(w, 1, 500); s.rng.seed(r); s.catchMouse = false; s.ask(CHASE); asked += got(s, w, 1100, 760, 8); if (got(s, w, 1100, 760, 60)) { for (int i = 0; i < 600; i++) s.step(D, w, 1100, 760, 30); if (got(s, w, 1100, 760, 60)) asked = -99; } } }
      CHECK(in == 20 && high == 20 && floor == 20, "naar musa som ligger stille: inne i vinduet %d, hoeyt oppe %d, fra gulvet %d av 20", in, high, floor);
      CHECK(now == tot, "slippes alt for musa naar jakten slaas paa: %d av %d", now, tot); CHECK(asked == 20, "\"Jag musa\" virker ogsaa naar jakten er av, og bare den ene gangen (%d)", asked); }
    { int hid = 0, climbs = 0; for (int r = 0; r < 60; r++) { World w; w.mons = {{{0,0,1920,1080},{0,0,1920,1040}}}; std::mt19937 q(r); auto u = [&](int a, int b) { return double(a + q() % (b - a)); };       // three windows, partly on top of each other
        for (int i = 1; i <= 3; i++) { double l = u(20, 1100), t = u(100, 600); w.wins.push_back({i, {l, t, l + u(400, 800), t + u(250, 700)}}); }
        Sim s; s.rng.seed(r); s.H = 72; s.catchMouse = false; s.x = u(100, 1800); s.y = 1040; s.attach(w, FLOOR, 0); s.go(STAND, 1); St o = STAND;
        for (int i = 0; i < 60 * 300; i++) { if (i % 2400 == 2399) std::rotate(w.wins.begin(), w.wins.begin() + 1 + q() % 2, w.wins.end()); s.step(D, w, -999, -999, 0); if (s.st == CLIMB) { if (o != CLIMB) climbs++;
          size_t k = 0; while (w.wins[k].id != s.win) k++; double e = s.side < 0 ? w.wins[k].r.l + 4 : w.wins[k].r.r - 4; for (size_t j = 0; j < k; j++) { auto& c = w.wins[j].r; for (double h = w.wins[k].r.t + 5; h < std::min(s.y, w.wins[k].r.b) - 5; h += 10) if (c.l < e && c.r > e && c.t < h && c.b > h) hid++; } } o = s.st; } }
      CHECK(climbs > 50 && !hid, "klatrer bare paa vindussider som synes (%d klatreturer, %d skjulte steder)", climbs, hid); }
    { bool order = true, calm = true, edge = true; World w = base(); w.wins[0].r = {100,500,1800,900}; w.wins.resize(1); const int SAYS[BEASTS] = {1, 1, 1, 1, 2, 2, 1, 3, 1, 2, 2, 2, 2, 3, 1};
      for (int r = 0; r < 4 * BEASTS; r++) { Sim s = on(w, 1, 300 + 22 * r); s.rng.seed(r); s.catchMouse = false; s.texts[5] = {L"foer"}; s.texts[6] = {L"etter"}; s.wishVar = r % BEASTS; s.play(DRAW); int n = 0; std::wstring o; double lo = s.x, hi = s.x;
        while (s.st == DRAW) { double x = s.x; s.step(D, w, -999, -999, 0); if (!s.moved) { lo = std::min(lo, s.x); hi = std::max(hi, s.x); } if (s.bubble == L"etter" && s.bubbleT > .3 && std::fabs(s.x - x) > .5) calm = false;
          if (s.bubble != o) { o = s.bubble; if (!o.empty()) { n++; if ((n == 1) != (o == L"foer") || (n == 2) != (o == L"etter") || (n < 3 && s.beastSays)) order = false; } } }
        if (n != 2 + SAYS[s.var] || s.gr == AIR) { order = false; printf("  tegning %d sa %d ting, gr %d\n", s.var, n, s.gr); } if (hi - lo < .6 * s.H || hi - lo > 5 * s.H) { edge = false; printf("  tegning %d gikk %.2f H\n", s.var, (hi - lo) / s.H); } }
      CHECK(order, "tavla: tekst foer og etter at tegningen vaakner, og alt som skal sies under historien"); CHECK(calm, "han staar stille mens teksten kan leses"); CHECK(edge, "alle 15 historiene holder seg innenfor plassen"); }
    { World w = base(); Sim s = on(w, 1, 900); std::set<int> k; bool twice = false; int last = -1; for (int i = 0; i < 10 * BEASTS; i++) { s.play(DRAW); if (s.var == last) twice = true; last = s.var; k.insert(s.var); if (i % BEASTS == BEASTS - 1) { if (k.size() != BEASTS) twice = true; k.clear(); } } CHECK(!twice, "alle 15 tegninger kommer foer noen gjentas"); }
    { int ok = 0, n = 40; World w = base(); for (int r = 0; r < n; r++) { Sim s = on(w, 1, 900); s.rng.seed(r); s.catchMouse = false; s.wishVar = DOOR; s.play(DRAW); double x0 = s.x, y0 = s.y; while (s.st == DRAW && !s.moved) s.step(D, w, -999, -999, 0); double x = s.x, y = s.y; bool seen = false; for (auto& q : s.segs(w)) if (std::fabs(q.y - y) < 1 && x > q.l && x < q.r) seen = true; if (s.gr == FLOOR) seen = true; while (s.st == DRAW) s.step(D, w, -999, -999, 0); if (seen && s.gr != AIR && std::hypot(x - x0, y - y0) > 3 * s.H && std::fabs(s.y - y) < 1) ok++; }
      CHECK(ok == n, "doera foerer til et annet sted som synes (%d av %d)", ok, n); }
    { World w = base(); w.wins[0].r = {100,500,1800,900}; w.wins.resize(1); bool got = true; for (int side : {-1, 1}) { Sim s = on(w, 1, 900); s.catchMouse = false; s.wishVar = CAT; s.play(DRAW); double mx = 0, top = 0; while (s.st == DRAW && s.act < 6) { mx = s.stage + side * 1.5 * s.H; s.step(D, w, mx, s.y - 1.4 * s.H, 0); if (s.act > 3) top = std::max(top, s.catY); } if (std::fabs(s.stage + s.dirS * s.catU * s.H - mx) > .3 * s.H || top < .5) got = false; } CHECK(got, "katten loeper til musepekeren og hopper etter den"); }
    { World w = base(); w.wins[0].r = {100,500,1800,900}; w.wins.resize(1); Sim s = on(w, 1, 900); s.catchMouse = false; s.play(DRAW); while (s.act < 1) s.step(D, w, -999, -999, 0); double was = s.stage; for (int i = 0; i < 40; i++) { w.wins[0].r.l += 3; w.wins[0].r.r += 3; s.step(D, w, -999, -999, 0); } CHECK(s.st == DRAW && std::fabs(s.stage - was - 120) < 1, "tavla foelger med naar vinduet flyttes"); }
    { bool all = true, fast = true; double worst = 0; int lost = 0; for (int lev : {0, 1, 4}) for (double wd : {120., 250., 350.}) for (int r = 0; r < 4; r++) { World w = base(); w.wins = {{1, {500, 500, 500 + wd, 900}}}; Sim s = on(w, 1, 500 + wd / 2); s.rng.seed(r); s.setLevel(lev); s.catchMouse = false; std::map<int, int> n;
        for (int p = 0; p < 19; p++) { s.askAny(); int had = s.things; double t0 = s.clock; while (s.things == had && s.clock - t0 < 30) s.step(D, w, -999, -999, 0); if (s.things == had) lost++; else n[s.st]++; worst = std::max(worst, s.clock - t0); for (int i = 0; i < 120; i++) s.step(D, w, -999, -999, 0); }
        if (n.size() != 18) all = false; }
      if (worst > 15) fast = false; CHECK(all && !lost, "hurtigtasten gir alle 18 ting paa 19 trykk, ogsaa fra smale vinduer og paa stille (%d uten noe)", lost); CHECK(fast, "og han er i gang innen %.1f sekunder", worst); }
    { bool ok = true; for (int a = BALL; a < STATES; a++) for (int r = 0; r < 4; r++) { World w = base(); w.wins = {{1, {500, 500, 620, 900}}, {2, {200, 800, 1700, 1000}}}; Sim s = on(w, 1, 560); s.rng.seed(r); s.catchMouse = false; s.ask((St)a); bool got = false; for (int i = 0; i < 60 * 25 && !got; i++) { s.step(D, w, -999, -999, 0); got = s.st == a; } if (!got) { ok = false; printf("  %d kom ikke\n", a); } } CHECK(ok, "valg i menyen virker ogsaa naar kanten er for smal"); }
    { Sim a; a.rng.seed(4); World w = base(); a = on(w, 1, 900); a.catchMouse = false; for (int p = 0; p < 7; p++) { a.askAny(); for (int i = 0; i < 900; i++) a.step(D, w, -999, -999, 0); } a.play(DRAW); std::string p = a.packBags(); Sim b; b.unpackBags(p); bool same = !a.bag.empty() && b.bag == a.bag && b.drawBag == a.drawBag && !a.drawBag.empty();
      for (std::string bad : {std::string(), std::string("tull"), p + ",999", std::string("9.9,1,2,-1,3"), p + "," + std::to_string(a.drawBag[0]), std::to_string((int)STATES) + "." + std::to_string((int)BEASTS) + ",0,-1"}) { Sim c; c.unpackBags(bad); if (!c.bag.empty() || !c.drawBag.empty()) same = false; } CHECK(same, "husker bunken til neste start, og taaler oedelagt innhold"); }
    { bool in = true, got = true; for (int v = -1; v < BEASTS; v++) for (int r = 0; r < 8; r++) { World w = base(); Sim s = on(w, 1, 900); s.rng.seed(r); s.catchMouse = false; s.wishVar = v; s.play(v < 0 ? BALLOONS : DRAW); for (int i = 0; i < 60 * (3 + 2 * r); i++) s.step(D, w, -999, -999, 0); s.ask(SING); bool did = false;
        for (int i = 0; i < 60 * 12; i++) { s.step(D, w, -999, -999, 0); if (s.st == SING) did = true; double up = s.canvasUp(); for (auto& l : s.figure().lines) if (l.y0 < -up || l.y1 < -up) in = false; } if (!did) got = false; }
      CHECK(in && got, "kan avbrytes hvor som helst med noe annet, uten at han blir klippet bort"); }
    { bool ok = true, calm = true, skip = true, any = true; double worst = 0, least = 9; const Texts G = {L"Hei! Jeg bor her.", L"Klikk paa ikonet mitt ved klokka hvis du vil endre noe.", L"Trykk Ctrl+Alt+S, saa finner jeg paa noe!"};
      for (int r = 0; r < 12; r++) { World w = base(); Sim s; s.rng.seed(r); s.setLevel(r % 5); s.x = 300 + 100 * r; s.y = 50; s.welcome(G); size_t said = 0; std::wstring o; double t0 = -1, shownT = 0; bool drew = false;
        for (int i = 0; i < 60 * 80 && !drew; i++) { double x = s.x; s.step(D, w, s.x + 60, s.y - 150, 0); if (s.greet && s.st == CHASE) ok = false; if (s.bubble != o) { if (std::count(G.begin(), G.end(), o)) least = std::min(least, shownT); shownT = 0; o = s.bubble; if (!o.empty() && said < 3) { if (o != G[said]) ok = false; if (++said == 3) t0 = s.clock; } } shownT += D; if (std::count(G.begin(), G.end(), o) && s.greet && std::fabs(s.x - x) > .01) calm = false; if (said == 3 && !s.greet && s.st >= BALLOONS && s.st < BALLOONS + TALKS) { drew = true; worst = std::max(worst, s.clock - t0); } }
        if (said != 3 || !drew || s.greet) ok = false;
        for (double at : {1.5, 6., 14., 25.}) { Sim q; q.rng.seed(r); q.setLevel(1); q.x = 700; q.y = 50; q.welcome(G); q.catchMouse = false; while (q.clock < at) q.step(D, w, -999, -999, 0); q.ask(SING); bool sang = false; for (int i = 0; i < 60 * 40; i++) { q.step(D, w, -999, -999, 0); if (q.st == SING) sang = true; for (auto& g : G) if (sang && q.bubble == g) skip = false; } if (!sang || q.greet) skip = false; }
        for (St from : {BALLOONS, CAR, SLEEP, DRAW}) { Sim q = on(w, 1, 900); q.rng.seed(r); q.catchMouse = false; q.play(from); for (int i = 0; i < 60 * (2 + r); i++) q.step(D, w, -999, -999, 0); q.welcome(G); std::set<std::wstring> h; for (int i = 0; i < 60 * 30; i++) { q.step(D, w, -999, -999, 0); h.insert(q.bubble); } for (auto& g : G) if (!h.count(g)) any = false; } }
      CHECK(ok, "velkomsten: tre bobler i rekkefoelge, og saa viser han noe selv etter %.0f sekunder", worst); CHECK(calm && least > 3.9, "staar stille, og hver boble staar minst %.1f sekunder", least); CHECK(skip, "velkomsten stopper naar man ber ham om noe"); CHECK(any, "kan vises fra menyen uansett hva han holder paa med"); }
    // three languages
    { bool all = true, his = true, whole = true; int bubbles = 0; for (auto& q : words) { std::wstring t[] = {q.no, q.en, q.de}; for (auto& k : t) { if (k.empty()) whole = false; for (const wchar_t* m : {L"%1", L"%2"}) if ((k.find(m) == std::wstring::npos) != (t[0].find(m) == std::wstring::npos)) whole = false; } }
      for (int l = 0; l < LANGS; l++) { lang = l; std::set<std::wstring> ok; for (auto& q : words) ok.insert(l == NO ? q.no : l == EN ? q.en : q.de); for (auto n : talkName) if (!findWord(n)) all = false;
        for (int k = 0; k < TALKS; k++) for (auto& t : standardTexts(k)) if (!ok.count(t)) all = false;
        for (int v = 0; v < BEASTS; v++) { World w = base(); Sim s = on(w, 1, 900); s.catchMouse = false; s.wishVar = v; s.play(DRAW); std::wstring o; while (s.st == DRAW) { double a = s.t; s.step(D, w, v == CAT ? 900 + 150 * std::sin(a) : -999, v == CAT ? 380 : -999, 0); if (s.bubble != o) { o = s.bubble; if (!o.empty()) { bubbles++; if (!ok.count(o)) his = false; } } } }
        Sim c; c.texts[0] = {L"min egen"}; c.speak(0); if (c.bubble != L"min egen") his = false; }
      lang = DE; if (tr(L"Trykk %1, så finner jeg på noe!", tr(L"Ctrl+Alt+S")) != L"Drück Strg+Alt+S, dann fällt mir etwas ein!" || std::wstring(tr(L"finnes ikke")) != L"finnes ikke") whole = false; lang = NO;
      CHECK(all, "standardtekstene og listene finnes paa norsk, engelsk og tysk"); CHECK(his && bubbles > 120, "alt han og dyrene sier ved tavla er paa det valgte spraaket (%d bobler)", bubbles); CHECK(whole, "alle %d tekstene er hele paa tre spraak", (int)(sizeof words / sizeof *words)); }
    // the Santa hat: red things on the head
    { auto red = [](const Sim& s) { int n = 0; for (auto& q : s.figure().props) if (q.rgb == 0xD8232F) n++; return n; }; bool same = true, in = true, near = true, other = true, off = true, ground = true, twin = false; std::set<int> seen; std::string where;
      auto look = [&](Sim& s, Sim& o) { Figure f = s.figure(); if (red(o)) off = false; if (s.st != o.st || s.x != o.x || s.y != o.y) same = false; seen.insert(s.st); int n = red(s); if (n > 1) twin = true; bool else_ = s.st == COOK || s.st == BREAD || s.st == CAKE || s.st == SKI || s.st == BOARD; if (else_ == (n > 0) && f.scale > .99 && !(s.st == DRAW && s.var == UFO)) other = false;
          if (!n || f.props.empty() || f.props[0].rgb != 0xD8232F) return; double U = s.canvasUp(), B = s.canvasHeight() - U, X = s.canvasHalf() * s.H; for (int i = 0; i < 5; i++) { auto& q = f.props[i]; double r = q.kind == Prop::OVAL ? q.p[1].x : q.w / 2; for (size_t k = 0; k < (q.kind == Prop::OVAL ? 1 : q.p.size()); k++) { Pt p = q.p[k];
              if (-p.y + r > U - 2 || p.y + r > B - 2 || std::fabs(p.x) + r > X - 2) { in = false; where = stName[s.st]; } if (std::hypot(p.x - f.hx, p.y - f.hy) > 5 * f.hr) near = false; if (q.kind == Prop::OVAL && f.hy < 0 && p.y > 0) ground = false; } } };
      for (int k = BALL; k < STATES; k++) for (int v = 0; v < (k == DRAW ? (int)BEASTS : k == DANCE ? DANCES : 1); v++) for (int fin = 0; fin < (k == DRAW ? 3 : 1); fin++) { World w = base(); Sim s = on(w, 1, 900); s.catchMouse = false; s.wishVar = v; s.play((St)k); if (k == DANCE) s.var = v; s.fin = fin; Sim o = s; s.cap = true; for (int i = 0; i < 60 * 30; i++) { s.step(D, w, -999, -999, 0); o.step(D, w, -999, -999, 0); look(s, o); } }
      for (int r = 0; r < 6; r++) { World w = base(); Sim s; s.rng.seed(r); s.setLevel(4); s.x = 700; s.y = 50; Sim o = s; s.cap = true; for (int i = 0; i < 60 * 240; i++) { double mx = 900 + 500 * std::sin(i * .004 + r), my = 420 + 260 * std::sin(i * .011); if (i % 1500 > 1200) w.wins[0].r.l += 3 * std::sin(i * .05), w.wins[0].r.r += 3 * std::sin(i * .05); s.step(i % 700 ? D : .4, w, mx, my, 0); o.step(i % 700 ? D : .4, w, mx, my, 0); look(s, o); } }
      CHECK(off, "ingen nisselue naar den er av"); CHECK(same, "lua endrer ikke hva han gjoer"); CHECK(other, "annet paa hodet gaar foran nisselua"); CHECK(in, "nisselua blir aldri klippet %s", where.c_str()); CHECK(near && ground, "lua sitter paa hodet og henger ikke ned i underlaget"); CHECK(twin, "tvillingen har ogsaa lue"); CHECK(seen.size() >= 26, "lua proevd i %d ulike tilstander", (int)seen.size()); }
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
    CHECK(seen.size() == 32, "alle %zu tilstander er brukt", seen.size());
    for (auto& k : seen) printf("  %s %.1f%%", k.first.c_str(), k.second / (60. * 1200 * 20) * 100); puts("");
    for (auto& k : why) printf("  %s", k.first.c_str()); puts("");
    return bad;
}
