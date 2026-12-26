// Strekmann: movement, behaviour and pose. No Windows calls, so it can be tested anywhere.
#pragma once
#include <vector>
#include <cmath>
#include <cstdint>
#include <random>
#include <algorithm>
#include <string>

struct Rc { double l, t, r, b; };
struct Win { intptr_t id; Rc r; };          // front to back
struct Mon { Rc full, work; };
struct Seg { intptr_t id; double l, r, y; };  // walkable part of a window's top edge
struct World { std::vector<Win> wins; std::vector<Mon> mons; };

enum St { SIT, STAND, WALK, CLIMB, JUMP, FALL, SPLAT, CROUCH, SLEEP, WAVE, CHASE, HANG, STUMBLE };
static const char* stName[] = {"SIT","STAND","WALK","CLIMB","JUMP","FALL","SPLAT","CROUCH","SLEEP","WAVE","CHASE","HANG","STUMBLE"};
enum Gr { AIR, FLOOR, TOP, SIDE, MOUSE };

struct Pose {
    // rot, hip height, plant(feet on ground), hang weight, lean, thighs, knees, upper arms, elbows
    double v[13] = {0, .44, 1, 0, 0, .1, .05, -.1, .05, .15, .1, -.15, .1};
};
struct Line { double x0, y0, x1, y1; };
struct Figure { std::vector<Line> lines; double hx, hy, hr; };

static const double PI = 3.14159265358979;
static const double REACH = 1.1;            // hands above feet with the arms stretched up

struct Sim {
    double H = 72, x = 200, y = 0, vx = 0, vy = 0;
    double face = 1, faceS = 1;
    St st = FALL; Gr gr = AIR; intptr_t win = 0; Rc last{0,0,0,0}; int side = 0;
    double t = 0, dur = 0, phase = 0, wv = 0, wvx = 0, clock = 0;
    double tx = 0; int plan = 0; intptr_t planId = 0; int planSide = 0; double jx = 0, jy = 0;
    intptr_t ignore = 0; double ignoreT = 0; intptr_t target = 0; double targetY = 0; bool grabbing = false;
    double mx = -1e6, my = -1e6, mvx = 0, mvy = 0; bool haveMouse = false;
    double coolMouse = 5, coolKnock = 0, swing = 0, swingV = 0;
    double fallSpeedLimit = 1200;            // px/s of the window (scaled by H/72)
    bool catchMouse = true;
    double idle = 0, sleepAfter = 180, roamAfter = 20;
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
    void jumpTo(double nx, double ny, intptr_t id) {
        double g = grav(), up = std::max(.7 * H, y - ny + .5 * H);
        vy = -std::sqrt(2 * g * up);
        double T = -vy / g + std::sqrt(2 * std::max(0.0, up + ny - y) / g);
        vx = (nx - x) / T; if (std::fabs(vx) > 5) face = vx > 0 ? 1 : -1;
        ignore = (gr == TOP) ? win : 0; if (ignore == id) ignore = 0;
        ignoreT = 9; target = id; targetY = ny; grabbing = false;
        gr = AIR; win = 0; plan = 0; go(JUMP);
    }
    double grav() const { return 34 * H; }
    void walkTo(double nx) { tx = nx; go(WALK); }

