// people.h - skinned pedestrians and riders from the Microsoft Rocketbox avatars, posed by motion clips or by hand.
#pragma once
#include "model.h"
struct ufbx_scene;
struct Rig { // one avatar's skeleton in metres, Y up, facing +Z
  struct Bone { std::string name; int parent; mat34 local, world; }; std::vector<Bone> b; std::unordered_map<std::string, int> id; ufbx_scene* scene = nullptr; std::vector<Material> mats; std::vector<int> matOf; mat34 base;
  int find(const std::string& n) const { auto it = id.find(n); return it == id.end() ? -1 : it->second; } vec3 pos(const std::string& n) const { int i = find(n); return i < 0 ? vec3{0, 0, 0} : b[i].world.t; }
  void fk(int from = 0); void turn(int bone, quat q); void aim(const std::string& bone, const std::string& child, vec3 dir); void ik(const std::string& up, const std::string& mid, const std::string& end, vec3 target, vec3 pole); void move(vec3 d);
};
Rig& avatar(const std::string& name);
float clipLength(const std::string& clip); float clipSpeed(const std::string& clip); // natural ground speed, m/s
void applyClip(Rig& r, const std::string& clip, float t, float w = 1); // w < 1 blends from the current pose; in place: horizontal travel removed
std::unique_ptr<Model> skin(Rig& r, const std::vector<vec3>* prev = nullptr, std::vector<vec3>* keep = nullptr, const std::function<void(Model&)>& tailor = {});
float footing(const std::string& avatar, const std::string& clip); // lowest point of the clip
std::unique_ptr<Model> person(const std::string& avatar, const std::string& clip, float t, float dt = 0); // dt > 0 adds a second motion key
const Model* rider(); // helmeted rider on the cafe racer, in the bike's own space
