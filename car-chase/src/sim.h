// sim.h - one shot's worth of action. Everything is recorded in world time so cameras, slow motion and sound can sample it afterwards.
#pragma once
#include "city.h"
#include "people.h"
#include "phys.h"
struct Key { float t, v; };
struct Curve { std::vector<Key> k; Curve(float c = 0) : k{{0, c}} {} Curve(std::initializer_list<Key> l) : k(l) {} float at(float t) const; }; // monotone cubic
struct Jump { float t, vy, pitch = 0, roll = 0; };                                    // leaves the ground at t with vertical speed vy
struct CarCfg {
  std::string model = "hero"; vec3 tint{.30f, .72f, .01f}; const Path* path = nullptr; float s0 = 0; Curve speed{20.f}, side{0.f}, slip{0.f}; float slipGain = 1.f, dir = 1; std::vector<Jump> jumps;
  float crash = 1e9f; vec3 kick{0, 0, 0}, twist{0, 0, 0}; int wreck0 = -1, wreck = 1; u32 lose = 0; float smoke = 1, dust = 1, roll = 1; bool lights = true, rider = false; float y = 0; Curve lift{0.f}, burn{0.f}, rev{0.f}; /* rev: blipping the throttle at a standstill rocks the body on its springs */ float lightsAt = -1e9f; bool eject = true, loose = false; float rough = 0, grip = 1, play = .9f; bool blast = false; std::vector<Dent> worn; /* damage it arrives with */ // burn: extra rear wheel speed, m/s; loose: a bike that flies off crests; rough: extra bumps in the road; play: metres the driver may stray from the marked line to straighten a bend; crash: the driver gives up at the first real hit around then, blast: at that very moment
};
struct Touch { float t, vn, dv, vt; int with; vec3 p; };                               // for the audit: closing speed, change of speed, sliding speed, and what was hit (car, rec or -1 for the town)
struct Ramp { vec3 p; float yaw, w, l, h; };                                           // foot, heading, width, length, height
struct Drive;
struct Car {
  CarCfg c; Vehicle* v = nullptr; int body = -1; bool dyn = false; std::vector<VehiclePose> H; std::vector<float> V, S, slip, thr, brk, rpm, air; std::vector<vec3> P; float dt = 1 / 240.f, t0 = 0; mat34 rel; int lastEv = -1000; std::shared_ptr<Drive> d; std::vector<Dent> dents; std::vector<Touch> touch; float armed = 1e9f, slow = 1, off = 0, lag = 0, grind = 0; bool struck = false, late = false; // slow, off, lag: how far the plan had to give in to the grip there is
  VehiclePose at(float t) const; float get(const std::vector<float>& a, float t) const; vec3 pos(float t) const { return at(t).p; } vec3 fwd(float t) const { return rot(at(t).q, {0, 0, 1}); } vec3 vel(float t) const { return (pos(t + .02f) - pos(t - .02f)) / .04f; }
  vec3 smoothPos(float t, float win) const; vec3 heart(float t, float win, float up) const; vec3 smoothDir(float t, float win) const; // zero-lag box averages for camera work
};
struct Rec { const Model* m = nullptr; vec3 tint{1, 1, 1}; int id = -1; mat34 rest; std::vector<int> st; std::vector<mat34> h; bool fragile = false; float mass = 1, gone = 1e9f, from = -1e9f; int kind = 0; int lastEv = -1000; mat34 at(float t, float t0, float dt) const; };
struct Puff { float t0; vec3 p, v; float r0, r1, tau, dens, life, heat = 0, soot = 0, rise = .5f, drag = 1.6f, fall = 0; u32 seed = 0; bool wet = false; vec3 pos(float a) const; float rad(float a) const { return r0 + (r1 - r0) * (1 - std::exp(-a / tau)); } float d(float a) const; };
struct Chip { float t0; vec3 p, v, axis; float w, size, life, e = .35f; int m = 0; vec3 tint{1, 1, 1}; float flutter = 0, g = 0, k = 0; // g, k: ground height at p and its slope along +Z
  mat34 at(float t) const; };
