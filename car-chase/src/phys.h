// phys.h - thin wrapper over Jolt Physics: static town, sleeping street furniture, kinematic drivers, dynamic wrecks.
#pragma once
#include "core.h"
struct PBox { vec3 half, c; }; // box part in body space
struct Hit3 { int a, b; vec3 p, n; float speed; };
struct Phys {
  struct Impl; std::unique_ptr<Impl> d; std::vector<Hit3> hits; // contacts that began during the last step
  Phys(); ~Phys();
  int wall(vec3 half, vec3 c, float yaw); int ground(float y, float size);
  int body(const std::vector<PBox>& parts, const mat34& x, float mass, float friction = .6f, float restitution = .25f, float cyl = 0, float comDrop = 0); // cyl > 0: one upright cylinder of that radius
  int ball(float r, const mat34& x, float mass); int hull(const std::vector<vec3>& pts, const mat34& x, float mass, float comDrop, bool kinematic, float friction = .45f, float restitution = .18f);
  void drive(int id, vec3 p, quat q, float dt); void release(int id, vec3 v, vec3 w); void kick(int id, vec3 dv, vec3 dw); void sleep(int id); void remove(int id);
  void step(float dt); bool active(int id) const; mat34 pose(int id) const; vec3 vel(int id) const; vec3 spin(int id) const; void setDamping(int id, float lin, float ang);
};
