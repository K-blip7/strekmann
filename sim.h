// Strekmann: movement, behaviour and pose. No Windows calls, so it can be tested anywhere.
#pragma once
#include "lang.h"
#include <map>
#include <vector>
#include <cmath>
#include <cstdint>
#include <random>
#include <algorithm>
#include <string>
#include <cstdlib>

struct Rc { double l, t, r, b; };
struct Win { intptr_t id; Rc r; };          // front to back
struct Mon { Rc full, work; };
struct Seg { intptr_t id; double l, r, y; };  // walkable part of a window's top edge
struct World { std::vector<Win> wins; std::vector<Mon> mons; };

enum St { SIT, STAND, WALK, CLIMB, JUMP, FALL, SPLAT, CROUCH, SLEEP, WAVE, CHASE, HANG, STUMBLE, LADDER, ENTER, LEAVE, GONE,
          BALL, RUN, HOP, ROPE, SING, DANCE, COOK, PLANE, BREAD, CAKE, WORK, READ,
          BALLOONS, CAR, SKI, BOARD, MAGIC, SHOCK, MUSIC, DRAW, STATES };   // the last eight come with a speech bubble   // things he does when he is bored
static const char* stName[] = {"SIT","STAND","WALK","CLIMB","JUMP","FALL","SPLAT","CROUCH","SLEEP","WAVE","CHASE","HANG","STUMBLE","LADDER","ENTER","LEAVE","GONE",
    "BALL","RUN","HOP","ROPE","SING","DANCE","COOK","PLANE","BREAD","CAKE","WORK","READ","BALLOONS","CAR","SKI","BOARD","MAGIC","SHOCK","MUSIC","DRAW"};
enum Gr { AIR, FLOOR, TOP, SIDE, MOUSE, RUNGS };

struct Pose {
    // rot, hip height, plant(feet on ground), hang weight, lean, thighs, knees, upper arms, elbows
    double v[13] = {0, .44, 1, 0, 0, .1, .05, -.1, .05, .15, .1, -.15, .1};
};
struct Line { double x0, y0, x1, y1; };
struct Pt { double x, y; };
struct Prop {                               // ball, rope, stove ... same coordinates as the figure
    enum Kind { LINE, AREA, OVAL } kind = LINE; std::vector<Pt> p;   // OVAL: centre, radii
    uint32_t rgb = 0; double w = 0, a = 1;  // colour (FIG = same as him), line width in pixels, opacity
    bool front = false, halo = true;
};
static const uint32_t FIG = 0xFFFFFFFF;
struct Figure { std::vector<Line> lines; double hx, hy, hr; std::vector<Prop> props; double scale = 1; };      // scale 0: he is out of sight

static const double PI = 3.14159265358979;
static const double REACH = 1.1;            // hands above feet with the arms stretched up
static const double UP = 1.95, DOWN = 1.15; // how far the picture reaches above and below his feet
static const int DANCES = 6;                // disco, twist, can-can, robot, halling, macarena

enum { VIOLIN, GUITAR, DRUMS, CELLO, BASS, PIANO, TRUMPET, ACCORDION, CONCERT, TUNES };     // what he plays; at the concert the animals come to listen

// what he says; the user can replace each list
static const int TALKS = STATES - BALLOONS + 1;          // drawing has two lists: before, and when the animal wakes up
static const wchar_t* talkName[TALKS] = {L"Ballonger", L"Bil", L"Ski", L"Snowboard", L"Trylling", L"Støt", L"Musikk", L"Tavle", L"Tavle: dyret våkner"};
enum { PIG, ELEPHANT, DOG, HEN, CAT, SPIDER, SNAKE, FROG, DOOR, UFO, CLOUD, BALLGAME, TWIN, OOPS, SWIRL, BEASTS, CHICK = BEASTS, SUN, PONY };    // what he draws on the board
typedef std::vector<std::wstring> Texts;
static Texts standardTexts(int k) {                      // in the language that is chosen
    static const std::vector<const wchar_t*> T[TALKS] = {
        {L"Hurra, jeg flyr!", L"Hei der nede!", L"For en utsikt!", L"Høyere, høyere!", L"Dette er livet!"},
        {L"Tut tut!", L"Hvem vil sitte på?", L"Snart framme!", L"Jeg har nesten lappen!", L"Fin dag for en kjøretur!"},
        {L"Heia Norge!", L"Ut på tur, aldri sur!", L"Har noen husket kvikklunsj?", L"Så du det hoppet?", L"Perfekt føre i dag!"},
        {L"Se på dette trikset!", L"Ny personlig rekord!", L"Jeg lander alltid! Nesten.", L"Wohoo!", L"Hvem trenger skiheis?"},
        {L"Abrakadabra!", L"Simsalabim!", L"Ta-da!", L"Hvor kom den fra?", L"Ingenting i ermene!"},
        {L"Au! Det merket jeg!", L"Hvem satte inn den?!", L"Rumpa mi er 100 % ladet!", L"Du kunne ha advart meg!", L"Nå er jeg helt våken!", L"Det lukter svidd …"},
        {L"Det var meningen!", L"Takk, takk! Takk skal dere ha!", L"Det sto sånn i notene!", L"Jeg må nok øve litt mer.", L"Bravo! Ekstranummer!", L"Musikk er farlig!"},
        {L"Nå skal du få se!", L"Jeg er en stor kunstner!", L"Hva skal jeg tegne i dag?", L"Kunst er lett!", L"Følg godt med nå!"},
        {L"Oi! Den lever!", L"Dette var ikke planen!", L"Hjelp!", L"Jeg tegner visst litt for bra!", L"Hei på deg! Snill, sant?"}};
    Texts o; for (auto t : T[k]) o.push_back(tr(t)); return o;
}

struct Sim {
    double H = 72, x = 200, y = 0, vx = 0, vy = 0;
    double face = 1, faceS = 1;
    St st = FALL; Gr gr = AIR; intptr_t win = 0; Rc last{0,0,0,0}; int side = 0;
    double t = 0, dur = 0, phase = 0, wv = 0, wvx = 0, clock = 0;
    double tx = 0; int plan = 0; intptr_t planId = 0; int planSide = 0; double jx = 0, jy = 0;
    intptr_t ignore = 0; double ignoreT = 0; intptr_t target = 0; double targetY = 0; bool grabbing = false, tooFar = false;
    intptr_t missed = 0; double missedT = 0;  // a window he could not reach: he leaves it alone for a while
    double mx = -1e6, my = -1e6, mvx = 0, mvy = 0; bool haveMouse = false;
    double coolMouse = 5, coolKnock = 0, swing = 0, swingV = 0;
    double fallSpeedLimit = 1200;            // px/s of the window (scaled by H/72)
    bool catchMouse = true;                  // on: he goes after it almost wherever it is; off: he only waves when it is close
    double eager = 0;                        // seconds left of "go and get it now": just switched on, or asked for in the menu
    void setCatch(bool on) { catchMouse = on; eager = on ? 20 : 0; }
    bool hunting() const { return (catchMouse && calm < 1) || eager > 0; }
    // can he get there from the edge he is on? By jumping up, or by diving from the end or the middle of it
    bool reachable(const World& w) const {
        double a, b; if (!span(w, a, b) || monAt(w, mx, my) != monAt(w, x, y - 1)) return false;
        double goal = std::clamp(mx, a + .2 * H, std::max(a + .2 * H, b - .2 * H)), up = y - my;
        return up < 14 * H && (gr == TOP || up > -.1 * H) && std::fabs(mx - goal) < 5 * H && std::fabs(goal - x) < 25 * H;
    }
    // time until his hands are at the height of the mouse on the way down, from where he is with speed v
    double timeTo(double v) const { double g = grav(), h = my + REACH * H - y, q = v * v + 2 * g * h; return q < 0 ? .1 : std::max(.05, (-v + std::sqrt(q)) / g); }
    void leap() {
        double rise = std::max(0.0, y - my - REACH * H) + .5 * H; vy = -std::sqrt(2 * grav() * rise); vx = std::clamp((mx - x) / timeTo(vy), -14 * H, 14 * H);
        ignore = 0; target = 0; tooFar = through = false; grabbing = true; gr = AIR; win = 0; go(JUMP);
    }
    bool touches() const { return std::fabs(mx - x) < .5 * H && my < y + .1 * H && my > y - (REACH + .35) * H; }
    double idle = 0, sleepAfter = 180, roamAfter = 20;
    double bored = 10, boredBusy = 10, boredAlone = 8;  // seconds since he last played; limits while the PC is in use / left alone
    double rest = .35, drive = .7;           // how long he sits still between things, and how often he gets up again
    double calm = 0; bool resting = false; int things = 0;       // how often he only sits, reads or sleeps; doing that now; how many things he has done
    bool shy() const { return calm > .5; }                       // the calm levels: gets no livelier when the PC is left alone
    double mousePause = 25;                                      // the shortest time between two hunts for the mouse he starts himself
    double climbEvery = 0, sinceClimb = 0; bool down = false;       // on the calm levels: goes up on a window again after this many seconds; on his way down to the floor to do so
    void setLevel(int n) {                   // still, calm, medium, active, very active
        static const double L[5][6] = {{1e18, 1e18, 1, 0, 1, 1e9}, {545, 545, .9, .5, .75, 600}, {255, 255, .6, .6, .5, 300}, {60, 52, .5, .6, .15, 25}, {10, 8, .35, .7, 0, 25}};
        n = std::clamp(n, 0, 4); mousePause = L[n][5]; coolMouse = 5; climbEvery = n == 1 ? 325 : n == 2 ? 155 : 0; boredBusy = L[n][0]; boredAlone = L[n][1]; rest = L[n][2]; drive = L[n][3]; calm = L[n][4];
    }
    St wish = STAND; bool wishAny = false; int wishVar = -1; double wishT = 0;   // asked for from the menu (STAND = nothing)
    St nextAct = STAND; int var = 0, lastDance = -1, lastTune = -1; std::vector<int> bag;
    double lad = 0, ladX = 0, ladY = 0, ladTx = 0, ladTy = 0, ladEnd = 0;   // ladder: how far out (0-1), foot, top, height where he lets go
    Texts texts[TALKS]; int lastText[TALKS]; int said = 0;   // his lines, and which one came last
    std::wstring bubble; double bubbleT = 0, bubbleDur = 0;  // what he is saying now
    double pace = 1;                         // stops while he talks, so there is time to read
    double flyH = 2;                         // how high the balloons take him
    Sim() { for (int k = 0; k < TALKS; k++) { texts[k] = standardTexts(k); lastText[k] = -1; } }
    double lift = 0, spin = 0;               // off the ground (in H) and turned round while playing
    std::string reason = "start";
    int falls = 0;
    Pose p; std::mt19937 rng{std::random_device{}()};

    double rnd(double a = 0, double b = 1) { return std::uniform_real_distribution<double>(a, b)(rng); }
    void go(St s, double d = 0) { st = s; t = 0; dur = d; }

    // ---- geometry ----
    static const Win* find(const World& w, intptr_t id) { for (auto& k : w.wins) if (k.id == id) return &k; return nullptr; }

    std::vector<Seg> segs(const World& w) const {
        std::vector<Seg> out;
        for (size_t i = 0; i < w.wins.size(); i++) {
            const Rc& r = w.wins[i].r;
            std::vector<std::pair<double,double>> iv;
            for (auto& m : w.mons)
                if (r.t >= m.work.t + .7 * H && r.t <= m.work.b - .3 * H) {
                    double a = std::max(r.l, m.work.l), b = std::min(r.r, m.work.r);
                    if (b > a) iv.push_back({a, b});
                }
            std::sort(iv.begin(), iv.end());
            for (size_t k = 1; k < iv.size();)     // join across neighbouring screens
                if (iv[k].first <= iv[k-1].second + 1) { iv[k-1].second = std::max(iv[k-1].second, iv[k].second); iv.erase(iv.begin() + k); }
                else k++;
            for (size_t j = 0; j < i; j++) {
                const Rc& c = w.wins[j].r;
                if (!(c.t <= r.t && c.b > r.t)) continue;
                std::vector<std::pair<double,double>> nv;
                for (auto& s : iv) {
                    if (c.r <= s.first || c.l >= s.second) { nv.push_back(s); continue; }
                    if (c.l > s.first) nv.push_back({s.first, c.l});
                    if (c.r < s.second) nv.push_back({c.r, s.second});
                }
                iv = nv;
            }
            for (auto& s : iv) if (s.second - s.first >= .5 * H) out.push_back({w.wins[i].id, s.first, s.second, r.t});
        }
        return out;
    }
    const Mon* monAt(const World& w, double px, double py) const {
        const Mon* best = nullptr; double bd = 1e18;
        for (auto& m : w.mons) {
            double dx = std::max({m.full.l - px, 0.0, px - m.full.r}), dy = std::max({m.full.t - py, 0.0, py - m.full.b});
            double d = dx * dx + dy * dy;
            if (d < bd) { bd = d; best = &m; }
        }
        return best;
    }
    double floorY(const World& w, double px, double py) const { const Mon* m = monAt(w, px, py); return m ? m->work.b : 1e6; }

    // span he can walk on where he stands now
    bool span(const World& w, double& a, double& b) const {
        if (gr == FLOOR) {
            const Mon* m = monAt(w, x, y - 1); if (!m) return false;
            a = m->work.l; b = m->work.r;
            for (int n = 0; n < 4; n++) for (auto& o : w.mons) if (std::fabs(o.work.b - m->work.b) < 2) {
                if (std::fabs(o.work.r - a) < 2) a = o.work.l;
                if (std::fabs(o.work.l - b) < 2) b = o.work.r;
            }
            return true;
        }
        if (gr == TOP) for (auto& s : segs(w)) if (s.id == win && x >= s.l - .15 * H && x <= s.r + .15 * H) { a = s.l; b = s.r; return true; }
        return false;
    }

    // ---- transitions ----
    void fall(const char* why, double ivx = 0, double ivy = 0) {
        reason = why; falls++;
        ignore = (gr == TOP || gr == SIDE) ? win : 0; ignoreT = .45;
        if (lift > .5) { y -= lift * H; lift = 0; }          // let go of the balloons up there
        gr = AIR; win = 0; vx = ivx; vy = ivy; target = 0; grabbing = false; plan = 0;
        go(FALL);
    }
    void attach(const World& w, Gr g, intptr_t id) {
        gr = g; win = id; wv = wvx = 0;
        if (auto k = find(w, id)) last = k->r;
    }
    void land(const World& w, Gr g, intptr_t id, double ny) {
        double sp = vy; bool wasFall = st == FALL;
        y = ny; vx = vy = 0; attach(w, g, id); target = 0; ignore = 0; grabbing = false;
        if (wasFall && sp > 11 * H) go(SPLAT, rnd(1.2, 2.2)); else go(CROUCH, .22);
    }
    static constexpr double LEAP = 9;        // fastest he can throw himself sideways (H per second): about five body lengths on the level
    void jumpTo(double nx, double ny, intptr_t id) {
        double g = grav(), up = std::max({.7 * H, y - ny + .5 * H, std::min(1.4 * H, .3 * std::fabs(nx - x))});
        vy = -std::sqrt(2 * g * up);
        double T = -vy / g + std::sqrt(2 * std::max(0.0, up + ny - y) / g);
        vx = (nx - x) / T; tooFar = std::fabs(vx) > LEAP * H; vx = std::clamp(vx, -LEAP * H, LEAP * H); if (std::fabs(vx) > 5) face = vx > 0 ? 1 : -1;
        ignore = (gr == TOP) ? win : 0; if (ignore == id) ignore = 0;
        ignoreT = 9; target = id; targetY = ny; grabbing = through = false;
        gr = AIR; win = 0; plan = 0; go(JUMP);
    }
    double grav() const { return 34 * H; }
    bool runUp() const { return plan == 2 && planId && std::fabs(jx - tx) > 2 * H; }   // a long jump needs speed
    void walkTo(double nx) { tx = nx; go(WALK); }

    static constexpr double LEAN = .4;
    bool needsLadder(const Rc& r) const { return gr == FLOOR && r.b < y - 1.2 * H; }   // cannot reach the window from the ground
    void raiseLadder(const World& w, const Rc& r) {
        side = planSide; double px = side < 0 ? r.l - .13 * H : r.r + .13 * H;
        ladX = x = px + side * LEAN * H; ladY = y; ladTy = std::max(r.t, r.b - .35 * H); ladEnd = ladTy + .75 * H;
        ladTx = ladX + (px - ladX) * (ladY - ladTy) / (ladY - ladEnd); lad = 0;
        attach(w, RUNGS, planId); go(LADDER);
    }
    // can the side of a window be seen all the way from its top down to "from"? Other windows may lie over it
    bool sideSeen(const World& w, intptr_t id, int s, double from) const {
        for (size_t i = 0; i < w.wins.size(); i++) if (w.wins[i].id == id) {
            const Rc& r = w.wins[i].r; double e = s < 0 ? r.l + 3 : r.r - 3, lo = r.t + 3, hi = std::min(from, r.b) - 3;
            for (size_t j = 0; j < i; j++) { const Rc& c = w.wins[j].r; if (c.l < e && c.r > e && c.t < hi && c.b > lo) return false; }
            return true;
        }
        return false;
    }
    bool planClimb(const World& w, const std::vector<Seg>& sg, double a, double b, bool ladders = false) {      // ladders: rather those he needs the ladder for
        struct C { intptr_t id; int s; double px; }; std::vector<C> c;
        for (auto& k : w.wins) {
            if (gr == TOP && k.id == win) continue;
            bool ladder = needsLadder(k.r);                  // it stands a little out from the window
            if (k.r.t > y - H || k.r.b < y - (ladder ? 14 : 4) * H) continue;
            double out = ladder ? LEAN * H : 0;
            for (auto& s : sg) if (s.id == k.id) {
                double pl = k.r.l - .13 * H - out, pr = k.r.r + .13 * H + out;
                if (s.l - k.r.l < .1 * H && pl > a + .1 * H && pl < b - .1 * H && sideSeen(w, k.id, -1, y)) c.push_back({k.id, -1, pl});
                if (k.r.r - s.r < .1 * H && pr > a + .1 * H && pr < b - .1 * H && sideSeen(w, k.id, 1, y)) c.push_back({k.id, 1, pr});
            }
        }
        if (c.empty()) return false;
        if (ladders) { std::vector<C> high; for (auto& q : c) if (needsLadder(find(w, q.id)->r)) high.push_back(q); if (!high.empty()) c = high; }
        // prefer near ones
        std::sort(c.begin(), c.end(), [&](const C& p, const C& q) { return std::fabs(p.px - x) < std::fabs(q.px - x); });
        C k = c[std::min<size_t>(c.size() - 1, (size_t)(rnd() * rnd() * c.size()))];
        walkTo(k.px); plan = needsLadder(find(w, k.id)->r) ? 4 : 1; planId = k.id; planSide = k.s; return true;
    }
    bool planHop(const World& w, const std::vector<Seg>& sg, double a, double b) {
        struct C { intptr_t id; double fx, nx, ny; }; std::vector<C> c;
        for (auto& s : sg) {
            if (gr == TOP && s.id == win) continue;
            if (y - s.y > 4 * H || (s.id == missed && missedT > 0)) continue;
            double lo = s.l + .3 * H, hi = s.r - .3 * H; if (hi < lo) lo = hi = (s.l + s.r) / 2;
            double from = std::clamp(std::clamp(x, lo, hi), a + .2 * H, b - .2 * H);
            double nx = std::clamp(from + rnd(-1.5, 1.5) * H, lo, hi);
            if (std::fabs(nx - from) > 2.5 * H && rnd() < .5) continue;      // thinks twice about the long ones
            if (std::fabs(nx - from) < (gr == TOP ? 9 : 4) * H) c.push_back({s.id, from, nx, s.y});
        }
        if (gr == TOP && (c.empty() || rnd() < .15)) {
            double from = (x - a < b - x) ? a + .25 * H : b - .25 * H, d = (x - a < b - x) ? -1 : 1;
            const Mon* m = monAt(w, x, y);
            double nx = std::clamp(from + d * 1.2 * H, m->work.l + .3 * H, m->work.r - .3 * H);
            c.push_back({0, from, nx, floorY(w, nx, y)});
        }
        if (c.empty()) return false;
        C k = c[(size_t)(rnd() * c.size()) % c.size()];
        walkTo(k.fx); plan = 2; planId = k.id; jx = k.nx; jy = k.ny; return true;
    }