struct Spark { float t0; vec3 p, v; float life, hot = 1; vec3 col{1.f, .55f, .18f}; float g = 0, k = 0, fl = 0; /* fl: an ember, light enough to ride the hot air */ vec3 at(float a) const; };
struct Dab { float t, x, z, r, k; };
enum { EV_THUD, EV_CRASH, EV_GLASS, EV_WOOD, EV_BOOM, EV_SCRAPE, EV_LAND, EV_SPLASH, EV_STONE, EV_WHOOSH, EV_POP, EV_SPRAY };
struct Event { float t; int type; vec3 p; float k; };
struct Ped { std::string who; vec3 p; float yaw = 0; std::vector<std::pair<float, std::string>> clips; std::vector<Key> speed{{0, 0}}; float phase = 0; std::vector<Key> turn{{0, 0}}; float rate = 1; }; // clips: start time, name
struct Glow { vec3 p; vec3 I; float r, t0, tau; }; // short-lived lights: muzzle of an explosion, sparks
enum { CH_SPLINTER, CH_PLANK, CH_GLASS, CH_STONE, CH_PAPER, CH_APPLE, CH_LIME, CH_ONION, CH_ORANGE, CH_TOMATO, CH_LEMON, CH_TILE, CH_METAL, CH_LEAF, CH_N };
const Model* chipModel(int k);
struct Sim {
  Town& T; float t0, t1, dt = 1 / 240.f, t = 0, wet = 0; /* how much rain is left on the ground */ int step = 0; bool live = false; Phys ph; std::vector<std::unique_ptr<Car>> cars; std::vector<Rec> recs; std::vector<Puff> puffs; std::vector<Chip> chips; std::vector<Spark> sparks; std::vector<Dab> dabs; std::vector<Event> ev; std::vector<Ped> peds; std::vector<Glow> glows; std::vector<vec4> rings; std::vector<Ramp> ramps; std::vector<Inst> dress; /* scenery added for one shot */ std::vector<Obb> walls; std::vector<int> wallId; std::vector<vec4> struck; Rng r{7}; // struck: x0, z0, x1, z1 of set pieces that were taken off the static set
  std::vector<std::pair<float, std::function<void()>>> script; std::vector<std::function<void(float)>> tick; std::vector<int> owner; // physics id -> car (>=0), rec (-2-i) or -1
  Sim(Town& town, float a, float b, bool props = true, vec4 hide = {0, 0, 0, 0}); int car(const CarCfg& c); int body(const Model* m, const mat34& x, float mass, const std::vector<PBox>& parts, vec3 tint = {1, 1, 1}, float cyl = 0); void at(float when, std::function<void()> f) { script.push_back({when, std::move(f)}); }
  void clear(vec3 p, float rad); // take furniture out of a camera's or an actor's way
  int parkIt(const char* model, vec3 p, float yaw, vec3 tint); int free(vec3 near); int fell(vec3 near); // fell: the same for a street lamp; a parked car that can be hit; free turns the nearest one of the set into such a car
  void guard(const Path& P, float a, float b, float side, float w); // an unbroken wall from a to b, w metres out on that side: something to scrape along without snagging on every doorstep
  void run(); void event(int type, vec3 p, float k);
  void sparkBurst(vec3 p, vec3 dir, int n, float speed, float spread = .6f, float life = .5f); void chipsBurst(int kind, vec3 p, vec3 v, int n, float spread, float size = 1, float life = 9); void dust(vec3 p, vec3 v, int n, float r, float dens, float life = 1.6f, float soot = .15f);
  void splash(vec3 p, vec3 v, int n, float size); void explode(vec3 p, float size); void fruit(vec3 p, vec3 v, int n); void scrape(int car, float side, float a, float b, float height = .6f); void burn(int car, vec3 at, float a, float b); void flash(vec3 p, vec3 I, float tau);
  float road(const Car& c, vec3 p, float bump) const; void letGo(Car& c, bool struck);
 private: void moveCar(Car& c); void ride(Car& c); void tumble(Car& c); void contacts(); void hurt(Car& c, vec3 p, vec3 out, float dv, float cap = .52f); void smokeAt(Car& c, int k, vec3 g, float slip, float burn, float v, vec3 go); void wake(Car& c, vec3 go, float v); void spray(Car& c, int k, vec3 g, vec3 go, float v); void flame(Car& c, float k); void embers(vec3 p, vec3 v, int n, float S);
};