    bool planClimb(const World& w, const std::vector<Seg>& sg, double a, double b) {
        struct C { intptr_t id; int s; double px; }; std::vector<C> c;
        for (auto& k : w.wins) {
            if (gr == TOP && k.id == win) continue;
            if (k.r.t > y - H || k.r.b < y - 4 * H) continue;
            for (auto& s : sg) if (s.id == k.id) {
                double pl = k.r.l - .13 * H, pr = k.r.r + .13 * H;
                if (s.l - k.r.l < .1 * H && pl > a + .1 * H && pl < b - .1 * H) c.push_back({k.id, -1, pl});
                if (k.r.r - s.r < .1 * H && pr > a + .1 * H && pr < b - .1 * H) c.push_back({k.id, 1, pr});
            }
        }
        if (c.empty()) return false;
        // prefer near ones
        std::sort(c.begin(), c.end(), [&](const C& p, const C& q) { return std::fabs(p.px - x) < std::fabs(q.px - x); });
        C k = c[std::min<size_t>(c.size() - 1, (size_t)(rnd() * rnd() * c.size()))];
        walkTo(k.px); plan = 1; planId = k.id; planSide = k.s; return true;
    }
    bool planHop(const World& w, const std::vector<Seg>& sg, double a, double b) {
        struct C { intptr_t id; double fx, nx, ny; }; std::vector<C> c;
        for (auto& s : sg) {
            if (gr == TOP && s.id == win) continue;
            if (y - s.y > 4 * H) continue;
            double lo = s.l + .3 * H, hi = s.r - .3 * H; if (hi < lo) lo = hi = (s.l + s.r) / 2;
            double from = std::clamp(std::clamp(x, lo, hi), a + .2 * H, b - .2 * H);
            double nx = std::clamp(from + rnd(-1.5, 1.5) * H, lo, hi);
            if (std::fabs(nx - from) < 6 * H) c.push_back({s.id, from, nx, s.y});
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

    void decide(const World& w) {
        plan = 0;
        double a, b; if (!span(w, a, b)) { fall("no-support"); return; }
        if (idle > sleepAfter) { go(SLEEP); return; }
        bool roam = idle > roamAfter; auto sg = segs(w);
        double r = rnd();
        double act = roam ? .85 : (gr == FLOOR ? .6 : .22);
        if (r < act) {
            double q = rnd();
            if (gr == FLOOR && !roam) q = rnd(0, .6);
            if (q < .35 && planClimb(w, sg, a, b)) return;
            if (q < .6 && planHop(w, sg, a, b)) return;
            if (q > .95) { go(WAVE, 1.6); return; }
            double lo = a + .4 * H, hi = b - .4 * H;
            if (hi > lo) { walkTo(std::clamp(x + (rnd() < .5 ? -1 : 1) * rnd(1.5, 9) * H, lo, hi)); return; }
        }
        if (r > .93) go(STAND, rnd(1.5, 4));
        else go(SIT, roam ? rnd(3, 7) : rnd(8, 25));
    }

    // ---- step ----
    void step(double dt, const World& w, double cx, double cy, double idleSec) {
        if (w.mons.empty() || dt <= 0) return;
        double pdt = std::min(dt, .04), k = H / 72;
        clock += dt; t += dt; idle = idleSec;
        coolMouse -= dt; coolKnock -= dt; ignoreT -= dt; if (ignoreT <= 0) ignore = 0;
        if (haveMouse) {
            double f = std::min(1.0, dt / .05);
            mvx += ((cx - mx) / dt - mvx) * f; mvy += ((cy - my) / dt - mvy) * f;
        }
        mx = cx; my = cy; haveMouse = true;
        double ms = std::hypot(mvx, mvy);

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
                last = q->r; x += dx; tx += dx; jx += 0; y = gr == TOP ? q->r.t : y + dy;
                double a, b;
                if (wv > fallSpeedLimit * k) fall("fast-move", std::clamp(wvx * .3, -9 * H, 9 * H), -2 * H);
                else if (gr == TOP && !span(w, a, b)) fall("no-room");
                else if (gr == SIDE) {
                    const Mon* m = monAt(w, x, y);
                    if (x < m->full.l || x > m->full.r) fall("no-room");
                }
            }
        } else if (gr == FLOOR) {
            double f = floorY(w, x, y - 1);
            if (y < f - 3) fall("floor-gone"); else y = f;
        }

        // pushed by the mouse
        bool grounded = gr == TOP || gr == SIDE || gr == FLOOR;
        if (grounded && coolKnock <= 0 && ms > 700 * k && std::fabs(mx - x) < .32 * H && my < y + .1 * H && my > y - 1.05 * H) {
            coolKnock = 1; coolMouse = std::max(coolMouse, 6.0);
            double px = std::clamp(mvx * .45, -14 * H, 14 * H);
            y -= 2; fall("pushed", px, -6 * H);
        }
        // notices the mouse
        if ((gr == TOP || gr == FLOOR) && (st == SIT || st == STAND || (st == WALK && plan == 0)) && coolMouse <= 0 && idle < 4 && ms < 500 * k) {
            double dx = mx - x, up = y - my;
            if (std::fabs(dx) < 4 * H && up > -.1 * H && up < 3 * H) {
                if (std::fabs(dx) > 3) face = dx > 0 ? 1 : -1;
                if (catchMouse && rnd() < .6) go(CHASE); else go(WAVE, 1.8);
                coolMouse = rnd(12, 30);
            }
        }

        switch (st) {
        case SIT: case STAND: case WAVE:
            if (t > dur) decide(w); break;
        case CROUCH: case SPLAT:
            if (t > dur) {
                if (st == SPLAT) go(CROUCH, .35);
                else if (rnd() < .5) go(STAND, rnd(.4, 1.2)); else decide(w);
            }
            break;
        case SLEEP:
            if (idle < 1.5 && t > 1) go(CROUCH, .4);
            break;
        case WALK: {
            double sp = 1.9 * H, d = tx - x;
            if (std::fabs(d) > 2) face = d > 0 ? 1 : -1;
            double s = std::min(std::fabs(d), sp * pdt); x += s * (d > 0 ? 1 : -1); phase += pdt * 9;
            double a, b;
            if (!span(w, a, b)) { fall("no-room"); break; }
            if (rnd() < pdt / 45) { go(STUMBLE, .45); break; }
            if (std::fabs(tx - x) < 1.5) arrive(w);
            break; }
        case STUMBLE:
            x += face * H * pdt;
            if (t > dur) { if (gr == TOP) fall("stumbled", face * 2 * H, -H); else go(SPLAT, 1.3); }
            break;
        case CLIMB: {
            const Win* q = find(w, win); if (!q) { fall("window-gone"); break; }
            x = side < 0 ? q->r.l - .13 * H : q->r.r + .13 * H; face = -side;
            y -= ((y - .9 * H > q->r.b) ? 9 : 1.5) * H * pdt; phase += pdt * 8;
            if (y <= q->r.t) {
                y = q->r.t; gr = TOP; double a, b;
                if (!span(w, a, b)) { fall("no-room"); break; }
                walkTo(std::clamp(x - side * rnd(.6, 2.5) * H, a + .3 * H, std::max(a + .3 * H, b - .3 * H)));
            }
            break; }
        case CHASE: {
            double a, b; if (!span(w, a, b)) { fall("no-room"); break; }
            double goal = std::clamp(mx, a + .2 * H, std::max(a + .2 * H, b - .2 * H)), d = goal - x;
            if (std::fabs(d) > 3) { face = d > 0 ? 1 : -1; x += (d > 0 ? 1 : -1) * std::min(std::fabs(d), 5 * H * pdt); phase += pdt * 17; }
            double up = y - my;
            if (t > 4 || up > 3.6 * H || up < -.4 * H || !catchMouse) { go(STAND, 1); break; }
            if (std::fabs(mx - x) < .3 * H) {
                if (up < (REACH + .15) * H) grab();
                else {
                    double g = grav(); vy = -std::sqrt(2 * g * (up - REACH * H + .12 * H)); vx = (mx - x) * 2;
                    ignore = 0; target = 0; grabbing = true; gr = AIR; win = 0; go(JUMP);
                }
            }
            break; }
        case HANG: {
            double ax = -mvx * .012 / k; swingV += ((-60 * swing) + ax * 60 - 3.5 * swingV) * pdt; swing += swingV * pdt;
            swing = std::clamp(swing, -1.2, 1.2);
            x = mx; y = my + REACH * H;
            if (t > dur || ms > 2600 * k || !catchMouse) {
                coolMouse = rnd(20, 40); coolKnock = 1;
                fall(ms > 2600 * k ? "shaken-off" : "let-go", std::clamp(mvx * .4, -12 * H, 12 * H), std::clamp(mvy * .3, -8 * H, 8 * H));
            }
            break; }
        case JUMP: case FALL: air(pdt, w); break;
        }
        pose(dt);
    }
    void grab() { gr = MOUSE; win = 0; grabbing = false; swing = swingV = 0; go(HANG, rnd(3, 6)); }