    // ---- boredom ----
    static double room(St s) {               // free space needed on each side
        switch (s) { case RUN: return 1.6; case COOK: return .95; case BREAD: case CAKE: case WORK: case MAGIC: return 1.05; case CAR: return 2.2; case SKI: case BOARD: return 2; case DRAW: return 2.6; case MUSIC: return 1.9; case BALLOONS: return .6; case SLEEP: return .8; case DANCE: return .6; case HOP: return .35; default: return .5; }
    }
    static bool playing(St s) { return s >= BALL; }
    // every activity comes once before any is repeated; those without room wait
    // ---- speech ----
    void speak(int k) {
        Texts& T = texts[k]; if (T.empty()) T = standardTexts(k);
        int n = (int)T.size(), i = (int)(rnd() * n) % n; if (i == lastText[k]) i = (i + 1) % n;     // never the same twice in a row
        lastText[k] = i; bubble = T[i]; bubbleT = 0; bubbleDur = std::clamp(2.6 + .06 * bubble.size(), 3.0, 6.0);
    }
    // ---- the board: he draws an animal, it comes alive and does its own thing, and jumps back in ----
    // Places are in H from where he began, positive towards the board. "act" is the time since the animal was let loose.
    static constexpr double BX = .85, DRAW0 = 2.2, DRAW1 = 7.4, WAKE = 8.1, LANDED = 8.9;
    std::vector<int> drawBag; std::vector<std::pair<double, std::vector<Line>>> past; bool moved = false; double catU = 0, catV = 0, catY = 0, catVY = 0;
    int lastBeast = -1, fin = 0; double stage = 0, dirS = 1, manU = 0, manV = 0, act = 0; bool beastSays = false;
    struct Shape { bool oval; std::vector<Pt> p; uint32_t c; double w; };     // oval: centre, radii
    static double kf(double a, std::initializer_list<Pt> k) {                 // place at time a from {time, place}
        const Pt* p = k.begin(); if (a <= p->x) return p->y;
        for (; p + 1 != k.end(); p++) if (a < p[1].x) return p->y + (p[1].y - p->y) * ease((a - p->x) / (p[1].x - p->x));
        return p->y;
    }
    double homeT() const { static const double T[BEASTS] = {10.6, 10, 10.2, 11.6, 10.5, 9.8, 9.4, 9.6, 6.2, 9.6, 11, 9.7, 11.4, 11.4, 9}; return T[var]; }   // when it jumps back into the board
    bool erased() const { return (var == PIG && fin % 3 == 2) || var == DOOR || var == SWIRL; }      // does not jump back in
    double manAt(double a) const {
        switch (var) {
        case PIG: if (a < 7.2) return kf(a, {{0,-.7},{.9,-2.1},{1.5,-2.1},{2.1,-.9},{3.3,2.1},{3.7,2.1},{4.3,.9},{5.4,-2.1},{5.7,-2.1},{6.3,-.9},{7.2,erased() ? .45 : 1.0}});
            return fin % 3 == 0 ? kf(a, {{7.65,1.0},{8.1,1.9},{10.4,1.9},{11.2,1.6}}) : fin % 3 == 1 ? 1.0 : .45;
        case ELEPHANT: return kf(a, {{.2,-.7},{1,-1.5},{1.6,-1.5},{2.2,-1.75},{4,-1.75},{4.6,-1.95}});
        case HEN: return kf(a, {{4.5,-.7},{5.3,-.4},{7.9,-.4},{9.2,-1.9},{9.7,-1.9},{11,-.6}});
        case SPIDER: return kf(a, {{.5,-.7},{1.15,BX},{5.6,BX},{6.3,-.75}});
        case DOOR: return moved ? kf(a, {{5,0},{5.8,.6}}) : kf(a, {{0,-.7},{1.3,.55},{1.4,.55},{2.1,BX}});
        case CLOUD: return a > 5.7 && a < 7.5 ? std::clamp(chalk(SUN, (a - 5.8) / 1.6).x - .3, .1, .8) : kf(a, {{.4,-.7},{1.6,-2.1},{2.1,-2.1},{3.9,2},{4.2,2},{5.6,.3},{7.5,.5},{8.4,-.9}});
        case BALLGAME: return fin % 2 ? kf(a, {{.3,-.7},{1.3,-.35},{1.7,-.35},{2,-.5},{2.6,-.4},{6.2,-.4},{7,-1.5}}) : kf(a, {{.3,-.7},{1.3,-.35},{1.7,-.35},{2,-.5},{2.6,-.4}});
        case TWIN: return kf(a, {{9.9,-.7},{10.3,-.36}});
        case OOPS: return a > 5.6 && a < 7.7 ? std::clamp(chalk(PONY, (a - 5.7) / 1.9).x - .3, 0.0, .8) : kf(a, {{3.9,-.7},{4.4,.6},{5.6,.3},{7.7,.3},{8.5,-.7}});
        case SWIRL: return kf(a, {{0,-.7},{.7,-.95},{2.1,.15},{2.9,BX},{7.4,BX},{8.1,-.6}});
        default: return -.7; }
    }
    // the ball: rolls to him, hits the bar, knocks the board over, and rolls slowly into the goal
    double goalT() const { return fin % 2 ? 7.5 : 6.5; }
    Pt ballAt(double a) const {
        auto arc = [&](double t0, double t1, Pt p, Pt q, double h) { double u = (a - t0) / (t1 - t0); return Pt{p.x + (q.x - p.x) * u, p.y + (q.y - p.y) * u + 4 * h * u * (1 - u)}; };
        if (a < 2) return {kf(a, {{0,1.6},{1.3,-.75}}), 0}; if (a < 2.4) return arc(2, 2.4, {-.75, 0}, {-2.05, .85}, .1); if (a < 3.3) return arc(2.4, 3.3, {-2.05, .85}, {BX - .35, .8}, .75);
        if (a < 3.9) return arc(3.3, 3.9, {BX - .35, .8}, {.3, 0}, .15); if (a < 4.3) return arc(3.9, 4.3, {.3, 0}, {.12, 0}, .15);
        double u = std::clamp((a - 4.3) / 2.2, 0.0, 1.0); if (a > 8.6) return {kf(a, {{8.6,-2.3},{9.7,.4}}), 0};
        return fin % 2 ? Pt{a < 7.2 ? .12 - 1.98 * (1 - (1 - u) * (1 - u)) : kf(a, {{7.2,-1.86},{7.6,-2.3}}), 0} : Pt{.12 - 2.42 * (1 - std::pow(1 - u, 1.5)), 0};
    }
    // how far above the ground it is by itself
    double airAt(double a) const {
        switch (var) {
        case CAT: return catY; case BALLGAME: return ballAt(a).y; case UFO: return kf(a, {{0,1.1},{1.4,1.85},{8.4,1.85},{9.6,1.2}}) + .04 * std::sin(a * 5); case CLOUD: return a > 8 ? 1.75 : kf(a, {{0,1.1},{1.1,1.55}}) + .02 * std::sin(a * 3);
        case FROG: for (double j : {.2, .9}) if (a > j && a < j + .6) return 1.6 * ((a - j) / .6) * (1 - (a - j) / .6); return 0;
        case TWIN: return a < .9 ? .12 * std::fabs(std::sin(a * 10)) : 0;
        default: return 0; }
    }
    double manScale() const {
        if (st != DRAW || act <= 0) return 1; double a = act;
        if (var == DOOR) return moved ? ease((a - 4.4) / .6) : 1 - ease((a - 1.4) / .7);
        if (var == UFO) return a < 5 ? 1 - ease((a - 3.1) / .6) : ease((a - 6.5) / .6);
        if (var == SWIRL) return a < 5 ? 1 - ease((a - 2.2) / .7) : ease((a - 7.4) / .6);
        return 1;
    }
    // the frog catches what he says: 0 - 1 while the bubble is on its way into its mouth; out: how far the tongue is out
    double eaten(double* out = 0) const {
        if (st != DRAW || var != FROG) return 0;
        for (double c : {3.5, 6.7}) if (act > c - .14 && act < c + .35) { if (out) *out = act < c ? (act - c + .14) / .14 : 1 - (act - c) / .35; return std::max(0.0, (act - c) / .35); }
        return 0;
    }
    double beastAt(double a) const {
        switch (var) {
        case CAT: return catU + catV * (a - act);
        case SPIDER: return kf(a, {{.1,1.6},{1.8,-1.6},{2.1,-1.6},{3.4,0}});
        case SNAKE: return kf(a, {{0,1.6},{1.5,.35}});
        case FROG: return kf(a, {{.2,1.6},{.8,1},{.9,1},{1.5,.5}});
        case UFO: return kf(a, {{0,1.6},{1.5,-.7},{3.8,-.7},{4.6,-2},{5.6,1.9},{6.4,-.7},{8.4,-.7},{9.6,.5}});
        case CLOUD: return a > 8 ? kf(a, {{8,BX},{8.8,1.5}}) : a < 1.2 ? kf(a, {{0,1.6},{1.2,-1}}) : a > 5.6 ? kf(a, {{5.6,.6},{6,.4}}) : manAt(a - .4) + (a < 1.6 ? (-1 - manAt(.8)) * (1.6 - a) / .4 : 0);
        case BALLGAME: return ballAt(a).x;
        case TWIN: return a < .9 ? kf(a, {{0,1.6},{.9,.7}}) : -manU;
        case OOPS: return a < 7 ? kf(a, {{.2,1.6},{1,1.3}}) : kf(a, {{8.7,1.6},{9.8,-2},{10.1,-2},{11.2,.4}});
        case DOOR: case SWIRL: return BX;
        case PIG: if (a < 6.6) return kf(a, {{.2,1.6},{1.8,-1.5},{2.1,-2},{2.5,-2},{3.9,1.5},{4.3,2},{4.6,2},{5.9,-1.5},{6.3,-2},{6.6,-2}});
            return fin % 3 == 0 ? kf(a, {{6.6,-2},{7.7,.6},{8.1,.75}}) : fin % 3 == 1 ? kf(a, {{6.6,-2},{7.7,.42}}) : kf(a, {{6.6,-2},{7.8,-.2}});
        case ELEPHANT: return kf(a, {{0,1.6},{1.2,.3},{9.3,.3},{10,.5}});
        case DOG: return kf(a, {{0,1.6},{1,.1},{1.6,.1},{2.6,-1.95},{2.8,-1.95},{3.8,-1.15},{4.8,-1.15},{6.2,2},{6.7,2},{8,-.15}});
        default: return kf(a, {{0,1.6},{1.5,.9},{2.1,.9},{3.1,.25},{4.5,.25},{5.5,1.35}}); }
    }
    bool jumps(double a, double& u) const { if (var == PIG) for (double j : {1.5, 3.7, 5.7}) if (a > j && a < j + .6) { u = (a - j) / .6; return true; } return false; }    // over the pig
    double spray() const { if (var != ELEPHANT) return -1; for (Pt k : {Pt{1.7, 3.2}, Pt{4.1, 5.5}, Pt{6.6, 9}}) if (act > k.x && act < k.y) return std::min({(act - k.x) / .4, (k.y - act) / .3, 1.0}); return -1; }
    // the animal in its own coordinates: x forward, y up; run is the phase of its legs, k what it is doing (trunk up, tail, wing)
    static std::vector<Shape> beast(int b, double run, double amp, double k, double T) {
        std::vector<Shape> o; auto ov = [&](double x, double y, double rx, double ry, uint32_t c) { o.push_back({true, {{x, y}, {rx, ry}}, c, 0}); }; auto ln = [&](std::vector<Pt> p, uint32_t c, double w) { o.push_back({false, std::move(p), c, w}); };
        auto legs = [&](double x0, double x1, double h, double w, uint32_t c) { int i = 0; for (double x : {x0, x0 + .07, x1 - .07, x1}) { double a = amp * std::sin(run + (i % 2 ? PI : 0) + (i > 1 ? 1 : 0)); ln({{x, h}, {x + .5 * h * a, w * .5 + h * .06 * std::fabs(a)}}, c, w); i++; } };
        const uint32_t EYE = 0x24272C;
        switch (b) {
        case PIG: legs(-.15, .15, .17, .06, 0xE27F9A); ov(0, .27, .235, .16, 0xF7A8BC);
            { std::vector<Pt> q; for (int i = 0; i <= 14; i++) { double u = i / 14.; q.push_back({-.23 - .1 * u + .025 * std::sin(u * 12), .3 + .03 * std::cos(u * 12) + .03 * std::sin(T * 9) * u}); } ln(q, 0xE27F9A, .024); }
            ln({{.17, .44}, {.15, .53}, {.23, .47}}, 0xE27F9A, .045); ov(.24, .37, .13, .12, 0xF7A8BC); ln({{.27, .47}, {.3, .54}, {.34, .45}}, 0xE27F9A, .045);
            ov(.355, .345, .05, .045, 0xE27F9A); ov(.345, .345, .009, .014, EYE); ov(.37, .345, .009, .014, EYE); ov(.27, .4, .015, .018, EYE); break;
        case ELEPHANT: { const uint32_t G1 = 0x9FB0C2, G2 = 0x8596AA; legs(-.24, .24, .32, .12, G2); ln({{-.38, .55}, {-.45, .4 + .02 * std::sin(T * 5)}, {-.44, .3}}, G2, .025); ov(0, .5, .39, .26, G1); ov(.4, .66, .19, .18, G1);
            std::vector<Pt> q; double x = .55, y = .62, a = -1.45 + 1.0 * k; for (int i = 0; i <= 9; i++) { q.push_back({x, y}); x += .048 * std::cos(a); y += .048 * std::sin(a); a += .06 + .17 * k + (1 - k) * .05 * std::sin(T * 2 + i * .5); }
            ln(q, G1, .085); ln({{.5, .53}, {.58, .49}, {.62, .52}}, 0xFCFCFA, .03); ov(.3, .66, .13 + .015 * std::sin(T * 4), .17, G2); ov(.47, .7, .017, .02, EYE); break; }
        case DOG: { const uint32_t B1 = 0xCB9152, B2 = 0x8A5A2E; legs(-.17, .15, .22, .05, B1); ln({{-.2, .34}, {-.29, .42}, {-.31 + .07 * std::sin(T * 17) * k, .52}}, B1, .045); ov(-.02, .3, .22, .1, B1); ln({{.13, .34}, {.22, .45}}, B1, .11);
            ov(.24, .48, .105, .095, B1); ov(.345, .45, .07, .045, B1); ov(.405, .47, .023, .02, EYE); ln({{.18, .55}, {.13, .46}, {.14, .38}}, B2, .06); ov(.275, .5, .015, .018, EYE); if (k > .5) ln({{.35, .41}, {.355, .36 + .01 * std::sin(T * 17)}}, 0xE8697F, .03); break; }
        case HEN: { const uint32_t C1 = 0xC97A3C, C2 = 0x9E5727, Y = 0xF2A92B; for (int i = 0; i < 2; i++) { double a = amp * std::sin(run + i * PI) * .06; ln({{-.02 + i * .05, .13}, {-.02 + i * .05 + a, 0}, {.03 + i * .05 + a, 0}}, Y, .02); }
            ln({{-.12, .27}, {-.24, .4}}, C2, .06); ln({{-.12, .25}, {-.27, .33}}, C2, .06); ov(0, .23, .165, .125, C1); double hx = .16 + .06 * std::max(0.0, -k), hy = .42 - .28 * std::max(0.0, -k); ln({{.1, .28}, {hx - .01, hy - .02}}, C1, .1);
            ov(hx - .03, hy + .075, .025, .03, 0xE0402F); ov(hx + .015, hy + .085, .025, .03, 0xE0402F); ov(hx, hy, .07, .07, C1); ln({{hx + .07, hy}, {hx + .115, hy - .015}}, Y, .035); ov(hx + .055, hy - .05, .018, .028, 0xE0402F); ov(hx + .025, hy + .015, .012, .014, EYE);
            double f = std::max(0.0, k) * std::sin(T * 26); ln({{.05, .26}, {-.04, .2 + .1 * f}, {-.1, .24 + .16 * f}}, C2, .07); break; }
        case CAT: { const uint32_t C1 = 0xF2A65A, C2 = 0xC9742A; legs(-.13, .13, .17, .045, C1); std::vector<Pt> q; for (int i = 0; i <= 8; i++) { double u = i / 8.; q.push_back({-.17 - .16 * u, .28 + .26 * u * u + .05 * std::sin(T * 6 + u * 4) * u}); } ln(q, C1, .045); ov(0, .26, .19, .1, C1);
            for (double x : {-.09, -.01, .07}) ln({{x, .355}, {x - .015, .28}}, C2, .022); ln({{.13, .47}, {.12, .57}, {.19, .51}}, C1, .035); ln({{.21, .51}, {.28, .57}, {.28, .47}}, C1, .035); ov(.2, .42, .105, .092, C1); ov(.23, .44, .014, .02, EYE); ov(.3, .415, .016, .012, 0xE8697F);
            for (double y : {.43, .385}) ln({{.26, .41}, {.38, y}}, 0x7A5C34, .008); break; }
        case SPIDER: { const uint32_t C1 = 0x3E424B; for (int i = 0; i < 8; i++) { static const double F[8] = {-.36, .34, -.2, .19, -.28, .27, -.12, .11}; double f = F[i], z = amp * .04 * std::sin(run + i * 1.7), top = .2 + .55 * std::fabs(f); ln({{f * .3, .2}, {f * .75, top}, {f + z, .012 + std::max(0.0, z)}}, C1, .028); }
            ov(-.05, .21, .14, .12, C1); ov(.11, .23, .09, .085, C1); ov(-.06, .25, .035, .045, 0xE0402F); for (double x : {.1, .165}) { ov(x, .26, .032, .036, 0xFCFCFA); ov(x + .01, .26, .014, .017, EYE); } ln({{.1, .195}, {.135, .18}, {.17, .195}}, 0xFCFCFA, .012);
            if (k > 0) { ln({{.2, .2}, {.29, .33}, {.31, .33 + .25 * k}}, 0x4CA64C, .02); for (int i = 0; i < 5; i++) { double a = 2 * PI * i / 5; ov(.31 + .05 * std::cos(a) * k, .36 + .25 * k + .05 * std::sin(a) * k, .034 * k, .034 * k, 0xF06C9B); } ov(.31, .36 + .25 * k, .025, .025, 0xFFD23F); } break; }
        case SNAKE: { const uint32_t C1 = 0x58B056; std::vector<Pt> q; for (int i = 0; i <= 9; i++) { double u = i / 9.; q.push_back({-.5 + .5 * u, .045 + .02 * std::fabs(std::sin(u * 9 + run))}); } double sw = .13 * k * std::sin(T * 3.2); for (int i = 1; i <= 8; i++) { double u = i / 8.; q.push_back({.17 * u * (1 - k) + (sw * std::sin(PI * u * .9) + .05 * std::sin(PI * u)) + .06 * u, .05 + u * (.05 + .55 * k)}); }
            Pt h = q.back(); ln(q, C1, .075); for (size_t i = 1; i < q.size(); i += 2) ov(q[i].x, q[i].y, .018, .018, 0xF6D94C); ov(h.x + .04, h.y + .015, .08, .055, C1); ov(h.x + .06, h.y + .035, .013, .016, EYE); if (std::fmod(T, .9) < .45) ln({{h.x + .12, h.y}, {h.x + .19, h.y + .005}}, 0xE0402F, .014); break; }
        case FROG: { const uint32_t C1 = 0x6CBF4B, C2 = 0x4E9A34; ln({{-.08, .1}, {-.19, .17}, {-.2, .025}, {-.06, .025}}, C2, .05); ov(0, .13 + .04 * k, .15 + .07 * k, .11 + .06 * k, C1); ov(.09, .23 + .08 * k, .11, .08, C1); ln({{.09, .1}, {.12, .025}, {.17, .025}}, C2, .04);
            for (double x : {.05, .14}) { ov(x, .31 + .08 * k, .038, .04, C1); ov(x + .008, .315 + .08 * k, .024, .026, 0xFCFCFA); ov(x + .014, .315 + .08 * k, .011, .014, EYE); } ln({{.04, .2 + .08 * k}, {.12, .19 + .08 * k}, {.19, .215 + .08 * k}}, C2, .014); break; }
        case DOOR: ln({{-.2, 0}, {-.2, .85}, {.2, .85}, {.2, 0}, {-.2, 0}}, 0x8A5A2E, .04); ln({{-.12, .47}, {-.12, .77}, {.12, .77}, {.12, .47}, {-.12, .47}}, 0x8A5A2E, .02); ln({{-.12, .08}, {-.12, .38}, {.12, .38}, {.12, .08}, {-.12, .08}}, 0x8A5A2E, .02); ov(-.15, .43, .02, .02, 0xF7C531); break;
        case UFO: ov(0, .22, .17, .16, 0xBDE7F4); ov(0, .23, .07, .085, 0x79D45A); for (double x : {-.028, .028}) ov(x, .24, .018, .027, EYE); ln({{0, .31}, {.02, .36}}, 0x79D45A, .014); ov(0, .1, .34, .085, 0x9AA7BA); ov(0, .065, .2, .035, 0x6F7D92); for (int i = 0; i < 4; i++) ov(-.21 + i * .14, .1, .022, .022, (int)(T * 5 + i) % 2 ? 0xFFD23F : 0xF0705A); break;
        case CLOUD: { const uint32_t C1 = 0x97A5B8; ov(-.19, .15, .15, .11, C1); ov(.19, .15, .15, .11, C1); ov(0, .22, .19, .16, C1); ov(0, .11, .28, .085, C1); for (double x : {-.03, .09}) ov(x, .2, .015, .02, EYE); ln({{-.07, .255}, {0, .235}}, EYE, .014); ln({{.06, .235}, {.13, .255}}, EYE, .014); ln({{-.01, .125}, {.03, .14}, {.07, .125}}, EYE, .014); break; }
        case BALLGAME: ov(0, .125, .125, .125, 0x24272C); ov(0, .125, .11, .11, 0xFCFCFA); ov(0, .125, .035, .035, 0x24272C); for (int i = 0; i < 5; i++) { double a = 2 * PI * i / 5 - run; ov(.082 * std::cos(a), .125 + .082 * std::sin(a), .021, .021, 0x24272C); } break;
        case TWIN: ov(0, .86, .115, .115, 0x3E8EDE); ln({{0, .745}, {0, .44}}, 0x3E8EDE, .062); ln({{0, .44}, {-.12, 0}}, 0x3E8EDE, .062); ln({{0, .44}, {.12, 0}}, 0x3E8EDE, .062); ln({{0, .7}, {-.2, .45}}, 0x3E8EDE, .062); ln({{0, .7}, {.2, .5}}, 0x3E8EDE, .062); break;
        case OOPS: { const uint32_t C1 = 0xB48AD8, C2 = 0x8A5DB5; double z = .03 * amp * std::sin(run); ln({{-.17, .28}, {-.27 - z, .03}}, C2, .05); ln({{-.04, .25}, {-.02 + z, .1}}, C2, .07); ln({{.12, .28}, {.23 - z, .03}}, C2, .035); ln({{-.2, .36}, {-.3, .45}, {-.27, .33}, {-.38, .4}}, C2, .03); ov(0, .32, .24, .11, C1); ln({{.15, .36}, {.13, .5}, {.21, .62}}, C1, .08); ov(.29, .64, .17, .075, C1); ln({{.17, .7}, {.12, .84}}, C1, .04);
            ov(.25, .7, .06, .065, 0xFCFCFA); ov(.265, .69, .02, .024, EYE); ov(.38, .67, .027, .03, 0xFCFCFA); ov(.385, .67, .011, .013, EYE); ln({{.33, .59}, {.44, .605}}, EYE, .013); for (double x : {.36, .41}) ln({{x, .595}, {x, .555}}, 0xFCFCFA, .025); break; }
        case SWIRL: { std::vector<Pt> q; for (int i = 0; i <= 60; i++) { double u = i / 60., a = u * 6 * PI - k; q.push_back({.3 * u * std::cos(a), .3 + .3 * u * std::sin(a)}); } ln(q, 0xF4F6F0, .02); break; }
        case SUN: for (int i = 0; i < 8; i++) { double a = PI * i / 4 + T * .5 * k; ln({{.17 * std::cos(a), .26 + .17 * std::sin(a)}, {.24 * std::cos(a), .26 + .24 * std::sin(a)}}, 0xFFC12E, .03); } ov(0, .26, .135, .135, 0xFFD23F); for (double x : {-.045, .045}) ov(x, .285, .014, .02, EYE); ln({{-.05, .225}, {0, .2}, {.05, .225}}, EYE, .014); break;
        case PONY: { const uint32_t C1 = 0xD39A66, C2 = 0x6B4226; legs(-.17, .16, .32, .05, C1); std::vector<Pt> q; for (int i = 0; i <= 6; i++) { double u = i / 6.; q.push_back({-.21 - .13 * u, .42 - .2 * u * u + .03 * std::sin(T * 8 + u * 3)}); } ln(q, C2, .06); ov(0, .38, .23, .12, C1); ln({{.16, .42}, {.25, .62}}, C1, .11); ov(.32, .64, .115, .065, C1); ln({{.24, .69}, {.25, .77}}, C1, .035); ln({{.2, .7}, {.14, .58}, {.09, .48}}, C2, .06); ov(.3, .665, .014, .018, EYE); ov(.41, .635, .01, .012, C2); break; }
        default: ln({{-.01, .05}, {-.01, 0}}, 0xF2A92B, .012); ln({{.02, .05}, {.02, 0}}, 0xF2A92B, .012); ov(0, .085, .055, .048, 0xFFD84A); ov(.045, .145, .038, .036, 0xFFD84A); ln({{.08, .145}, {.1, .14}}, 0xF2A92B, .02); ov(.055, .152, .007, .008, EYE); break; }    // a chick
        return o;
    }
    struct Fit { double s, cx, cy; };                    // how a drawing is made to fill the board
    static Fit fit(int b) {
        static Fit f[PONY + 1]; if (f[b].s == 0) { double l = 9, r = -9, t = -9, u = 9; for (auto& q : beast(b, 0, 0, 0, 0)) for (size_t i = 0; i < (q.oval ? 1 : q.p.size()); i++) { double rx = q.oval ? q.p[1].x : 0, ry = q.oval ? q.p[1].y : 0; l = std::min(l, q.p[i].x - rx); r = std::max(r, q.p[i].x + rx); u = std::min(u, q.p[i].y - ry); t = std::max(t, q.p[i].y + ry); }
            f[b] = {std::min({.82 / (r - l), .58 / (t - u), 1.6}), (l + r) / 2, (u + t) / 2}; }
        return f[b];
    }
    static Pt toBoard(int b, Pt q) { Fit f = fit(b); return {BX - (q.x - f.cx) * f.s, .9 + (q.y - f.cy) * f.s}; }                 // it looks towards him
    // the chalk lines up to the part p of the whole; returns where the chalk is
    static Pt chalk(int b, double p, std::vector<std::vector<Pt>>* out = 0, double k = 0) {
        std::vector<std::vector<Pt>> L; double all = 0;
        for (auto& z : beast(b, 0, 0, k, 0)) { std::vector<Pt> q; if (z.oval) for (int i = 0; i <= 22; i++) { double a = 2 * PI * i / 22; q.push_back(toBoard(b, {z.p[0].x + z.p[1].x * std::sin(a), z.p[0].y + z.p[1].y * std::cos(a)})); } else for (auto& e : z.p) q.push_back(toBoard(b, e));
            for (size_t i = 1; i < q.size(); i++) all += std::hypot(q[i].x - q[i-1].x, q[i].y - q[i-1].y) + .004; L.push_back(q); }
        double left = std::clamp(p, 0.0, 1.0) * all; Pt tip = L[0][0];
        for (auto& q : L) { std::vector<Pt> r{q[0]}; for (size_t i = 1; i < q.size() && left > 0; i++) { double n = std::hypot(q[i].x - q[i-1].x, q[i].y - q[i-1].y) + .004, u = std::min(1.0, left / n); tip = {q[i-1].x + (q[i].x - q[i-1].x) * u, q[i-1].y + (q[i].y - q[i-1].y) * u}; r.push_back(tip); left -= n; }
            if (out && r.size() > 1) out->push_back(r); if (left <= 0) break; }
        return tip;
    }
    double drawn() const { return (t - DRAW0) / (DRAW1 - DRAW0); }
    // the door leads to somewhere else on the screen
    void otherPlace(const World& w) {
        struct Way { intptr_t id; double x, y; }; std::vector<Way> away, all;
        for (int i = 0; i < 12; i++) { for (auto& q : segs(w)) if (q.r - q.l > 2.4 * H) all.push_back({q.id, rnd(q.l + .6 * H, q.r - 1.2 * H), q.y}); for (auto& m : w.mons) { double nx = rnd(m.work.l + .8 * H, m.work.r - 1.2 * H); all.push_back({0, nx, floorY(w, nx, m.work.b - 1)}); } }
        for (auto& c : all) if (std::hypot(c.x - x, c.y - y) > 5 * H) away.push_back(c);
        auto& v = away.empty() ? all : away; if (v.empty()) return; Way c = v[(size_t)(rnd() * v.size()) % v.size()];
        x = tx = c.x; y = c.y; attach(w, c.id ? TOP : FLOOR, c.id); dirS = 1; stage = x; manU = manV = 0;
    }
    void catStep(double dt) {                             // it only has eyes for the mouse
        double to = act < .8 ? 1.6 : act > homeT() - 1.4 ? .5 : std::clamp((mx - stage) / H * dirS, -2.1, 2.1), d = to - catU, up = (y - my) / H, was = catU;
        if (std::fabs(d) > .1) catU += std::clamp(d, -3.4 * dt, 3.4 * dt); catV += ((catU - was) / dt - catV) * std::min(1.0, dt * 12);
        if (catY <= 0 && act > 1 && act < homeT() - 1.6 && std::fabs(d) < .35) catVY = up > .5 && up < 4 ? 5.3 : up > -.3 && up <= .5 ? 2.2 : 0;
        if (catVY != 0 || catY > 0) { catVY -= 14 * dt; catY += catVY * dt; if (catY <= 0) catY = catVY = 0; }
    }
    void drawStep(double dt, const World& w) {
        if (t > LANDED + .4 && (act > 0 || bubble.empty())) { if (act == 0) dur = t + homeT() + .8 + 1; act += dt; if (var == CAT) catStep(dt); if (var == DOOR && act > 3.2 && !moved) { moved = true; otherPlace(w); } }          // waits until the line can be read
        double to = act > 0 ? manAt(act) : t < DRAW0 - .4 ? 0 : t < DRAW1 ? std::clamp(chalk(var, drawn(), 0).x - .3, 0.0, .8) : -.7, was = manU;
        manU += std::clamp(to - manU, -(act > 0 ? 9 : 1.7) * dt, (act > 0 ? 9 : 1.7) * dt); double v = (manU - was) / dt; manV += (v - manV) * std::min(1.0, dt * 14);
        x = stage + dirS * manU * H; phase += std::fabs(manU - was) * (std::fabs(manV) > 1.8 ? 5.5 : 5);
        if (var == TWIN) { past.push_back({t, body().lines}); while (past.size() > 1 && past[1].first < t - .22) past.erase(past.begin()); }
        bool away = act > 0 && (var == BALLGAME ? act < 2.6 || act > 4.9 : var == DOG ? act > 1.1 && act < 2.4 : var == HEN && std::fabs(manV) < .3 && act > 9 && act < 9.7);          // looks after the stick he threw
        face = dirS * (act > 0 && std::fabs(manV) > .5 && !(var == ELEPHANT || var == SWIRL || var == TWIN || (var == PIG && act > 7.5)) ? (manV > 0 ? 1 : -1) : act > 0 && !away && var != UFO && var != CLOUD && beastAt(act) < manU ? -1 : away ? -1 : 1);
    }
    Pt beastHead() const {
        static const Pt h[BEASTS] = {{.24, .37}, {.4, .66}, {.24, .48}, {.16, .42}, {.2, .42}, {.11, .23}, {.1, .6}, {.12, .24}, {0, .5}, {0, .25}, {0, .2}, {0, .1}, {0, .86}, {.29, .64}, {0, .3}};
        if (var == SWIRL) return {stage + dirS * BX * H - x, -.95 * H}; double u = beastAt(act), v = beastAt(act + .03) - beastAt(act - .03); Pt k = var == OOPS && act > 7 ? Pt{.32, .64} : h[var]; return {stage + dirS * (u + (v > .003 ? 1 : -1) * k.x) * H - x, -(k.y + airAt(act)) * H}; }
    // where the bubble comes from
    Pt voice(const Figure& f) const { return beastSays && st == DRAW ? beastHead() : Pt{f.hx, f.hy}; }

