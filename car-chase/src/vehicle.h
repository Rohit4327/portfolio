// vehicle.h - turns downloaded car models into rigs: body + separate wheels, repainted, debadged, with crash-damaged variants.
#pragma once
#include "render.h"
struct Vehicle { // origin on the ground at mid wheelbase, +Z forward, +Y up, metres
  std::string name; Model body, wheel[4]; std::unique_ptr<Model> wreck[2]; int nw = 4; vec3 wc[4]; float wr[4] = {.33f, .33f, .33f, .33f}, ww = .24f, wheelbase = 2.7f, track = 1.5f; vec3 half{.95f, .72f, 2.35f}; float mass = 1600; bool bike = false; std::vector<vec3> lampF, lampR; std::vector<std::vector<vec3>> drl, stop; // lamp centres, and light signatures drawn as thin lines
};
extern std::map<std::string, std::unique_ptr<Vehicle>> gCars;
Vehicle* car(const std::string& name); // loads on first use
struct VehiclePose { vec3 p{0, 0, 0}; quat q; float spin = 0, spinRate = 0, steer = 0, susp[4] = {0, 0, 0, 0}; }; // susp: wheel travel
void addVehicle(std::vector<Inst>& out, const Vehicle& v, const std::vector<VehiclePose>& keys, vec3 tint, float brake, float head, int wreck = -1, u32 missingWheels = 0, float dt = 1.f / 48, int uid = -1);