    void arrive(const World& w) {
        int pl = plan; plan = 0;
        if (pl == 1) {
            const Win* q = find(w, planId);
            if (q) {
                double px = planSide < 0 ? q->r.l - .13 * H : q->r.r + .13 * H;
                if (std::fabs(px - x) < .3 * H && q->r.t < y - .5 * H && q->r.b >= y - 4.2 * H) {
                    side = planSide; attach(w, SIDE, planId); go(CLIMB); return;
                }
            }
        } else if (pl == 2) {
            if (planId == 0) { jumpTo(jx, jy, 0); return; }
            for (auto& s : segs(w)) if (s.id == planId && jx >= s.l && jx <= s.r && std::fabs(s.y - jy) < 4) { jumpTo(jx, s.y, planId); return; }
        }
        if (rnd() < .5) go(SIT, idle > roamAfter ? rnd(3, 6) : rnd(8, 25)); else decide(w);
    }

    void air(double dt, const World& w) {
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
        if (grabbing && std::hypot(mx - x, my - (y - REACH * H)) < .35 * H) { grab(); return; }
        if (vy <= 0) return;
        for (auto& s : segs(w)) {
            if (s.id == ignore || py > s.y + 1 || y < s.y || x < s.l || x > s.r) continue;
            if (st == JUMP && target && s.id != target && y < targetY + .1 * H) continue;
            land(w, TOP, s.id, s.y); return;
        }
        double f = floorY(w, x, std::min(py, y));
        if (y >= f) land(w, FLOOR, 0, f);
    }