    // is it time for the next line, or will it be in "ahead" seconds?
    bool lineDue(int k, double ahead = 0) const {
        static const double AT[TALKS] = {2.4, 5.4, 4.1, 4.1, 4.4, 1.5, 9, 2.3, 99}, AGAIN[TALKS] = {8.4, 13.6, 12.6, 12.6, 10.4, 99, 99, LANDED, 99};   // on snow: after the jumps
        if (st == MUSIC) return (said == 0 && t + ahead > tuneAt()) || (var == CONCERT && said == 1 && t + ahead > 16.6);
        return (said == 0 && t + ahead > AT[k]) || (said == 1 && t + ahead > AGAIN[k] && dur - t > 3 && (st == DRAW || texts[k].size() > 1));
    }
    // ---- the modes: always here, on a visit now and then, or away while you work and here in the breaks (pomodoro) ----
    enum { HERE, VISITS, POMODORO };
    int mode = HERE, round = 1; bool onBreak = false, away = false, guest = false, hold = false;      // away: he is to go; guest: here for a moment only; hold: a film is on, so no visits
    double visitEvery = 1800, workFor = 1500, breakFor = 300, longFor = 900, left = 0, guestT = 0, breath = 0; int tricks = 0; bool party = false;
    std::wstring line; bool sayOn = false;                      // what he is to say as soon as he stands still
    static const int ROUNDS = 4;
    std::wstring pick(std::initializer_list<const wchar_t*> l) { return tr(l.begin()[(size_t)(rnd() * l.size()) % l.size()]); }
    bool longBreak() const { return onBreak && round == ROUNDS; }
    bool inDoor() const { return st == ENTER || st == LEAVE || st == GONE; }
    bool speaking() const { return sayOn && !bubble.empty() && (st == STAND || st == WAVE); }
    void setMode(int m, bool quiet = false) {                   // choosing the same one again starts it afresh
        bool was = away || st == GONE || st == LEAVE; mode = m; round = 1; onBreak = guest = party = false; line.clear();
        if (m == HERE) { away = false; if (was && !quiet) line = tr(L"Nå blir jeg her!"); return; }
        away = true; left = m == VISITS ? visitEvery * rnd(.7, 1.3) : workFor; wish = STAND; wishAny = false; eager = 0; greet = 0;
        if (!was) line = tr(m == VISITS ? L"Ha det! Jeg kommer innom av og til." : L"Lykke til! Vi ses i pausen.");
    }
    bool asked() const { return wish != STAND || wishAny || eager > 0 || greet; }
    bool free() const { return !asked() && line.empty() && !speaking() && plan != 3 && !seeking && (!playing(st) || resting) && (gr == TOP || gr == FLOOR) && !inDoor() && st != CHASE && st != SPLAT && st != CROUCH; }
    void modeStep(double dt, const World& w) {
        if (mode == HERE) { if (st == GONE) comeIn(w); return; }
        if (asked() && !onBreak && !guest && st != LEAVE) { guest = true; guestT = 0; tricks = 0; away = false; line.clear(); }            // called in from the menu or with the hotkey
        if (guest) {
            guestT += dt; breath -= dt;
            if (st == GONE) comeIn(w);
            else if (asked() || playing(st) || inDoor()) breath = 1.2;
            else if ((free() && breath < 0) || guestT > 180) {
                if (tricks > 0 && guestT < 60) { tricks--; askAny(); } else { guest = false; away = true; line = mode == VISITS ? pick({L"Ha det! Vi ses!", L"Nå må jeg videre!", L"Ha det bra så lenge!"}) : tr(L"Lykke til videre!"); }
            }
        }
        if (mode == VISITS) {
            if (guest) return;
            if ((left -= dt) > 0 || hold || idle > 60 || st != GONE) return;             // nobody there to say hello to: waits
            left = visitEvery * rnd(.7, 1.3); guest = true; guestT = 0; breath = 1.2; tricks = rnd() < .5 ? 1 : 2; away = false; line = pick({L"Hei hei!", L"Savnet du meg?", L"Jeg var i nabolaget!", L"Bare en liten tur innom!"});
        } else if ((left -= dt) <= 0) {
            if (onBreak) { round = round % ROUNDS + 1; onBreak = false; left = workFor; away = true; party = false; wish = STAND; wishAny = false; eager = 0; greet = 0; line = pick({L"Tilbake til jobb!", L"Pausen er over. Lykke til!"}); }
            else { onBreak = true; left = longBreak() ? longFor : breakFor; guest = away = false; party = longBreak(); breath = 1; line = party ? tr(L"Fire runder! Nå blir det kake!") : pick({L"Pause! Strekk på deg!", L"Pause! Hent deg noe å drikke!", L"Bra jobbet! Nå tar vi pause."}); }
        } else if (onBreak) {
            if (st == GONE) { comeIn(w); return; }
            if (!free()) breath = rnd(2, 5); else if ((breath -= dt) < 0 && left > 8) { if (party) ask(CAKE); else askAny(); party = false; }
        }
    }
    void comeIn(const World& w) {                               // a door on the screen where the mouse is
        struct Way { intptr_t id; double x, y; }; std::vector<Way> c; const Mon* m = monAt(w, mx, my); if (!m) return;
        for (int i = 0; i < 6; i++) { for (auto& q : segs(w)) if (q.r - q.l > 2.4 * H && monAt(w, (q.l + q.r) / 2, q.y) == m) c.push_back({q.id, rnd(q.l + .6 * H, q.r - 1.4 * H), q.y}); if (i % 2 && m->work.r - m->work.l > 3 * H) c.push_back({0, rnd(m->work.l + .8 * H, m->work.r - 1.4 * H), m->work.b}); }
        plan = 0; seeking = resting = false; lift = spin = 0; vx = vy = 0; bubble.clear(); coolMouse = std::max(coolMouse, 5.0); lad = 0; beastSays = false;
        if (c.empty()) { x = (m->work.l + m->work.r) / 2; y = m->work.t + .2 * H; fall("no-door"); return; }
        Way k = c[(size_t)(rnd() * c.size()) % c.size()]; x = tx = stage = k.x; y = k.y; face = faceS = dirS = 1; attach(w, k.id ? TOP : FLOOR, k.id); go(ENTER, 3.6);
    }
    void sayStep() {
        if (sayOn && !speaking()) sayOn = false;
        if (line.empty() || inDoor() || (gr != TOP && gr != FLOOR) || st == SPLAT || st == CROUCH || st == STUMBLE || st == SHOCK || greet) return;
        if (lift > .3) { fall("says"); return; }
        plan = 0; seeking = resting = beastSays = false; bubble = line; line.clear(); bubbleT = 0; bubbleDur = std::clamp(2.4 + .05 * bubble.size(), 3.0, 5.0); sayOn = true; coolMouse = std::max(coolMouse, 6.0); go(WAVE, bubbleDur + .3);
    }
    void leaveStep(const World& w) {
        double a, b; if (!away || inDoor() || !line.empty() || speaking() || (gr != TOP && gr != FLOOR) || st == SPLAT || st == CROUCH || st == STUMBLE || st == SHOCK || !span(w, a, b)) return;
        if (lift > .3) { fall("leaves"); return; }
        auto fits = [&](double d) { return x + d * .95 * H < b && x + d * .95 * H > a; };
        if (!fits(face) && fits(-face)) face = -face;
        plan = 0; seeking = resting = false; dirS = face; doorU = fits(face) ? .6 : 0; stage = x; go(LEAVE, 3.5);
    }
    double doorU = 0;                                           // how far from him the door is when he leaves
    double doorScale() const { return st == GONE ? 0 : st == ENTER ? ease((t - 1.15) / .45) : st == LEAVE ? 1 - ease((t - 1.75) / .4) : 1; }
    void doorStep(double dt) {
        double was = x; if (st == ENTER) x = stage + kf(t, {{1.5, 0}, {2.3, .6}}) * H; else x = stage + dirS * kf(t, {{1, 0}, {1.8, doorU}}) * H;
        phase += std::fabs(x - was) / H * 9; (void)dt;
    }
    // ---- the shock: lightning from the top of the screen when the charger is plugged in ----
    static constexpr double HIT = .45, LANDS = 1.15;            // when it strikes, and when he is down again
    double zapT = 0, skyY = 0;                                  // seconds left to find a moment for it; the top of the screen he is on
    bool zap() { if (away || inDoor() || greet || hold || st == SHOCK) return false; zapT = 15; return true; }
    void zapStep(double dt, const World& w) {                   // drops what he is doing; when he climbs or falls it waits until he stands on something
        if (zapT <= 0) return;
        zapT -= dt; if (away || inDoor() || greet || hold) { zapT = 0; return; }
        double a, b; if ((gr != TOP && gr != FLOOR) || st == SPLAT || st == CROUCH || st == STUMBLE || !span(w, a, b)) return;
        if (lift > .3) { fall("shock"); return; }
        int v = wishVar; zapT = 0; plan = 0; seeking = down = sayOn = false; eager = 0; coolMouse = std::max(coolMouse, 8.0); play(SHOCK); wishVar = v;      // what he was asked for comes afterwards
    }
    // how much his hair stands on end
    double hair() const { return st == SHOCK ? ease((t - HIT) / .08) * ease((dur - .3 - t) / .7) : 0; }
    // ---- the welcome: the first time ever he says hello and tells how to use him ----
    int greet = 0; double greetT = 0; Texts greetings;       // the next line (from 1); when all are said he waits a little, and then shows something himself
    void welcome(const Texts& t) { greetings = t; greet = t.empty() ? 0 : 1; wish = STAND; wishAny = false; wishVar = -1; eager = 0; }
    bool greetsNow() const { return greet > 1 && !bubble.empty() && (st == STAND || st == WAVE); }
    void greetStep(double dt, const World& w) {
        if (!greet) return;
        if (wish != STAND || wishAny || eager > 0) { greet = 0; bubbleT = std::max(bubbleT, bubbleDur - .25); return; }      // has understood it already
        int n = (int)greetings.size(); coolMouse = std::max(coolMouse, 3.0);
        if (greet > n) {
            if (greetsNow()) return;
            if (greet == n + 1) { greet++; greetT = 30; }
            if ((greetT -= dt) < 0) { greet = 0; if (st < BALLOONS || st >= BALLOONS + TALKS) ask(DRAW); }                // unless he is already showing something
            return;
        }
        if ((gr != TOP && gr != FLOOR) || st == SPLAT || st == CROUCH || st == STUMBLE || inDoor() || greetsNow()) return;
        if (lift > .5) { fall("welcome"); return; }
        plan = 0; seeking = false; beastSays = false; bubble = greetings[greet - 1]; bubbleT = 0; bubbleDur = std::clamp(2.6 + .07 * bubble.size(), 4.0, 6.5);
        for (auto& m : w.mons) if (m.full.l <= 0 && m.full.r > 0 && m.full.t <= 0 && m.full.b > 0 && greet > 1) face = x < m.full.r - 1.5 * H ? 1 : -1;       // towards the clock
        go(greet == 1 ? WAVE : STAND, bubbleDur + .3); greet++;
    }
    void talk(double dt) {
        bubbleT += dt; if (bubbleT > bubbleDur || eaten() > .97) bubble.clear();
        int k = st - BALLOONS;
        if (greetsNow() || speaking()) return;
        if (k < 0 || k >= TALKS) { bubbleT = std::max(bubbleT, bubbleDur - .25); return; }          // interrupted: it fades at once
        struct Say { double at; bool beast; const wchar_t* s; double dur; };
        static const std::vector<Say> SAY[BEASTS] = {{{2.2, true, L"Nøff! Nøff!", 1.7}}, {{.7, true, L"Trøøøt!", 1.7}}, {{.7, true, L"Voff!", 1.7}}, {{3.5, true, L"Klukk, klukk!", 1.7}},
            {{1.1, true, L"Mjau!", 1.7}, {5.6, false, L"Den vil bare ha musa di!", 2.8}}, {{3.6, true, L"Til deg!", 1.9}, {6.8, false, L"Å, så snilt!", 2.4}}, {{.5, true, L"Ssss!", 1.4}}, {{1.7, false, L"Visste du at frosker ikke k...", 2.2}, {4.9, false, L"Hei! Det var min snakkeb...", 2.2}, {7.8, true, L"Raaap!", 1.6}},
            {{5.9, false, L"Her er jeg!", 2}}, {{.9, true, L"Blipp blopp!", 1.6}, {7.8, false, L"Det kilte!", 1.7}}, {{5.7, false, L"Jeg trenger en sol!", 1.9}, {8.9, false, L"Mye bedre!", 2}}, {{3.4, false, L"Oi, oi, oi!", 1.8}, {6.6, false, L"MÅÅÅL!", 2}},
            {{6.3, false, L"Jeg er den ekte!", 1.8}, {8.2, true, L"Nei, JEG er den ekte!", 1.8}}, {{1, true, L"Hva har du GJORT?", 1.9}, {3, false, L"Kunst er vanskelig ...", 2}, {9.9, true, L"Så fin jeg er!", 1.5}}, {{3.8, true, L"Slipp meg ut!", 2.2}}};
        double at = st == DRAW && said >= 2 && said - 2 < (int)SAY[var].size() ? SAY[var][said - 2].at : 1e9; if (st == DRAW && var == BALLGAME && said == 3) at = goalT() + .1;
        if (st == DRAW && said >= 2 && act > at) {
            const Say& q = SAY[var][said - 2]; said++; beastSays = q.beast; bubble = tr(q.s); bubbleT = 0; bubbleDur = q.dur;
        } else if (st == DRAW && said < 2 && lineDue(k)) speak(k + said++);
        else if (st != DRAW && lineDue(k)) { said++; if (st == MUSIC && var == CONCERT && said == 1) { bubble = tr(L"Mmm! Tomat!"); bubbleT = 0; bubbleDur = 2.4; } else speak(k); if (st == SHOCK) dur = std::max(dur, t + bubbleDur + .3); if (st == MUSIC) dur = std::max(dur, t + bubbleDur + 1.3); }
    }
    bool rides(St s) const { return s == RUN || s == CAR || s == SKI || s == BOARD; }
    // ---- the deck: every movement is a card of its own, each dance and each drawing too, and all come once before any is repeated ----
    static int card(St s, int v = -1) { return s * 32 + v + 1; }
    static St cardS(int c) { return St(c / 32); }
    static int cardV(int c) { return c % 32 - 1; }
    static std::vector<int> fullBag() {
        std::vector<int> d; for (St s : {BALL, RUN, HOP, ROPE, SING, COOK, PLANE, BREAD, CAKE, WORK, READ, BALLOONS, CAR, SKI, BOARD, MAGIC, SLEEP, CLIMB}) d.push_back(card(s));
        for (int i = 0; i < DANCES; i++) d.push_back(card(DANCE, i)); for (int i = 0; i < TUNES; i++) d.push_back(card(MUSIC, i)); for (int i = 0; i < BEASTS; i++) d.push_back(card(DRAW, i)); return d;
    }
    void fillBag() { bag = fullBag(); std::shuffle(bag.begin(), bag.end(), rng); }
    static St family(St s) { return s == BREAD || s == CAKE ? COOK : s == BOARD ? SKI : s; }      // things that look alike do not follow each other
    St lastKind = STAND;
    // the place in the bag of the next card he can use, -1 if there is none. A kind there is so much of that the rest can only just keep it apart goes first
    template <class F> int nextCard(F ok) const {
        std::map<int, int> n; int all = 0, first = -1, other = -1; for (int c : bag) if (ok(cardS(c))) { n[family(cardS(c))]++; all++; }
        for (size_t i = 0; i < bag.size(); i++) if (ok(cardS(bag[i]))) {
            int k = family(cardS(bag[i])); if (first < 0) first = (int)i;
            if (k == lastKind) continue;
            if (n[k] > all / 2) return (int)i;
            if (other < 0) other = (int)i;
        }
        return other >= 0 ? other : first;
    }
    bool fitsHere(const World& w, St s, double a, double b) const {        // here, or on the floor if he goes there
        const Mon* m = monAt(w, x, y - 1); return std::max(b - a, m ? m->work.r - m->work.l : 0.0) >= 2 * room(s) * H + 4;
    }
    // what is left in the two bags, so he goes on where he was the next time he starts
    static std::string bagTag() { return "k" + std::to_string((int)STATES) + "." + std::to_string((int)BEASTS) + ","; }
    std::string packBags() const {
        std::string s = bagTag(); for (int b : bag) s += std::to_string(b) + ","; s += "-1"; for (int b : drawBag) s += "," + std::to_string(b); return s;
    }
    void unpackBags(const std::string& s) {                  // anything odd, or from a version with other activities: starts afresh
        if (s.rfind(bagTag(), 0) != 0) return;
        std::vector<int> b, left = fullBag(), d; bool second = false;
        for (size_t i = s.find(','); i != std::string::npos; i = s.find(',', i + 1)) {
            int v = std::atoi(s.c_str() + i + 1); if (v == -1) { second = true; continue; }
            if (second) { if (v < 0 || v >= BEASTS || std::find(d.begin(), d.end(), v) != d.end()) return; d.push_back(v); }
            else { auto f = std::find(left.begin(), left.end(), v); if (f == left.end()) return; left.erase(f); b.push_back(v); }
        }
        if (second) { bag = b; drawBag = d; }
    }
    bool planPlay(const World& w, double a, double b) {
        auto ok = [&](St s) { return s != CLIMB && !(shy() && (s == SLEEP || s == READ)) && fitsHere(w, s, a, b); };       // those he does anyway
        int i = nextCard(ok); if (i < 0) { fillBag(); i = nextCard(ok); } if (i < 0) return false;
        int c = bag[i]; bag.erase(bag.begin() + i); double m = room(cardS(c)) * H;
        if (b - a < 2 * m + 4) { ask(cardS(c), cardV(c)); go(STAND, 1); return true; }          // finds a better place first
        nextAct = cardS(c); wishVar = cardV(c); walkTo(std::clamp(x, a + m + 1, b - m - 1)); plan = 3; return true;
    }
    void ask(St s, int v = -1) { if (s == CHASE) { eager = 20; return; } wish = s; wishAny = false; wishVar = v; wishT = 20; seeks = 0; }
    void askAny() { wish = STAND; wishAny = true; wishVar = -1; wishT = 20; seeks = 0; }   // whatever he likes, but no nap
    int seeks = 0; bool seeking = false, through = false;        // on his way to a place with more room; jumping all the way down in front of the windows
    // it is too narrow here: the nearest window edge with room he can jump to, or else down on the floor
    bool seekRoom(const World& w, double a, double b, double m) {
        if (gr != TOP || ++seeks > 4) return false;
        double best = 1e9; intptr_t id = 0; double fx = 0;
        for (auto& s : segs(w)) {
            if (s.id == win || s.r - s.l < 2 * m + 4 || y - s.y > 3 * H || (s.id == missed && missedT > 0)) continue;
            double lo = s.l + .5 * H, hi = s.r - .5 * H, from = std::clamp(std::clamp(x, lo, hi), a + .2 * H, std::max(a + .2 * H, b - .2 * H)), nx = std::clamp(from, lo, hi), far_ = std::fabs(nx - from) + .3 * std::fabs(from - x) + .2 * std::fabs(s.y - y);
            if (std::fabs(nx - from) < 6 * H && far_ < best) { best = far_; id = s.id; fx = from; jx = nx; jy = s.y; }
        }
        if (!id) {
            const Mon* q = monAt(w, x, y); bool l = x - a < b - x; fx = l ? std::min(a + .25 * H, x) : std::max(b - .25 * H, x);
            jx = std::clamp(fx + (l ? -1.2 : 1.2) * H, q->work.l + .3 * H, q->work.r - .3 * H); jy = floorY(w, jx, y);
        }
        walkTo(fx); plan = 2; planId = id; seeking = true; wishT = 20; return true;
    }
    // up on a window, with the ladder if there is one that high: from the floor at once, from a window he jumps down first
    bool goClimb(const World& w, double a, double b) {
        auto sg = segs(w); if (gr == FLOOR) return planClimb(w, sg, a, b, true);
        const Mon* m = monAt(w, x, y); bool l = x - a < b - x; double fx = l ? std::min(a + .25 * H, x) : std::max(b - .25 * H, x), nx = std::clamp(fx + (l ? -1.2 : 1.2) * H, m->work.l + .3 * H, m->work.r - .3 * H);
        Sim t = *this; t.gr = FLOOR; t.win = 0; t.x = nx; t.y = floorY(w, nx, y); double c, d;
        if (!t.span(w, c, d) || !t.planClimb(w, sg, c, d, true)) return false;
        jx = nx; jy = t.y; walkTo(fx); plan = 2; planId = 0; down = true; return true;
    }
    void grantWish(const World& w, double dt) {              // as soon as he has both feet on the ground, and has found room for it
        if ((wish == STAND && !wishAny) || inDoor() || speaking() || !line.empty() || st == SHOCK) return;
        if ((wishT -= dt) < 0) { wish = STAND; wishAny = false; wishVar = -1; return; }
        double a, b;
        if ((gr != TOP && gr != FLOOR) || st == SPLAT || st == CROUCH || st == STUMBLE || !span(w, a, b)) return;
        if (lift > .5) { fall("asked"); return; }                // comes down from the balloons first
        if (wish == CLIMB) {
            if (st == WALK && (plan == 1 || plan == 4 || (plan == 2 && down))) return;            // on his way
            auto sg = segs(w); wishT = 40; if (goClimb(w, a, b) || planClimb(w, sg, a, b)) return;
            wish = STAND; line = tr(L"Her er det ingenting å klatre på!"); return;
        }
        if (wishAny) {                                           // the next one in the bag
            Sim t = *this; bool climbs = t.goClimb(w, a, b);        // is there anything to climb? If not that card waits
            auto fits = [&](St s) { return s != SLEEP && (s != CLIMB || climbs) && fitsHere(w, s, a, b); };
            int i = nextCard(fits); if (i < 0) { fillBag(); i = nextCard(fits); }
            wishAny = false; wishVar = -1; seeking = false; if (i < 0) return;
            wish = cardS(bag[i]); wishVar = cardV(bag[i]); bag.erase(bag.begin() + i);
            if (wish == CLIMB) { goClimb(w, a, b); things++; lastKind = CLIMB; wishVar = -1; wishT = 40; return; }
        } else if (seeking && st == WALK && plan == 2) return;
        double m = room(wish) * H; seeking = false;
        if (b - a < 2 * m + 4) { if (!seekRoom(w, a, b, m)) { wish = STAND; wishVar = -1; } return; }
        nextAct = wish; wish = STAND; walkTo(std::clamp(x, a + m + 1, b - m - 1)); plan = 3;
    }
    void play(St s) {
        lastKind = family(s); bored = 0; resting = false; things++; said = 0; bubble.clear(); pace = 1; beastSays = false; int v = wishVar; wishVar = -1;
        switch (s) {
        case BALL: go(s, 3.1 * 4); break;
        case RUN: tx = x; go(s, rnd(5, 9)); break;
        case HOP: go(s, .8 * 9); break;
        case ROPE: go(s, .62 * 18); break;
        case SING: go(s, rnd(8, 13)); break;
        case DANCE: do var = (int)(rnd() * DANCES) % DANCES; while (var == lastDance); if (v >= 0) var = v; lastDance = var; go(s, var == 5 ? 12.8 : 9.6); break;   // macarena: two whole rounds
        case COOK: go(s, 13); break;
        case BREAD: go(s, 15); break;
        case CAKE: go(s, 17); break;
        case WORK: go(s, 16); break;
        case READ: go(s, 17); break;
        case BALLOONS: go(s, 15); break;
        case CAR: tx = x; go(s, 21.5); break;
        case SKI: case BOARD: tx = x; go(s, 20.5); break;
        case MAGIC: go(s, 14); break;
        case SHOCK: go(s, 6); break;
        case MUSIC: { static const double T[TUNES] = {13, 14, 15, 15.5, 14.5, 13.5, 16, 13.5, 20.5}; do var = (int)(rnd() * TUNES) % TUNES; while (var == lastTune); if (v >= 0) var = v; lastTune = var; stage = x; dirS = face; go(s, T[var]); break; }
        case DRAW: { if (v < 0) { if (drawBag.empty()) { for (int i = 0; i < BEASTS; i++) drawBag.push_back(i); std::shuffle(drawBag.begin(), drawBag.end(), rng); if (drawBag.back() == lastBeast) std::swap(drawBag.back(), drawBag.front()); } v = drawBag.back(); drawBag.pop_back(); }
            var = lastBeast = v; moved = false; catU = 1.6; catV = catY = catVY = 0; past.clear();
            fin = (int)(rnd() * 6) % 6; stage = x; dirS = face; manU = manV = act = 0; go(s, 60); break; }       // the real length is known when the animal is loose
        case PLANE: var = face > 0 ? 1 : -1; go(s, 4.4 * 3); break;
        default: go(SLEEP, rnd(12, 25)); break;   // a nap
        }
    }

    void decide(const World& w) {
        plan = 0; down = false;
        double a, b; if (!span(w, a, b)) { fall("no-support"); return; }
        if (wish != STAND || wishAny) { go(STAND, .2); return; }      // has something to do already
        if (idle > sleepAfter) { go(SLEEP); return; }
        bool roam = idle > roamAfter && !shy(); auto sg = segs(w);
        if (bored > (roam ? boredAlone : boredBusy) && rnd() < .9 && planPlay(w, a, b)) return;
        if (climbEvery > 0 && sinceClimb > climbEvery && !away) { if (goClimb(w, a, b)) return; sinceClimb = climbEvery * .7; }      // nothing to climb: looks again later
        if (!roam && rnd() < calm) {                             // just being there
            double q = rnd();
            if (q < (gr == FLOOR ? .15 : .03) && planClimb(w, sg, a, b)) return;      // up on a window, where he can dangle his legs
            q = rnd(); if (rnd() < .3) face = -face;
            if (q < .28 && b - a > 2 * room(READ) * H + 4 && x > a + room(READ) * H && x < b - room(READ) * H) { bubble.clear(); go(READ, rnd(40, 100) * rest); resting = true; }
            else if (q < .5) go(SLEEP, rnd(40, 130) * rest);
            else if (q < .62) go(STAND, rnd(6, 16));
            else go(SIT, rnd(30, 90) * rest);
            return;
        }
        double r = rnd();
        double act = roam ? .85 : drive;
        if (r < act) {
            double q = rnd();
            if (gr == FLOOR && !roam) q = rnd(0, .6);
            bool top = gr == TOP;                            // from a window he would rather jump to the next one
            if (q < (top ? .2 : .35) && planClimb(w, sg, a, b)) return;
            if (q < (top ? .75 : .6) && planHop(w, sg, a, b)) return;
            if (q > .95) { go(WAVE, 1.6); return; }
            double lo = a + .4 * H, hi = b - .4 * H;
            if (hi > lo) { walkTo(std::clamp(x + (rnd() < .5 ? -1 : 1) * rnd(1.5, 9) * H, lo, hi)); return; }
        }
        if (r > .93) go(STAND, rnd(1.5, 4));
        else go(SIT, (roam ? rnd(3, 7) : rnd(8, 25)) * rest);
    }

    // did the mouse pass through him on its way from (px, py)? A quick one can be past him before the next look
    bool swept(double px, double py) const {
        bool lying = st == SLEEP; double w2 = (lying ? .6 : .32) * H, foot = y - lift * H, lo[2] = {x - w2, foot - (lying ? .5 : 1.05) * H}, hi[2] = {x + w2, foot + .1 * H}, p[2] = {px, py}, d[2] = {mx - px, my - py}, a = 0, b = 1;
        for (int i = 0; i < 2; i++) {
            if (std::fabs(d[i]) < 1e-9) { if (p[i] < lo[i] || p[i] > hi[i]) return false; continue; }
            double u = (lo[i] - p[i]) / d[i], v = (hi[i] - p[i]) / d[i]; a = std::max(a, std::min(u, v)); b = std::min(b, std::max(u, v));
        }
        return a <= b;
    }
    // ---- step ----
    void step(double dt, const World& w, double cx, double cy, double idleSec) {
        if (w.mons.empty() || dt <= 0) return;
        double pdt = std::min(dt, .04), k = H / 72;
        sinceClimb += dt; if (st == CLIMB || st == LADDER) { sinceClimb = 0; if (wish == CLIMB) wish = STAND; }
        clock += dt; t += dt; idle = idleSec; bored += dt;
        eager -= dt; coolMouse -= dt; coolKnock -= dt; ignoreT -= dt; missedT -= dt; if (ignoreT <= 0) ignore = 0;
        double wasX = haveMouse ? mx : cx, wasY = haveMouse ? my : cy;
        if (haveMouse) {
            double f = std::min(1.0, dt / .05);
            mvx += ((cx - mx) / dt - mvx) * f; mvy += ((cy - my) / dt - mvy) * f;
        }
        mx = cx; my = cy; haveMouse = true;
        double ms = std::hypot(mvx, mvy);

        skyY = monAt(w, x, y - 1)->full.t; modeStep(dt, w);
        if (st == GONE) { x = mx; y = my; gr = AIR; win = 0; bubble.clear(); return; }      // he is wherever the user is

        // follow the window he is on
        if (gr == TOP || gr == SIDE) {
            const Win* q = find(w, win);
            if (!q) fall("window-gone");
            else {
                double dl = q->r.l - last.l, dr = q->r.r - last.r, dy = q->r.t - last.t;
                bool moved = std::fabs(dl - dr) <= 2;
                double dx = moved ? dl : (gr == SIDE ? (side < 0 ? dl : dr) : 0);
                double f = std::min(1.0, dt / .05);
                wv += (std::hypot(dx, dy) / dt - wv) * f; wvx += (dx / dt - wvx) * f;
                last = q->r; x += dx; tx += dx; stage += dx; jx += 0; y = gr == TOP ? q->r.t : y + dy;
                double a, b;
                if (wv > fallSpeedLimit * k) fall("fast-move", std::clamp(wvx * .3, -9 * H, 9 * H), -2 * H);
                else if (gr == TOP && !span(w, a, b)) fall("no-room");
                else if (gr == SIDE) {
                    const Mon* m = monAt(w, x, y);
                    if (x < m->full.l || x > m->full.r) fall("no-room");
                    else if (!sideSeen(w, win, side, y)) fall("covered");             // another window came in front
                }
            }
        } else if (gr == RUNGS) {                             // the ladder slips if the window it leans on moves
            const Win* q = find(w, win);
            if (!q) fall("window-gone");
            else if (std::fabs(side < 0 ? q->r.l - last.l : q->r.r - last.r) > 4 || std::fabs(q->r.b - last.b) > 4 || !sideSeen(w, win, side, q->r.b)) fall("ladder", side * 2 * H, -H);
        } else if (gr == FLOOR) {
            double f = floorY(w, x, y - 1);
            if (y < f - 3) fall("floor-gone"); else y = f;
        }

        // pushed by the mouse
        bool grounded = gr == TOP || gr == SIDE || gr == FLOOR || gr == RUNGS;
        if (grounded && coolKnock <= 0 && ms > 700 * k && doorScale() > .5 && swept(wasX, wasY)) {
            coolKnock = 1; coolMouse = std::max(coolMouse, 6.0);
            double px = std::clamp(mvx * .45, -14 * H, 14 * H);
            y -= 2; fall("pushed", px, -6 * H);
        }
        greetStep(dt, w); zapStep(dt, w); sayStep(); leaveStep(w);
        // notices the mouse
        bool still = st == SIT || st == STAND || (st == WALK && plan == 0);
        if (eager > 0 && st != SHOCK && (gr == TOP || gr == FLOOR) && (still || st == WALK || st == WAVE || st == SLEEP || playing(st))) {      // drops what he is doing
            if (lift > .3) fall("eager"); else { bubbleT = std::max(bubbleT, bubbleDur - .25); plan = 0; go(CHASE); }
        } else if ((gr == TOP || gr == FLOOR) && still && coolMouse <= 0 && ms < 500 * k) {
            double dx = mx - x, up = y - my;
            bool hunt = catchMouse && calm < 1;
            if (hunt ? idle < 60 && reachable(w) : calm < 1 && idle < 4 && std::fabs(dx) < 4 * H && up > -.1 * H && up < 3 * H) {
                if (std::fabs(dx) > 3) face = dx > 0 ? 1 : -1;
                if (hunt) { plan = 0; go(CHASE); } else go(WAVE, 1.8);
                coolMouse = hunt ? mousePause * rnd(1, mousePause > 25 ? 1.2 : 2.4) : rnd(25, 60);
            }
        }

        grantWish(w, dt);
        switch (st) {
        case SIT: case STAND: case WAVE:
            if (t > dur) decide(w); break;
        case ENTER: doorStep(pdt); if (t > dur) go(STAND, .3); break;
        case LEAVE: doorStep(pdt); if (t > dur) { go(GONE); bubble.clear(); return; } break;
        case CROUCH: case SPLAT:
            if (t > dur) {
                if (st == SPLAT) go(CROUCH, .35);
                else if (rnd() < .5) go(STAND, rnd(.4, 1.2)); else decide(w);
            }
            break;
        case SLEEP:
            if (dur > 0 ? t > dur : idle < 1.5 && t > 1) go(CROUCH, .4);
            break;
        case WALK: {
            double sp = (runUp() ? 4.5 : 1.9) * H, d = tx - x;
            if (std::fabs(d) > 2) face = d > 0 ? 1 : -1;
            double s = std::min(std::fabs(d), sp * pdt); x += s * (d > 0 ? 1 : -1); phase += pdt * (runUp() ? 15 : 9);
            double a, b;
            if (!span(w, a, b)) { fall("no-room"); break; }
            if (plan != 3 && !runUp() && rnd() < pdt / 45) { go(STUMBLE, .45); break; }
            if (std::fabs(tx - x) < 1.5) arrive(w);
            break; }
        case STUMBLE:
            x += face * H * pdt;
            if (t > dur) { if (gr == TOP) fall("stumbled", face * 2 * H, -H); else go(SPLAT, 1.3); }
            break;
        case CLIMB: {
            const Win* q = find(w, win); if (!q) { fall("window-gone"); break; }
            face = -side; double up = (y - q->r.t) / H;               // pulls himself over the edge at the end
            y -= (y - .9 * H > q->r.b ? 9 : up < 1 ? 1.15 : 1.5) * H * pdt; if (up > 1) phase += pdt * 8;
            x = (side < 0 ? q->r.l : q->r.r) + side * (.13 - .28 * ease((.45 - (y - q->r.t) / H) / .45)) * H;
            if (y <= q->r.t) {
                y = q->r.t; gr = TOP; double a, b;
                if (!span(w, a, b)) { fall("no-room"); break; }
                walkTo(std::clamp(x - side * rnd(.6, 2.5) * H, a + .3 * H, std::max(a + .3 * H, b - .3 * H)));
            }
            break; }
        case LADDER: {
            face = -side; lad = std::min(1.0, t / 1.1);
            if (t < 1.5) break;
            y = std::max(ladEnd, y - 1.9 * H * pdt); phase += pdt * 8; x = ladX + (ladTx - ladX) * (ladY - y) / (ladY - ladTy);
            if (y <= ladEnd) { attach(w, SIDE, win); go(CLIMB); }
            break; }
        case CHASE: {
            double a, b; if (!span(w, a, b)) { fall("no-room"); break; }
            double goal = std::clamp(mx, a + .2 * H, std::max(a + .2 * H, b - .2 * H)), d = goal - x;
            if (std::fabs(d) > 3) { face = d > 0 ? 1 : -1; x += (d > 0 ? 1 : -1) * std::min(std::fabs(d), 5 * H * pdt); phase += pdt * 17; }
            double up = y - my;
            if (t > 8 || !hunting() || (eager <= 0 && !reachable(w))) { go(STAND, 1); break; }
            bool level = up > -.1 * H && up < (REACH + .15) * H;
            if (level && std::fabs(mx - x) < .3 * H) grab();
            else if (std::fabs(goal - x) < .3 * H || (!level && std::fabs(mx - x) < 1.5 * H)) { if (up < 16 * H) leap(); else go(STAND, 1); }
            break; }
        case HANG: {
            double ax = -mvx * .012 / k; swingV += ((-60 * swing) + ax * 60 - 3.5 * swingV) * pdt; swing += swingV * pdt;
            swing = std::clamp(swing, -1.2, 1.2);
            x = mx; y = my + REACH * H;
            if (t > dur || ms > 2600 * k || !hunting()) {
                eager = 0; coolMouse = std::max(coolMouse, rnd(40, 80)); coolKnock = 1;
                fall(ms > 2600 * k ? "shaken-off" : "let-go", std::clamp(mvx * .4, -12 * H, 12 * H), std::clamp(mvy * .3, -8 * H, 8 * H));
            }
            break; }
        case JUMP: case FALL: air(pdt, w); break;
        case BALL: case RUN: case HOP: case ROPE: case SING: case DANCE: case COOK: case PLANE: case BREAD: case CAKE: case WORK: case READ:
        case BALLOONS: case CAR: case SKI: case BOARD: case MAGIC: case SHOCK: case MUSIC: case DRAW: {
            double a, b, edge = st == CAR ? .75 : st == RUN || st == DRAW ? .3 : .45, m = (st == SHOCK ? -.2 : rides(st) || st == DRAW || st == MUSIC ? edge : room(st) * .9) * H; if (!span(w, a, b)) { fall("no-room"); break; }
            if (t > dur || x < a + m || x > b - m) { if (!resting) bored = 0; resting = false; go(STAND, rnd(1, 2.5)); break; }
            if (st == BALLOONS && t < 1) flyH = std::clamp((y - monAt(w, x, y - 1)->full.t) / H - 2.4, .4, 2.2);
            if (rides(st)) {
                double go = st == RUN ? 1 : std::clamp(std::min(t - (st == CAR ? 2.2 : 1), dur - t - 1.2), 0.0, 1.0);    // sets off and stops softly
                if (st != RUN) { double want = bubble.empty() && !lineDue(st - BALLOONS, .8) ? 1 : 0; pace += std::clamp(want - pace, -1.6 * pdt, 1.2 * pdt); go *= pace; }
                if (std::fabs(tx - x) < 2) {                 // turn and run the other way
                    double lo = a + m + .2 * H, hi = b - m - .2 * H; bool right = x < (lo + hi) / 2;
                    tx = right ? std::min(hi, x + rnd(3, 9) * H) : std::max(lo, x - rnd(3, 9) * H);
                }
                double d = tx - x; if (go > 0 && std::fabs(d) > 1) face = d > 0 ? 1 : -1;
                double sp = st == RUN ? 5 : go * 5.5 * std::min(1.0, .25 + std::fabs(d) / (1.2 * H));
                x += (d > 0 ? 1 : -1) * std::min(std::fabs(d), sp * H * pdt); phase += pdt * (st == RUN ? 16 : sp * 3);
            }
            if (st == DRAW) drawStep(pdt, w);
            if (st == MUSIC) tuneStep(pdt);
            if (st == PLANE) { double u = planeU(); face = u < 0 ? var : (planeAt(u).x < 0 ? -1 : 1); }
            break; }
        }
        if (st != LADDER && lad > 0) lad = std::max(0.0, lad - dt / .35);      // folds up behind him
        talk(dt);
        pose(dt);
    }
    void grab() { gr = MOUSE; win = 0; grabbing = false; swing = swingV = 0; go(HANG, rnd(3, 6)); if (eager > 0) eager = dur + 1; }

    void arrive(const World& w) {
        int pl = plan; plan = 0;
        if (pl == 3) { play(nextAct); return; }
        if (pl == 1) {
            const Win* q = find(w, planId);
            if (q) {
                double px = planSide < 0 ? q->r.l - .13 * H : q->r.r + .13 * H;
                if (std::fabs(px - x) < .3 * H && q->r.t < y - .5 * H && q->r.b >= y - 4.2 * H && sideSeen(w, planId, planSide, y)) {
                    side = planSide; attach(w, SIDE, planId); go(CLIMB); return;
                }
            }
        } else if (pl == 4) {
            const Win* q = find(w, planId);
            if (q && needsLadder(q->r) && sideSeen(w, planId, planSide, y) && std::fabs((planSide < 0 ? q->r.l - (.13 + LEAN) * H : q->r.r + (.13 + LEAN) * H) - x) < .3 * H) { raiseLadder(w, q->r); return; }
        } else if (pl == 2) {
            if (planId == 0) { bool all = seeking || down; down = false; jumpTo(jx, jy, 0); through = all; return; }
            for (auto& s : segs(w)) if (s.id == planId && jx >= s.l && jx <= s.r && std::fabs(s.y - jy) < 4) { jumpTo(jx, s.y, planId); return; }
        }
        if (rnd() < .5) go(SIT, (idle > roamAfter ? rnd(3, 6) : rnd(8, 25)) * rest); else decide(w);
    }

    void air(double dt, const World& w) {
        if (grabbing) vx += (std::clamp((mx - x) / timeTo(vy), -14 * H, 14 * H) - vx) * std::min(1.0, dt * 12);      // steers after the mouse
        double py = y; vy = std::min(vy + grav() * dt, 32 * H); x += vx * dt; y += vy * dt;
        const Mon* m = monAt(w, x, py); double lo = m->full.l, hi = m->full.r;
        if (x < lo + .15 * H || x > hi - .15 * H) {       // keep him on the screen
            bool other = false;
            for (auto& o : w.mons) if (&o != m && py >= o.full.t && py <= o.full.b) {
                if (x < lo + .15 * H && std::fabs(o.full.r - lo) < 2) other = true;
                if (x > hi - .15 * H && std::fabs(o.full.l - hi) < 2) other = true;
            }
            if (!other) { x = std::clamp(x, lo + .15 * H, hi - .15 * H); vx *= -.3; }
        }
        if (grabbing && std::hypot(mx - x, my - std::clamp(my, std::min(py, y) - REACH * H, std::max(py, y) - REACH * H)) < .35 * H) { grab(); return; }
        if (vy <= 0) return;
        if (st == JUMP && tooFar && y > targetY) {            // did not make it: catches the edge if he is close enough
            const Win* q = find(w, target); double sd = vx > 0 ? -1 : 1, px = q ? (sd < 0 ? q->r.l - .13 * H : q->r.r + .13 * H) : 0;
            if (q && std::fabs(q->r.t - targetY) < 4 && std::fabs(px - x) < .3 * H && y < q->r.t + 1.2 * H && y < q->r.b && sideSeen(w, target, (int)sd, y)) { x = px; vx = vy = 0; side = (int)sd; attach(w, SIDE, target); target = 0; ignore = 0; reason = "caught-edge"; go(CLIMB); return; }
            if (!q || y > targetY + 1.2 * H) { reason = "too-far"; falls++; missed = target; missedT = rnd(90, 180); target = 0; go(FALL); }
        }
        for (auto& s : segs(w)) {
            if (s.id == ignore || py > s.y + 1 || y < s.y || x < s.l || x > s.r) continue;
            if (grabbing && my > s.y - .1 * H) continue;           // dives past the edge, the mouse is further down
            if (grabbing && touches()) { grab(); return; }
            if (st == JUMP && through) continue;
            if (st == JUMP && target && s.id != target && y < targetY + .1 * H) continue;
            land(w, TOP, s.id, s.y); return;
        }
        double f = floorY(w, x, std::min(py, y));
        if (y >= f) { if (grabbing && touches()) { y = f; grab(); return; } land(w, FLOOR, 0, f); }
    }

