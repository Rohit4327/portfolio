// render.h - CPU path tracer: Embree for rays, OIDN for denoising, world-space radiance cache for multi-bounce light.
#pragma once
#include "model.h"
struct Inst { const Model* m = nullptr; std::vector<mat34> key{mat34{}}; vec3 tint{1, 1, 1}; bool stat = false; float glow = 1, brake = 0, head = 0; // emission scale, brake lights, headlights
  mat34 at(float t) const { if (key.size() == 1) return key[0]; float f = t * (key.size() - 1); int i = std::min(int(f), int(key.size()) - 2); return mlerp(key[i], key[i + 1], f - i); } };
struct Light { vec3 p, dir{0, -1, 0}, I; float r = .05f, cosIn = -1, cosOut = -1, range = 60; }; // I: radiant intensity
struct CamKey { vec3 p; quat q; float fov = 40; float focus = 10; }; // vertical fov in degrees, camera looks down -Z
struct Sky {
  int w = 0, h = 0; std::vector<float> px; std::vector<float> lo; int lw = 0, lh = 0; float yaw = 0, gain = 1; vec3 tint{1, 1, 1};
  vec3 sunDirMap{0, 1, 0}, sunE0{0, 0, 0}; vec3 sunDir{0, 1, 0}, sunE{0, 0, 0}; float sunRad = .0085f; vec3 avg{0, 0, 0};
  bool load(const std::string& file, int maxW = 4096); void orient(float yawToSun, float gain_, float sunScale, vec3 sunTint, float sunElev = -1);
  vec3 look(vec3 d) const; vec3 blur(vec3 d) const; float warpEl = 0;
};
struct Smoke { // one dense grid per frame, resampled around whatever is burning or skidding
  int nx = 0, ny = 0, nz = 0; vec3 org; float vs = .15f; std::vector<float> d, sun, heat; std::vector<vec3> col; bool on = false; vec3 albedo{.8f, .78f, .75f}; float fireGain = 0;
  float tri(const std::vector<float>& a, vec3 p) const; aabb box() const { return {org, org + vec3(nx * vs, ny * vs, nz * vs)}; }
  void init(vec3 lo, vec3 hi, float voxel, size_t maxVox = 9000000); void light(vec3 sunDir, float sigma);
};
struct GICache {
  struct Cell { std::atomic<u64> key{0}; std::atomic<float> r{0}, g{0}, b{0}; std::atomic<u32> n{0}; };
  std::vector<Cell> t; u64 mask = 0; static constexpr float FINE = .45f, COARSE = 1.8f;
  void init(int bits) { std::vector<Cell> n(size_t(1) << bits); t.swap(n); mask = (u64(1) << bits) - 1; }
  Cell* find(vec3 p, vec3 n, float cs, bool ins); void add(vec3 p, vec3 n, vec3 L); bool get(vec3 p, vec3 n, Rng& r, vec3& E, vec3 amb);
};
struct FrameSettings {
  int w = 1280, h = 536, spp = 4; u32 seed = 0; CamKey cam[5]; int camKeys = 2; float lensR = 0; float anam = 1; // lens radius (m), anamorphic squeeze of the bokeh
  float haze = .0025f, hazeH = 40; vec3 hazeTint{1, 1, 1}; float hazeG = .55f; bool shafts = true; float wet = .5f; int quality = 0; bool aovOnly = false;
};
struct Film { int w = 0, h = 0; std::vector<vec3> hdr, albedo, normal; std::vector<float> depth; };
struct Renderer {
  Sky sky; Smoke smoke; GICache gi; std::vector<Inst> stat, dyn; std::vector<Light> lights; RTCScene top = nullptr; std::vector<RTCGeometry> statG; FrameSettings fs; std::vector<const Inst*> ids; float groundY = 0;
  double tTrace = 0, tDenoise = 0;
  void setStatic(std::vector<Inst> s); // geometry that never moves
  void build();                         // top level BVH for the current dynamic instances
  void train(const std::vector<std::array<CamKey, 1>>& cams, int paths, u32 seed);
  void render(Film& f); void denoise(Film& f, int quality = 6);
  CamKey camAt(float t) const;
};
struct Grade { float exposure = 1, contrast = 1.10f, sat = 1.04f, teal = .35f, bloom = .06f, streak = .14f, grain = .022f, vignette = .32f, ca = .0012f, fade = 1, flash = 0; vec3 gain{1.05f, 1.f, .90f}; vec3 sunScreen{0, 0, -1}; /* xy in 0..1, z visibility */ float ghosts = 1; u32 seed = 0; float letter = 0; float shakeBlur = 0; };
void postProcess(const Film& f, const Grade& g, int W, int H, std::vector<u8>& rgb);
