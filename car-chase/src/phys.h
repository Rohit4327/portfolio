// phys.h - thin wrapper over Jolt Physics: static town, sleeping street furniture, driven cars, dynamic wrecks.
#pragma once
#include "core.h"
struct PBox { vec3 half, c; }; // box part in body space
struct Hit3 { int a, b; vec3 p, n; float speed; vec3 dv; float J = 0; bool fresh = true; }; // n points from a to b, dv is how fast a moves relative to b there, J the push the solver needed (N s)
struct Phys {
  struct Impl; std::unique_ptr<Impl> d; std::vector<Hit3> hits; // contacts of the last step: the ones that just began, and for cars also the ones that go on
  Phys(); ~Phys();
  int wall(vec3 half, vec3 c, float yaw, bool floor = false, float fr = .55f); int ground(float y, float size); int fence(const std::vector<vec3>& foot, float h, vec3 from, float fr); // floor: driven cars stand on their wheels, only loose things feel it
  int body(const std::vector<PBox>& parts, const mat34& x, float mass, float friction = .6f, float restitution = .25f, float cyl = 0, float comDrop = 0); // cyl > 0: one upright cylinder of that radius
  int ball(float r, const mat34& x, float mass); int hull(const std::vector<vec3>& pts, const mat34& x, float mass, float comDrop, bool kinematic, float friction = .45f, float restitution = .18f);
  int puppet(const std::vector<vec3>& pts, const mat34& x, float mass, vec3 com, vec3& inertia); int wheel(float r, float w, const mat34& x, float mass); // puppet: a real body with a driver, moved by forces only
  void push(int id, vec3 F, vec3 at); void turn(int id, vec3 T); vec3 velAt(int id, vec3 p) const; void letGo(int id); void ghost(int id, bool on); void place(int id, const mat34& x, vec3 v, vec3 w); bool ray(vec3 o, vec3 d, float& t, vec3& n) const; // ray: against the set only, t in: reach, out: distance
  void drive(int id, vec3 p, quat q, float dt); void release(int id, vec3 v, vec3 w); void kick(int id, vec3 dv, vec3 dw); void sleep(int id); void remove(int id);
  void step(float dt); bool active(int id) const; mat34 pose(int id) const; vec3 vel(int id) const; vec3 spin(int id) const; void setDamping(int id, float lin, float ang);
};