    // ---- things he plays with (in H, up is positive, x forward unless noted) ----
    double pop() const { return std::clamp(std::min(t, dur - t) / .25, 0.0, 1.0); }   // things appear and vanish softly
    double ballUp(double& toss) const {      // four bounces, then a throw in the air
        double c = std::fmod(t, 3.1); toss = 0;
        if (c < 2.2) { double v = std::fabs(2 * std::fmod(c, .55) / .55 - 1); return .085 + .355 * (1 - (1 - v) * (1 - v)); }
        double u = (c - 2.2) / .9; toss = 4 * u * (1 - u); return .44 + toss;
    }
    double planeU() const { double c = std::fmod(t, 4.4); return c < .9 || c > 4.1 ? -1 : (c - .9) / 3.2; }
    Pt planeAt(double u) const {             // x to the right
        double a = 2 * PI * u;
        return {var * (1.9 * std::sin(a) + .3 * std::cos(a)), .95 + .5 * std::pow(std::max(0.0, std::sin(PI * u)), .6) + .05 * std::sin(3 * a)};
    }
    double cookLeft() const { return dur - t; }              // the last seconds he eats
    double flip() const { double c = std::fmod(t, 2.4); return c < 1.5 || cookLeft() < 3.4 ? 0 : (c - 1.5) / .9; }
    double canvasHalf() const { return st == DRAW ? 4.7 : st == PLANE ? 2.3 : st == MUSIC ? 3.1 : 1.5; }
    // pixels above his feet and in all; as long as the ladder is out the picture covers all of it
    double canvasTop() const { return st == BALLOONS ? 4.8 : st == DRAW || st == MUSIC ? 3 : st == SHOCK ? std::max(2.5, t < 1.2 ? (y - skyY) / H + .1 : 0) : UP; }
    double canvasUp() const { return lad > 0 ? y - ladTy + 2 * H : canvasTop() * H; }
    // tricks on skis and snowboard: -1 on the ground, 0-1 through the air; n counts them
    double trick(int& n) const { static const double J[4] = {1.8, 3.1, 10.4, 11.5}; for (n = 0; n < 4; n++) if (t >= J[n] && t < J[n] + .85) return (t - J[n]) / .85; return -1; }
    static double ease(double u) { u = std::clamp(u, 0.0, 1.0); return u * u * (3 - 2 * u); }
    double carOut() const { return ease((t - .3) / 1.6) * ease((dur - t) / .7); }
    double canvasHeight() const { return lad > 0 ? ladY - ladTy + (2 + DOWN) * H : (canvasTop() + DOWN) * H; }

    // ---- pose ----
    static void aim(double dx, double du, double& a, double& e) {            // arm angles that put the hand at (dx, du) from the shoulder
        double D = std::clamp(std::hypot(dx, du), .08, .385); a = std::atan2(dx, -du) - std::acos((.0361 + D * D - .04) / (.38 * D)); e = PI - std::acos(std::clamp((.0361 + .04 - D * D) / .076, -1.0, 1.0));
    }
    // ---- the orchestra: each one plays nicely at first, and then something happens ----
    static double span01(double a, double from, double to) { return std::clamp((a - from) / (to - from), 0.0, 1.0); }
    double tuneAt() const { static const double A[TUNES] = {9, 10.5, 11.6, 12, 11, 9, 7.9, 9.5, 13.4}; return A[var]; }     // when he says something about it
    // how far he is from where he began, in H towards the instrument
    double slideAt(double a) const {
        switch (var) {
        case GUITAR: return 1.3 * (1 - std::pow(1 - span01(a, 5.2, 7), 2));
        case DRUMS: return kf(a, {{6.95,0},{8.4,1.25},{8.95,1.25},{10.4,-1.0}});
        case BASS: return kf(a, {{7.0,0},{7.6,-.25}});
        case PIANO: return .85 * span01(a, 7.1, 7.85) + .6 * span01(a, dur - 1.1, dur - .5);
        case CONCERT: return kf(a, {{.1,0},{1.3,-1.1}});
        default: return 0; }
    }
    void tuneStep(double dt) {
        double v = slideAt(t + .01) - slideAt(t - .01); x = stage + dirS * slideAt(t) * H;
        if (var == DRUMS) { face = std::fabs(v) < .002 ? (t > 8.4 && t < 10.4 ? face : dirS) : v > 0 ? dirS : -dirS; phase += dt * 16; }
        if (var == CONCERT) { face = t < 1.3 ? -dirS : dirS; phase += std::fabs(v) * 50 * dt * 5; }
    }
    // the audience: hen, cat, dog and pig. How far each one has dozed off, and how high it is off the ground
    double dozing(int i) const { return ease((t - 5 - .7 * i) / .8) * (t < CLASH ? 1 : 0); }
    double petUp(int i) const {
        double in = span01(t, 1.1 + .45 * i, 1.55 + .45 * i), jump = span01(t, CLASH + .03 * i, CLASH + .85 + .05 * i), glad = ease((t - 14.4) / .4) * ease((dur - .6 - t) / .5);
        return 1.6 * in * (1 - in) + (4.4 + .5 * (i % 2)) * jump * (1 - jump) + .16 * glad * std::fabs(std::sin(t * 7 + i));
    }
    static constexpr double CLASH = 10.3, THROWN = 12, SPLASH = 12.55;
    Pt cymbal(double a) const {              // where it is when it has left the stand
        if (a < 7) { double u = span01(a, 6.5, 7); return {.8 + .12 * u, .88 - .71 * u * u + .5 * u * (1 - u)}; }
        return {kf(a, {{6.9,.9},{8.35,1.8},{8.5,1.8},{10.3,-1.4}}), .17};
    }
    double bellows(double a) const { double w = .16 + .07 * std::sin(a * 3.2); if (a > 5.4) w += (.375 - w) * ease((a - 5.4) / 1.2); if (a > 7) w += (.09 - w) * span01(a, 7, 7.1); if (a > 9.2) w += .05 * std::fabs(std::sin(a * 2)) * ease((a - 9.2) / .5); return w; }
    bool tuneOn(double a) const {            // is there music at this moment?
        switch (var) { case VIOLIN: return a > .7 && a < 6.9; case GUITAR: return a > .6 && a < 9.8; case CELLO: return a > .9 && a < dur - 1.6; case BASS: return (a > 1.2 && a < 6.3) || (a > 10.2 && a < 10.7); case PIANO: return a > 1.9 && a < 6.9; case TRUMPET: return a > 11.2 && a < dur - .8; case ACCORDION: return a > .6 && a < 5.6; case CONCERT: return a > 2.6 && a < 8.2; default: return false; }
    }
    double blow(double a) const { return std::max({ease((a - .9) / .2) * ease((1.9 - a) / .2) * .4, ease((a - 2.9) / .3) * ease((4.1 - a) / .2) * .7, ease((a - 4.7) / .8) * ease((6.7 - a) / .1)}); }      // into a trumpet that does not want to
    void tunePose(Pose& q, double& rate, double& up, double& turn) const {
        double A = .3, E = .3, B = -.3, F = .3, S = std::sin(t * 13);
        auto set = [&](std::initializer_list<double> l) { int i = 0; for (double v : l) q.v[i++] = v; };
        auto hold = [&](double le, double a, double u, double& p1, double& p2) { double v = u - .279; aim(a * std::cos(le) + v * std::sin(le), -a * std::sin(le) + v * std::cos(le), p1, p2); };      // along and up his body from the hip
        auto at = [&](double le, double hip, double a, double u, double& p1, double& p2) { aim(a - .279 * std::sin(le), u - hip - .279 * std::cos(le), p1, p2); };         // from the ground where he is
        auto stand = [&](double le) { set({0,.44,1,0,le, .15,.06,-.15,.06, A,E, B,F}); };
        auto sit = [&](double le) { set({0,.3,0,0,le, 1.35,1.3,1.25,1.25, A,E, B,F}); };
        auto cheer = [&] { up = .1 * std::fabs(std::sin(t * 7)); set({0,.44,1,0,-.06, .15,.06,-.15,.06, 2.15+.12*S,.15, -2.15-.12*S,-.15}); };
        rate = 25;
        switch (var) {
        case VIOLIN: {
            double le = -.04 + .07 * std::sin(t * 1.7); hold(le, .33, .285, B, F);
            if (t < 7) { double d = .11 + .17 * (.5 + .5 * std::sin(t * (t > 4.6 ? 9 : 4.6))); hold(le, .24 + .2 * d, .35 - .98 * d, A, E); rate = 35; stand(le); }
            else if (t < 8.6) { A = 2.3 + .1 * S; E = .3; stand(-.18); }                              // follows the bow with his eyes
            else { A = .9; E = 1.3 + .1 * std::sin(t * 4); stand(.02 * std::sin(t * 9)); } break; }
        case GUITAR: {
            bool down = t > 5.35 && t < 10; double le = t < 5.2 ? .08 + .16 * std::sin(t * 9) : down ? -.42 + .06 * std::sin(t * 9) : .12; rate = 32;
            hold(le, .1, t < 10 ? .05 + .06 * std::sin(t * (down ? 31 : 18)) : .04, A, E); hold(le, .31 + .035 * std::sin(t * (down ? 7 : 3)), .13, B, F);
            if (down) set({0,.22,1,0,le, .3,1.9,.12,1.7, A,E, B,F}); else { if (t < 5.2) up = .07 * std::pow(std::max(0.0, std::sin(t * 4.5)), 2); set({0,.42,1,0,le, .38,.25,-.38,.05, A,E, B,F}); }
            if (t > 5.1 && t < 5.5) up = 1.1 * span01(t, 5.1, 5.5) * (1 - span01(t, 5.1, 5.5)); break; }
        case DRUMS: {
            if (t < 6.5) { double ph = 6 * t + .55 * t * t, h1 = std::max(0.0, std::sin(ph)), h2 = std::max(0.0, -std::sin(ph)), le = .1 + .04 * std::sin(ph); bool crash = (int)(ph / (2 * PI)) % 4 == 3; rate = 50;
                at(le, .3, .22, .5 + .12 * h1, A, E); if (crash) at(le, .3, .33, .74 + .1 * h2, B, F); else at(le, .3, .3, .55 + .12 * h2, B, F); sit(le); }
            else if (t < 6.95) { A = 2.4; E = .2; B = 1.4; F = .3; sit(-.12); }
            else if (t < 10.45) { double s = std::sin(phase), c = std::cos(phase); rate = 35; if (t > 8.6 && t < 9.1) { double u = span01(t, 8.6, 9.1); up = 2.2 * u * (1 - u); set({0,.4,1,0,.1, 1.2,1.3,-.5,1.2, 2.4,.2, -2.2,-.2}); } else set({0,.44,1,0,.22, .9*s,.35+1.3*std::max(0.0,c), -.9*s,.35+1.3*std::max(0.0,-c), 1.5+.2*S,.1, 1.25-.2*S,.1}); }
            else if (t < 11.2) set({0,.3,1,0,.7, 1.0,1.7,.4,1.5, .5,.2, .3,.2});
            else { cheer(); q.v[11] = 2.45; q.v[12] = .1; } break; }
        case CELLO: {
            double le = .05 + .05 * std::sin(t * 1.3), d = .17 + .1 * std::sin(t * 2.1); at(le, .3, .34 - .97 * d, .35 + .03 * d, A, E); at(le, .3, .2, .74 + .05 * std::sin(t * 1.1), B, F);
            if (t > dur - 1.5) { A = .5; E = .4; le = -.2; } sit(le); break; }                        // looks up: has it stopped?
        case BASS: {
            double k = ease((t - .2) / .7); up = .25 * k; hold(0, .3, .16 + .05 * std::sin(t * 6.5), A, E); hold(0, .27, .42 + .07 * std::sin(t * 1.6), B, F);
            if (t < .2) stand(0); else if (t < .9) set({0,.44,1,0,.1, .9*(1-k)+.1,1.3*(1-k),-.1,.05, .4,.3, .8,.3});
            else if (t < 6.2) stand(.03 * std::sin(t * 3.2)); else if (t < 7.1) { rate = 35; at(-.1, .44, .3, .85, A, E); at(-.1, .44, .27, .95, B, F); stand(-.1 + .05 * std::sin(t * 30)); }
            else if (t < 7.6) { double u = span01(t, 7.1, 7.6); up = .25 * (1 - u); rate = 30; set({-1.52*u,.44-.35*u,1-u,0,0, .3,.2,-.2,.2, 2.4,.2, 2.0,.2}); }
            else if (t < dur - .7) { up = 0; double reach = ease((t - 9) / .5), pluck = std::sin(PI * span01(t, 10, 10.35)); set({-1.52,.09,0,0,0, .1+.15*std::max(0.0,std::sin(t*5)),.1,.02,.05, .2+1.3*reach-.35*pluck,.6*(1-reach)+.5*pluck, .1,.2}); }
            else up = 0;
            break; }
        case PIANO: {
            if (t < 1.5) { double b = std::sin(PI * span01(t, .3, 1.4)); A = .5 + .4 * b; E = 1.5; B = -.4 - .5 * b; F = -.3; stand(.55 * b); }
            else if (t < 7.05) { double le = .1 + .07 * std::sin(t * 2.2); at(le, .3, .33 + .05 * std::sin(t * 3), .47 + .06 * std::max(0.0, std::sin(t * 12)), A, E); at(le, .3, .33 - .04 * std::sin(t * 2.3), .47 + .06 * std::max(0.0, -std::sin(t * 12)), B, F); rate = 30; sit(le); }
            else if (t < 7.85) { double u = span01(t, 7.1, 7.85); up = .62 * u + 3.4 * u * (1 - u); rate = 40; set({0,.44,1,0,-.1, .9,.8,-.8,.6, 2.4+.3*std::sin(t*35),.2, -2.4+.3*std::sin(t*33),-.2}); }
            else if (t < dur - 1.1) { up = .62; double b = std::sin(PI * span01(t, 9.2, 10.4)); if (t < 8.7) { rate = 40; A = 1 + .1 * std::sin(t * 40); E = 1.8; B = .8 + .1 * std::sin(t * 37); F = 1.9; stand(.12 + .03 * std::sin(t * 40)); } else { A = .5 + .4 * b; E = 1.5; B = -.4 - .5 * b; F = -.3; stand(.95 * b); } }
            else { double u = span01(t, dur - 1.1, dur - .5); up = .62 * (1 - u) + 1.4 * u * (1 - u); set({0,u < 1 ? .4 : .34,1,0,u < 1 ? .1 : .3, .6,.8,-.3,.8, 2.1,.2, -2,-.2}); }
            break; }
        case TRUMPET: {
            double b = blow(t), le = -.03 - .22 * b + .05 * b * std::sin(t * 45); bool looks = (t > 2 && t < 2.8) || (t > 4.2 && t < 4.6); if (looks) le = .06; if (t > 11) le = -.1 + .08 * std::sin(t * 6);
            hold(le, .27, .345, A, E); hold(le, .35, .33, B, F); rate = 35;
            if (t > 6.7 && t < 11) { if (t < 7.6) { B = -1.6; F = -.4; stand(-.25); } else { B = -.7; F = 1.4; stand(.05); } A = .45; E = .5; } else if (looks) { A = .75; E = 1.25; B = .8; F = 1.1; stand(.12); }
            else { if (t > 11) up = .03 * std::fabs(std::sin(t * 6)); stand(le); } break; }
        case CONCERT: {
            if (t < 1.35) { double s = std::sin(phase), c = std::cos(phase); set({0,.44,1,0,.05, .5*s,.15+.75*std::max(0.0,c), -.5*s,.15+.75*std::max(0.0,-c), -.5*s,.35, .5*s,.35}); }
            else if (t < 2.5) { double b = std::sin(PI * span01(t, 1.4, 2.4)); A = .5 + .4 * b; E = 1.5; B = -.4 - .5 * b; F = -.3; stand(.8 * b); }
            else if (t < 8.3) { double le = -.04 + .08 * std::sin(t * 1.5), d = .11 + .17 * (.5 + .5 * std::sin(t * 3.4)); hold(le, .33, .285, B, F); hold(le, .24 + .2 * d, .35 - .98 * d, A, E); stand(le); }
            else if (t < 9.3) { A = -.75; E = 1.5; B = -.65; F = 1.45; set({0,.44,1,0,.06, .12,.05,-.12+.1*std::fabs(std::sin(t*9)),.1+.35*std::fabs(std::sin(t*9)), A,E, B,F}); }           // are they ASLEEP? Taps his foot
            else if (t < 11.1) { double shut = t < CLASH ? ease((t - CLASH + .1) / .1) : ease((CLASH + .5 - t) / .3), z = t > CLASH ? .02 * std::sin(t * 90) * ease((11 - t) / .6) : 0, le = -.16 * ease((t - 9.5) / .5) + .3 * shut; rate = 45; hold(le, .36 - .08 * shut + z, .24, A, E); hold(le, -.05 + .28 * shut + z, .24, B, F); if (shut < .5) { B = -.9; F = -.5; } stand(le); }
            else if (t < SPLASH) { up = .06 * std::fabs(std::sin(t * 9)); A = 1.3 + .1 * S; E = .3; B = -.4; F = .4; stand(-.2 + .03 * S); }                                                            // laughs and points
            else if (t < 13.1) { rate = 40; A = 1.1; E = -.4; B = -1.1; F = .4; stand(-.22 * ease((13 - t) / .4)); }
            else if (t < 14.6) { hold(0, .13, .37 + .03 * std::sin(t * 8), A, E); stand(.03); }                                                                   // tastes it
            else if (t < 16.6) { double b = std::sin(PI * span01(std::fmod(t - 14.6, 1), 0, .95)); A = .5 + .4 * b; E = 1.5; B = -.4 - .5 * b; F = -.3; stand(.8 * b); }
            else cheer();
            break; }
        default: {
            double w = bellows(t), le = .06 * std::sin(t * 3.2); if (t > 5.4 && t < 7) le = -.05 + .03 * std::sin(t * 50); hold(le, w, .15, A, E); hold(-le, w, .15, B, F); B = -B; F = -F; rate = 40;
            if (t > 7.05 && t < 8.9) { double u = span01(t, 7.05, 8.9); up = 5.6 * u * (1 - u); turn = -2 * PI * ease(u); set({0,.44,1,0,0, .4+.2*std::sin(t*20),.6,-.4-.2*std::sin(t*20),.6, A,E, B,F}); }
            else if (t >= 8.9 && t < 9.25) set({0,.27,1,0,.2, 1.15,1.95,.95,1.85, A,E, B,F});
            else set({0,.44,1,0,t > 9.25 ? .12*std::sin(t*4)*ease((dur-t)/2) : le, .2+.1*std::sin(t*3.2),.1,-.2+.1*std::sin(t*3.2),.1, A,E, B,F}); } }
    }
    void storyPose(Pose& q, double& rate, double& up, double& turn) const {
        double a = act, S = std::sin(t * 13), a1, e1;
        auto set = [&](std::initializer_list<double> l) { int i = 0; for (double v : l) q.v[i++] = v; };
        auto stand = [&](double a, double b, double c, double e) { set({0,.44,1,0,0, .13,.05,-.13,.05, a,b, c,e}); };
        auto cheer = [&] { up = .16 * std::fabs(std::sin(t * 8)); stand(2.5 + .2 * S, .2, -2.5 - .2 * S, -.2); };
        auto draws = [&](int b, double p) { rate = 40; Pt c = chalk(b, p); aim(c.x - manU, c.y - .72, a1, e1); set({0,.44,1,0,.02, .15,.08,-.15,.08, a1,e1, -.3,.4}); };
        auto run = [&] { rate = 35; double s = std::sin(t * 16), c = std::cos(t * 16); set({0,.44,1,0,.1, .9*s,.35+1.3*std::max(0.0,c), -.9*s,.35+1.3*std::max(0.0,-c), 2.4+.3*S,.3, -2.3-.3*S,-.3}); };
        switch (var) {
        case CAT: if (a > 2 && a < 8.5) { up = .02 * std::fabs(std::sin(t * 9)); set({0,.44,1,0,-.08, .15,.08,-.15,.08, 1.5+.06*S,.1, -.7,1.5}); } else stand(.3, .4, -.3, .3); break;       // points at it and laughs
        case SPIDER:
            if (a < .5) { rate = 30; stand(2.4 + .4 * S, .4, -2.4 - .4 * S, -.4); }
            else if (a < 1.15) { rate = 30; double u = (a - .5) / .65; up = 1.36 * u + 2 * u * (1 - u); set({0,.4,1,0,.15, 1.2,1.3,-.5,1.2, 2.6,.2, 2.2,.3}); }
            else if (a < 5.6) { up = 1.36; if (a < 4) set({.03*std::sin(t*40),.24,1,0,.35, 1.2,2.1,.9,2.0, 1.0,2.0, .8,2.1}); else set({0,.3,1,0,.45, .9,1.5,.6,1.4, .5,.5, .3,.6}); }                 // shivers, then peeps down
            else if (a < 6.3) { double u = (a - 5.6) / .7; up = 1.36 * (1 - u) + 1.2 * u * (1 - u); set({0,.44,1,0,0, .5,.6,-.2,.5, 2.2,.2, -2,-.2}); }
            else if (a < homeT()) set({0,.44,1,0,.12, .13,.05,-.13,.05, 1.5+.05*std::sin(t*3),.4, a > 7 ? .9 : -.3,a > 7 ? 1.6 : .3}); else stand(2.4 + .3 * S, .3, -.3, .3); break;
        case SNAKE: if (a > 1.4 && a < homeT() - .4) { double w = std::sin(a * 3.2 + 1); set({0,.44,1,0,.08*w, .15+.1*w,.1,-.15+.1*w,.1, 1.25,1.5+.12*std::sin(t*14), .95,1.75-.12*std::sin(t*14)}); up = fin % 2 ? .05 * std::fabs(std::sin(a * 3.2)) : -1; } else stand(.3, .4, -.3, .3); break;
        case FROG: if ((a > 1.7 && a < 3.4) || (a > 4.9 && a < 6.6)) stand(1.1 + .25 * std::sin(t * 6), .9, -.6, 1.3); else if ((a > 3.5 && a < 4.4) || (a > 6.7 && a < 7.8)) { rate = 25; stand(2.2 + .3 * S, .8, 1.6 - .3 * S, 1.2); } else stand(.35, 1.5, .2, 1.6); break;
        case DOOR: if (moved) { if (a > 5.8) stand(2.3 + .2 * S, .1, -2.3 - .2 * S, -.1); else stand(.3, .3, -.3, .3); } else if (a > 1.4) { double u = ease((a - 1.4) / .7); up = .45 * u + .8 * u * (1 - u); set({0,.4,1,0,.2, .9,1.1,-.3,.9, 1.6,.2, .8,.4}); } else stand(1.4, .2, -.3, .3); break;
        case UFO: { double u = a < 5 ? ease((a - 1.9) / 1.6) : 1 - ease((a - 6.5) / 1.1); up = 1.15 * u; if (u > .02) { rate = 25; turn = (a < 5 ? 1 : -1) * 1.6 * PI * u * (1 - u) + .2 * std::sin(t * 6) * u; set({0,.44,1,0,0, .5+.4*S,.6,-.5-.4*S,.6, 2.2+.4*S,.3, -2.2-.4*S,-.3}); } else if (a > 7.7) stand(1.7, 1.9, -.3, .3); else if (a > 1) stand(1.9, .5, -.3, .3); else stand(.3, .3, -.3, .3); break; }
        case CLOUD: if (a > 5.7 && a < 7.5) draws(SUN, (a - 5.8) / 1.6); else if (a > 8.4) cheer(); else { rate = 25; set({0,.4,1,0,.25, .2,.3,-.2,.3, 2.5,1.0, 2.2,1.3}); } break;         // arms over his head
        case BALLGAME:
            if (a > 1.6 && a < 2.5) { rate = 40; a < 1.95 ? set({0,.44,1,0,.1, -1.0,1.0,.15,.05, -.8,.3, .9,.4}) : set({0,.44,1,0,-.2, 1.5,.05,-.15,.05, 1.0,.4, -1.2,-.1}); }
            else if (a > 3.3 && a < 5) { rate = 25; stand(2.3, 2.0 + .1 * S, -2.3, -2.0 - .1 * S); }
            else if (fin % 2 && a > 7 && a < 7.5) { rate = 30; set({0,.44,1,0,-.05, a > 7.15 ? .9 : -.3,.1,-.1,.05, .6,.3, -.6,.3}); }
            else if (a > goalT() && a < 8.9) cheer(); else if (a > 5) set({0,.42,1,0,.2, .2,.2,-.2,.1, .5,.9, .4,1.0}); else stand(.3, .3, -.3, .3); break;
        case TWIN:
            if (a > 1.2 && a < 2.4) stand(2.4 + .45 * std::sin(t * 11), .3, -.3, .3); else if (a > 2.7 && a < 3.7) cheer(); else if (a > 3.9 && a < 4.7) set({0,.18,1,0,.3, 1.3,2.1,.7,2.0, 1.5,.1, 1.4,.1});
            else if (a > 4.8 && a < 6.2) { int b = (int)(a * 4) % 2; set({0,.42,1,0,b ? .12 : -.12, .35,.4,-.35,.2, b ? 2.6 : .9,.2, b ? -.9 : -2.6,-.2}); }
            else if (a > 6.2 && a < 9.8) { rate = 25; up = .03 * std::fabs(S); set({0,.44,1,0,.12, .2,.05,-.2,.05, 1.5+.12*S,.1, -.7,1.6}); }            // "I am the real one"
            else if (a > 10 && a < 10.9) { rate = 25; set({0,.44,1,0,.08, .25,.1,-.2,.05, 2.0,.15, -.4,.4}); } else stand(.3, .3, -.3, .3); break;
        case OOPS: if (a > 5.6 && a < 7.7) draws(PONY, (a - 5.7) / 1.9); else if (a > 4.3 && a < 5.6) { rate = 30; set({0,.44,1,0,.15, .35,.2,-.3,.1, 1.35+.4*std::sin(t*17),.2, -.6,.3}); } else if (a > 2.9 && a < 4) stand(.9, 1.5, -.9, -1.5); else if (a > 9 && a < 11.6) stand(1.7 + .3 * std::sin(t * 18), .9, 1.5 - .3 * std::sin(t * 18), 1.0); else stand(.35, 1.4, -.3, .3); break;     // shrugs, claps
        default:
            if (a < 2.1) { rate = 25; double s = std::sin(t * 15), c = std::cos(t * 15); set({0,.42,1,0,-.35, .55+.4*s,.3+.6*std::max(0.0,c), .45-.4*s,.3+.6*std::max(0.0,-c), 1.5,.15, 1.2,.2}); }         // tries to run away from the whirl
            else if (a < 2.9) { double u = (a - 2.1) / .8; up = .45 * u; turn = 2.4 * PI * u; set({0,.44,1,0,0, .4,.5,-.4,.5, 2.2,.2, -2.2,-.2}); }
            else if (a < 7.4) { if (a > 3.7 && a < 5.8) { rate = 25; stand(2.1 + .35 * std::sin(t * 16), .6, 1.9 - .35 * std::sin(t * 16), .7); } else run(); }
            else if (a < 8.1) { double u = (a - 7.4) / .7; up = .45 * (1 - u) + 2.2 * u * (1 - u); turn = -2 * PI * u; set({0,.36,1,0,.2, 1.1,1.6,.9,1.6, 1.5,.6, 1.3,.6}); }
            else if (a < 9) { rate = 40; set({0,.42,1,0,.18*std::sin(t*34), .25,.2,-.25,.2, .5+.5*std::sin(t*34),.2, -.5+.5*std::sin(t*34),-.2}); } else stand(.3, .4, -.3, .3); }
    }
    void pose(double dt) {
        double s = std::sin(phase), c = std::cos(phase), T = clock;
        Pose q; double rate = 14, up = -1, turn = 0;
        auto set = [&](std::initializer_list<double> l) { int i = 0; for (double v : l) q.v[i++] = v; };
        switch (st) {
        case STAND: if (greetsNow() && greet == 3) { set({0,.44,1,0,.08, .15,.05,-.13,.05, 1.0+.1*std::sin(t*5),.05, -.6,1.5}); break; }                  // points down at the clock
            if (greetsNow()) { set({0,.44,1,0,.03*std::sin(t*3), .14,.05,-.14,.05, 1.1+.3*std::sin(t*5),1.0, .5-.3*std::sin(t*5),1.2}); break; }
            set({0,.44,1,0, .02*std::sin(T*2), .12,.05,-.12,.05, .15,.12,-.18,.1}); break;
        case SIT:
            if (gr == TOP) set({0,.04,0,0, -.12+.03*std::sin(T*1.3), 1.42,1.35+.3*std::sin(T*2.6),1.36,1.3-.3*std::sin(T*2.6), -.55,.1,-.45,.1});
            else set({0,.05,0,0, -.25, 1.5,.02,1.9,1.35, -.75,.1,-.6,.1});
            break;
        case ENTER: case LEAVE: if (st == ENTER ? t < 1.4 || t > 2.3 : t < 1 || t > 1.85) break; set({0,.44,1,0,.06, .5*s,.15+.75*std::max(0.0,c), -.5*s,.15+.75*std::max(0.0,-c), -.5*s,.35, .5*s,.35}); break;
        case WALK: if (runUp()) { rate = 35; set({0,.44,1,0,.22, .9*s,.35+1.3*std::max(0.0,c), -.9*s,.35+1.3*std::max(0.0,-c), -1.0*s,1.4, 1.0*s,1.4}); break; }
            rate = 30; set({0,.44,1,0,.06, .5*s,.15+.75*std::max(0.0,c), -.5*s,.15+.75*std::max(0.0,-c), -.5*s,.35, .5*s,.35}); break;
        case CHASE: rate = 35; set({0,.44,1,0,.25, .85*s,.3+1.2*std::max(0.0,c), -.85*s,.3+1.2*std::max(0.0,-c), 1.9+.2*s,.3, 1.6-.2*s,.4}); break;
        case CLIMB: {
            double h = (y - last.t) / H, fw = ((side < 0 ? last.l : last.r) - x) * face / H, u = ease((.75 - h) / .65), hip = .36 - .06 * u, le = .12 + .4 * u;      // the edge, seen from his feet; u: on his way over it
            rate = 25; set({0,hip,0,0,le, 1.0+.45*s*(1-u)+.95*u,1.5+.45*u, 1.0-.45*s*(1-u)-.75*u,1.5-.9*u, 2.5-.4*s,.35, 2.5+.4*s,.35});
            double sx = .279 * std::sin(le), su = hip + .279 * std::cos(le);
            for (int i = 9; i < 13; i += 2) if (su - .19 * std::cos(q.v[i]) - .2 * std::cos(q.v[i] + q.v[i+1]) > h - .02) { rate = 40; aim(fw + (i == 9 ? .06 : .02) - sx, h + .01 - su, q.v[i], q.v[i+1]); }      // no higher than the edge: there the hands hold on
            break; }
        case LADDER:
            if (t < 1.5) { double u = std::min(1.0, t / 1.1); set({0,.44,1,0,-.1*u, .2,.1,-.2,.1, 1.3+1.0*u+.2*std::sin(t*14)*(1-u),.35, 1.0+1.0*u-.2*std::sin(t*14)*(1-u),.45}); }
            else { rate = 25; set({0,.38,0,0,.1, .85+.45*s,1.3, .85-.45*s,1.3, 2.3-.4*s,.4, 2.3+.4*s,.4}); }
            break;
        case JUMP: if (vy < 0) set({0,.44,0,0,.12, .5,.9,-.2,.7, 2.6,.2,2.2,.3}); else set({0,.44,0,0,.05, .7,.6,.1,.4, 1.9,.2,-1.7,.2}); break;
        case FALL: rate = 22; set({.45*std::sin(t*7),.44,0,0,0, .7+.5*std::sin(t*17),.7,-.5+.5*std::sin(t*15),.6, 2.3+.7*std::sin(t*21),.4,-2.3+.7*std::sin(t*19),-.4}); break;
        case SPLAT: rate = 25; set({1.5,.07,0,0,0, .1,.15,-.1,.1, 2.7,.3,2.2,.5}); break;
        case CROUCH: rate = 20; set({0,.3,1,0,.45, 1.15,1.95,.95,1.85, .5,.4,.2,.4}); break;
        case SLEEP: rate = 5; set({-1.52,.07,0,0,.02*std::sin(T*1.6), .05,.0,.55,1.1, .3,.9,2.7,.7}); break;
        case WAVE: set({0,.44,1,0,-.04, .12,.05,-.12,.05, 2.0,.75+.5*std::sin(t*12),-.18,.1}); break;
        case HANG: rate = 18; set({swing*face,.44,0,1,0, .15+.25*std::sin(T*5),.3,-.1-.25*std::sin(T*5),.4, PI,.0,PI-.1,.05}); break;
        case BALL: { rate = 30; double z, h = (ballUp(z) - .085) / .355; if (z > 0) set({0,.44,1,0,-.08, .2,.2+.2*z,-.2,.2, .55+1.5*z,.85-.4*z, .4+1.5*z,.8-.4*z});
            else set({0,.44,1,0,.12, .3,.35,-.15,.35, .35+.2*h,.5+.35*h, -.45,.4}); break; }
        case RUN: rate = 35; set({0,.44,1,0,.22, .9*s,.35+1.3*std::max(0.0,c), -.9*s,.35+1.3*std::max(0.0,-c), -1.0*s,1.4, 1.0*s,1.4}); break;
        case HOP: {                          // every third jump is a somersault
            rate = 30; int n = (int)(t / .8); double u = t / .8 - n, v = std::clamp((u - .2) / .65, 0.0, 1.0), j = 4 * v * (1 - v); bool som = n % 3 == 2;
            up = j * (som ? .6 : .36); if (som) turn = 2 * PI * v * v * (3 - 2 * v);
            if (v <= 0 || v >= 1) set({0,.3,1,0,.3, .9,1.5,.8,1.45, -.7,.2,-.9,.2});
            else if (som) set({0,.44,1,0,.35, 1.5,1.8,1.4,1.8, 1.2,.5,1.1,.5});
            else set({0,.44,1,0,0, .35,.6,-.35,.6, 2.6,.1,-2.6,-.1});
            break; }
        case ROPE: { rate = 35; double j = std::max(0.0, std::cos(2 * PI * t / .62)); up = .17 * j; set({0,.44,1,0,0, .1+.12*j,.12+.3*j,-.05+.12*j,.12+.3*j, .5,.75,-.5,-.75}); break; }
        case SING: set({0,.44,1,0,-.1+.1*std::sin(t*2.2), .16,.06,-.16,.06, 1.0,1.75, -1.2+.7*std::sin(t*1.1),-.3-.3*std::sin(t*2.2)}); break;
        case DANCE: {
            double b = t * PI / .5, sb = std::sin(b), hb = std::fabs(std::sin(b)); int beat = (int)(t / .5); bool odd = beat & 1; rate = 18;   // 120 beats a minute
            if (var == 0) {                  // disco
                face = beat / 8 % 2 ? -1 : 1;
                if (odd) set({0,.44,1,0,-.12, .45,.1,-.25,.45, 2.5,.05,-.6,-.9}); else set({0,.44,1,0,.15, .15,.4,-.4,.1, .55,-.6,-.6,-.9});
            } else if (var == 1)             // twist
                { rate = 30; double d = .5 + .5 * std::sin(t * .9); set({0,.44,1,0,-.1*sb, .55+.45*d+.25*sb,.9+.9*d,.2+.45*d-.25*sb,.9+.8*d, .5+.8*sb,1.3,.5-.8*sb,1.3}); }
            else if (var == 2) {             // can-can
                up = .06 * hb; double k = std::fabs(std::sin(b / 2));
                if (beat / 2 % 2) set({0,.44,1,0,-.12, 1.9*k,.9*(1-k),-.05,.05, 1.1,-1.9,-1.1,1.9}); else set({0,.44,1,0,-.12, -.05,.05,1.9*k,.9*(1-k), 1.1,-1.9,-1.1,1.9});
            } else if (var == 3) {           // robot
                rate = 45; static const double A[4][4] = {{1.57,1.57,-.2,0},{1.57,-1.57,-1.57,-1.57},{.2,0,-1.57,1.57},{2.6,-1.0,.5,1.57}};
                int n = beat % 4; face = beat / 4 % 2 ? -1 : 1; set({0,.44,1,0,n == 2 ? .2 : 0, n & 1 ? .5 : .1,n & 1 ? .8 : 0,-.1,0, A[n][0],A[n][1],A[n][2],A[n][3]});
            } else if (var == 5) {           // macarena, 16 beats: one arm at a time, then the hips and a jump round
                rate = 20; double m = t / .4; int n = (int)m % 16, turnNo = (int)m / 16; double u = m - (int)m, dip = .5 - .5 * std::cos(2 * PI * m);
                //                       rest       forward   palms up  shoulder  head      hip       behind
                static const double A[7][2] = {{-.1,.15},{1.5,.05},{1.85,.3},{1.0,2.5},{2.5,1.6},{-.35,1.3},{-.9,.6}};
                auto arm = [&](int k) { return A[std::clamp((n - k + 2) / 2, 0, 6)]; };
                const double *a0 = arm(0), *a1 = arm(1); double wig = n >= 12 && n < 15 ? std::sin(2 * PI * m) : 0;
                bool jump = n == 15; if (jump) up = .22 * 4 * u * (1 - u);
                face = (turnNo + (jump && u > .4)) % 2 ? -1 : 1;
                set({0,.44,1,0,.3*wig, .14+.12*dip+.35*std::fabs(wig),.08+.25*dip+.6*std::fabs(wig),-.14+.12*dip+.2*wig,.08+.25*dip+.3*std::fabs(wig), a0[0],a0[1],a1[0],a1[1]});
            } else {                         // halling: kicks close to the floor, then a leap with a turn
                double z = std::fmod(t, 3.2); rate = 26;
                if (z < 2) { up = .05 * hb; double lo = 1.35; if (odd) set({0,.17,0,0,-.05, 1.45,.1,lo,2.35, .9,1.4,1.1,1.2}); else set({0,.17,0,0,-.05, lo,2.35,1.45,.1, .9,1.4,1.1,1.2}); }
                else { double v = std::clamp((z - 2.2) / .75, 0.0, 1.0); up = 2.2 * v * (1 - v); turn = -2 * PI * v * v * (3 - 2 * v);
                    if (v > 0 && v < 1) set({0,.44,1,0,.1, 1.7,.1,-.2,1.2, 1.6,.2,-1.4,-.2}); else set({0,.3,1,0,.3, .9,1.5,.8,1.45, -.6,.2,-.8,.2}); }
            }
            break; }
        case COOK: { double f = flip();
            if (cookLeft() < 3.4) set({0,.44,1,0,-.05, .15,.08,-.15,.08, 1.05+.1*std::sin(t*9),1.75, -.3,.6});
            else set({0,.44,1,0,.1, .15,.1,-.15,.1, .4+(f > 0 ? .55*std::exp(-14*f) : .05*std::sin(t*5)),.75, f > 0 ? -.9 : -.35,.7});
            break; }
        case PLANE: { rate = 22; double z = std::fmod(t, 4.4);
            if (z < .5) set({0,.44,1,0,0, .15,.05,-.15,.05, 1.9,.6,-.2,.2});
            else if (z < .8) set({0,.44,1,0,-.25, .35,.2,-.3,.1, -2.6,-.9,.9,.2});    // takes aim
            else if (z < 1.3) set({0,.44,1,0,.25, .5,.4,-.45,.1, 1.9,.2,-.7,.2});
            else if (z < 3.7) set({0,.44,1,0,-.1, .12,.05,-.12,.05, .3,1.9,-.2,.1});   // looks after it
            else set({0,.44,1,0,.05, .2,.15,-.2,.1, 2.1,.3,1.7,.3});
            break; }
        case BREAD:
            if (t < 5) { double k = std::sin(t * 7); set({0,.44,1,0,.32+.08*k, .3,.25,-.2,.15, .75+.12*k,.35, .9+.12*k,.3}); }          // kneads
            else if (t < 10) set({0,.44,1,0,.05+.03*std::sin(t*2), .12,.05,-.12+.1*std::fabs(std::sin(t*6)),.1+.35*std::fabs(std::sin(t*6)), -.5,1.9, -.45,1.8});   // waits, taps his foot
            else if (t < 11) set({0,.44,1,0,.25, .3,.3,-.2,.2, .95,.35, 1.0,.3});
            else set({0,.44,1,0,-.04, .15,.08,-.15,.08, 1.05+.1*std::sin(t*9),1.75, -.4,.7});                                             // tastes it
            break;
        case CAKE:
            if (t < 11.5) { rate = 18; double k = std::sin(t * 5); set({0,.44,1,0,.14, .22,.12,-.18,.1, .75+.055*t+.08*k,.25, .6,.9}); }
            else { up = .1 * std::fabs(std::sin(t * 6)); set({0,.44,1,0,-.08, .25,.1,-.25,.1, 2.6+.2*std::sin(t*12),.1, -2.6+.2*std::sin(t*12),-.1}); }        // ta-da
            break;
        case WORK: { double z = dur - t;
            if (z < 1.8) set({0,.24,0,0,-.22, 1.5,1.5,1.4,1.4, 2.7,.2,-2.7,-.2});                                                        // done, stretches
            else if (t > 7 && t < 9.4) set({0,.24,0,0,-.05, 1.5,1.5,1.4,1.4, 1.05,1.75, 1.1,.15});                                       // coffee
            else { rate = 30; set({0,.24,0,0,.14+.02*std::sin(t*1.5), 1.5,1.5,1.4,1.4, 1.12+.05*std::sin(t*23),.1+.1*std::sin(t*31), 1.2+.05*std::sin(t*27),.1+.1*std::sin(t*19)}); }
            break; }
        case READ: { double turning = std::fmod(t, 3.4) > 2.7 ? .35 : 0;
            if (gr == TOP) set({0,.04,0,0, .02+.03*std::sin(t*.9), 1.42,1.35+.2*std::sin(t*2),1.36,1.3-.2*std::sin(t*2), .85+turning,.75, .8,.8});
            else set({0,.05,0,0, -.06+.03*std::sin(t*.9), 1.5,.02,2.2,1.75, .85+turning,.75, .8,.8});
            break; }
        case BALLOONS: { double e = ease((t - 1.4) / 2.6) * ease((dur - .7 - t) / 2.6); up = e * (flyH + .12 * std::sin(t * 2.1)); rate = 16; double w1 = std::sin(t * 4), w2 = std::sin(t * 4 + 1.4);
            if (e < .03) set({0,.44,1,0,-.05, .15,.05+.25*std::fabs(w1),-.15,.05, 2.95,.05, 2.4+.4*std::sin(t*9),.3});
            else set({.13*std::sin(t*1.5),.44,0,0,0, .35+.45*w1,.6+.2*w2,-.2-.45*w1,.6-.2*w2, 2.95,.05, 2.1+.55*std::sin(t*8),.35}); break; }
        case CAR: { double k = ease(t / 1.9);
            if (t < 2) set({0,.44,1,0,.75-.8*k, .5-.3*k,.7-.6*k,-.1,.3-.2*k, .7+1.0*k+.08*std::sin(t*16)*(1-k),.15, .8+1.0*k,.15});     // heaves it up from the ground
            else if (dur - t < .8) set({0,.44,1,0,0, .12,.05,-.12,.05, .4,.3,-.3,.2});
            else { rate = 20; double j = .012 * std::sin(phase * 2.3); bool wave = !bubble.empty() && bubbleT > .5 && bubbleT < 2; set({0,.3+j,0,0,-.08, 1.35,.3,1.25,.3, 1.15+.06*std::sin(t*3),.25, wave ? 2.5+.4*std::sin(t*11) : 1.1,wave ? .3 : .3}); }
            break; }
        case SKI: { int n; double v = trick(n); rate = 24;
            if (v >= 0) { bool flip = n & 1; up = (flip ? .55 : .5) * 4 * v * (1 - v); if (flip) { turn = -2 * PI * ease(v); set({0,.4,1,0,.3, .9,1.3,.8,1.3, 1.6,.3,-1.4,-.2}); } else set({0,.44,1,0,.1, .95,.2,-.75,.2, 1.9,.2,-1.7,-.2}); }
            else { double p = std::sin(phase * .45); set({0,.38,1,0,.3+.08*p, .72,.95,.6,.95, .75+.75*p,.35, .65+.75*p,.35}); }
            break; }
        case BOARD: { int n; double v = trick(n); rate = 24;
            if (v >= 0) { up = .55 * 4 * v * (1 - v); turn = (n & 1 ? -2 : 2) * PI * ease(v); set({0,.36,1,0,.1, .95,1.3,-.95,-1.3, 2.0,.2,-2.0,-.2}); }
            else { double p = std::sin(t * 3.2); set({.08*p,.36,1,0,.1+.08*p, .7+.08*p,.7,-.7+.08*p,-.7, 1.35+.25*p,.2,-1.35+.25*p,-.2}); }
            break; }
        case DRAW: {
            auto reach = [&](Pt to, double& a, double& e) { double dx = to.x - manU, du = to.y - .72, D = std::clamp(std::hypot(dx, du), .08, .385); a = std::atan2(dx, -du) - std::acos((.0361 + D * D - .04) / (.38 * D)); e = PI - std::acos(std::clamp((.0361 + .04 - D * D) / .076, -1.0, 1.0)); };
            double sp = std::fabs(manV), k = ease(t / 1.6), u, sn = std::sin(phase), cs = std::cos(phase), a1 = .3, e1 = .2;
            if (act <= 0) {
                if (t < 1.7) { set({0,.44,1,0,.75-.8*k, .5-.3*k,.7-.6*k,-.1,.3-.2*k, .7+1.0*k+.08*std::sin(t*16)*(1-k),.15, .8+1.0*k,.15}); break; }
                if (t > DRAW0 - .3 && t < DRAW1) { rate = 40; reach(chalk(var, drawn()), a1, e1); }
                else if (t >= DRAW1 && t < WAKE) { a1 = -.5; e1 = .9; }
                else if (t >= WAKE) { a1 = 2.5 + .2 * std::sin(t * 13); e1 = .3; if (t < WAKE + .35) up = .25 * std::sin(PI * (t - WAKE) / .35); }
                if (sp > .3) set({0,.44,1,0,.03, .42*sn,.12+.6*std::max(0.0,cs), -.42*sn,.12+.6*std::max(0.0,-cs), a1,e1, t >= WAKE ? -2.4 : -.3,.3});
                else set({0,.44,1,0,t >= WAKE ? -.1 : .02, .13,.05,-.13,.05, a1,e1, t >= WAKE ? -2.4+.2*std::sin(t*12) : -.3,.4});
                break; }
            auto stand = [&](double a, double b, double c, double e) { set({0,.44,1,0,0, .13,.05,-.13,.05, a,b, c,e}); };
            if (jumps(act, u)) { rate = 30; up = 3.2 * u * (1 - u); set({0,.4,1,0,.15, 1.2,1.3,-.5,1.2, 2.6,.2,2.2,.3}); break; }
            if (var == PIG && fin % 3 == 0 && act > 7.65 && act < 10.2) { rate = 18; up = act < 8.1 ? 1.4 * (act - 7.65) * (8.1 - act) / .2 : 0; set({-1.5,.07,0,0,0, .1,.1,.5,.9, .3+.3*std::sin(t*5),.3,2.6,.4}); break; }                     // knocked over
            if (sp > 1.8 && var != SPIDER && var != SWIRL && var != DOOR) { rate = 35; set({0,.44,1,0,.22, .9*sn,.35+1.3*std::max(0.0,cs), -.9*sn,.35+1.3*std::max(0.0,-cs), 2.7+.25*std::sin(t*15),.25, 2.3-.25*std::sin(t*14),.3}); break; }
            if (sp > .3 && var != ELEPHANT && var != SPIDER && var != SWIRL && !(var == DOOR && act > 1.4 && !moved) && !(var == CLOUD && act > 5.7 && act < 7.5) && !(var == OOPS && act > 4 && act < 7.7) && !(var == BALLGAME && act > 1.7 && act < 2.6) && !(var == TWIN && act > 9)) { rate = 30; set({0,.44,1,0,.06, .5*sn,.15+.75*std::max(0.0,cs), -.5*sn,.15+.75*std::max(0.0,-cs), -.5*sn,.35, .5*sn,.35}); break; }
            if (var >= CAT) { storyPose(q, rate, up, turn); break; }
            if (var == PIG) {
                if (fin % 3 == 1 && act > 7.7 && act < homeT()) set({0,.2,1,0,.55, 1.35,2.1,.5,1.9, .75+.18*std::sin(t*8),.3, -.4,.3});
                else if (fin % 3 == 2 && act > 7.4 && act < 9.2) { rate = 30; set({0,.44,1,0,.15, .35,.2,-.3,.1, 1.35+.4*std::sin(t*17),.2, -.6,.3}); }
                else stand(act > 9.2 ? 2.4 : .3, .4, act > 9.2 ? -2.4 : -.3, act > 9.2 ? -.3 : .3);
            } else if (var == ELEPHANT) {
                double w = spray(); bool third = act > 5.9 && act < 9.2;
                if (third && fin % 2 == 0) stand(1.35, 1.35, -.7, .9);                                                                  // under the umbrella
                else if (third) { up = .04 * std::fabs(std::sin(t * 6)); stand(2.5 + .25 * std::sin(t * 12), .9, -2.4 + .25 * std::sin(t * 12), -.9); }      // makes a shower of it
                else if (w > 0) { rate = 22; set({0,.42,1,0,-.22, .35,.3,-.35,.1, 1.7+.5*std::sin(t*19),.5, 1.3+.5*std::sin(t*17),.6}); }
                else if ((act > 3.3 && act < 4) || (act > 5.5 && act <= 5.9)) { rate = 40; set({0,.4,1,0,.2*std::sin(t*34), .25,.2,-.25,.2, .5+.5*std::sin(t*34),.2,-.5+.5*std::sin(t*34),-.2}); }    // shakes it off
                else stand(.3, .4, -.3, .3);
            } else if (var == DOG) {
                double j = act < 3 ? act - 1.1 : act - 4.3;
                if (j > 0 && j < .75) { rate = 30; j < .35 ? set({0,.44,1,0,-.2, .2,.05,-.3,.1, -2.3,-.3, .9,.2}) : set({0,.44,1,0,.3, .45,.3,-.35,.1, 1.5,.1, -.6,.2}); }
                else if (act > 3.6 && act < 4.3) set({0,.36,1,0,.45, .7,1.2,-.1,.9, .7,.2, -.3,.3});
                else if (act > 6.9 && act < 8.3) { up = .16 * std::fabs(std::sin(t * 8)); stand(2.5 + .2 * std::sin(t * 13), .2, -2.5 - .2 * std::sin(t * 13), -.2); }
                else if (act > 8.3 && act < homeT()) set({0,.2,1,0,.5, 1.35,2.1,.5,1.9, .85+.18*std::sin(t*8),.3, -.4,.3});
                else stand(.4, .3, -.3, .3);
            } else {
                if (act > 5.3 && act < 7.1) set({0,.17,1,0,.4, 1.35,2.2,.6,2.0, .6,1.0, .3,1.2});
                else if (act > 7.1 && act < 7.8) { up = .5 * std::max(0.0, std::sin(PI * (act - 7.1) / .5)); stand(2.6, .2, -2.6, -.2); }
                else stand(act > 11 ? 2.4 + .4 * std::sin(t * 11) : .2, .3, -.2, .3);
            }
            break; }
        case MAGIC:
            if (t < 3.2) set({0,.44,1,0,.08, .15,.08,-.15,.08, .95+.3*std::sin(t*7),.25, -.5,.8});
            else { double k = std::fabs(std::sin(t * 4)); if (t < 5.5) up = .08 * k; set({0,.44,1,0,-.08, .18,.1,-.18,.1, 2.3+.12*std::sin(t*5),.1, -1.5-.1*std::sin(t*5),-.25}); }
            break;
        case SHOCK:
            if (t < HIT) set({0,.44,1,0,-.06, .12,.05,-.12,.05, .5,1.2,-.3,.3});                                        // feels something in the air
            else if (t < LANDS) { rate = 45; double u = (t - HIT) / (LANDS - HIT), z = std::sin(t * 70); up = 2.2 * u * (1 - u); set({.06*z,.44,1,0,-.12, .75+.1*z,.15,-.75+.1*z,-.15, 2.1+.12*z,.2, -2.1+.12*z,-.2}); }
            else if (t < LANDS + .3) { rate = 25; set({0,.3,1,0,.45, 1.15,1.95,.95,1.85, .9,.6,-.9,-.6}); }
            else if (t < dur - .8) { rate = 20; double a1, e1, a2, e2, z = std::sin(t * 13); aim(-.24 - .03 * z, -.25 + .05 * z, a1, e1); aim(-.22 + .03 * z, -.27 - .05 * z, a2, e2); up = .035 * std::fabs(std::sin(t * 6.5)); set({0,.44,1,0,.24, .2,.22,-.12,.2, a1,e1, a2,e2}); }      // rubs his behind
            else set({0,.44,1,0,.05*std::sin(t*26), .14,.05,-.14,.05, .3,.3,-.3,.3});
            break;
        case MUSIC: tunePose(q, rate, up, turn); break;
        case STUMBLE: rate = 25; set({.75*t/.45,.44,0,0,.1, .7,.5,-.6,.3, 2+std::sin(t*25),.2,-2+std::sin(t*23),.2}); break;
        }
        double f = 1 - std::exp(-rate * dt);
        for (int i = 0; i < 13; i++) p.v[i] += (q.v[i] - p.v[i]) * f;
        if (up >= 0) lift = up; else lift *= std::exp(-14 * dt);
        if (turn == 0 && spin != 0) p.v[0] += std::remainder(spin, 2 * PI);     // interrupted: straightens up the short way
        spin = turn;
        faceS += (face - faceS) * (1 - std::exp(-16 * dt)); capStep(dt);
    }

