// vehicle.h - turns downloaded car models into rigs: body + separate wheels, repainted, debadged. damage.cpp dents them.
#pragma once
#include "render.h"
struct Vehicle { // origin on the ground at mid wheelbase, +Z forward, +Y up, metres
  std::string name; Model body, wheel[4]; int nw = 4; vec3 wc[4]; float wr[4] = {.33f, .33f, .33f, .33f}, ww = .24f, wheelbase = 2.7f, track = 1.5f; vec3 half{.95f, .72f, 2.35f}; float mass = 1600; bool bike = false; std::vector<vec3> lampF, lampR; std::vector<std::vector<vec3>> drl, stop; // lamp centres, and light signatures drawn as thin lines
};
extern std::map<std::string, std::unique_ptr<Vehicle>> gCars;
Vehicle* car(const std::string& name); // loads on first use
const Model* whole(const std::string& name); // body and wheels in one piece, for cars that only get knocked about
struct VehiclePose { vec3 p{0, 0, 0}; quat q; float spin = 0, spinRate = 0, steer = 0, susp[4] = {0, 0, 0, 0}, spinB = 0, rateB = 0; }; // susp: wheel travel; spin, spinRate: front wheels, spinB, rateB: rear
struct Dent { float t; vec3 c, d; float R, depth; u32 seed; }; // in the car's own space: when, where, which way in, how wide and how deep
const Model* batter(const Vehicle& v, const std::vector<Dent>& dents, float t); void batterReset(); // the body with its dents at that moment, or null while it is whole
vec3 crushed(const std::vector<Dent>& dents, float t); bool lampOut(const std::vector<Dent>& dents, float t, vec3 lamp); // how far a wreck has folded towards what it hit; whether a lamp died
void addVehicle(std::vector<Inst>& out, const Vehicle& v, const std::vector<VehiclePose>& keys, vec3 tint, float brake, float head, const Model* body = nullptr, u32 missingWheels = 0, float dt = 1.f / 48, int uid = -1, float grime = 0, float hot = 0);
