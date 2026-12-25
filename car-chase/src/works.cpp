// works.cpp - masonry added once the town was finished and driven through. It has a file of its own on purpose: a pile of falling chairs is chaotic down to the last bit, so any change to the layout code would make them fall differently from the recorded sound.
#include "city.h"
enum { PLASTER = 1, STONE = 5, STONE2 = 6 }; // places in the town's material table

static std::unique_ptr<Model> bridgePier(const Model& bridge) { // carries the +X end of an arch bridge where no house stands to take it: battered rubble pier, plinth, impost, weathered cap, plastered gable above
  auto m = std::make_unique<Model>(); m->mats = bridge.mats; auto box = [&](int k, const mat34& X, vec3 lo, vec3 hi) { addBox(m->prim(k), X * translate((lo + hi) * .5f), (hi - lo) * .5f); };
  const float span = 7.3f, D = 3.4f, xi = span / 2 - .10f, x0 = xi + 1.22f, x1 = xi + .86f, h = 6.30f, top = 7.0f, z0 = .14f, z1 = .05f, w0 = -D - z0, w1 = -D - z1; { Prim& p = m->prim(STONE2); // xi: face towards the lane, x0 and x1: outer face at the foot and at the shoulder, z and w: the two street sides
    p.quad({xi, 0, z0}, {x0, 0, z0}, {x1, h, z1}, {xi, h, z1}, {xi, 0}, {x0, 0}, {x1, h}, {xi, h}); p.quad({x0, 0, w0}, {xi, 0, w0}, {xi, h, w1}, {x1, h, w1}, {-x0, 0}, {-xi, 0}, {-xi, h}, {-x1, h}); p.quad({x0, 0, z0}, {x0, 0, w0}, {x1, h, w1}, {x1, h, z1}, {-z0, 0}, {-w0, 0}, {-w1, h}, {-z1, h}); p.quad({xi, 0, w0}, {xi, 0, z0}, {xi, top, z1}, {xi, top, w1}, {w0, 0}, {z0, 0}, {z1, top}, {w1, top});
    p.quad({xi, h, z1}, {x1, h, z1}, {xi, top, z1}, {xi, top, z1}, {xi, h}, {x1, h}, {xi, top}, {xi, top}); p.quad({x1, h, w1}, {xi, h, w1}, {xi, top, w1}, {xi, top, w1}, {-x1, h}, {-xi, h}, {-xi, top}, {-xi, top}); }
  box(STONE, translate({xi, top, 0}) * rotZ(-std::atan2(top - h, x1 - xi)), {-.02f, -.02f, w1 - .07f}, {std::sqrt(sqr(top - h) + sqr(x1 - xi)) + .09f, .10f, z1 + .07f}); box(STONE, mat34{}, {xi - .06f, 0, w0 - .06f}, {x0 + .06f, .42f, z0 + .06f}); box(STONE, mat34{}, {xi - .09f, 4.26f, w0 - .02f}, {xi + 1.05f, 4.44f, z0 + .02f});
  { Prim& p = m->prim(PLASTER); const float x = span / 2 - .01f, a = 6.9f, e = 8.86f, r = e + .5f; p.quad({x, a, 0}, {x, a, -D}, {x, e, -D}, {x, e, 0}, {0, a}, {D, a}, {D, e}, {0, e}); p.quad({x, e, 0}, {x, e, -D}, {x, r, -D / 2}, {x, r, -D / 2}, {0, e}, {D, e}, {D / 2, r}, {D / 2, r}); } m->commit(); return m; }

void mendTown(Town& T) { // two of the arch bridges over the alley have a house on one side only
  std::vector<Inst> found; for (auto& i : T.stat) if (i.m->box.lo.y > 4 && std::fabs(i.m->box.size().x - 7.3f) < .8f && i.m->box.size().z > 3.3f) for (vec3 a : {vec3{-136.8f, 0, 102.8f}, vec3{-110.6f, 0, 57.1f}}) if (len(i.key[0].t - a) < .5f) found.push_back(i);
  if (found.empty()) return; const Model* pier = T.add(bridgePier(*found[0].m)); for (Inst& i : found) { i.m = pier; T.stat.push_back(i); } }