    // ---- the Santa hat ----
    bool cap = false;                        // wears it, unless he has something else on his head
    Pt capP{0, 0}, capV{0, 0}, capO{0, 0}, capU{0, 0};         // where his head was, its speed, how far the tip swings out and how fast
    bool capOn() const { return cap && !(st == COOK || st == BREAD || st == CAKE || st == SKI || st == BOARD || (st == DRAW && var == UFO && fin % 2 && act > 6.9)); }
    void capStep(double dt) {
        if (dt <= 0) return;
        Figure b = body(); Pt h{x + b.hx, y + b.hy}, v{(h.x - capP.x) / dt, (h.y - capP.y) / dt};
        if (std::hypot(h.x - capP.x, h.y - capP.y) > H) v = capV;                  // first time, or he has been moved to another place
        capU.x += -.3 * (v.x - capV.x) - (150 * capO.x + 9 * capU.x) * dt; capU.y += -.3 * (v.y - capV.y) - (150 * capO.y + 9 * capU.y) * dt;
        capO.x += capU.x * dt; capO.y += capU.y * dt; capP = h; capV = v;
        double l = std::hypot(capO.x, capO.y), m = .1 * H; if (l > m) { capO.x *= m / l; capO.y *= m / l; capU.x *= .5; capU.y *= .5; }
    }
    // neck to the middle of the head h with radius r, f: which way he looks (-1 to 1), goes from one to the other as he turns
    std::vector<Prop> santa(Pt neck, Pt h, double r, double f) const {
        const uint32_t RED = 0xD8232F, WHITE = 0xFCFCFA, EDGE = 0xB4BAC4; std::vector<Prop> out;
        double ux = h.x - neck.x, uy = h.y - neck.y, l = std::max(1e-6, std::hypot(ux, uy)); ux /= l; uy /= l; double k = r / (.115 * H);
        auto at = [&](double fw, double up) { return Pt{h.x + (-uy * fw * f + ux * up) * r, h.y + (ux * fw * f + uy * up) * r}; };
        auto add = [&](Prop::Kind kind, std::vector<Pt> p, uint32_t c, double w, bool halo) { Prop q; q.kind = kind; q.p = std::move(p); q.rgb = c; q.w = w * r; q.front = true; q.halo = halo; out.push_back(std::move(q)); };
        // the tip hangs down behind him, whichever way he is turned
        Pt back = at(-1.75, 2.3), tip{back.x + capO.x * k, back.y + .65 * r + capO.y * k}, a = at(1.02, .8), b = at(-1.02, .8);
        if (h.y < 0) tip.y = std::min(tip.y, -.4 * r);              // lies on the ground, not in it
        auto curve = [](Pt p, Pt c, Pt q, double s) { return Pt{(1 - s) * (1 - s) * p.x + 2 * s * (1 - s) * c.x + s * s * q.x, (1 - s) * (1 - s) * p.y + 2 * s * (1 - s) * c.y + s * s * q.y}; };
        Pt c1 = at(.3, 3.7), c2 = at(-.75, 2.35); std::vector<Pt> p; for (int i = 0; i <= 10; i++) p.push_back(curve(a, c1, tip, i / 10.)); for (int i = 1; i <= 8; i++) p.push_back(curve(tip, c2, b, i / 8.));
        add(Prop::AREA, p, RED, 0, true);
        add(Prop::OVAL, {tip, {.42 * r, .42 * r}}, EDGE, 0, true); add(Prop::OVAL, {tip, {.33 * r, .33 * r}}, WHITE, 0, false);
        add(Prop::LINE, {at(-1.08, .74), at(1.08, .74)}, EDGE, .58, true); add(Prop::LINE, {at(-1.08, .74), at(1.08, .74)}, WHITE, .42, false);
        return out;
    }

    // pixels relative to the feet, y downwards
    Figure figure() const {
        Figure o = body(); if (st == GONE) { o.lines.clear(); o.scale = 0; return o; } double k = std::min(manScale(), doorScale()); addProps(o);
        if (k < 1) { double cy = -(lift + (inDoor() || (var == DOOR && moved) ? 0 : .5)) * H; for (auto& l : o.lines) { l.x0 *= k; l.x1 *= k; l.y0 = cy + (l.y0 - cy) * k; l.y1 = cy + (l.y1 - cy) * k; } o.hx *= k; o.hy = cy + (o.hy - cy) * k; o.hr *= k; o.scale = k; if (k < .04) { o.lines.clear(); o.scale = 0; } }
        if (capOn() && o.scale > 0) { double u = (t - HIT) / 1.1, z = st == SHOCK ? (.13 * hair() + (u > 0 && u < 1 ? 1.4 * u * (1 - u) : 0)) * H : 0; auto c = santa({o.lines[4].x1, o.lines[4].y1 - z}, {o.hx, o.hy - z}, o.hr, faceS); o.props.insert(o.props.begin(), c.begin(), c.end()); }      // under whatever he holds up
        return o;
    }
    Figure body() const {
        const double TH = .22, SH = .22, TO = .3, UA = .19, FA = .2, HR = .115;
        const double* v = p.v; Figure o;
        double leg = std::max(TH * std::cos(v[5]) + SH * std::cos(v[5] - v[6]), TH * std::cos(v[7]) + SH * std::cos(v[7] - v[8]));
        double hip = v[2] * leg + (1 - v[2]) * v[1], piv = hip * (1 - v[3]) + REACH * v[3], cr = std::cos(v[0] + spin), sr = std::sin(v[0] + spin);
        auto P = [&](double px, double up) {        // body space -> screen
            double dx = px, du = up - piv, rx = dx * cr + du * sr, ru = -dx * sr + du * cr;
            return std::pair<double,double>{rx * faceS * H, -(ru + piv + lift) * H};
        };
        auto L = [&](double ax, double au, double bx, double bu) { auto a = P(ax, au), b = P(bx, bu); o.lines.push_back({a.first, a.second, b.first, b.second}); };
        double nx = TO * std::sin(v[4]), nu = hip + TO * std::cos(v[4]);
        for (int i = 0; i < 2; i++) {
            double a = v[5 + 2*i], b = a - v[6 + 2*i], kx = TH * std::sin(a), ku = hip - TH * std::cos(a);
            L(0, hip, kx, ku); L(kx, ku, kx + SH * std::sin(b), ku - SH * std::cos(b));
        }
        L(0, hip, nx, nu);
        double sx = nx * .93, su = hip + (nu - hip) * .93;
        for (int i = 0; i < 2; i++) {
            double a = v[9 + 2*i], b = a + v[10 + 2*i], ex = sx + UA * std::sin(a), eu = su - UA * std::cos(a);
            L(sx, su, ex, eu); L(ex, eu, ex + FA * std::sin(b), eu - FA * std::cos(b));
        }
        auto h = P(nx + HR * std::sin(v[4]), nu + HR * std::cos(v[4])); o.hx = h.first; o.hy = h.second; o.hr = HR * H;
        return o;
    }

