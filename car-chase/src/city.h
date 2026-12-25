// city.h - procedural Tuscan-style town: buildings, streets, landmarks and street dressing.
#pragma once
#include "vehicle.h"
struct Path { // arc-length parameterised curve
  std::vector<vec3> p; std::vector<float> s; float len_ = 0; Path() = default; explicit Path(const std::vector<vec3>& ctrl, bool loop = false);
  vec3 at(float d) const; vec3 tan(float d) const; float curv(float d) const; float length() const { return len_; } vec3 off(float d, float side, float up = 0) const { vec3 t = tan(d); return at(d) + vec3(t.z, 0, -t.x) * side + vec3(0, up, 0); } // side > 0 is to the left of travel
  float nearest(vec3 q) const;
};
struct Prop { const Model* m; mat34 x; vec3 half, ctr; float mass; int shape = 0; vec3 tint{1, 1, 1}; bool fragile = false; }; // dynamic street dressing: shape 0 box, 1 cylinder, 2 sphere
struct Obb { vec3 c, half; float yaw; };
struct Town {
  std::vector<Inst> stat; std::vector<Prop> props; std::vector<Obb> walls; std::map<std::string, Path> route; std::vector<Light> lamps; std::vector<std::unique_ptr<Model>> own; vec3 statue{0, 0, 0}; std::function<float(float, float)> H; float slope = 0; // H: ground height, empty on level sets; slope: average fall along +Z for debris
  float ground(vec3 p) const { return H ? H(p.x, p.z) : 0.f; }
  Model* add(std::unique_ptr<Model> m) { own.push_back(std::move(m)); return own.back().get(); }
  void put(const Model* m, const mat34& x, vec3 tint = {1, 1, 1}) { Inst i; i.m = m; i.key = {x}; i.tint = tint; stat.push_back(i); }
};
const Model* prop(const std::string& name);               // Poly Haven / downloaded model, metres, origin on the ground
std::unique_ptr<Town> buildTown(bool full = true);
void mendTown(Town& T);                                   // works.cpp: later repairs, all of them out of reach of the cars
std::unique_ptr<Town> buildTunnel();
std::unique_ptr<Town> buildHills();
std::unique_ptr<Town> buildSteps();                       // the scalinata: church, six flights, lower town and the tunnel mouth
std::unique_ptr<Model> plankRamp(float w, float l, float h); // roadworks ramp rising toward +Z, origin at its foot
inline float rampY(float u) { return u * (.437f + .563f * u); } // starts shallow and steepens, the way stunt crews build them
