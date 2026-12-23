// probe.cpp - quick look development scenes.
#include "vehicle.h"
static CamKey lookAt(vec3 p, vec3 t, float fov) { CamKey q; q.p = p; vec3 z = norm(p - t), x = norm(cross({0, 1, 0}, z)); q.q = toQuat({x, cross(z, x), z, {0, 0, 0}}); q.fov = fov; q.focus = len(p - t); return q; }
int main(int c, char** v) {
  std::string out = v[1]; Renderer R; R.sky.load(v[2]); R.sky.orient(rad(-40), 1, 1, {1, 1, 1}, rad(24));
  Model g; Material gm; gm.tBase = texFromFile(dataDir() + "/tex/pavement_01/diff.jpg", true); gm.tNorm = texFromFile(dataDir() + "/tex/pavement_01/nor.jpg", false); gm.tMR = texFromFile(dataDir() + "/tex/pavement_01/arm.jpg", false); gm.flags = MF_WET; g.mat(gm); g.prim(0).quad({-60, 0, 60}, {60, 0, 60}, {60, 0, -60}, {-60, 0, -60}, {0, 0}, {48, 0}, {48, 48}, {0, 48}); g.commit(); std::vector<Inst> st(1); st[0].m = &g; R.setStatic(st);
  Timer t; const char* nm[] = {"hero", "sedan", "suv", "suv2", "bike", "cinque", "cinque2", "punto", "vespa", "vespa2"}; vec3 col[] = {{.30f, .72f, .01f}, {.008f, .008f, .009f}, {.008f, .008f, .009f}, {1, 1, 1}, {1, 1, 1}, {.75f, .62f, .38f}, {.62f, .1f, .06f}, {.16f, .3f, .45f}, {.5f, .015f, .01f}, {1, 1, 1}};
  for (int i = 0; i < 10; i++) { Vehicle* k = car(nm[i]); VehiclePose p; p.p = {(i % 5 - 2) * 3.6f, 0, i < 5 ? 0.f : -7.f}; p.q = axisAngle({0, 1, 0}, rad(18)); p.steer = rad(22); p.spin = .4f; addVehicle(R.dyn, *k, {p}, col[i], 1, 1); }
  for (int i = 0; i < 3; i++) for (int w = 0; w < 2; w++) { VehiclePose p; p.p = {(i - 1) * 3.6f + w * 1.8f * 6 - 6, 0, 8.5f}; p.p = {(i * 2 + w - 2.5f) * 3.1f, 0, 8.f}; p.q = axisAngle({0, 1, 0}, rad(-20)); if (i < 3) addVehicle(R.dyn, *car(nm[i]), {p}, col[i], 0, 0, w); }
  printf("load %.1fs\n", t.s()); R.build(); FrameSettings& f = R.fs; f.w = 1600; f.h = 670; f.spp = 8; f.camKeys = 1; f.wet = .6f; f.haze = .001f; CamKey cams[3] = {lookAt({2, 2.2f, 5.5f}, {0, .6f, 0}, 40), lookAt({-3.5f, 2.6f, 17}, {0, .5f, 8}, 34), lookAt({5, 2.4f, -16}, {0, .6f, -4}, 34)}; std::vector<std::array<CamKey, 1>> tc; for (auto& k : cams) tc.push_back({k}); R.train(tc, 200000, 1);
  for (int i = 0; i < 3; i++) { f.cam[0] = cams[i]; Film F; R.render(F); double tt = R.tTrace; R.denoise(F); Grade gr; gr.exposure = .5f / std::max(1e-3f, lum(R.sky.avg)); std::vector<u8> o; postProcess(F, gr, f.w, f.h, o); writePNG(out + std::to_string(i) + ".png", f.w, f.h, o.data()); printf("trace %.2f\n", tt); }
}
