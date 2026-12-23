#include "vehicle.h"
std::map<std::string, std::unique_ptr<Vehicle>> gCars;
static int64_t i64_(float x) { return int64_t(std::llround(x)); }
struct Recipe { const char* name; const char* file; float length, yaw; std::vector<int> drop, paint, tire, notWheel; bool bike; float mass; std::function<void(Model&)> fix; };
static void setPaint(Material& m, float metal = .22f, float rough = .36f) { m.base = {1, 1, 1}; m.tBase = m.tMR = m.tNorm = -1; m.metal = metal; m.rough = rough; m.coat = 1; m.coatRough = .02f; m.flags = MF_PAINT; }
static void setGlass(Material& m, vec3 c, float op) { m.base = c; m.opacity = op; m.metal = 0; m.rough = .03f; m.flags = MF_GLASS; m.tBase = m.tMR = -1; }
static void setTire(Material& m) { m.metal = 0; m.rough = .82f; if (m.tBase < 0) m.base = {.018f, .018f, .018f}; }
static void gloss(Material& m, vec3 b, float r) { m.base = b; m.metal = 0; m.rough = r; m.coat = 1; m.coatRough = .02f; m.flags = 0; m.tBase = m.tMR = -1; m.opacity = 1; }
static const std::vector<Recipe>& recipes() {
  static std::vector<Recipe> R = {
    {"hero", "m3", 4.68f, -90, {12, 15, 21, 13}, {3}, {18}, {3, 2, 5, 8, 17, 14, 16, 20, 6, 7}, false, 1550, [](Model& m) {
       gloss(m.mats[7], {.006f, .006f, .007f}, .25f); setGlass(m.mats[6], {.02f, .024f, .024f}, .72f); setGlass(m.mats[20], {.9f, .9f, .92f}, .1f); setGlass(m.mats[16], {.5f, .006f, .004f}, .62f); m.mats[16].emis = {.9f, .018f, .008f}; m.mats[16].flags |= MF_BRAKE; m.mats[19].emis = {16, .5f, .2f}; m.mats[19].flags = MF_BRAKE; m.mats[19].base = {.5f, .05f, .04f};
       m.mats[1].base = {.012f, .012f, .012f}; m.mats[8].base = {.02f, .02f, .02f}; m.mats[0].base = {.03f, .03f, .032f}; m.mats[0].metal = .8f; m.mats[0].rough = .3f; m.mats[4].base = {.05f, .05f, .052f}; m.mats[4].metal = .9f; m.mats[4].rough = .22f; m.mats[5].base = {.65f, .45f, .02f}; }},
    {"sedan", "sedan", 4.98f, 0, {31, 26}, {9}, {7}, {3, 9, 10, 11, 12, 13, 14, 16, 17, 19, 5}, false, 1900, [](Model& m) {
       setGlass(m.mats[14], {.012f, .013f, .014f}, .85f); setGlass(m.mats[34], {.5f, .01f, .008f}, .6f); setGlass(m.mats[37], {.9f, .9f, .92f}, .08f); setGlass(m.mats[39], {1, 1, 1}, .1f); m.mats[39].emis = {9, 9.6f, 11}; m.mats[39].flags |= MF_HEAD; setGlass(m.mats[32], {.6f, .02f, .02f}, .5f); m.mats[32].emis = {12, .25f, .1f}; m.mats[32].flags |= MF_BRAKE;
       gloss(m.mats[12], {.008f, .008f, .008f}, .3f); m.mats[13].base = {.09f, .09f, .095f}; m.mats[13].rough = .16f; m.mats[2].metal = .9f; m.mats[2].rough = .3f; m.mats[6].base = {.16f, .16f, .17f}; m.mats[0].base = {.2f, .2f, .2f}; m.mats[0].rough = .2f; m.mats[27].emis = m.mats[28].emis = {.6f, .6f, .6f}; }},
    {"suv", "suv_track", 4.82f, 0, {26, 6}, {0}, {40}, {0, 3, 38, 11, 31, 1}, false, 2400, [](Model& m) {
       setGlass(m.mats[41], {.01f, .012f, .014f}, .84f); setGlass(m.mats[42], {.01f, .012f, .014f}, .84f); setGlass(m.mats[36], {1, 1, 1}, .06f); setGlass(m.mats[9], {.55f, .01f, .01f}, .6f); m.mats[9].emis = {10, .2f, .08f}; m.mats[9].flags |= MF_BRAKE; setGlass(m.mats[10], {.55f, .01f, .01f}, .6f); m.mats[10].emis = {12, .2f, .08f}; m.mats[10].flags |= MF_BRAKE; m.mats[33].emis = {9, 9.6f, 11}; m.mats[33].flags = MF_HEAD; m.mats[33].tEmis = -1;
       m.mats[43].rough = .05f; m.mats[1].metal = .9f; m.mats[1].rough = .22f; m.mats[1].base = {.12f, .12f, .12f}; m.mats[25].base = {.02f, .02f, .02f}; m.mats[25].rough = .3f; m.mats[24].rough = .3f; m.mats[24].metal = .7f; m.mats[24].base = {.1f, .1f, .1f}; m.mats[38].base = {.014f, .014f, .014f}; m.mats[38].rough = .55f; }},
    {"suv2", "suv_evoque", 4.36f, 0, {0, 7}, {}, {5}, {4, 6, 2}, false, 2000, [](Model& m) { setGlass(m.mats[1], {.01f, .012f, .014f}, .85f); m.mats[4].coat = 1; m.mats[4].coatRough = .03f; }},
    {"bike", "caferacer", 2.12f, 180, {}, {}, {4, 6}, {0, 2, 7, 8, 9, 5}, true, 200, [](Model& m) { gloss(m.mats[8], {.01f, .01f, .011f}, .3f); m.mats[5].emis = {30, 28, 24}; m.mats[5].tEmis = -1; m.mats[0].base = {.03f, .03f, .03f}; m.mats[1].base = {.02f, .02f, .02f}; m.mats[2].base = {.03f, .03f, .03f}; m.mats[2].rough = .4f; m.mats[3].metal = .9f; }},
    {"cinque", "fiat500", 2.97f, 0, {5, 8}, {0}, {7}, {0, 1, 3, 4, 9, 10, 11, 6, 2}, false, 520, [](Model& m) { setGlass(m.mats[9], {.35f, .4f, .4f}, .5f); setGlass(m.mats[2], {1, 1, 1}, .1f); m.mats[2].emis = vec3(0.f); m.mats[2].tEmis = -1; m.mats[11].emis = vec3(0.f); m.mats[6].emis = vec3(0.f); m.mats[3].emis = vec3(0.f); m.mats[1].metal = .8f; }},
    {"cinque2", "fiat500f", 2.97f, 0, {}, {1}, {6}, {1, 0, 11, 17, 18, 20}, false, 520, [](Model& m) { setGlass(m.mats[9], {.35f, .4f, .4f}, .5f); }},
    {"punto", "punto", 3.80f, 0, {8, 1}, {6}, {2}, {6, 7, 4, 0}, false, 900, [](Model& m) { m.mats[6].tBase = -1; setGlass(m.mats[4], {.1f, .12f, .12f}, .7f); }},
    {"vespa", "vespa_red", 1.75f, 180, {}, {0}, {6, 7}, {0, 2, 1, 5}, true, 110, [](Model&) {}},
    {"vespa2", "vespa_yel", 1.75f, 180, {}, {}, {5}, {1, 2, 3, 0}, true, 110, [](Model& m) { m.mats[1].coat = 1; m.mats[1].rough = .4f; }},
  };
  return R;
}
// Crumple: push vertices in around impact points with noisy folds so panels catch light unevenly.
static void crumple(Model& m, vec3 c, vec3 dir, float R, float depth, u32 seed) {
  for (auto& p : m.prims) { const std::string& n = m.mats[p.mat].name; (void)n; for (auto& v : p.P) { vec3 d = v - c; float along = dot(d, dir); vec3 side = d - dir * along; float r = std::sqrt(len2(side * vec3(.55f, .9f, .55f)) + sqr(std::max(0.f, along) * 1.15f)); if (r > R) continue; float w = sqr(1 - r / R); vec3 q = v * 1.9f + vec3(float(seed) * 7.3f); vec3 j{vnoise(q) - .5f, vnoise(q + vec3(31, 7, 3)) - .5f, vnoise(q + vec3(5, 41, 17)) - .5f}; vec3 q2 = v * 4.6f + vec3(float(seed)); float f = std::fabs(vnoise(q2) - .5f) * 2; v += dir * (depth * w * (.75f + .5f * f)) + j * (depth * w * .55f) + vec3(0, depth * w * .22f * f, 0); } }
  for (auto& p : m.prims) computeNormals(p);
}
Vehicle* car(const std::string& name) {
  auto it = gCars.find(name); if (it != gCars.end()) return it->second.get(); const Recipe* r = nullptr; for (auto& q : recipes()) if (name == q.name) r = &q; if (!r) { fprintf(stderr, "no vehicle %s\n", name.c_str()); return nullptr; }
  auto M = loadGLTF(dataDir() + "/glb/" + r->file + ".glb"); if (!M) return nullptr; auto V = std::make_unique<Vehicle>(); V->name = name; V->mass = r->mass; V->bike = r->bike;
  std::erase_if(M->prims, [&](const Prim& p) { return std::count(r->drop.begin(), r->drop.end(), p.mat) > 0; }); r->fix(*M); for (int i : r->paint) setPaint(M->mats[i]); for (int i : r->tire) setTire(M->mats[i]);
  for (auto& m : M->mats) { m.rough = std::max(m.rough, .03f); m.base = vmax(m.base, vec3(.004f)); }
  M->transform(rotY(rad(r->yaw))); vec3 s = M->box.size(); M->transform(scale(vec3(r->length / s.z)));
  auto isTire = [&](int m) { return std::count(r->tire.begin(), r->tire.end(), m) > 0; }; auto noWheel = [&](int m) { return std::count(r->notWheel.begin(), r->notWheel.end(), m) > 0; };
  // Tyres are the rubber components that touch the ground; door seals and grips often share their material.
  float gy = 1e30f; for (auto& p : M->prims) if (isTire(p.mat)) for (auto& v : p.P) gy = std::min(gy, v.y); std::map<const Prim*, std::vector<u8>> tv; aabb all; float mn = r->length * (r->bike ? .2f : .1f);
  for (auto& p : M->prims) if (isTire(p.mat)) { std::vector<u32> par(p.P.size()); for (u32 i = 0; i < par.size(); i++) par[i] = i; std::function<u32(u32)> find = [&](u32 a) { while (par[a] != a) a = par[a] = par[par[a]]; return a; }; std::unordered_map<u64, u32> weld; for (u32 i = 0; i < par.size(); i++) { vec3 q = p.P[i] * 5000.f; u64 k = hash64(u64(i64_(q.x)) * 73856093ull ^ u64(i64_(q.y)) * 19349663ull ^ u64(i64_(q.z)) * 83492791ull); auto [w, n] = weld.try_emplace(k, i); if (!n) par[find(i)] = find(w->second); }
      for (size_t t = 0; t < p.I.size(); t += 3) { par[find(p.I[t])] = find(p.I[t + 1]); par[find(p.I[t + 1])] = find(p.I[t + 2]); } std::unordered_map<u32, aabb> cb; for (u32 i = 0; i < par.size(); i++) cb[find(i)].add(p.P[i]); auto& f = tv[&p]; f.resize(par.size()); for (u32 i = 0; i < par.size(); i++) { const aabb& b = cb[find(i)]; f[i] = b.lo.y < gy + r->length * .035f && b.size().y > mn && b.size().y < mn * 2.1f; if (f[i]) all.add(p.P[i]); } }
  vec3 mid = all.mid(); int nw = V->nw = r->bike ? 2 : 4; aabb wb[4]; auto quad = [&](vec3 v) { int f = v.z > mid.z ? 0 : 1; return nw == 2 ? f : f * 2 + (v.x > mid.x ? 0 : 1); };
  for (auto& [p, f] : tv) for (u32 i = 0; i < f.size(); i++) if (f[i]) wb[quad(p->P[i])].add(p->P[i]);
  vec3 org{mid.x, all.lo.y, 0}; { float zf = wb[0].mid().z, zr = wb[nw == 2 ? 1 : 2].mid().z; org.z = (zf + zr) * .5f; V->wheelbase = zf - zr; V->track = nw == 4 ? wb[0].mid().x - wb[1].mid().x : 0; }
  for (int k = 0; k < nw; k++) { V->wr[k] = std::max(wb[k].size().y, wb[k].size().z) * .5f; V->wc[k] = wb[k].mid() - org; V->wc[k].y = V->wr[k]; V->ww = wb[k].size().x; V->wheel[k].mats = M->mats; } V->body.mats = M->mats;
  for (auto& p : M->prims) { // split triangle soup into wheels and body
    Prim out[5]; std::vector<int> remap[5]; for (int k = 0; k < 5; k++) { out[k].mat = p.mat; out[k].name = p.name; }
    std::vector<u8> tag(p.I.size() / 3, 4); if (!noWheel(p.mat)) for (size_t t = 0; t < tag.size(); t++) { vec3 c = (p.P[p.I[3 * t]] + p.P[p.I[3 * t + 1]] + p.P[p.I[3 * t + 2]]) / 3.f; int k = quad(c); vec3 w = wb[k].mid(); float hw = wb[k].size().x * .5f; if (std::fabs(c.x - w.x) < hw * 1.12f && sqr(c.y - w.y) + sqr(c.z - w.z) < sqr(V->wr[k] * 1.01f)) tag[t] = u8(k); }
    for (int k = 0; k < 5; k++) { size_t n = std::count(tag.begin(), tag.end(), u8(k)); if (!n) continue; std::vector<int> mp(p.P.size(), -1); Prim& q = out[k]; q.I.reserve(n * 3); vec3 o = k < 4 ? wb[k].mid() : org; if (k < 4) o.y = wb[k].lo.y + V->wr[k];
      for (size_t t = 0; t < tag.size(); t++) if (tag[t] == k) for (int j = 0; j < 3; j++) { u32 i = p.I[3 * t + j]; if (mp[i] < 0) { mp[i] = int(q.P.size()); q.P.push_back(p.P[i] - o); q.N.push_back(p.N[i]); if (!p.UV.empty()) q.UV.push_back(p.UV[i]); if (!p.C.empty()) q.C.push_back(p.C[i]); } q.I.push_back(u32(mp[i])); }
      (k < 4 ? V->wheel[k] : V->body).prims.push_back(std::move(q)); } }
  V->body.mergeByMaterial(); V->body.bounds(); vec3 hs = V->body.box.size(); V->half = {std::min(hs.x * .5f, nw == 4 ? V->track * .5f + V->ww * .75f : .4f), hs.y * .5f, hs.z * .5f};
  if (nw == 4) { float hw = V->half.x * .72f, zf = V->body.box.hi.z, zr = V->body.box.lo.z; V->lampF = {{hw, .66f, zf - .25f}, {-hw, .66f, zf - .25f}}; V->lampR = {{hw, .82f, zr + .1f}, {-hw, .82f, zr + .1f}}; } else { V->lampF = {{0, .85f, V->body.box.hi.z}}; V->lampR = {{0, .7f, V->body.box.lo.z}}; }
  if (nw == 4 && r->mass > 1000) for (int k = 0; k < 2; k++) { auto w = std::make_unique<Model>(); w->mats = V->body.mats; w->prims = V->body.prims; float z = V->body.box.hi.z, x = V->half.x; if (k == 0) { crumple(*w, {.25f, .55f, z + .05f}, {0, .05f, -1}, 1.5f, .5f, 3); crumple(*w, {-.6f, .75f, z}, {.2f, .1f, -1}, 1.1f, .4f, 5); } else { crumple(*w, {0, .5f, z + .05f}, {.1f, 0, -1}, 1.3f, .38f, 7); crumple(*w, {x, .75f, .2f}, {-1, 0, .1f}, 1.2f, .24f, 9); crumple(*w, {.45f, V->body.box.hi.y, .25f}, {-.15f, -1, 0}, 1.5f, .20f, 11); crumple(*w, {.3f, .7f, V->body.box.lo.z}, {0, .1f, 1}, 1.1f, .32f, 13); }
    for (auto& m : w->mats) { if (m.flags & MF_BRAKE) m.emis = m.emis * .3f; if (m.flags & MF_HEAD) m.emis = vec3(0.f); if (m.flags & MF_PAINT) { m.rough = .5f; m.coatRough = .09f; } if (m.flags == MF_GLASS && k) { m.opacity = .9f; m.base = {.35f, .37f, .37f}; m.rough = .4f; } } w->commit(); V->wreck[k] = std::move(w); }
  V->body.commit(); for (int k = 0; k < nw; k++) { V->wheel[k].mergeByMaterial(); V->wheel[k].commit(); }
  printf("vehicle %-8s body %zu wheel %zu tris  wb %.2f track %.2f r %.3f half %.2f %.2f %.2f\n", name.c_str(), V->body.tris(), V->wheel[0].tris(), V->wheelbase, V->track, V->wr[0], V->half.x, V->half.y, V->half.z);
  return (gCars[name] = std::move(V)).get();
}
void addVehicle(std::vector<Inst>& out, const Vehicle& v, const std::vector<VehiclePose>& K, vec3 tint, float brake, float head, int wreck, u32 missing, float dt, int uid) {
  Inst b; b.uid = uid; b.m = wreck >= 0 && v.wreck[wreck] ? v.wreck[wreck].get() : &v.body; b.tint = tint; b.brake = brake; b.head = head; b.key.clear(); for (auto& k : K) b.key.push_back(toMat(k.q, k.p)); out.push_back(b);
  float total = std::fabs(K[0].spinRate) * dt; int n = std::clamp(int(std::ceil(total / .28f)) + 1, std::max<int>(2, int(K.size())), 24);
  for (int w = 0; w < v.nw; w++) { if (missing >> w & 1) continue; Inst a; a.uid = uid < 0 ? -1 : uid + 1 + w; a.m = &v.wheel[w]; a.tint = tint; a.key.clear();
    for (int i = 0; i < n; i++) { float t = float(i) / (n - 1), f = t * (K.size() - 1); int j = K.size() > 1 ? std::min(int(f), int(K.size()) - 2) : 0; f -= j; const VehiclePose &A = K[j], &B = K[std::min(j + 1, int(K.size()) - 1)]; quat q = nlerp(A.q, B.q, f); vec3 p = mix(A.p, B.p, f); float st = (v.nw == 2 ? w == 0 : w < 2) ? mix(A.steer, B.steer, f) : 0; float sp = A.spin + A.spinRate * dt * t; mat34 m = toMat(q, p) * translate(v.wc[w] + vec3(0, mix(A.susp[w], B.susp[w], f), 0)) * rotY(st) * rotX(sp); a.key.push_back(m); }
    out.push_back(std::move(a)); }
}