    // lies down (k from 0 to 1): belly on the ground, paws out in front, the head on top of them and the eyes shut
    static void lieDown(int b, std::vector<Shape>& L, double k, double T) {
        if (k <= 0) return; const bool hen = b == HEN; const int neck = b == DOG ? 6 : hen ? 5 : -1, head = b == PIG ? 6 : b == DOG ? 7 : hen ? 6 : 9, eye = b == PIG || b == CAT ? 12 : 11, tail = b == PIG ? 5 : b == DOG || b == CAT ? 4 : -1;
        const double belly = b == PIG ? .1 : b == DOG ? .19 : hen ? .095 : .15, down = b == PIG ? .215 : b == DOG ? .355 : hen ? .2 : .3, fwd = b == PIG ? .05 : hen ? -.05 : .07, paw = b == PIG ? .36 : b == DOG ? .5 : .42, air = .008 * std::sin(T * 2.4 + b);
        for (int i = 0; i < (int)L.size(); i++) { auto& q = L[i];
            if (hen ? i < 2 : i < 4) { if (hen) { for (auto& e : q.p) e.y *= 1 - .8 * k; continue; } bool front = i > 1; Pt a{front ? .1 : -.14, .05}, c{front ? paw - .05 * (i & 1) : -.02 + .05 * i, .03}; q.p[0].x += (a.x - q.p[0].x) * k; q.p[0].y += (a.y - q.p[0].y) * k; q.p[1].x += (c.x - q.p[1].x) * k; q.p[1].y += (c.y - q.p[1].y) * k; continue; }
            bool up = i >= head && !(hen && i == 12);
            for (size_t j = 0; j < (q.oval ? 1 : q.p.size()); j++) { auto& e = q.p[j]; if (up || (i == neck && j == 1)) { e.y -= (down - air) * k; e.x += fwd * k; } else { e.y -= (belly - air) * k; if (i == tail) e.y += (std::max(.03, .45 * e.y) - e.y) * k; } }
            if (i == eye && k > .5) { Pt c = q.p[0]; q = {false, {{c.x - .022, c.y + .004}, {c.x, c.y - .008}, {c.x + .022, c.y + .004}}, q.c, .014}; }
        }
    }
    // the pig gets up on its hind legs and throws with its front leg
    double rearing() const { return .62 * ease((t - 11.25) / .35) * ease((12.95 - t) / .45); }
    static Pt reared(Pt e, double r) { return {-.12 + (e.x + .12) * std::cos(r) - e.y * std::sin(r), (e.x + .12) * std::sin(r) + e.y * std::cos(r)}; }
    static constexpr Pt PIGARM{.12, .25};
    Pt pigPaw(double a) const {              // from the pig's middle, forwards and up
        double w = kf(a, {{11.35,.1},{11.5,.1},{11.88,2.35},{11.93,2.35},{12.1,-.35},{12.5,-.35},{12.8,-.9}}), l = .25; Pt s = reared(PIGARM, rearing()); return {s.x + l * std::cos(w), s.y + l * std::sin(w)};
    }
    template <class A_, class O_> void tuneProps(const Figure& o, double s, A_ add, O_ oval) const {
        const uint32_t WHITE = 0xFCFCFA, DARK = 0x4A5058, INK = 0x24272C, WOOD = 0xB5652B, WOOD2 = 0x7E3F18, GOLD = 0xF0B429, GOLD2 = 0xB97F12, STEEL = 0x8C95A1, HAIR = 0xE9DFC8, WATER = 0x5FB4EE;
        Pt hand{o.lines[6].x1, o.lines[6].y1}, hand2{o.lines[8].x1, o.lines[8].y1}, hip{o.lines[4].x0, o.lines[4].y0}, neck{o.lines[4].x1, o.lines[4].y1};
        double l = std::max(1e-6, std::hypot(neck.x - hip.x, neck.y - hip.y)), dx = (neck.x - hip.x) / l, dy = (neck.y - hip.y) / l;
        auto P = [&](double u, double up) { return Pt{stage + dirS * u * H - x, -up * H}; };                                  // stays where it is
        auto M = [&](double a, double u) { return Pt{hip.x + (-dy * a * face + dx * u) * H, hip.y + (dx * a * face + dy * u) * H}; };           // follows his body
        auto line = [&](std::vector<Pt> p, uint32_t c, double w, bool front = true, bool halo = true, double a = 1) { add(Prop::LINE, std::move(p), c, w, front, halo, a); };
        auto area = [&](std::vector<Pt> p, uint32_t c, bool front = true, bool halo = true, double a = 1) { add(Prop::AREA, std::move(p), c, 0, front, halo, a); };
        auto blob = [&](auto& Q, double a, double u, double ra, double ru, uint32_t c, bool front = true, bool halo = true) { std::vector<Pt> p; for (int i = 0; i < 20; i++) { double b = 2 * PI * i / 20; p.push_back(Q(a + ra * std::cos(b), u + ru * std::sin(b))); } area(p, c, front, halo); };
        auto box = [&](double x0, double x1, double y0, double y1, uint32_t c, bool front = false, bool halo = true) { area({P(x0, y0), P(x0, y1), P(x1, y1), P(x1, y0)}, c, front, halo); };
        auto burst = [&](Pt c, double q, double z = 1) { if (q <= 0 || q >= 1) return; for (int i = 0; i < 7; i++) { double b = 2 * PI * i / 7 + .3, r0 = (.07 + .13 * q) * z * H, r1 = (.12 + .2 * q) * z * H; line({{c.x + r0 * std::cos(b), c.y + r0 * std::sin(b)}, {c.x + r1 * std::cos(b), c.y + r1 * std::sin(b)}}, 0xF5B414, .025, true, true, 1 - q); } };
        auto smoke = [&](Pt c, double from, double to, int n, uint32_t col, double size) { for (int i = 0; i < n; i++) { double u = std::fmod(t * .55 + (double)i / n, 1), b = t - u / .55; if (b < from || b > to) continue; oval({c.x + (.1 * std::sin(i * 2.4) + .05 * std::sin(u * 7 + i)) * H, c.y - .75 * u * H}, size * (.5 + u), size * (.5 + u), col, true, false, .7 * std::sin(PI * std::min(1.0, u + .12))); } };
        // the fiddles are all built the same way: along the neck (a), across it (c)
        auto fiddle = [&](auto Q, double z, double neckL, bool front) {
            line({Q(.3 * z, 0), Q(neckL, 0)}, INK, std::max(.028, .075 * z), front); oval(Q(neckL, 0), .02 + .035 * z, .02 + .035 * z, WOOD2, front);
            blob(Q, .15 * z, 0, .19 * z, .2 * z, WOOD2, front); blob(Q, .44 * z, 0, .15 * z, .155 * z, WOOD2, front); blob(Q, .15 * z, 0, .16 * z, .17 * z, WOOD, front, false); blob(Q, .44 * z, 0, .12 * z, .125 * z, WOOD, front, false); blob(Q, .3 * z, 0, .12 * z, .1 * z, WOOD, front, false);
            line({Q(.36 * z, 0), Q(neckL, 0)}, INK, std::max(.02, .05 * z), front, false); if (z > .4) for (int e : {-1, 1}) { line({Q(.2 * z, .075 * e * z), Q(.35 * z, .06 * e * z)}, INK, .02 * z, front, false); line({Q(.08 * z, .014 * e), Q(neckL, .008 * e)}, 0xE6E9ED, .007, front, false); }
            line({Q(.2 * z, -.05 * z), Q(.2 * z, .05 * z)}, HAIR, .03 * z, front, false); };
        auto bow = [&](Pt a, Pt b) { double x1 = b.x - a.x, y1 = b.y - a.y, m = std::max(1e-6, std::hypot(x1, y1)); Pt n{-y1 / m * .022 * H, x1 / m * .022 * H}; line({a, b}, WOOD2, .024); line({{a.x + n.x, a.y + n.y}, {b.x + n.x, b.y + n.y}}, HAIR, .012, true, false); };
        auto toward = [&](Pt a, Pt b, double len) { double m = std::max(1e-6, std::hypot(b.x - a.x, b.y - a.y)); return Pt{a.x + (b.x - a.x) / m * len * s * H, a.y + (b.y - a.y) / m * len * s * H}; };
        switch (var) {
        case VIOLIN: {
            auto Q = [&](double a, double c) { a *= s; c *= s; return M(.1 + .985 * a + .17 * c, .345 - .17 * a + .985 * c); }; fiddle(Q, .41, .38, true);
            if (t < 7) { Pt c = M(.24, .36); bow(hand, toward(hand, c, .52)); }
            else {
                double u = span01(t, 7, 8.5), r = PI / 2 * (1 - u) * 7 * (u < 1), top = .15 + (capOn() ? .13 : 0), w = u < 1 ? 0 : .13 * std::exp(-2 * (t - 8.5)) * std::sin((t - 8.5) * 13); Pt from = P(.3, .75), to{o.hx, o.hy - top * H}, c{from.x + (to.x - from.x) * u, from.y + (to.y - from.y) * u - 4 * 1.05 * u * (1 - u) * H};
                double ca = std::cos(r + w) * .26 * s * H, sa = std::sin(r + w) * .26 * s * H; bow({c.x - ca, c.y - sa}, {c.x + ca, c.y + sa}); burst(M(.25, .36), (t - 7) / .4);
                std::vector<Pt> p; double k = std::exp(-1.5 * (t - 7)); for (int i = 0; i <= 14; i++) { double q = i / 14.; p.push_back(M(.36 + .1 * q + .035 * std::sin(q * 14 + t * 20 * k) * q, .3 + .28 * q * (.6 + .4 * std::cos(t * 25) * k))); } line(p, STEEL, .012, true, true, s); }
            break; }
        case GUITAR: {
            double burnt = ease((t - 9.7) / .3); uint32_t C = burnt > .5 ? 0x3A3D42 : 0xE0402F, C2 = burnt > .5 ? 0x24272C : 0x9E2318; const double ca = .927, sa = .375;
            auto Q = [&](double a, double c) { a *= s; c *= s; return M(.03 + ca * a - sa * c, .035 + sa * a + ca * c); };
            line({Q(.1, 0), Q(.46, 0)}, 0x6B3A1E, .04); area({Q(.44, -.03), Q(.45, .035), Q(.55, .05), Q(.55, -.01)}, C2);
            for (int k = 0; k < 2; k++) { double g = k ? -.018 : 0; blob(Q, -.03, 0, .12 + g, .125 + g, k ? C : C2, true, !k); blob(Q, .09, .065, .085 + g, .05 + g, k ? C : C2, true, !k); blob(Q, .09, -.065, .075 + g, .05 + g, k ? C : C2, true, !k); }
            line({Q(-.07, 0), Q(.45, 0)}, 0xE6E9ED, .012, true, false); line({Q(.02, -.04), Q(.02, .04)}, INK, .022, true, false); line({Q(-.07, -.035), Q(-.07, .035)}, STEEL, .02, true, false);
            if (t > 5.4 && t < 7) for (int i = 0; i < 6; i++) { double u = std::fmod(t * 3 + i / 6., 1); Pt c{-face * (.1 + .4 * u) * H, -(.02 + .5 * u * (1 - u) * (1 + i % 3)) * H}; line({c, {c.x - face * .05 * H, c.y - .02 * H}}, 0xF5B414, .02, true, true, 1 - u); }
            Pt b = Q(0, .06); smoke(b, 7.2, dur - 1.2, t > 8.6 ? 7 : 5, 0x9AA2AD, t > 8.6 ? .085 : .06);
            double f = ease((t - 8.4) / .4) * ease((9.9 - t) / .2); if (f > .02) for (int i = 0; i < 3; i++) for (int k = 0; k < 2; k++) { double h = (.16 + .05 * std::sin(t * 19 + i * 2)) * f * (k ? .55 : 1), w = (k ? .022 : .042) * f; Pt c = Q(-.1 + .1 * i, .08); area({{c.x - w * H, c.y}, {c.x - w * .8 * H, c.y - h * .45 * H}, {c.x + .015 * H * std::sin(t * 15 + i), c.y - h * H}, {c.x + w * .8 * H, c.y - h * .45 * H}, {c.x + w * H, c.y}}, k ? 0xFFD23F : 0xF28C28, true, !k); }
            burst(b, (t - 9.7) / .4, 1.3); break; }
        case DRUMS: {
            double ph = 6 * t + .55 * t * t, hit = t < 6.5 ? std::max(0.0, std::sin(ph)) : 0; auto D = [&](double cx, double cy, double w, double h, uint32_t c) { box(cx - w * s, cx + w * s, cy - h * s, cy + h * s, c); for (int e : {-1, 1}) line({P(cx - w * s, cy + e * h * s), P(cx + w * s, cy + e * h * s)}, 0xE6E9ED, .025, false, false); };
            box(-.13 * s, .13 * s, .2, .25, INK); line({P(0, .2), P(-.1 * s, 0)}, STEEL, .025, false); line({P(0, .2), P(.1 * s, 0)}, STEEL, .025, false);
            line({P(.8, .02), P(.8, .02 + .84 * s)}, STEEL, .022, false); line({P(.7, 0), P(.8, .12), P(.9, 0)}, STEEL, .022, false);
            line({P(.36, .36), P(.28, 0)}, STEEL, .02, false); line({P(.36, .36), P(.44, 0)}, STEEL, .02, false); D(.36, .4, .12, .045, 0x3E8EDE); D(.62, .5, .11, .07, 0x3E8EDE);
            double r = (.21 + .008 * hit) * s; oval(P(.62, .21), r, r, 0x2F6DB5); oval(P(.62, .21), r - .025, r - .025, WHITE, false, false); oval(P(.62, .21), .05 * s, .05 * s, 0x3E8EDE, false, false);
            if (t < 6.5) { double w = (int)(ph / (2 * PI)) % 4 == 0 || (int)(ph / (2 * PI)) % 4 == 3 ? .035 * std::sin(t * 38) : 0; line({P(.8 - .18 * s, .88 - w), P(.8 + .18 * s, .88 + w)}, GOLD2, .04, false); line({P(.8 - .17 * s, .885 - w), P(.8 + .17 * s, .885 + w)}, GOLD, .022, false, false);
                for (int i = 0; i < 2; i++) { Pt h = i ? hand2 : hand; bool crash = i && (int)(ph / (2 * PI)) % 4 == 3; double k = std::max(0.0, i ? -std::sin(ph) : std::sin(ph)); Pt e = crash ? P(.7, .9 + .1 * k) : i ? P(.56, .58 + .14 * k) : P(.4, .455 + .16 * k); line({h, toward(h, e, .24)}, 0xD9A766, .025); if (k < .25 && std::cos(ph) * (i ? -1 : 1) < 0) burst(e, .35, .5); }
            } else { Pt c = cymbal(t); double flat = t < 10.4 ? 1 : std::max(.14, std::fabs(std::cos((t - 10.4) * 14)) * (1 - span01(t, 10.4, 11))), up = ease((t - 11.05) / .3), spin = c.x * 6; Pt m = P(c.x, .02 + (c.y - .02) * flat); double top = std::min(hand.y, hand2.y) - .02 * H; m.x += ((hand.x + hand2.x) / 2 - m.x) * up; m.y += (top - m.y) * up; double ry = .16 * flat;
                burst(P(.8, .9), (t - 6.5) / .4); oval(m, .17 * s, (ry + .012) * s, GOLD2, true); oval(m, .15 * s, ry * .88 * s, GOLD, true, false); oval(m, .05 * s, .05 * std::max(.3, flat) * s, GOLD2, true, false); if (flat > .9 && t > 6.5) for (int i = 0; i < 3; i++) { double b = spin * dirS + i * 2 * PI / 3; line({{m.x + .07 * H * std::cos(b), m.y + .07 * H * std::sin(b)}, {m.x + .125 * H * std::cos(b), m.y + .125 * H * std::sin(b)}}, GOLD2, .014, true, false); } }
            break; }
        case CELLO: {
            box(-.15 * s, .13 * s, .21, .25, WOOD2); for (double e : {-.12, .1}) line({P(e * s, .21), P(e * s, 0)}, WOOD2, .03, false); line({P(-.14 * s, .25), P(-.17 * s, .62 * s)}, WOOD2, .03, false);
            auto Q = [&](double a, double c) { a *= s; c *= s; return P(.41 - .26 * a - .965 * c, .08 + .965 * a - .26 * c); }; line({P(.43, 0), Q(.05, 0)}, STEEL, .02); fiddle(Q, .8, .9, true); { Pt c = P(.34, .35); bow(hand, toward(hand, c, .55)); }
            double k = ease((t - 4) / 1.1) * ease((dur - 1 - t) / .9), wet = ease((t - 5.5) / 3) * ease((dur - t) / 1); const double X[6] = {-.24, -.1, .08, .25, .0, .14}, U[6] = {0, .09, .1, .01, -.02, -.01}, R[6] = {.12, .15, .16, .12, .15, .14};
            if (k > .02) { for (int p = 0; p < 2; p++) for (int i = 0; i < 6; i++) oval(P(.03 + X[i] * k, 1.5 + .03 * std::sin(t * 1.6) + U[i] * k), (R[i] - (p ? .02 : 0)) * k, (R[i] * .85 - (p ? .02 : 0)) * k, p ? 0x9AA5B5 : 0x6E7A8C, true, !p);
                for (int i = 0; i < 14; i++) { double q = std::fmod(t * 1.7 + i * .5698, 1), b = t - q / 1.7, x0 = -.25 + .56 * std::fmod(i * .7549, 1), yy = 1.4 - 1.4 * q; if (b < 5.2 || b > dur - 2) continue; if (std::fabs(x0) < .13 && yy < .84) continue; line({P(x0, yy), P(x0 - .01, yy - .07)}, WATER, .017, true, false); } }
            if (wet > .02) oval(P(.02, .012), .42 * wet, .028 * wet, WATER, false, false, .75);
            double g = ease((t - 7.5) / 3) * ease((dur - t) / .4); if (g > .02) { Pt b = P(-.42, 0), c = P(-.42 + .02 * std::sin(t * 2), .3 * g); line({b, c}, 0x4CA64C, .024); area({P(-.42, .08 * g), P(-.34, .15 * g), P(-.42, .13 * g)}, 0x4CA64C); double z = ease((t - 9.3) / 1.2) * ease((dur - t) / .4); for (int i = 0; i < 6 && z > .02; i++) { double a = 2 * PI * i / 6; oval({c.x + .05 * z * H * std::cos(a), c.y + .05 * z * H * std::sin(a)}, .034 * z, .034 * z, 0xF06C9B, true); } oval(c, .028, .028, 0xFFD23F, true, false); }
            break; }
        case BASS: {
            box(-.15 * s, .15 * s, .2, .25, 0x9C6B3F); for (int e : {-1, 1}) line({P(e * .1 * s, .2), P(e * .13 * s, 0)}, 0x9C6B3F, .035, false);
            double f = std::pow(span01(t, 6.95, 7.65), 2), th = .09 + (t > 5.9 && t < 6.95 ? .05 * std::sin((t - 5.9) * 9) * (t - 5.9) : 0) + 1.58 * f + (t > 7.65 ? .05 * std::exp(-6 * (t - 7.65)) * std::sin((t - 7.65) * 25) : 0), base = .03 + .25 * f, al = s;
            auto Q = [&](double a, double c) { a *= al; c *= al; return P(.37 - a * std::sin(th) - c * std::cos(th), base + a * std::cos(th) - c * std::sin(th)); }; line({Q(-.05, 0), Q(.05, 0)}, STEEL, .025); fiddle(Q, 1.18, 1.5, true);
            if (t > 7.6 && t < 8.5) for (int i = 0; i < 6; i++) { double q = (t - 7.6) / .9; oval(P(-.35 + (i - 2.5) * (.25 + .2 * q), .06 + .15 * q), .05 + .06 * q, .05 + .06 * q, 0xC9CED6, true, false, .8 * (1 - q)); }
            if (t > 9 && t < dur - .6) { auto& l1 = o.lines[5]; auto& l2 = o.lines[6]; line({{l1.x1, l1.y1}, {l2.x1, l2.y1}}, FIG, .055); (void)l2; }                                   // the hand comes up in front
            burst(hand, (t - 10.25) / .35, .7); break; }
        case PIANO: {
            box(-.17 * s, .17 * s, .21, .26, INK); for (int e : {-1, 1}) line({P(e * .13 * s, .21), P(e * .13 * s, 0)}, INK, .035, false);
            auto X = [&](double u) { return .8 + (u - .8) * s; }; for (double e : {.45, .85, 1.22}) line({P(X(e), .4), P(X(e), .02)}, INK, .05, false); box(X(.38), X(1.32), .4, .58, INK); box(X(.3), X(.4), .4, .47, INK); box(X(.29), X(.39), .47, .495, WHITE, false, false); line({P(X(.4), .6), P(X(1.33), .6)}, DARK, .012, false, false);
            line({P(X(.75), .4), P(X(.72), .1), P(X(.66), .06)}, GOLD, .015, false, false);
            double op = .62 * s * (1 - std::pow(span01(t, 6.92, 7.05), 2)), j = t > 7.05 && t < 7.3 ? .05 * std::exp(-9 * (t - 7.05)) * std::fabs(std::sin((t - 7.05) * 30)) : 0; op += j;
            Pt h = P(X(1.32), .6), e = P(X(1.32) - .92 * s * std::cos(op), .6 + .92 * s * std::sin(op)); if (op > .1 && t < 6.93) line({P(X(.72), .6), P(X(1.32) - .62 * std::cos(op), .6 + .62 * std::sin(op))}, 0xA9713E, .02, false); line({h, e}, INK, .045, false);
            if (t > 7.02 && t < 7.8) { double q = (t - 7.02) / .78; for (int i = 0; i < 5; i++) oval(P(.42 + i * .22 + .1 * (i - 2) * q, .64 + .15 * q), .04 + .05 * q, .04 + .05 * q, 0xC9CED6, true, false, .8 * (1 - q)); burst(P(.4, .66), (t - 7.02) / .4, 1.3); }
            break; }
        case TRUMPET: {
            double b = blow(t), out = t > 6.7 && t < 11 ? 1 : 0; auto Q = [&](double a, double c) { a *= s; c *= s; if (!out) return M(.11 + a, .365 + c); Pt h = hand; return Pt{h.x + (.8 * (a - .15) + .3 * c) * face * H, h.y - (-.25 * (a - .15) + .9 * c) * H}; };
            for (int k = 0; k < 2; k++) { uint32_t c = k ? GOLD : GOLD2; double w = k ? .022 : .04; line({Q(.01, 0), Q(.42, 0)}, c, w, true, !k); line({Q(.12, 0), Q(.1, -.045), Q(.13, -.085), Q(.29, -.085), Q(.32, -.045), Q(.3, 0)}, c, w * .8, true, !k); double z = k ? 0 : .012; double fat = 1 + .5 * ease((t - 5.4) / 1.2) * ease((6.8 - t) / .1); area({Q(.36, .014 + z), Q(.46, .03 + z), Q(.54 + z, (.085 + z) * fat), Q(.54 + z, -(.085 + z) * fat), Q(.46, -.03 - z), Q(.36, -.014 - z)}, c, true, !k); }
            for (int i = 0; i < 3; i++) line({Q(.17 + .045 * i, 0), Q(.17 + .045 * i, .045 + (t > 11 && std::sin(t * 9 + i * 2) > 0 ? -.015 : 0))}, GOLD2, .018, true, false);
            if (b > .05) { Pt c = M(.085, .37); oval(c, .05 + .04 * b, .045 + .035 * b, FIG, true); oval(c, .02 + .04 * b, .015 + .035 * b, WHITE, true, false); for (int i = 0; i < 3 && b > .5; i++) { double q = std::fmod(t * 1.6 + i / 3., 1); oval({o.hx - face * (.12 + .15 * q) * H, o.hy - (.06 + .16 * q * (1 - q) * 4 - .1 * i) * H}, .018, .024, WATER, true, true, 1 - q); } }
            double g = span01(t, 5.4, 6.7); if (g > 0 && g < 1) { double a = .12 + .36 * g, z = .05 + .035 * g; oval(Q(a, 0), z + .01, z + .01, GOLD2, true); oval(Q(a, 0), z - .008, z - .008, GOLD, true, false); }                                       // something is on its way
            burst(M(.68, .37), (t - 6.7) / .4, 1.3);
            if (t > 6.7) { double u = span01(t, 6.7, 7.7), z = (.35 + .55 * ease(u * 2)) * (t > dur - .3 ? s : 1), cx = .72 + .68 * u, cy = .8 * (1 - u) + 1.9 * u * (1 - u), k = 0; bool dance = t > 11.2; if (dance) { cy = .07 * std::fabs(std::sin(t * 6)); cx += .08 * std::sin(t * 3); } double dir = dance ? (std::sin(t * 3) > 0 ? 1 : -1) : u < 1 ? 1 : -1; k = u < 1 || dance ? 1 : std::sin(t * 3) > .6 ? -.6 : 0;
                auto L = beast(HEN, t * 16, u < 1 || dance ? .8 : 0, k, t); for (int p = 0; p < 2; p++) for (auto& q : L) if (q.oval) oval(P(cx + dir * q.p[0].x * z, cy + q.p[0].y * z), q.p[1].x * z, q.p[1].y * z, q.c, true, !p); else { std::vector<Pt> r; for (auto& e : q.p) r.push_back(P(cx + dir * e.x * z, cy + e.y * z)); line(r, q.c, q.w * z, true, !p); }
                for (int i = 0; i < 6 && t < 8.8; i++) { double q = (t - 6.7) / 2.1; Pt c = P(.85 + .1 * i + .06 * std::sin(q * 9 + i), 1.25 + .1 * std::sin(i * 2.) - 1.1 * q); line({c, {c.x + .05 * H, c.y - .02 * H * std::sin(t * 6 + i)}}, 0xC97A3C, .03, true, true, 1 - q); } }
            break; }
        case CONCERT: {
            static const int WHO[4] = {HEN, CAT, DOG, PIG}; static const double AT0[4] = {.02, .44, .9, 1.38}, Z[4] = {.85, .8, .8, .85};
            for (int i = 0; i < 4; i++) {                       // the audience
                double k = ease((t - 1.1 - .45 * i) / .35) * ease((dur - .1 * i - t) / .3); if (k < .03) continue; double nap = dozing(i), h = petUp(i), z = Z[i] * k, cx = AT0[i] + (nap > 0 || t < 2.5 || t > CLASH ? 0 : .03 * std::sin(t * 1.5)); bool wild = t > CLASH && t < CLASH + .9;
                auto L = beast(WHO[i], t * 26, wild ? 1 : 0, WHO[i] == HEN && wild ? 1 : 0, t); lieDown(WHO[i], L, nap, t); double r = i == 3 ? rearing() : 0;
                if (r > 0) { for (int j = 0; j < (int)L.size(); j++) for (size_t m = 0; m < (L[j].oval ? 1 : L[j].p.size()); m++) if (j > 1 || m == 0) L[j].p[m] = reared(L[j].p[m], r);
                    double g = ease((t - 11.25) / .2) * ease((12.95 - t) / .2); Pt a = reared(PIGARM, r), c = pigPaw(t), was = L[3].p[1]; c = {was.x + (c.x - was.x) * g, was.y + (c.y - was.y) * g}; L.erase(L.begin() + 3); L.push_back({false, {a, c}, 0xE27F9A, .07}); L.push_back({true, {c, {.036, .036}}, 0xB65873, 0}); }
                for (int p = 0; p < 2; p++) for (auto& q : L) if (q.oval) oval(P(cx - q.p[0].x * z, h + q.p[0].y * z), q.p[1].x * z, q.p[1].y * z, q.c, true, !p); else { std::vector<Pt> r2; for (auto& e : q.p) r2.push_back(P(cx - e.x * z, h + e.y * z)); line(r2, q.c, q.w * z, true, !p); }
                if (nap > .9) for (int j = 0; j < 2; j++) { double u = std::fmod(t * .45 + j * .5 + i * .23, 1), d = .045 + .05 * u, a = std::sin(PI * u); Pt c = P(cx - .16 + .12 * u, .34 + .5 * u); line({{c.x, c.y}, {c.x + d * H, c.y}, {c.x, c.y + d * H}, {c.x + d * H, c.y + d * H}}, FIG, .022, true, true, a); }
            }
            double v = s * ease((t - 2.4) / .25) * ease((8.6 - t) / .3); if (v > .03) { auto Q = [&](double a, double c) { a *= v; c *= v; return M(.1 + .985 * a + .17 * c, .345 - .17 * a + .985 * c); }; fiddle(Q, .41, .38, true); if (t < 8.4) bow(hand, toward(hand, M(.24, .36), .52 * v)); }
            double g = ease((t - 9.3) / .25) * ease((11.4 - t) / .3); if (g > .03) for (Pt h : {hand2, hand}) { oval(h, .045 * g, .2 * g, GOLD2, true); oval(h, .028 * g, .18 * g, GOLD, true, false); }
            burst(M(.28, .24), (t - CLASH) / .5, 2.4); if (t > CLASH + .12) burst(M(.28, .24), (t - CLASH - .12) / .5, 3.2);
            auto tomato = [&](Pt c, double r) { oval(c, r, r * .9, 0xDE3B2B, true); for (int e : {-1, 0, 1}) line({{c.x, c.y - r * .7 * H}, {c.x + e * r * .6 * H, c.y - (e ? .85 : 1.35) * r * H}}, 0x4CA64C, .02, true, false); };
            auto held = [&](double a) { Pt c = pigPaw(a); return P(AT0[3] - (c.x + .03) * Z[3], (c.y + .04) * Z[3]); }; Pt from = held(THROWN), face0{o.hx + face * .05 * H, o.hy};
            if (t > 11.35 && t < THROWN) tomato(held(t), .065 * ease((t - 11.35) / .15)); else if (t >= THROWN && t < SPLASH) { double u = span01(t, THROWN, SPLASH); tomato({from.x + (face0.x - from.x) * u, from.y + (face0.y - from.y) * u - 1.5 * u * (1 - u) * H}, .065); }
            if (t >= SPLASH) {
                double q = (t - SPLASH) / .45, w = ease((16.2 - t) / 1.8); if (q < 1) for (int i = 0; i < 8; i++) { double b = 2 * PI * i / 8; oval({face0.x + .34 * q * H * std::cos(b), face0.y + (.26 * std::sin(b) + .3 * q) * q * H}, .024, .024, 0xDE3B2B, true, true, 1 - q); }
                if (w > .03) { oval(face0, .085 * w, .08 * w, 0xDE3B2B, true, false); for (int i = 0; i < 5; i++) { double b = 2 * PI * i / 5 + .4; oval({face0.x + .075 * w * H * std::cos(b), face0.y + .075 * w * H * std::sin(b)}, .034 * w, .034 * w, 0xDE3B2B, true, false); } double d = std::min(.16, .07 * (t - SPLASH)) * w; line({{face0.x + .03 * H, face0.y + .06 * H}, {face0.x + .03 * H, face0.y + .06 * H + d * H}}, 0xDE3B2B, .03 * w, true, false); oval({face0.x - .02 * H, face0.y - .02 * H}, .014 * w, .014 * w, 0xF7E3A1, true, false); }
            }
            for (int i = 0; i < 7; i++) {                       // and flowers for him
                double b = 14.7 + .28 * i, u = span01(t, b, b + .75), a = ease((dur - t) / .35); if (t < b || a < .03) continue; double x1 = -1.1 + .16 * (i - 1.5) + (i > 3 ? .2 : 0), x0 = AT0[i % 4]; Pt c = P(x0 + (x1 - x0) * u, .45 * (1 - u) + .035 * u + 3 * u * (1 - u)); double r = u < 1 ? t * 9 : i * 1.3; const uint32_t C[4] = {0xF06C9B, 0xF7C531, 0xB266D9, 0xFF7A45};
                Pt e{c.x + .15 * a * H * std::cos(r), c.y - .15 * a * H * std::fabs(std::sin(r)) * (u < 1)}; line({c, e}, 0x4CA64C, .022); for (int j = 0; j < 5; j++) { double w = 2 * PI * j / 5; oval({c.x + .033 * a * H * std::cos(w), c.y + .033 * a * H * std::sin(w)}, .024 * a, .024 * a, C[i % 4], true); } oval(c, .02 * a, .02 * a, WHITE, true, false); }
            break; }
        default: {
            const uint32_t R = 0xD8432F, R2 = 0x8E2417; double w = std::max(.05, (std::fabs((hand.x - hip.x) * -dy + (hand.y - hip.y) * dx) + std::fabs((hand2.x - hip.x) * -dy + (hand2.y - hip.y) * dx)) / 2 / H), u = .15, h = .13 * s; int n = 9;
            std::vector<Pt> z; for (int i = 0; i <= n; i++) z.push_back(M(-w + 2 * w * i / n, u + (i % 2 ? h : h * .8))); for (int i = n; i >= 0; i--) z.push_back(M(-w + 2 * w * i / n, u - (i % 2 ? h : h * .8))); area(z, R2);
            for (int i = 0; i < n; i++) { double a = -w + 2 * w * (i + .15) / n, b = -w + 2 * w * (i + .85) / n; area({M(a, u + h * .78), M(b, u + h * .78), M(b, u - h * .78), M(a, u - h * .78)}, i % 2 ? 0xF4E3C8 : R, true, false); }
            for (int e : {-1, 1}) { double a = e * w, b = e * (w + .06 * s); area({M(a, u + h * 1.15), M(b, u + h * 1.15), M(b, u - h * 1.15), M(a, u - h * 1.15)}, INK); for (int i = 0; i < 4; i++) oval(M(e * (w + .03 * s), u + h * (.8 - .53 * i)), .012, .012, WHITE, true, false); }
            if (t > 7.05 && t < 7.7) { double q = (t - 7.05) / .65; for (int i = 0; i < 6; i++) oval(P((i - 2.5) * (.1 + .14 * q), .05 + .1 * q), .05 + .05 * q, .05 + .05 * q, 0xC9CED6, true, false, .8 * (1 - q)); }
            if (t > 9.2 && t < dur - 1) for (int i = 0; i < 3; i++) { double a = t * 4 + i * 2 * PI / 3, r = .2; Pt c{o.hx + r * H * std::cos(a), o.hy - ((capOn() ? .4 : .21) + .045 * std::sin(a)) * H}; for (int k = 0; k < 2; k++) { double b = k * PI / 2 + t; line({{c.x - .035 * H * std::cos(b), c.y - .035 * H * std::sin(b)}, {c.x + .035 * H * std::cos(b), c.y + .035 * H * std::sin(b)}}, 0xF5B414, .02); } } }
        }
        // the notes rise from where they were played
        static const Pt AT[TUNES] = {{.42,.95}, {.45,.8}, {0,0}, {.55,.75}, {.5,1.25}, {.55,.75}, {.8,.95}, {.3,.85}, {.42,.95}};
        for (int i = 0; i < 3; i++) { double u = std::fmod(t * .42 + i / 3., 1), b = t - u / .42; if (!tuneOn(b)) continue; bool last = var == BASS && b > 9; Pt c = P((last ? -.5 : slideAt(b) + AT[var].x) + .4 * u + .07 * std::sin(u * 9 + i * 2), (last ? .55 : AT[var].y) + .8 * u); double a = std::min(1.0, 1.6 * std::sin(PI * u));
            Pt top{c.x + .045 * H, c.y - .17 * H}; line({{c.x + .045 * H, c.y}, top, {top.x + .07 * H, top.y + .05 * H}}, FIG, .025, true, true, a); if (i % 2) line({{top.x, top.y + .045 * H}, {top.x + .07 * H, top.y + .095 * H}}, FIG, .022, true, true, a); oval(c, .05, .038, FIG, true, true, a); }
    }
    // the things that belong to the later stories
    template <class P_, class A_, class O_> void storyProps(const Figure& o, double u, double up, double dir, double size, P_ P, A_ add, O_ oval) const {
        const uint32_t DARK = 0x4A5058, WATER = 0x5FB4EE; double a = act, home = homeT(); Pt hand{o.lines[6].x1, o.lines[6].y1};
        auto hearts = [&](double hu, double hup) { for (int i = 0; i < 3; i++) { double q = std::fmod(t * .6 + i / 3., 1), z = .045 + .02 * q; Pt c = P(hu + .12 * std::sin(i * 2.6 + q * 4), hup + .5 * q); std::vector<Pt> r; for (int j = 0; j <= 16; j++) { double b = 2 * PI * j / 16, sx = std::sin(b); r.push_back({c.x + z * H * 1.1 * sx * sx * sx, c.y - z * H * (.81 * std::cos(b) - .31 * std::cos(2 * b) - .13 * std::cos(3 * b))}); } add(Prop::AREA, r, 0xE0402F, 0, true, true, std::sin(PI * q)); } };
        switch (var) {
        case SPIDER: if (a > 6.7 && a < home) { Pt c{hand.x + .02 * H, hand.y - .16 * H}; add(Prop::LINE, {{hand.x, hand.y + .04 * H}, c}, 0x4CA64C, .02, true); for (int i = 0; i < 5; i++) { double b = 2 * PI * i / 5; oval({c.x + .05 * H * std::cos(b), c.y + .05 * H * std::sin(b)}, .034, .034, 0xF06C9B, true); } oval(c, .025, .025, 0xFFD23F, true, false); if (a > 7.2) hearts(-.35, .75); } break;
        case SNAKE: if (a > 1.5 && a < home - .3) { Pt m{o.hx + face * .1 * H, o.hy + .035 * H}, e{m.x + face * .34 * H, m.y + .13 * H}; add(Prop::LINE, {m, e}, 0x9C6B3F, .035, true); oval(e, .03, .03, 0x9C6B3F, true);
            for (int i = 0; i < 3; i++) { double q = std::fmod(t * .5 + i / 3., 1), b = std::sin(PI * q); if (a < 1.8 + q) continue; Pt c{e.x + face * (.1 + .3 * q) * H, e.y - (.1 + .7 * q + .05 * std::sin(q * 9)) * H}, z{c.x + .045 * H, c.y - .17 * H}; add(Prop::LINE, {{c.x + .045 * H, c.y}, z, {z.x + .07 * H, z.y + .05 * H}}, FIG, .025, true, true, b); oval(c, .05, .038, FIG, true, true, b); } } break;
        case FROG: { double out = 0; eaten(&out); if (out > 0) { Pt m = beastHead(), e = P(-.6, 1.4); add(Prop::LINE, {{m.x, m.y + .02 * H}, {m.x + (e.x - m.x) * out, m.y + (e.y - m.y) * out}}, 0xE8697F, .04, true); oval({m.x + (e.x - m.x) * out, m.y + (e.y - m.y) * out}, .045, .045, 0xE8697F, true); } break; }
        case UFO: { double k = std::max(ease((a - 1.6) / .3) * ease((3.8 - a) / .3), ease((a - 6.3) / .3) * ease((7.9 - a) / .3)); if (k > .02) { add(Prop::AREA, {P(u - .12, up + .04), P(u + .12, up + .04), P(u + .42, .01), P(u - .42, .01)}, 0xFFE86B, 0, false, false, .45 * k); oval(P(u, .02), .42, .035, 0xFFE86B, false, false, .6 * k); }
            if (fin % 2 && a > 6.9) for (int e : {-1, 1}) { Pt h{o.hx + e * .05 * H, o.hy - .1 * H}, z{o.hx + e * .11 * H, o.hy - (.24 + .015 * std::sin(t * 12 + e)) * H}; add(Prop::LINE, {h, z}, 0x79D45A, .02, true); oval(z, .028, .028, 0x79D45A, true); }        // came back with antennas
            break; }
        case CLOUD: { double c = beastAt(std::min(a, 7.9)), al = ease((a - .9) / .4) * ease((8.7 - a) / .6), wet = ease((a - 1.5) / 5) * ease((home - a) / 1.5);
            if (a > 8 && a < 8.9) { double z = 1 - ease((a - 8.1) / .8); for (auto& q : beast(CLOUD, 0, 0, 0, t)) if (q.oval && z > .03) oval(P(.4 - q.p[0].x * z, 1.55 + q.p[0].y * z), q.p[1].x * z, q.p[1].y * z, q.c, true, false, z); }
            if (al > .02 && a < 8.3) for (int i = 0; i < 16; i++) { double q = std::fmod(t * 1.7 + i * .5698, 1), x0 = c - .3 + .6 * std::fmod(i * .7549, 1), top = std::fabs(x0 - manU) < .14 ? .98 : 0, yy = 1.6 - 1.6 * q; if (yy < top) continue; add(Prop::LINE, {P(x0, yy), P(x0 - .01, yy - .07)}, WATER, .016, true, false, al); }
            if (wet > .02) oval(P(manU, .012), .4 * wet, .03 * wet, WATER, false, false, .7);
            double rb = ease((a - 8.8) / .8) * ease((home + .3 - a) / .6); if (rb > .02) { const uint32_t C[5] = {0xE0402F, 0xF28C28, 0xF7D038, 0x4CB56B, 0x3E8EDE}; for (int k = 0; k < 5; k++) { std::vector<Pt> r; double R = 1.45 - .07 * k; for (int i = 0; i <= 24; i++) { double b = PI * (1 - i / 24. * std::min(1.0, (a - 8.8) / .8)); r.push_back(P(-.6 + R * std::cos(b), R * 1.25 * std::sin(b))); } add(Prop::LINE, r, C[k], .06, false, false, .75 * rb); } }
            break; }
        case BALLGAME: { double g = ease((a - .5) / .5) * ease((9 - a) / .5); if (g > .02) { auto Q = [&](double x, double y) { return P(-2.08 - x * .42, y * g); }; for (int i = 1; i < 4; i++) { add(Prop::LINE, {Q(0, i * .24), Q(.4 + .6 * (1 - i * .24), i * .24)}, 0xAEB6C0, .012, false, false); add(Prop::LINE, {Q(i * .28, 0), Q(i * .13, .95)}, 0xAEB6C0, .012, false, false); }
                add(Prop::LINE, {Q(1, 0), Q(.42, .95), Q(0, .95)}, 0x8C95A1, .03); add(Prop::LINE, {Q(0, 0), Q(0, .97)}, DARK, .06, true); add(Prop::LINE, {Q(0, .01), Q(0, .96)}, 0xFCFCFA, .036, true, false); }
            for (double h : {2.4, 3.3}) if (a > h && a < h + .35) { double q = (a - h) / .35; Pt c = h < 3 ? P(-2.05, .95) : P(BX - .35, .9); for (int i = 0; i < 7; i++) { double b = 2 * PI * i / 7; add(Prop::LINE, {{c.x + (.08 + .15 * q) * H * std::cos(b), c.y + (.08 + .15 * q) * H * std::sin(b)}, {c.x + (.13 + .2 * q) * H * std::cos(b), c.y + (.13 + .2 * q) * H * std::sin(b)}}, 0xF5B414, .025, true, true, 1 - q); } }
            if (a > goalT() && a < 9) for (int i = 0; i < 14; i++) { double q = std::fmod((a - goalT()) * .7 + i * .13, 1); const uint32_t C[4] = {0xE0402F, 0xF7C531, 0x4CB56B, 0x3E8EDE}; oval(P(manU + .7 * std::sin(i * 2.4), 1.7 - 1.5 * q), .025, .018, C[i % 4], true, false, 1 - q); }
            break; }
        case TWIN: { if (past.empty()) break; auto& L = past.front().second; const uint32_t C = 0x3E8EDE; if (a > home + .7) break; Pt c = P(u, up); auto M = [&](double px, double py) { return Pt{c.x - px * size, c.y + py * size}; };
            for (int pass = 0; pass < 2; pass++) { for (auto& l : L) add(Prop::LINE, {M(l.x0, l.y0), M(l.x1, l.y1)}, C, .062 * size, true, !pass); auto& n = L[4]; double dx = n.x1 - n.x0, dy = n.y1 - n.y0, z = std::max(1.0, std::hypot(dx, dy)); Pt h{n.x1 + dx / z * .115 * H, n.y1 + dy / z * .115 * H}; std::vector<Pt> r; for (int i = 0; i <= 18; i++) { double b = 2 * PI * i / 18; r.push_back(M(h.x + .115 * H * std::cos(b), h.y + .115 * H * std::sin(b))); } add(Prop::LINE, r, C, .062 * size, true, !pass); if (pass && cap) for (auto& q : santa(M(n.x1, n.y1), M(h.x, h.y), .115 * H * size, -faceS)) add(q.kind, q.p, q.rgb, q.w / H, true, q.halo); }
            if (a > 10.2 && a < 10.7) { double q = (a - 10.2) / .5; Pt m = P(0, 1.08); for (int i = 0; i < 7; i++) { double b = 2 * PI * i / 7; add(Prop::LINE, {{m.x + (.05 + .12 * q) * H * std::cos(b), m.y + (.05 + .12 * q) * H * std::sin(b)}, {m.x + (.1 + .18 * q) * H * std::cos(b), m.y + (.1 + .18 * q) * H * std::sin(b)}}, 0xF5B414, .025, true, true, 1 - q); } }
            break; }
        case OOPS: if (a > 4.3 && a < 5.6) add(Prop::LINE, {{hand.x - .06 * H, hand.y}, {hand.x + .06 * H, hand.y}}, 0xF2C14E, .09, true); break;
        case CAT: if (a > 1.5 && a < home - 1.6 && catY > .1 && std::hypot((mx - stage) / H * dirS - u, (y - my) / H - up - .5) < .45) { Pt m{mx - x, my - y}; for (int i = 0; i < 6; i++) { double b = 2 * PI * i / 6 + t * 3; add(Prop::LINE, {{m.x + .12 * H * std::cos(b), m.y + .12 * H * std::sin(b)}, {m.x + .2 * H * std::cos(b), m.y + .2 * H * std::sin(b)}}, 0xF5B414, .022, true); } } break;
        default: break; }
        (void)dir;
    }
    template <class P_, class A_> void theDoor(P_ P, A_ add, double u, double y0, double z, double k, double open) const {
        auto D = [&](double dx, double dy) { return P(u + dx * z, y0 + dy * z * k); };
        add(Prop::AREA, {D(-.27, 0), D(-.27, 1.12), D(.27, 1.12), D(.27, 0)}, 0x7A4A22, 0, false, true); add(Prop::AREA, {D(-.21, 0), D(-.21, 1.05), D(.21, 1.05), D(.21, 0)}, open > .05 ? 0xFFE9A8 : 0x5A3517, 0, false, false);
        double r = .21 - .42 * (1 - .75 * open), sk = .07 * open; add(Prop::AREA, {D(.21, 0), D(.21, 1.05), D(r, 1.05 + sk), D(r, -sk * .6)}, 0xB9763B, 0, false, false); add(Prop::OVAL, {D(r + .05 * (1 - .6 * open), .5), {.022 * z * H, .022 * z * H}}, 0xF7C531, 0, false, false);
    }
    void addProps(Figure& o) const {
        if (lad > 0) {
            double u = lad * lad * (3 - 2 * lad), dx = ladTx - ladX, dy = ladTy - ladY, n = -dy / (.27 * H); Prop q; q.rgb = 0xC98A3C;
            auto at = [&](double k, double off) { return Pt{ladX + dx * k + off * H - x, ladY + dy * k - y}; };
            q.w = .028 * H; for (double k = .6 / n; k < u; k += 1 / n) { q.p = {at(k, -.15), at(k, .15)}; o.props.push_back(q); }
            q.w = .04 * H; for (double e : {-.15, .15}) { q.p = {at(0, e), at(u, e)}; o.props.push_back(q); }
        }
        if (st == ENTER || st == LEAVE) {
            double k = ease(t / .6) * ease((dur - t) / .6), open = ease((t - .65) / .35) * ease((dur - .9 - t) / .4), u = st == ENTER ? 0 : doorU;
            auto P = [&](double fx, double up) { return Pt{stage + dirS * fx * H - x, -up * H}; };
            auto add = [&](Prop::Kind n, std::vector<Pt> p, uint32_t c, double w = 0, bool front = false, bool halo = true) { Prop q; q.kind = n; q.p = std::move(p); q.rgb = c; q.w = w * H; q.front = front; q.halo = halo; o.props.push_back(std::move(q)); };
            if (k > .02) theDoor(P, add, u, 0, 1, k, open);
        }
        if (!playing(st)) return;
        const uint32_t WHITE = 0xFCFCFA, DARK = 0x4A5058, RED = 0xE0402F, GOLD = 0xE9A93C;
        double F = face, s = pop();
        Pt hand{o.lines[6].x1, o.lines[6].y1}, hand2{o.lines[8].x1, o.lines[8].y1};
        auto add = [&](Prop::Kind k, std::vector<Pt> p, uint32_t c, double w = 0, bool front = false, bool halo = true, double a = 1) {
            Prop q; q.kind = k; q.p = std::move(p); q.rgb = c; q.w = w * H; q.a = a; q.front = front; q.halo = halo; o.props.push_back(std::move(q)); };
        auto G = [&](double fx, double up) { return Pt{fx * F * H, -up * H}; };          // from the ground where he stands
        auto oval = [&](Pt c, double rx, double ry, uint32_t col, bool front = false, bool halo = true, double a = 1) { add(Prop::OVAL, {c, {rx * H, ry * H}}, col, 0, front, halo, a); };
        auto notes = [&](double fx, double up, int n) {
            for (int i = 0; i < n; i++) {
                double u = std::fmod(t * .4 + (double)i / n, 1); if (t * .4 + (double)i / n < 1) continue;   // the first ones start at the mouth
                double a = std::sin(PI * u), nx = fx + .5 * u + .06 * std::sin(u * 10 + i), nu = up + .5 * u; Pt c = G(nx, nu), top{c.x + .045 * H, c.y - .17 * H};
                add(Prop::LINE, {{c.x + .045 * H, c.y}, top, {top.x + .07 * H, top.y + .05 * H}}, FIG, .025, false, true, a); oval(c, .05, .038, FIG, false, true, a);
            } };
        auto hat = [&] {
            Pt h = {o.hx, o.hy - .1 * H};    // chef's hat
            for (int k = 0; k < 2; k++) for (int i = -1; i < 2; i++) { double q = k ? .065 : .082; oval({h.x + i * .065 * H, h.y - (i ? .13 : .16) * H}, q, q, k ? WHITE : DARK, true, !k); }   // dark edge, so it shows on white windows
            add(Prop::LINE, {{h.x - .09 * H, h.y}, {h.x - .09 * H, h.y - .1 * H}}, DARK, .034, true, false); add(Prop::LINE, {{h.x + .09 * H, h.y}, {h.x + .09 * H, h.y - .1 * H}}, DARK, .034, true, false);
            add(Prop::AREA, {{h.x - .09 * H, h.y}, {h.x - .09 * H, h.y - .13 * H}, {h.x + .09 * H, h.y - .13 * H}, {h.x + .09 * H, h.y}}, WHITE, 0, true, false);
            add(Prop::LINE, {{h.x - .09 * H, h.y}, {h.x + .09 * H, h.y}}, 0xB9BEC6, .02, true, false);
        };
        auto box = [&](double x0, double x1, double y0, double y1, uint32_t c, bool halo = true, bool front = false) { add(Prop::AREA, {G(x0, y0), G(x0, y1), G(x1, y1), G(x1, y0)}, c, 0, front, halo); };
        auto steam = [&](double fx, double up) { for (int i = 0; i < 2; i++) { double u = std::fmod(t * .5 + i * .5, 1); std::vector<Pt> q;
            for (int k = 0; k < 7; k++) q.push_back(G(fx - .05 + i * .1 + .02 * std::sin(k * 1.1 + t * 4), up + .2 * u + k * .025));
            add(Prop::LINE, q, 0xAEB6C0, .018, false, true, .8 * std::sin(PI * u)); } };
        const double r0 = p.v[0] + spin; Pt ux{std::cos(r0) * faceS, std::sin(r0)}, uy{std::sin(r0) * faceS, -std::cos(r0)};     // along and up his body
        auto from = [&](Pt o0, double a, double u) { return Pt{o0.x + (ux.x * a + uy.x * u) * H, o0.y + (ux.y * a + uy.y * u) * H}; };
        auto beanie = [&](uint32_t c) {
            Pt h{o.hx, o.hy}; std::vector<Pt> q; for (int i = 0; i <= 8; i++) { double a = PI * i / 8; q.push_back(from(h, -.15 * std::cos(a), .035 + .16 * std::sin(a))); }
            add(Prop::AREA, q, c, 0, true); add(Prop::LINE, {from(h, -.145, .045), from(h, .145, .045)}, 0xF7C531, .045, true, false); oval(from(h, 0, .215), .045, .045, 0xF7C531, true); };
        auto snow = [&] {
            for (int i = 0; i < 6; i++) { double u = std::fmod(t * 1.6 + i / 6., 1); if (t > 1.2 && dur - t > 1.4 && lift < .05 && pace > .3) oval(G(-.25 - .55 * u, .03 + .22 * u * (1 - u) * (1 + i % 3)), .035 * (1 - .5 * u), .035 * (1 - .5 * u), 0xCFE4F7, false, true, 1 - u); }
            for (int i = 0; i < 9; i++) { double u = std::fmod(t * .22 + i * .37, 1); oval({(-1.2 + .3 * i + .08 * std::sin(t * 2 + i)) * H, (-1.6 + 1.55 * u) * H}, .018, .018, 0x9CC3E6, false, true, .9 * std::sin(PI * u)); } };
        switch (st) {
        case MUSIC: tuneProps(o, s, add, oval); break;
        case SHOCK: {
            const uint32_t EDGE = 0xE08A00, BOLT = 0xFFD23F, CORE = 0xFFFBE0, SKIN = 0x26324E; Pt hip{o.lines[4].x0, o.lines[4].y0}, bum{hip.x - F * .06 * H, hip.y};
            for (int i = -3; i <= 3 && hair() > .02; i++) { double a = i * .34, l = (.12 + .035 * (i & 1)) * hair(), z = t < LANDS ? .012 * std::sin(t * 60 + i * 2) : 0; Pt h{o.hx, o.hy}; add(Prop::LINE, {from(h, .115 * std::sin(a), .115 * std::cos(a)), from(h, (.115 + l) * std::sin(a) + z, (.115 + l) * std::cos(a))}, FIG, .03); }
            double k = ease((HIT + .42 - t) / .25), grow = std::clamp((t - HIT + .1) / .1, 0.0, 1.0);
            if (grow > 0 && k > .02) {                          // down behind him and in from the side
                double top = -(y - skyY), end = -.62 * H, len = end - top; int n = std::max(1, (int)std::lround(len / (.42 * H))); std::vector<Pt> q;
                for (int i = 0; i <= n; i++) { double u = (double)i / n, side = i == 0 ? 0 : (i % 2 ? 1 : -1) * (.1 + .07 * std::sin(i * 2.7)); q.push_back({(-F * (.42 - .06 * u) + side) * H, top + len * u}); }
                if (t >= HIT) { q.push_back({-F * .2 * H, std::min(bum.y - .06 * H, end + .1 * H)}); q.push_back({-F * .3 * H, bum.y - .01 * H}); q.push_back(bum); }
                else q.resize(std::max<size_t>(2, (size_t)std::lround(grow * q.size())));
                std::vector<std::vector<Pt>> forks; for (int i = 2; i + 1 < n && i < (int)q.size() - 1; i += 3) { Pt c = q[i]; double d = i % 2 ? 1 : -1; forks.push_back({c, {c.x + d * .2 * H, c.y + .16 * H}, {c.x + d * .22 * H, c.y + .36 * H}}); }
                struct { uint32_t c; double w; } L[] = {{EDGE, .125}, {BOLT, .085}, {CORE, .03}};
                for (auto& z : L) { for (auto& f : forks) add(Prop::LINE, f, z.c, z.w * .5, true, false, k); add(Prop::LINE, q, z.c, z.w, true, false, k); }
            }
            if (t > HIT && t < HIT + .45) { double u = (t - HIT) / .45; oval(bum, .12 + .2 * u, .12 + .2 * u, 0xFFE86B, true, false, .55 * (1 - u)); }
            if ((t > HIT + .04 && t < HIT + .3) || (t > HIT + .42 && t < HIT + .66)) {             // the bones show: twice, and calmly
                for (auto& l : o.lines) add(Prop::LINE, {{l.x0, l.y0}, {l.x1, l.y1}}, SKIN, .13, true, false);
                oval({o.hx, o.hy}, .15, .15, SKIN, true, false);
                for (int i = 0; i < 9; i++) { auto& l = o.lines[i]; double dx = l.x1 - l.x0, dy = l.y1 - l.y0, m = std::max(1e-6, std::hypot(dx, dy)); dx /= m; dy /= m; Pt a{l.x0 + dx * .035 * H, l.y0 + dy * .035 * H}, b{l.x1 - dx * .035 * H, l.y1 - dy * .035 * H};
                    add(Prop::LINE, {a, b}, WHITE, .03, true, false); if (i != 4) for (Pt c : {a, b}) for (int e : {-1, 1}) oval({c.x - dy * e * .018 * H, c.y + dx * e * .018 * H}, .022, .022, WHITE, true, false);
                    else for (int r = 0; r < 3; r++) { double u = .42 + .19 * r, z = (.055 + .01 * r) * H; Pt c{l.x0 + (l.x1 - l.x0) * u, l.y0 + (l.y1 - l.y0) * u}; add(Prop::LINE, {{c.x - dy * z, c.y + dx * z}, {c.x + dy * z, c.y - dx * z}}, WHITE, .02, true, false); } }
                Pt h{o.hx, o.hy}; oval(from(h, 0, .02), .1, .092, WHITE, true, false); add(Prop::LINE, {from(h, -.04, -.075), from(h, .04, -.075)}, WHITE, .07, true, false);
                for (int e : {-1, 1}) oval(from(h, .042 * e, .015), .028, .032, SKIN, true, false); for (int i = -1; i < 2; i++) add(Prop::LINE, {from(h, .025 * i, -.065), from(h, .025 * i, -.095)}, SKIN, .01, true, false);
            }
            if (t > HIT && t < 1.7) for (int i = 0; i < 5; i++) {  // small sparks around him
                double u = std::fmod((t - HIT) * 1.5 + i * .37, 1), a = i * 2.4 + 1, r = .42 + .2 * u; Pt c{hip.x + r * H * std::cos(a), hip.y - (.12 + r * std::sin(a)) * H}, d{.05 * H * std::cos(a), -.05 * H * std::sin(a)};
                add(Prop::LINE, {{c.x - d.x, c.y - d.y}, {c.x + d.y * .7, c.y - d.x * .7}, {c.x - d.y * .7, c.y + d.x * .7}, {c.x + d.x, c.y + d.y}}, 0xF5B414, .022, true, true, std::sin(PI * u) * ease((1.7 - t) / .4)); }
            if (t > LANDS) for (int i = 0; i < 4; i++) {           // and smoke
                double u = std::fmod((t - LANDS) * .45 + i * .25, 1); if ((t - LANDS) * .45 < 1 - i * .25 - .01 && i) continue;
                oval({bum.x - F * (.05 + .16 * u + .03 * std::sin(u * 8 + i)) * H, bum.y - (.02 + .75 * u) * H}, .035 + .055 * u, .035 + .055 * u, 0x9AA2AD, true, false, .75 * std::sin(PI * std::min(1.0, u + .15)) * ease((dur - t) / 1.2)); }
            break; }
        case BALLOONS: {
            const uint32_t C[5] = {RED, 0x3E8EDE, 0xF7C531, 0x4CB56B, 0xB266D9}; const double X[5] = {-.34, -.17, .02, .2, .36}, U[5] = {.62, .86, .7, .9, .6};
            for (int i = 0; i < 5; i++) { Pt c{hand.x + (X[i] * s + .03 * std::sin(t * 1.8 + i)) * H, hand.y - (U[i] + .02 * std::sin(t * 2.3 + i * 2)) * s * H};
                add(Prop::LINE, {hand, {(hand.x + c.x) / 2 + .02 * H, (hand.y + c.y) / 2}, {c.x, c.y + .16 * H * s}}, 0x7A828C, .012);
                add(Prop::AREA, {{c.x, c.y + .13 * H * s}, {c.x - .03 * H * s, c.y + .18 * H * s}, {c.x + .03 * H * s, c.y + .18 * H * s}}, C[i]);
                oval(c, .125 * s, .15 * s, C[i]); oval({c.x - .045 * H * s, c.y - .06 * H * s}, .025 * s, .04 * s, WHITE, false, false, .75); }
            break; }
        case CAR: {
            double k = carOut(); if (k < .02) break; bool on = t > 2.2 && dur - t > 1.2;
            double j = on ? .01 * std::sin(phase * 2.3) : 0; auto K = [&](double fx, double u) { return Pt{fx * faceS * H, -(u + (u > .13 ? j : 0)) * k * H}; };
            if (on) for (int i = 0; i < 4; i++) { double u = std::fmod(t * 1.3 + i * .25, 1); oval(K(-.7 - .5 * u, .15 + .15 * u), .03 + .05 * u, .03 + .05 * u, 0xBFC5CC, false, true, .8 * (1 - u)); }
            add(Prop::LINE, {K(.27, .38), K(.17, .64)}, 0x8FB9D8, .035, true);                                        // windscreen
            add(Prop::AREA, {K(-.63, .13), K(-.66, .34), K(-.56, .4), K(-.28, .4), K(-.2, .33), K(.14, .33), K(.26, .4), K(.56, .35), K(.67, .27), K(.67, .13)}, RED, 0, true);
            add(Prop::LINE, {K(-.18, .3), K(-.18, .17), K(.16, .17), K(.16, .3)}, 0xA82A1D, .014, true, false); add(Prop::LINE, {K(.05, .27), K(.11, .27)}, WHITE, .016, true, false);
            oval(K(.62, .27), .035, .035 * k, 0xFFE680, true, false); add(Prop::LINE, {K(-.68, .15), K(.7, .15)}, 0xC9CED6, .03, true, false);
            for (double fx : {-.4, .4}) { Pt c = K(fx, .12); oval(c, .125, .125 * k, 0x24272C, true); oval(c, .06, .06 * k, 0xC9CED6, true, false);
                double a = phase * 1.5 * (faceS > 0 ? 1 : -1); add(Prop::LINE, {{c.x - .055 * H * std::cos(a), c.y - .055 * H * k * std::sin(a)}, {c.x + .055 * H * std::cos(a), c.y + .055 * H * k * std::sin(a)}}, DARK, .02, true, false); }
            break; }
        case SKI: {
            snow(); beanie(RED);
            for (int i = 0; i < 2; i++) { Pt f{o.lines[1 + 2 * i].x1, o.lines[1 + 2 * i].y1}; add(Prop::LINE, {from(f, -.33 * s, -.02), from(f, .33 * s, -.02), from(f, .43 * s, .05)}, i ? 0x2F6DB5 : 0x3E8EDE, .035, true);
                Pt h = i ? hand2 : hand, e = from(h, -.2 * s, -.46 * s); if (lift < .05) e.y = std::min(e.y, -.02 * H); add(Prop::LINE, {from(h, .02, .05), e}, 0x6B737D, .02); oval({h.x + (e.x - h.x) * .86, h.y + (e.y - h.y) * .86}, .03, .015, 0x6B737D); }
            break; }
        case BOARD: {
            snow(); beanie(0x4CB56B); Pt f{(o.lines[1].x1 + o.lines[3].x1) / 2, (o.lines[1].y1 + o.lines[3].y1) / 2};
            add(Prop::LINE, {from(f, -.46 * s, .05), from(f, -.34 * s, -.02), from(f, .34 * s, -.02), from(f, .46 * s, .05)}, 0xF28C28, .06, true); add(Prop::LINE, {from(f, -.2 * s, -.02), from(f, .2 * s, -.02)}, 0x7A3FC0, .025, true, false);
            break; }
        case DRAW: {
            const uint32_t WOOD = 0xA9713E, CHALK = 0xF4F6F0; double kb = ease((t - .2) / 1.4) * (act <= 0 ? 1 : var == DOOR ? ease((3.1 - act) / .7) : ease((dur - t) / .8));
            double tip = var == BALLGAME ? 1.42 * std::pow(std::clamp((act - 3.3) / .55, 0.0, 1.0), 2) * ease((9.4 - act) / .7) : 0;
            auto P = [&](double u, double up) { return Pt{stage + dirS * u * H - x, -up * H}; };
            auto B = [&](Pt q) { double u = q.x - BX - .38, v = q.y * kb; return P(BX + .38 + u * std::cos(tip) + v * std::sin(tip), v * std::cos(tip) - u * std::sin(tip)); };
            const double home = homeT(), h1 = ease((act - home) / .7), out = ease((t - WAKE) / (LANDED - WAKE)); bool gone = erased(), inside = t < WAKE || (act > home + .7 && !gone && var != CLOUD) || (var == SWIRL);
            if (kb > .02) {
                for (double e : {-.33, .33}) add(Prop::LINE, {B({BX + e * .75, 1.36}), B({BX + e * 1.15, 0})}, WOOD, .045);
                auto rect = [&](double g, double u0, double u1, uint32_t c, bool halo) { add(Prop::AREA, {B({BX - .47 - g, u0 - g}), B({BX - .47 - g, u1 + g}), B({BX + .47 + g, u1 + g}), B({BX + .47 + g, u0 - g})}, c, 0, false, halo); };
                rect(.035, .56, 1.24, WOOD, true); rect(0, .56, 1.24, 0x2C5A48, false); add(Prop::LINE, {B({BX - .3, .53}), B({BX + .3, .53})}, 0x8A5A2E, .035, false, false);
                auto lines = [&](int b, double p, double al) { std::vector<std::vector<Pt>> L; chalk(b, p, &L); for (auto& q : L) { std::vector<Pt> r; for (auto& e : q) r.push_back(B(e)); add(Prop::LINE, r, CHALK, .016, false, false, al); } };
                if (var == CLOUD && act > 5.8) lines(SUN, (act - 5.8) / 1.6, act < 8 || act > home + .7 ? 1 : .13);
                if (var == OOPS && act > 5.7) lines(PONY, (act - 5.7) / 1.9, act < 7.9 || act > home + .7 ? 1 : .13);
                if (t > DRAW0 && !((var == OOPS || var == CLOUD) && act > 5.5)) { std::vector<std::vector<Pt>> L; chalk(var, drawn(), &L, var == SWIRL && t > DRAW1 ? 7 * (t - DRAW1) : 0); double al = inside ? (t > DRAW1 && t < WAKE ? .6 + .4 * std::sin(t * 30) : 1) : .13, wob = t > DRAW1 && t < WAKE ? .012 * std::sin(t * 40) : 0;
                    for (auto& q : L) { std::vector<Pt> r; for (auto& e : q) r.push_back(B({e.x + wob, e.y})); add(Prop::LINE, r, CHALK, .016, false, false, al); } }
                if ((t > DRAW0 - .2 && t < DRAW1) || (var == CLOUD && act > 5.7 && act < 7.5) || (var == OOPS && act > 5.6 && act < 7.7)) oval(hand, .02, .02, CHALK, true, true);
            }
            if (t > WAKE && t < WAKE + .8) for (int i = 0; i < 8; i++) { double q = (t - WAKE) / .8, a = i * PI / 4; oval(P(BX + (.15 + .4 * q) * std::cos(a), .9 + (.12 + .35 * q) * std::sin(a)), .05 + .05 * q, .05 + .05 * q, 0xE8ECE6, true, true, 1 - q); }
            if (var == SWIRL && act > 2.85 && act < 7.45) { double off = .24 * std::sin((act - 2.85) * 2.1); if (act > 3.7 && act < 5.8) off = .24 * std::sin(.85 * 2.1); Pt c = P(BX + off, .63); auto M = [&](double px, double py) { return Pt{c.x + px * .46, c.y + py * .46}; };      // he is a chalk drawing now
                for (auto& l : o.lines) add(Prop::LINE, {M(l.x0, l.y0), M(l.x1, l.y1)}, CHALK, .03, false, false); std::vector<Pt> r; for (int i = 0; i <= 14; i++) { double a = 2 * PI * i / 14; r.push_back(M(o.hx + o.hr * std::cos(a), o.hy + o.hr * std::sin(a))); } add(Prop::LINE, r, CHALK, .03, false, false); }
            if (var == SWIRL && act > 7.4 && act < 9.2) for (int i = 0; i < 9; i++) { double q = std::fmod(act * 1.3 + i / 9., 1); oval(P(manU + .4 * std::sin(i * 2.4) * (.5 + q), lift + .45 + .35 * std::cos(i * 1.7) + .2 * q), .03 + .04 * q, .03 + .04 * q, 0xD5DBD4, true, true, (1 - q) * std::min(1.0, (9.2 - act) * 2)); }
            if (t <= WAKE || inside) break;
            if (var == DOOR) {                                 // on the board, and then a real one where he comes out
                auto door = [&](double u, double y0, double z, double k, double open) { theDoor(P, add, u, y0, z, k, open); };
                if (!moved) { if (kb > .02) door(BX, .58 * kb, .57 * ease((t - WAKE) / .5) * (kb > .9 ? 1 : kb), 1, ease((act - 1.0) / .35) * ease((2.6 - act) / .3)); }
                else { double k = ease((act - 3.3) / .6) * ease((dur - t) / .7); if (k > .02) door(0, 0, 1, k, ease((act - 4) / .35) * ease((6 - act) / .4)); }
                break; }
            // the animal, on its way out, loose, or on its way back
            double u = beastAt(act), w = (beastAt(act + .03) - beastAt(act - .03)) / .06, dir = w > .15 ? 1 : w < -.15 ? -1 : -1, size = 1, up = 0, al = 1, k = 0, amp = std::clamp(std::fabs(w) * 1.2, 0.0, .9), T = t;
            static const double PH[BEASTS] = {9, 5, 8, 14, 10, 16, 9, 1, 1, 1, 1, 8, 1, 8, 1}; double run = u * PH[var]; int shape = var; if (act > 0) up = airAt(act);
            if (var == CAT) w = catV; if (var == CAT) dir = catV > .2 ? 1 : catV < -.2 ? -1 : (mx - stage) * dirS / H > catU ? 1 : -1;
            if (var == SPIDER) k = ease((act - 3.4) / .4) * ease((7 - act) / .3); if (var == SNAKE) k = ease((act - 1.7) / .8) * ease((home - .1 - act) / .6);
            if (var == FROG) k = act > 3.85 && act < 8 ? (act > 7.05 ? 1 : .5) * std::min(1.0, (act - 3.85) * 5) * (act > 7.8 ? (8 - act) * 5 : 1) : 0;
            if (var == CLOUD && act > 8) { shape = SUN; k = 1; } if (var == OOPS && act > 7) shape = PONY; if (var == OOPS && act > 2.9 && act < 7) dir = 1; if (var == OOPS && shape == PONY && std::fabs(w) > .3) up = .13 * std::fabs(std::sin(u * 7));
            if (var == PIG) { if (act > 7 && fin % 3) dir = fin % 3 == 1 ? 1 : 1; else if (act > 6.6) dir = 1; if (fin % 3 == 0 && act > 8.1 && act < 10.2) up = .12 * std::fabs(std::sin(t * 8)); }
            if (var == DOG) { k = 1; if (act > 1 && act < 2.75) dir = -1; if (act > 2.75 && act < 6.4) dir = 1; if (act > 8.1 && act < home) up = .09 * std::fabs(std::sin(t * 9)); }
            if (var == HEN) { if (act > 1.5 && act < 2.1) k = -std::fabs(std::sin((act - 1.5) * 10.5)); if (act > 3.3 && act < 4.4) { k = 1; up = .02 * std::sin(t * 40); } if (act > 5.6 && act < 7) k = -.5 - .5 * std::sin(act * 8); }
            if (var == ELEPHANT) k = act > .6 && act < 1.5 ? 1.25 * std::sin(PI * (act - .6) / .9) : std::max({0.0, spray(), act > 1.4 && act < 9 ? .55 : 0.0});
            if (act <= 0) { Fit f = fit(var); double u0 = BX + f.cx * f.s, up0 = .9 - f.cy * f.s, land = var == UFO || var == CLOUD ? 1.1 : 0; size = f.s + (1 - f.s) * out; u = u0 + (1.6 - u0) * out; up = up0 * (1 - out) + land * out + (land > 0 ? .4 : 1.6) * out * (1 - out); }
            if (var == OOPS && shape == PONY && act < 8.7) { double q = ease((act - 7.9) / .8); Fit f = fit(PONY); double u0 = BX + f.cx * f.s, up0 = .9 - f.cy * f.s; if (act < 7.9) al = 0; size = f.s + (1 - f.s) * q; u = u0 + (1.6 - u0) * q; up = up0 * (1 - q) + 1.6 * q * (1 - q); dir = -1; }
            if (var == OOPS && act > 4.4 && act < 7) { al = 1 - ease((act - 4.5) / .9); if (act < 5.8) for (int i = 0; i < 9; i++) { double q = std::fmod(act * .9 + i / 9., 1); oval(P(u + .3 * std::sin(i * 2.4) * (.6 + q), .35 + .25 * std::cos(i * 1.7) + .25 * q), .03 + .04 * q, .03 + .04 * q, 0xDDE2DC, true, true, (1 - q) * std::min(1.0, (5.8 - act) * 2)); } }
            if (var == CLOUD && act > 8 && act < home) { double q = ease((act - 8) / .8); size = .8 + .5 * q; up = .7 + 1.25 * q; }
            if (var == PIG && gone) { al = 1 - ease((act - 7.9) / 1.2); if (act > 7.8 && act < 9.6) for (int i = 0; i < 10; i++) { double q = std::fmod(act * .9 + i * .1, 1); oval(P(u + .3 * std::sin(i * 2.4) * (.6 + q), .28 + .2 * std::cos(i * 1.7) + .25 * q), .03 + .04 * q, .03 + .04 * q, 0xDDE2DC, true, true, (1 - q) * std::min(1.0, (9.6 - act) * 2)); } }
            else if (act > home) { dir = 1; Fit f = fit(shape); size = (var == CLOUD ? 1.3 : 1) + (f.s - (var == CLOUD ? 1.3 : 1)) * h1; u += (BX - f.cx * f.s - u) * h1; double hi = airAt(act); if (var == CLOUD) hi = 1.95; up = hi * (1 - h1) + (.9 - f.cy * f.s) * h1 + (hi > .5 ? 0 : 1.6) * h1 * (1 - h1); }
            auto put = [&](const std::vector<Shape>& L, double u, double up, double dir, double size, double al, bool front) { for (int pass = 0; pass < 2; pass++) for (auto& q : L) {       // edges first, so the parts melt together
                if (q.oval) oval(P(u + dir * q.p[0].x * size, up + q.p[0].y * size), q.p[1].x * size, q.p[1].y * size, q.c, front, !pass, al);
                else { std::vector<Pt> r; for (auto& e : q.p) r.push_back(P(u + dir * e.x * size, up + e.y * size)); add(Prop::LINE, r, q.c, q.w * size, front, !pass, al); } if (al < 1 && pass) break; } };
            if (al > .02 && var != TWIN) put(beast(shape, run, amp, k, T), u, up, dir, size, al, var != ELEPHANT && var != UFO);
            if (var >= CAT) storyProps(o, u, up, dir, size, P, add, oval);
            auto hearts = [&](double hu, double hup) { for (int i = 0; i < 3; i++) { double q = std::fmod(t * .6 + i / 3., 1), z = .045 + .02 * q; Pt c = P(hu + .12 * std::sin(i * 2.6 + q * 4), hup + .5 * q); double al = std::sin(PI * q);
                std::vector<Pt> r; for (int j = 0; j <= 16; j++) { double a = 2 * PI * j / 16, sx = std::sin(a); r.push_back({c.x + z * H * 1.1 * sx * sx * sx, c.y - z * H * (.81 * std::cos(a) - .31 * std::cos(2 * a) - .13 * std::cos(3 * a))}); } add(Prop::AREA, r, RED, 0, true, true, al); } };
            if (var == PIG) {
                if (fin % 3 == 1 && act > 8 && act < home) hearts(.6, .65);
                if (gone && act > 7.2 && act < 9.4) { double a = std::atan2(hand.y, hand.x); (void)a; add(Prop::LINE, {{hand.x - .06 * H, hand.y}, {hand.x + .06 * H, hand.y}}, 0xF2C14E, .09, true); }
                if (fin % 3 == 0 && act > 8.1 && act < 10.2) for (int i = 0; i < 3; i++) { double a = t * 7 + i * 2.094; oval({o.hx + .22 * H * std::cos(a), o.hy - .2 * H + .06 * H * std::sin(a)}, .035, .035, 0xF5B414, true); }
            } else if (var == ELEPHANT) {
                const uint32_t WATER = 0x5FB4EE; bool third = act > 5.9 && act < 9.3, brolly = third && fin % 2 == 0; double wet = ease((act - 2) / 6) * ease((home + 1.2 - act) / 1.2);
                if (wet > .01) oval(P(manU, .012), .55 * wet, .035 * wet, WATER, false, false, .75);
                if (brolly) { double g = ease((act - 5.9) / .4) * ease((9.3 - act) / .3); Pt top{hand.x, hand.y - .62 * H}; std::vector<Pt> r; for (int i = 0; i <= 12; i++) { double a = PI * i / 12; r.push_back({top.x - .5 * g * H * std::cos(a), top.y + .2 * H - .26 * H * std::sin(a)}); }
                    add(Prop::LINE, {{hand.x, hand.y + .06 * H}, top}, DARK, .025, true); add(Prop::AREA, r, 0xB266D9, 0, true); for (double e : {-.25, .25}) add(Prop::LINE, {{top.x, top.y - .05 * H}, {top.x + e * g * H, top.y + .2 * H}}, 0x8E47B5, .014, true, false); }
                double w3 = spray(); if (w3 > 0) { auto L = beast(var, run, amp, k, T); Pt tip{0, 0}; for (auto& q : L) if (!q.oval && q.p.size() == 10) tip = q.p.back();
                    double x0 = u - tip.x, y0 = tip.y, x1 = manU + (brolly ? .15 : 0), y1 = brolly ? 1.35 : .85;
                    for (int i = 0; i < 26; i++) { double q = std::fmod(t * 2.1 + i / 26., 1), j = .05 * std::sin(i * 5.3); if (q > w3 * 1.05) continue; double r = .033 + .016 * std::fabs(std::sin(i * 3.1)); oval(P(x0 + (x1 - x0) * q + j * q, y0 + (y1 - y0) * q + 1.5 * q * (1 - q) + j * q), r, r * 1.15, i % 3 ? WATER : 0xA9D8F7, true, i % 2 == 0, .95); }
                    for (int i = 0; i < 12; i++) { double q = std::fmod(t * 1.9 + i / 12., 1), v = (i % 2 ? 1 : -1) * (.15 + .35 * std::fabs(std::sin(i * 2.7))); oval(P(x1 + v * q * (brolly ? 1.5 : 1), y1 + .5 * q - 1.6 * q * q), .02, .025, WATER, true, false, w3 * (1 - q)); } }
                if (act > 2.2 && !brolly && act < home) for (int i = 0; i < 5; i++) { double q = std::fmod(t * 1.1 + i * .2, 1); oval(P(manU + .13 * std::sin(i * 2.3), .85 - .7 * q), .013, .022, WATER, true, false, 1 - q); }
                if (third && !brolly) for (int i = 0; i < 9; i++) { double q = std::fmod(t * .5 + i / 9., 1); oval(i < 5 ? Pt{o.hx + (i - 2) * .055 * H, o.hy - (.11 + .03 * (i % 2)) * H} : P(manU + .35 * std::sin(i * 2.2 + t), .5 + .8 * q), .045, .045, i < 5 ? 0xCBE5F7 : 0xBFE0F6, true, true, i < 5 ? 1 : 1 - q); }
            } else if (var == DOG) {
                auto stick = [&](Pt a, Pt b, double w) { add(Prop::LINE, {a, b}, 0x8A5A2E, w, true); }; Pt m = P(u + dir * .38, up + .4); bool late = act > 6.5;
                auto fly = [&](double q, double from, double to) { Pt c = P(from + (to - from) * q, .8 * (1 - q) + 2.6 * q * (1 - q) + .03); double a = t * 16; stick({c.x - .13 * H * std::cos(a), c.y - .13 * H * std::sin(a)}, {c.x + .13 * H * std::cos(a), c.y + .13 * H * std::sin(a)}, .035); };
                if (act > .5 && act < 1.45) stick({hand.x - .1 * H, hand.y - .05 * H}, {hand.x + .14 * H, hand.y + .02 * H}, .035);
                else if (act >= 1.45 && act < 2.2) fly((act - 1.45) / .75, -1, -2.25);
                else if (act >= 2.2 && act < 2.7) stick(P(-2.38, .025), P(-2.12, .025), .035);
                else if (act >= 2.7 && act < 4.1) stick({m.x - .13 * H, m.y}, {m.x + .13 * H, m.y}, .035);
                else if (act >= 4.1 && act < 4.65) stick({hand.x - .1 * H, hand.y - .05 * H}, {hand.x + .14 * H, hand.y + .02 * H}, .035);
                else if (act >= 4.65 && act < 5.6) fly((act - 4.65) / .95, -.3, 2.25);
                else if (!late && act >= 5.6) stick(P(2.12, .025), P(2.38, .025), .035);
                else if (late && act < home + .5) { if (fin % 2) m.y += .13 * H; if (act > 8.2) m = {P(-.1, 0).x, std::min(-.08 * H, m.y + (act - 8.2) * 2.5 * H)}; else if (act > 8) m.x += (P(-.1, 0).x - m.x) * (act - 8) / .2; if (fin % 2) { stick({m.x - .42 * H, m.y}, {m.x + .42 * H, m.y}, .13); for (double e : {-.42, .42}) oval({m.x + e * H, m.y}, .035, .06, 0xE3BE8A, true, false); add(Prop::LINE, {{m.x + .15 * H, m.y - .05 * H}, {m.x + .22 * H, m.y - .17 * H}}, 0x8A5A2E, .035, true); oval({m.x + .25 * H, m.y - .19 * H}, .045, .03, 0x4CB56B, true); }      // a whole log ...
                    else { oval({m.x + dir * dirS * .03 * H, m.y + .02 * H}, .1, .07, 0xFFD23F, true); oval({m.x + dir * dirS * .09 * H, m.y - .09 * H}, .055, .055, 0xFFD23F, true); add(Prop::LINE, {{m.x + dir * dirS * .14 * H, m.y - .085 * H}, {m.x + dir * dirS * .18 * H, m.y - .08 * H}}, 0xF28C28, .03, true, false); oval({m.x + dir * dirS * .1 * H, m.y - .105 * H}, .01, .012, 0x24272C, true, false); } }       // ... or a rubber duck
                if (act > 8.4 && act < home) hearts(-.4, .7);
            } else if (var == HEN) {
                int n = fin % 2 ? 3 : 1; for (int i = 0; i < n; i++) { double eu = .22 - i * .17, crack = 7.05 + i * .25, laid = 4.3 + i * .12;
                    if (act < laid) continue;
                    double sh = act > 5.7 && act < crack ? .012 * std::sin(t * 38 + i) : 0;
                    if (act < crack) { oval(P(eu + sh, .085), .062, .08, 0xE8CFA8, true); oval(P(eu + sh - .015, .11), .015, .02, 0xFFF6E6, true, false); if (act > 6.3) { Pt c = P(eu + sh, .1); add(Prop::LINE, {{c.x - .05 * H, c.y}, {c.x - .02 * H, c.y - .025 * H}, {c.x + .01 * H, c.y + .012 * H}, {c.x + .05 * H, c.y - .015 * H}}, 0x7A5C34, .012, true, false); } continue; }
                    double al2 = ease((home + .5 - act) / .8); for (int e : {-1, 1}) add(Prop::AREA, {P(eu + e * .09 - .05, .05), P(eu + e * .09 - .03, .005), P(eu + e * .09 + .03, .005), P(eu + e * .09 + .05, .05), P(eu + e * .09 + .02, .03), P(eu + e * .09 - .02, .055)}, 0xE8CFA8, 0, true, true, al2);
                    double lag = act - .55 - i * .22, c0 = manAt(lag) , go = ease((act - crack - .5) / .8), cu = eu + (c0 + .28 + i * .17 - eu) * go, v = manAt(lag + .05) - manAt(lag - .05), hop = act < crack + .4 ? .5 * std::sin(PI * std::clamp((act - crack) / .4, 0.0, 1.0)) * .5 : (std::fabs(v) > .01 || go < 1 ? .035 * std::fabs(std::sin(t * 16 + i)) : 0), sz = 1;
                    if (act > home - .5) { double q = ease((act - home + .5 - i * .1) / .9); cu += (BX - cu) * q; hop += .55 * q + 1.6 * q * (1 - q); sz = 1 - .4 * q; if (act > home + .65) continue; }
                    put(beast(CHICK, 0, 0, 0, t), cu, hop, act > home - .5 || v > .005 ? 1 : -1, sz, 1, true); }
            }
            break; }
        case MAGIC: {
            const uint32_t HAT = 0x24272C; box(.38, .38 + .5 * s, .26, .3, 0x9C6B3F); box(.43, .47, 0, .26, 0x9C6B3F); box(.79, .83, 0, .26, 0x9C6B3F); if (s < 1) break;
            double u = ease((t - 3.3) / .9), hop = u >= 1 ? .03 * std::fabs(std::sin(t * 4)) : 0, by = .36 + .24 * u + hop, tw = .02 * std::sin(t * 6);
            if (u > 0) {                                                                                              // the rabbit
                for (int e : {-1, 1}) for (int k = 0; k < 3; k++) { Pt c = G(.63 + e * .045 + (e > 0 ? tw : 0), by + .17); double g = k == 0 ? .012 : k == 1 ? 0 : -.014; oval(c, .028 + g, .1 + g, k == 0 ? DARK : k == 1 ? WHITE : 0xF6B8C6, false, k == 0); }
                oval(G(.63, by), .102, .097, DARK); oval(G(.63, by), .09, .085, WHITE, false, false);
                for (int e : {-1, 1}) oval(G(.63 + e * .035, by + .02), .013, .016, HAT, false, false);
                oval(G(.63, by - .015), .014, .01, 0xE87D93, false, false); }
            add(Prop::AREA, {G(.53, .3), G(.51, .5), G(.75, .5), G(.73, .3)}, HAT); add(Prop::LINE, {G(.525, .35), G(.735, .35)}, RED, .035, false, false); add(Prop::LINE, {G(.45, .5), G(.81, .5)}, HAT, .04, false, false);
            if (t > 3 && t < 4) for (int i = 0; i < 7; i++) { double q = t - 3, a = i * PI / 6; oval(G(.63 + (.08 + .28 * q) * std::cos(a), .55 + (.05 + .28 * q) * std::sin(a)), .06 + .05 * q, .06 + .05 * q, 0xD9D3EE, true, true, 1 - q); }
            add(Prop::LINE, {hand, {hand.x + F * .2 * H, hand.y + (t < 3.2 ? .02 : -.12) * H}}, HAT, .03, true); oval({hand.x + F * .2 * H, hand.y + (t < 3.2 ? .02 : -.12) * H}, .02, .02, WHITE, true);
            for (int i = 0; i < 5; i++) { double q = std::fmod(t * .8 + i / 5., 1), z = .03 * std::sin(PI * q); Pt c = t < 3.2 ? G(.5 + .07 * i, .6 + .2 * q) : G(.35 + .14 * i, .95 + .25 * std::fabs(std::sin(i * 2.1)) + .1 * q);
                add(Prop::LINE, {{c.x - z * H, c.y}, {c.x + z * H, c.y}}, GOLD, .015); add(Prop::LINE, {{c.x, c.y - z * H}, {c.x, c.y + z * H}}, GOLD, .015, false, false); }
            break; }
        case BREAD: {
            const uint32_t DOUGH = 0xF3DFB4, CRUST = 0xC47A2C, DARKCRUST = 0x8F5218; bool baking = t >= 5 && t < 10.5; double k = std::sin(t * 7);
            hat(); box(.36, .36 + .6 * s, 0, .34 * s, DARK); if (s < 1) break;
            box(.45, .87, .05, .24, baking ? 0xFFB347 : 0x2E3238, false); box(.34, .98, .325, .36, 0xB98A55, false);
            for (double x : {.5, .58, .82}) oval(G(x, .285), .014, .014, WHITE, false, false);
            auto loaf = [&](double cx, double y0, double w, double hgt, uint32_t c, bool halo) {
                std::vector<Pt> q; for (int i = 0; i <= 12; i++) { double a = PI * i / 12; q.push_back(G(cx - w * std::cos(a), y0 + hgt * std::pow(std::sin(a), .6))); } add(Prop::AREA, q, c, 0, false, halo); };
            if (t < 5) { loaf(.62 + .02 * k, .36, .15 + .025 * k, .11 - .025 * k, DOUGH, true);
                for (int i = 0; i < 4; i++) { double u = std::fmod(t * .9 + i * .25, 1); oval(G(.5 + .08 * i + .05 * u, .42 + .2 * u), .012, .012, 0xD9D4C8, false, true, .8 * (1 - u)); } }
            else if (baking) { double u = std::min(1.0, (t - 5) / 4); loaf(.66, .07, .13 + .03 * u, .06 + .08 * u, u < .6 ? DOUGH : CRUST, false); }
            else { double left = std::clamp((dur - .5 - t) / 3, 0.0, 1.0); loaf(.66, .36, .19, .17, CRUST, true);
                for (int i = -1; i < 2; i++) add(Prop::LINE, {G(.63 + i * .09, .42), G(.68 + i * .09, .49)}, DARKCRUST, .018, false, false);
                steam(.66, .56); if (t > 11.3 && left > .1) { oval(hand, .07 * left, .055 * left, CRUST, true); oval(hand, .055 * left, .04 * left, DOUGH, true, false); } }
            break; }
        case CAKE: {
            const uint32_t PINK = 0xF48FB1, MINT = 0x8ED6C1, CREAM = 0xFFF3D6; const uint32_t tier[3] = {PINK, CREAM, MINT}; const double hw[3] = {.27, .19, .115};
            hat(); box(.38, .38 + .62 * s, .2, .24, 0x9C6B3F); box(.44, .48, 0, .2, 0x9C6B3F); box(.9, .94, 0, .2, 0x9C6B3F); if (s < 1) break;
            double cx = .66, y0 = .24; oval(G(cx, .25), .3, .02, 0xDDE2E8);
            for (int i = 0; i < 3; i++) { double u = std::clamp((t - .8 - 2 * i) / .5, 0.0, 1.0); if (u <= 0) break;
                double w = hw[i], drop = .25 * (1 - u) * (1 - u), y1 = y0 + .13 * (i + 1) + drop, b = y1 - .13; box(cx - w, cx + w, b, y1, tier[i]);
                double c = std::clamp((t - 2 - 2 * i) / .8, 0.0, 1.0);                 // icing runs along the edge
                if (c > 0) { add(Prop::LINE, {G(cx - w, y1), G(cx - w + 2 * w * c, y1)}, i == 1 ? RED : 0xFFFFFF, .035, false, false);
                    int n = 5 - i; for (int k = 0; k < n; k++) if ((k + .5) / n < c) { double x = cx - w + 2 * w * (k + .5) / n; add(Prop::LINE, {G(x, y1), G(x, y1 - .035 - .02 * (k % 2))}, i == 1 ? RED : 0xFFFFFF, .028, false, false); } } }
            if (t > 7) for (int i = 0; i < 4; i++) if (t > 7 + i * .4) oval(G(cx + (i < 2 ? -1 : 1) * (i % 2 ? .155 : .235), i % 2 ? .53 : .40), .024, .024, 0xC2183B, false, false);
            if (t > 9) for (int i = -1; i < 2; i++) { double x = cx + i * .065, f = .024 + .006 * std::sin(t * 17 + i * 2); add(Prop::LINE, {G(x, .64), G(x, .72)}, i ? 0x5B8DEF : GOLD, .022);
                if (t > 10) { oval(G(x + .004 * std::sin(t * 13 + i), .75), .016, f, 0xFF9A1F); oval(G(x, .745), .008, .012, 0xFFF3A0, false, false); } }
            if (t < 11.5) { double hx = hand.x, hy = hand.y, q = .05 * H; Pt e{hx + F * .13 * H, hy + .11 * H};
                add(Prop::AREA, {{hx - F * q * .5, hy + q}, {hx - F * q, hy - q * .6}, {hx + F * q, hy - q}, e}, 0x7FA9D6, 0, true); oval(e, .016, .016, WHITE, true); }      // piping bag
            else for (int i = 0; i < 7; i++) { double u = std::fmod((t - 11.5) * .7 + i / 7., 1), a = i * 2.4, r = .28 + .3 * u, q = .035 * std::sin(PI * u); Pt c = G(cx + r * .9 * std::cos(a), .62 + r * std::fabs(std::sin(a)));
                add(Prop::LINE, {{c.x - q * H, c.y}, {c.x + q * H, c.y}}, GOLD, .016); add(Prop::LINE, {{c.x, c.y - q * H}, {c.x, c.y + q * H}}, GOLD, .016, false, false); }
            break; }
        case WORK: {
            const uint32_t WOOD = 0x9C6B3F; add(Prop::LINE, {G(-.12, .185), G(.1, .185)}, WOOD, .05); add(Prop::LINE, {G(-.08, .17), G(-.11, .02)}, WOOD, .03); add(Prop::LINE, {G(.06, .17), G(.09, .02)}, WOOD, .03);
            box(.28, .28 + .68 * s, .315, .35, WOOD); box(.86, .9, 0, .315, WOOD); if (s < 1) break;
            add(Prop::LINE, {G(.36, .365), G(.62, .365)}, DARK, .025);                 // laptop
            add(Prop::AREA, {G(.6, .36), G(.68, .66), G(.95, .66), G(.87, .36)}, DARK); add(Prop::AREA, {G(.632, .39), G(.698, .635), G(.916, .635), G(.85, .39)}, dur - t < 2 ? 0x7ED08A : 0xBFE3FF, 0, false, false);
            if (dur - t < 2) add(Prop::LINE, {G(.715, .51), G(.76, .46), G(.84, .58)}, WHITE, .03, false, false);        // done
            else for (int i = 0; i < 5; i++) { double l = .05 + .1 * std::fabs(std::sin((i + std::floor(t * 1.6)) * 2.3)), u = .6 - i * .043, x = .652 + (u - .36) * .267; add(Prop::LINE, {G(x, u), G(x + l, u)}, i % 3 ? 0x2F6DB5 : 0xD05A3C, .014, false, false); }
            if (t > 7 && t < 9.4) { Pt m = hand; add(Prop::AREA, {{m.x - .04 * H, m.y - .05 * H}, {m.x - .035 * H, m.y + .05 * H}, {m.x + .035 * H, m.y + .05 * H}, {m.x + .04 * H, m.y - .05 * H}}, RED, 0, true); }
            break; }
        case READ: {
            const uint32_t PAGE = 0xFFFDF4, INK = 0x9AA0A8; double cx = .33, cu = gr == TOP ? .35 : .37;
            auto page = [&](double q, uint32_t c, double grow, bool halo) { add(Prop::AREA, {G(cx, cu + .07 + grow), G(cx + q, cu + .11 + grow), G(cx + q, cu - .08 - grow), G(cx, cu - .12 - grow)}, c, 0, true, halo); };
            page(-.18 * s, 0xB23A48, .015, true); page(.18 * s, 0xB23A48, .015, true); page(-.16 * s, PAGE, 0, false); page(.16 * s, PAGE, 0, false); if (s < 1) break;
            for (int sd : {-1, 1}) for (int i = 0; i < 4; i++) add(Prop::LINE, {G(cx + sd * .03, cu + .045 - i * .04), G(cx + sd * (i == 3 ? .08 : .13), cu + .045 - i * .04 + (i == 3 ? .012 : .025))}, INK, .012, true, false);
            double z = std::fmod(t, 3.4); if (z > 2.8) page(.16 * std::cos(PI * (z - 2.8) / .6), 0xEDE8D8, 0, false);       // turns the page
            add(Prop::LINE, {G(cx, cu + .07), G(cx, cu - .12)}, 0xC9C2B0, .012, true, false);
            break; }
        case BALL: { double z, r = .085 * s; Pt c = G(.3, ballUp(z)); double a = t * 5;
            oval(c, r, r, RED); add(Prop::LINE, {{c.x - r * H * .8 * std::cos(a), c.y - r * H * .8 * std::sin(a)}, {c.x + r * H * .8 * std::cos(a), c.y + r * H * .8 * std::sin(a)}}, WHITE, .02, false, false); break; }
        case ROPE: {
            double c = std::cos(2 * PI * t / .62), mid = -(.64 - .62 * c) * H, my = (mid - .125 * (hand.y + hand2.y)) / .75, bx = .2 * H; std::vector<Pt> q;
            double d = hand.x > hand2.x ? 1 : -1;
            for (int i = 0; i <= 20; i++) { double u = i / 20., e = 1 - u, a = e*e*e, b = 3*e*e*u, f = 3*e*u*u, g = u*u*u;
                q.push_back({a * hand.x + b * (hand.x + d * bx) + f * (hand2.x - d * bx) + g * hand2.x, (a * hand.y + g * hand2.y) + (b + f) * my}); }
            add(Prop::LINE, q, RED, .028); break; }
        case SING: {
            double dx = o.hx + F * .1 * H - hand.x, dy = o.hy + .04 * H - hand.y, l = std::max(1.0, std::hypot(dx, dy)); Pt e{hand.x + dx / l * .1 * H, hand.y + dy / l * .1 * H};
            oval({o.hx + F * .045 * H, o.hy + .03 * H}, .022, .012 + .025 * std::fabs(std::sin(t * 6)), FIG, true, false);
            add(Prop::LINE, {hand, e}, DARK, .04, true); oval(e, .042, .042, 0x8A929C, true); notes(.3, .95, 3); break; }
        case DANCE: notes(.5, .85, 2); break;
        case COOK: {
            auto Q = [&](double fx, double up) { return G(.6 + (fx - .6) * s, up * s); };
            add(Prop::AREA, {Q(.4, 0), Q(.4, .3), Q(.82, .3), Q(.82, 0)}, DARK); add(Prop::AREA, {Q(.47, .05), Q(.47, .19), Q(.75, .19), Q(.75, .05)}, 0xF2A33A, 0, false, false);
            for (double k : {.49, .61, .73}) oval(Q(k, .245), .016 * s, .016 * s, WHITE, false, false);
            hat();
            bool eat = cookLeft() < 3.4; double f = flip(), rise = f > 0 && !eat ? .1 * std::exp(-10 * f) : 0;
            add(Prop::LINE, {Q(.5, .36 + rise), Q(.52, .325 + rise), Q(.76, .325 + rise), Q(.78, .36 + rise)}, 0x2E3238, .035);
            if (!eat) {
                add(Prop::LINE, {Q(.5, .345 + rise), hand}, 0x2E3238, .03);
                double j = 4 * f * (1 - f), a = f * 3 * PI; Pt c = Q(.64, .36 + .75 * j); double ca = std::cos(a) * .1 * H * s, sa = std::sin(a) * .1 * H * s;
                add(Prop::LINE, {{c.x - ca, c.y - sa}, {c.x + ca, c.y + sa}}, GOLD, .04, true);
                for (int i = 0; i < 2; i++) { double u = std::fmod(t * .5 + i * .5, 1); std::vector<Pt> q;
                    for (int k = 0; k < 7; k++) q.push_back(Q(.57 + i * .14 + .025 * std::sin(k * 1.1 + t * 4), .45 + .25 * u + k * .03));
                    add(Prop::LINE, q, 0xAEB6C0, .02, false, true, .8 * std::sin(PI * u)); }
            } else { double r = .085 * std::clamp((cookLeft() - .4) / 2.6, 0.0, 1.0); if (r > .012) oval(hand, r, r * .8, GOLD, true); }
            break; }
        case PLANE: {
            double u = planeU(), a; Pt c;
            if (u < 0) { c = {hand.x, hand.y - .03 * H}; a = F > 0 ? -.2 : PI + .2; }
            else { Pt p0 = planeAt(std::max(0.0, u - .01)), p1 = planeAt(std::min(1.0, u + .01)), m = planeAt(u); c = {m.x * H, -m.y * H}; a = std::atan2(-(p1.y - p0.y), p1.x - p0.x); }
            double ca = std::cos(a), sa = std::sin(a), k = ca < 0 ? -1 : 1;             // never upside down
            auto R = [&](double px, double py) { py *= k; return Pt{c.x + (px * ca - py * sa) * H * s, c.y + (px * sa + py * ca) * H * s}; };
            std::vector<Pt> body{R(.17, 0), R(-.13, -.085), R(-.09, 0), R(-.13, .06), R(.17, 0)};
            add(Prop::AREA, body, WHITE, 0, true); add(Prop::LINE, body, DARK, .014, true, false); add(Prop::LINE, {R(.17, 0), R(-.09, 0)}, DARK, .014, true, false);
            break; }
        default: break;
        }
    }
};