    // ---- pose ----
    void pose(double dt) {
        double s = std::sin(phase), c = std::cos(phase), T = clock;
        Pose q; double rate = 14;
        auto set = [&](std::initializer_list<double> l) { int i = 0; for (double v : l) q.v[i++] = v; };
        switch (st) {
        case STAND: set({0,.44,1,0, .02*std::sin(T*2), .12,.05,-.12,.05, .15,.12,-.18,.1}); break;
        case SIT:
            if (gr == TOP) set({0,.04,0,0, -.12+.03*std::sin(T*1.3), 1.42,1.35+.3*std::sin(T*2.6),1.36,1.3-.3*std::sin(T*2.6), -.55,.1,-.45,.1});
            else set({0,.05,0,0, -.25, 1.5,.02,1.9,1.35, -.75,.1,-.6,.1});
            break;
        case WALK: rate = 30; set({0,.44,1,0,.06, .5*s,.15+.75*std::max(0.0,c), -.5*s,.15+.75*std::max(0.0,-c), -.5*s,.35, .5*s,.35}); break;
        case CHASE: rate = 35; set({0,.44,1,0,.25, .85*s,.3+1.2*std::max(0.0,c), -.85*s,.3+1.2*std::max(0.0,-c), 1.9+.2*s,.3, 1.6-.2*s,.4}); break;
        case CLIMB: rate = 25; set({0,.36,0,0,.12, 1.0+.45*s,1.5, 1.0-.45*s,1.5, 2.5-.4*s,.35, 2.5+.4*s,.35}); break;
        case JUMP: if (vy < 0) set({0,.44,0,0,.12, .5,.9,-.2,.7, 2.6,.2,2.2,.3}); else set({0,.44,0,0,.05, .7,.6,.1,.4, 1.9,.2,-1.7,.2}); break;
        case FALL: rate = 22; set({.45*std::sin(t*7),.44,0,0,0, .7+.5*std::sin(t*17),.7,-.5+.5*std::sin(t*15),.6, 2.3+.7*std::sin(t*21),.4,-2.3+.7*std::sin(t*19),-.4}); break;
        case SPLAT: rate = 25; set({1.5,.07,0,0,0, .1,.15,-.1,.1, 2.7,.3,2.2,.5}); break;
        case CROUCH: rate = 20; set({0,.3,1,0,.45, 1.15,1.95,.95,1.85, .5,.4,.2,.4}); break;
        case SLEEP: rate = 5; set({-1.52,.07,0,0,.02*std::sin(T*1.6), .05,.0,.55,1.1, .3,.9,2.7,.7}); break;
        case WAVE: set({0,.44,1,0,-.04, .12,.05,-.12,.05, 2.0,.75+.5*std::sin(t*12),-.18,.1}); break;
        case HANG: rate = 18; set({swing*face,.44,0,1,0, .15+.25*std::sin(T*5),.3,-.1-.25*std::sin(T*5),.4, PI,.0,PI-.1,.05}); break;
        case STUMBLE: rate = 25; set({.75*t/.45,.44,0,0,.1, .7,.5,-.6,.3, 2+std::sin(t*25),.2,-2+std::sin(t*23),.2}); break;
        }
        double f = 1 - std::exp(-rate * dt);
        for (int i = 0; i < 13; i++) p.v[i] += (q.v[i] - p.v[i]) * f;
        faceS += (face - faceS) * (1 - std::exp(-16 * dt));
    }

    // pixels relative to the feet, y downwards
    Figure figure() const {
        const double TH = .22, SH = .22, TO = .3, UA = .19, FA = .2, HR = .115;
        const double* v = p.v; Figure o;
        double leg = std::max(TH * std::cos(v[5]) + SH * std::cos(v[5] - v[6]), TH * std::cos(v[7]) + SH * std::cos(v[7] - v[8]));
        double hip = v[2] * leg + (1 - v[2]) * v[1], piv = hip * (1 - v[3]) + REACH * v[3], cr = std::cos(v[0]), sr = std::sin(v[0]);
        auto P = [&](double px, double up) {        // body space -> screen
            double dx = px, du = up - piv, rx = dx * cr + du * sr, ru = -dx * sr + du * cr;
            return std::pair<double,double>{rx * faceS * H, -(ru + piv) * H};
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
};
