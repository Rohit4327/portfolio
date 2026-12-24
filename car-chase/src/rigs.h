// rigs.h - camera rigs, casting and set dressing shared by the storyboard files.
#pragma once
#include "film.h"
using Cam = std::function<CamKey(Sim&, float, float)>; using Build = std::function<void(Sim&)>;
inline const vec3 GREEN{.30f, .72f, .01f}, BLACK{.008f, .008f, .009f}, GRAPHITE{.022f, .023f, .026f};
inline vec3 v(float x, float y, float z) { return {x, y, z}; }
inline float bearing(vec3 d) { return std::atan2(d.x, -d.z) * 57.29578f; }
inline const Path* P(const char* n, int set = 0) { return &theSet(set).route[n]; }
inline const Path* mk(std::initializer_list<vec3> l) { static std::vector<std::unique_ptr<Path>> keep; keep.push_back(std::make_unique<Path>(std::vector<vec3>(l))); return keep.back().get(); }
// ---- cars
inline CarCfg hero(const Path* p, float s, Curve sp, Curve side = 0.f) { CarCfg c; c.path = p; c.s0 = s; c.speed = sp; c.side = side; return c; }
inline CarCfg foe(const char* m, const Path* p, float s, Curve sp, Curve side = 0.f) { CarCfg c; c.model = m; c.tint = BLACK; c.path = p; c.s0 = s; c.speed = sp; c.side = side; if (!strcmp(m, "bike")) { c.rider = true; c.tint = GRAPHITE; } return c; }
inline CarCfg wreck(CarCfg c, float t, vec3 kick, vec3 twist, int after = 1, u32 lose = 0) { c.crash = t; c.kick = kick; c.twist = twist; c.wreck = after; c.lose = lose; return c; }
inline CarCfg back(CarCfg c) { c.dir = -1; return c; }
inline CarCfg loose(CarCfg c, float rough = .03f) { c.loose = true; c.rough = rough; return c; } // for stairs: leaves the ground at every edge
inline CarCfg smoky(CarCfg c, float k) { c.smoke = k; return c; }
inline CarCfg slide(CarCfg c, Curve slip, float gain = 1) { c.slip = slip; c.slipGain = gain; return c; }
// ---- cameras
struct CK { float t; vec3 p, a; float fov; };
inline Cam fly(std::vector<CK> k) { return [k](Sim&, float f, float) { Curve c[7]; for (int i = 0; i < 7; i++) { c[i].k.clear(); for (auto& q : k) c[i].k.push_back({q.t, i < 3 ? (&q.p.x)[i] : i < 6 ? (&q.a.x)[i - 3] : q.fov}); } auto g = [&](int i) { return c[i].at(f); }; return aim({g(0), g(1), g(2)}, {g(3), g(4), g(5)}, g(6)); }; }
inline Cam still(vec3 p, vec3 t, float fov, vec3 dp = {0, 0, 0}, vec3 dt = {0, 0, 0}) { return [=](Sim&, float f, float) { return aim(p + dp * f, t + dt * f, fov); }; }
inline Cam pan(vec3 p, int ci, Curve fov, float lag = .05f, float ty = .7f, vec3 dp = {0, 0, 0}, float win = .22f) { return [=](Sim& S, float f, float w) { return aim(p + dp * f, S.cars[ci]->smoothPos(w - lag, win) + vec3(0, ty, 0), fov.at(f)); }; }
inline Cam await(vec3 p, int ci, float hold, Curve fov, float ty = .7f) { return [=](Sim& S, float f, float w) { float u = hold + .16f * std::log1p(std::exp((w - hold) / .16f)); return aim(p, S.cars[ci]->smoothPos(u, .22f) + vec3(0, ty, 0), fov.at(f)); }; } // frames the place the car will turn up in, then goes with it
inline Cam beside(vec3 p, int ci, Curve off, Curve fov, float lag = .05f, float ty = .7f) { return [=](Sim& S, float f, float w) { vec3 t = S.cars[ci]->smoothPos(w - lag, .22f) + vec3(0, ty, 0), d = norm(vec3(t.x - p.x, 0, t.z - p.z)); return aim(p, t + vec3(d.z, 0, -d.x) * off.at(f), fov.at(f)); }; } // keeps the car off centre by so many metres
inline float along(const Car& c, float w, float win) { float s = 0; for (int i = 0; i < 7; i++) s += c.get(c.S, w + win * (i / 6.f - .5f)) / 7; return s; }
// rail: rides the street's own curve (lead metres ahead of the car, side metres left), so it never cuts a corner through a house
inline Cam duo(vec3 p, int ci, vec3 q, Curve k, Curve fov, float ty = .7f, vec3 dp = {0, 0, 0}, float win = .3f) { return [=](Sim& S, float f, float w) { return aim(p + dp * f, mix(S.cars[ci]->smoothPos(w, win) + vec3(0, ty, 0), q, k.at(f)), fov.at(f)); }; } // holds a car and the thing it is about to meet
inline Cam rail(int ci, Curve lead, Curve side, Curve up, Curve fov, float ahead = 0, float ty = .7f, float win = .35f) { return [=](Sim& S, float f, float w) { Car& c = *S.cars[ci]; const Path& q = *c.c.path; float d = c.c.dir, s = along(c, w, win); vec3 p = q.off(s + lead.at(f) * d, side.at(f) * d, up.at(f)), t = c.smoothPos(w, .12f) + (q.off(s + ahead * d, 0) - q.off(s, 0)) + vec3(0, ty, 0); return aim(p, t, fov.at(f)); }; }
inline Cam mount(int ci, vec3 lp, vec3 lt, float fov, float stab = .55f, vec3 dp = {0, 0, 0}) { return [=](Sim& S, float f, float w) { Car& c = *S.cars[ci]; VehiclePose a = c.at(w); vec3 h = c.smoothDir(w, .3f); quat q0 = axisAngle({0, 1, 0}, std::atan2(h.x, h.z)), q = nlerp(a.q, q0, stab); vec3 b = c.smoothPos(w, .06f); return aim(b + rot(q, lp + dp * f), b + rot(q, lt), fov); }; }
inline Cam glide(int ci, Curve lead, Curve x, Curve up, Curve fov, float ty = .7f, float win = .5f) { return [=](Sim& S, float f, float w) { vec3 c = S.cars[ci]->smoothPos(w, win); float z = c.z + lead.at(f); return aim({x.at(f), S.T.slope * z + up.at(f), z}, S.cars[ci]->smoothPos(w, .14f) + vec3(0, ty, 0), fov.at(f)); }; } // straight line down the stairs, blind to the treads
inline Cam orbit(int ci, float R, float h, Curve deg, float fov, float ty = .6f, float win = .3f) { return [=](Sim& S, float f, float w) { vec3 c = S.cars[ci]->smoothPos(w, win); float a = rad(deg.at(f)); return aim(c + vec3(std::sin(a) * R, h, -std::cos(a) * R), c + vec3(0, ty, 0), fov); }; }
inline CamKey aimUp(vec3 p, vec3 t, float fov, vec3 up) { vec3 z = norm(p - t), x = norm(cross(up, z)); CamKey q; q.p = p; q.q = toQuat({x, cross(z, x), z, {0, 0, 0}}); q.fov = fov; q.focus = len(p - t); return q; }
inline Cam top(int ci, Curve h, float fov, float lead = 4, float tilt = .12f, Curve turn = 0.f) { return [=](Sim& S, float f, float w) { Car& c = *S.cars[ci]; vec3 d = c.smoothDir(w, 1.0f); d.y = 0; d = norm(d); float a = rad(turn.at(f)); vec3 u{d.x * std::cos(a) + d.z * std::sin(a), 0, d.z * std::cos(a) - d.x * std::sin(a)}; vec3 b = c.smoothPos(w, .5f) + d * lead; float H = h.at(f); return aimUp(b + vec3(0, H, 0) - d * (H * tilt), b, fov, u); }; }
inline Cam pull(Cam c, int ci, float least = 9) { return [=](Sim& S, float f, float w) { CamKey k = c(S, f, w); k.focus = std::max(least, len(S.cars[ci]->smoothPos(w, .12f) - k.p)); return k; }; } // focus stays on a car, so whoever stands by the lens goes soft
inline Cam roll(Cam c, float deg) { return [=](Sim& S, float f, float w) { CamKey k = c(S, f, w); k.q = k.q * axisAngle({0, 0, 1}, rad(deg)); return k; }; }
// ---- people
inline float yawTo(vec3 d) { return std::atan2(d.x, d.z); }
inline std::string gen(const char* who, const char* clip) { return std::string(strstr(who, "Female") ? "f_" : "m_") + clip; }
inline void stand(Sim& S, const char* who, vec3 p, vec3 face, const std::string& clip, float ph = 0, float sp = 0) { Ped q; q.who = who; q.p = p; q.yaw = yawTo(face); q.clips = {{-1e6f, clip}}; q.phase = ph + 1e6f; q.phase = ph; q.clips[0].first = -20; q.speed = {{0, sp}}; S.peds.push_back(q); }
inline void startle(Sim& S, const char* who, vec3 p, vec3 face, const std::string& idle, float ph, float t, float pace = 1.9f) { bool f = who[0] == 'F' || std::string(who).find("Female") != std::string::npos; std::string x = f ? "f_" : "m_"; Ped q; q.who = who; q.p = p; q.yaw = yawTo(face); q.rate = pace; q.clips = {{-20 - ph, idle}, {t, x + "crouch_in"}, {t + (clipLength(x + "crouch_in") - .05f) / pace, x + "crouch_idle"}}; q.speed = {{0, 0}, {t, 0}, {t + .12f, -1.5f}, {t + .45f, -.5f}, {t + .7f, 0}}; S.peds.push_back(q); } // sees it late, ducks and shuffles back
inline void walker(Sim& S, const char* who, vec3 p, vec3 dir, float ph = 0) { std::string c = gen(who, "walk_neutral_01"); stand(S, who, p, dir, c, ph, clipSpeed(c)); }
inline void bolt(Sim& S, const char* who, vec3 p, vec3 face, float t, vec3 to, float ph = 0) { Ped q; q.who = who; q.p = p; q.yaw = yawTo(face); std::string r = gen(who, "run_fast_01"); q.clips = {{-20, gen(who, "idle_nervous_01")}, {t, r}}; q.phase = ph; float v = clipSpeed(r), a = yawTo(to) - q.yaw; while (a > PI) a -= TAU; while (a < -PI) a += TAU; q.speed = {{t - .02f, 0}, {t + .4f, v}}; q.turn = {{t - .05f, 0}, {t + .28f, a}}; S.peds.push_back(q); }
// ---- look shorthands
inline void sun(Shot& s, float yaw, float el, float warm = .25f) { s.look.sunYaw = yaw; s.look.sunEl = el; s.look.warm = warm; }
inline void slow(Shot& s, float r) { s.rate = Curve(r); s.shake *= .5f; }
struct Board { std::vector<Shot> L; Shot& add(const char* id, float dur, Build b, Cam c) { Shot s; s.id = id; s.dur = dur; s.build = std::move(b); s.cam = std::move(c); L.push_back(std::move(s)); return L.back(); } };
void actOne(Board& B); void actTwo(Board& B); void finale(Board& B);
