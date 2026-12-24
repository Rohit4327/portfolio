// render.h - CPU path tracer: Embree for rays, OIDN for denoising, world-space radiance cache for multi-bounce light.
#pragma once
#include "model.h"
struct Inst { const Model* m = nullptr; std::vector<mat34> key{mat34{}}; vec3 tint{1, 1, 1}; bool stat = false; float glow = 1, brake = 0, head = 0, grime = 0; int uid = -1; // emission scale, brake lights, headlights, road dirt (negative on wheels); uid: same object from frame to frame, or -1
  mat34 at(float t) const { if (key.size() == 1) return key[0]; float f = t * (key.size() - 1); int i = std::min(int(f), int(key.size()) - 2); return mlerp(key[i], key[i + 1], f - i); } };
struct Light { vec3 p, dir{0, -1, 0}, I; float r = .05f, cosIn = -1, cosOut = -1, range = 60; }; // I: radiant intensity
struct CamKey { vec3 p; quat q; float fov = 40; float focus = 10; int rig = 0, on = -1, sub = -1; }; // vertical fov in degrees, camera looks down -Z
struct Sky {
  int w = 0, h = 0; std::vector<float> px; std::vector<float> lo; int lw = 0, lh = 0; float yaw = 0, gain = 1; vec3 tint{1, 1, 1};
  vec3 sunDirMap{0, 1, 0}, sunE0{0, 0, 0}; vec3 sunDir{0, 1, 0}, sunE{0, 0, 0}; float sunRad = .0085f; vec3 avg{0, 0, 0};
  bool load(const std::string& file, int maxW = 4096); void orient(float yawToSun, float gain_, float sunScale, vec3 sunTint, float sunElev = -1);
  vec3 look(vec3 d) const; vec3 blur(vec3 d) const; float warp(float v) const; float vMap = .25f, vSun = .25f;
};
struct Smoke { // one dense grid per frame, resampled around whatever is burning or skidding
  int nx = 0, ny = 0, nz = 0; vec3 org; float vs = .15f; std::vector<vec4> g; std::vector<float> clear; /* sun through the smoke alone, for the surfaces under it */ bool on = false; vec3 albedo{.80f, .78f, .74f}; float foam = 0; /* share of water: spray scatters light many times and stays white from every side */ float strands = 0; /* share of water thrown up in thin threads */ float fireGain = 0; // g: density, sunlight, heat, soot
  std::vector<vec3> lamp; int lx = 0, ly = 0, lz = 0; float ls = 1; vec3 lampAt(vec3 p) const; // light from lamps, headlights, sparks and fire on a grid twice as coarse, summed up once per frame
  vec4 tri(vec3 p) const; float sun(vec3 p) const; aabb box() const { return {org, org + vec3(nx * vs, ny * vs, nz * vs)}; }
  void init(vec3 lo, vec3 hi, float voxel, size_t maxVox = 2600000); void light(vec3 sunDir, float sigma);
};
struct GroundMap { float x0 = 0, z0 = 0, cs = .05f; int n = 0; std::vector<float> d; // rubber laid on the road
  void init(vec3 c, float size, int res) { n = res; cs = size / res; x0 = c.x - size / 2; z0 = c.z - size / 2; d.assign(size_t(n) * n, 0); }
  float at(float x, float z) const { float u = (x - x0) / cs - .5f, v = (z - z0) / cs - .5f; if (u < 0 || v < 0 || u >= n - 1 || v >= n - 1) return 0; int i = int(u), j = int(v); float a = u - i, b = v - j; const float* p = &d[size_t(j) * n + i]; return mix(mix(p[0], p[1], a), mix(p[n], p[n + 1], a), b); }
  void dab(float x, float z, float r, float k) { int i0 = int((x - r - x0) / cs), i1 = int((x + r - x0) / cs) + 1, j0 = int((z - r - z0) / cs), j1 = int((z + r - z0) / cs) + 1; for (int j = std::max(0, j0); j <= std::min(n - 1, j1); j++) for (int i = std::max(0, i0); i <= std::min(n - 1, i1); i++) { float q = std::hypot(x0 + (i + .5f) * cs - x, z0 + (j + .5f) * cs - z) / r; if (q < 1) { float& t = d[size_t(j) * n + i]; t = std::max(t, k * (1 - q * q)); } } }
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
struct Seen { vec3 p; float dist = 0, tau = 0; int uid = -3; }; // the surface at a pixel near mid-shutter; uid -2 is static ground truth, -3 sky
struct Film { int w = 0, h = 0; std::vector<vec3> hdr, albedo, normal; std::vector<float> depth; std::vector<Seen> seen; };
struct Renderer {
  Sky sky; Smoke smoke; GroundMap skid; GICache gi; std::vector<Inst> stat, dyn; std::vector<Light> lights; RTCScene top = nullptr; std::vector<RTCGeometry> statG; FrameSettings fs; std::vector<const Inst*> ids; float groundY = 0, clock = 0; std::vector<vec4> rings; /* the river moves with the clock, a ring is where something heavy went in: x, z, when, how hard */
  double tTrace = 0, tDenoise = 0;
  void setStatic(std::vector<Inst> s); // geometry that never moves
  void build();                         // top level BVH for the current dynamic instances
  void train(const std::vector<std::array<CamKey, 1>>& cams, int paths, u32 seed);
  void render(Film& f); void denoise(Film& f, int quality = 6);
  void clay(Film& f) const; size_t triangles() const; // bare geometry with its edges, for the breakdown reel
  struct History { bool ok = false; int w = 0, h = 0; std::vector<vec3> I; std::vector<float> n; std::vector<Seen> seen; FrameSettings fs; std::unordered_map<int, std::vector<mat34>> key; } hist;
  void accumulate(Film& f, int most); // blend the last finished frame along each surface's motion
  CamKey camAt(float t) const; bool sees(vec3 a, vec3 b, float t) const; /* nothing solid between two points at a moment of the shutter */ void lightSmoke(float sigma); // sun through the smoke itself and past the buildings
};
struct Grade { float exposure = 1, contrast = 1.10f, sat = 1.04f, teal = .9f, bloom = .06f, streak = .14f, grain = .022f, vignette = .32f, ca = .0012f, fade = 1, flash = 0; vec3 gain{1.02f, 1.f, .975f}; float stone = .58f; std::vector<vec4> drops; /* water on the front glass: x, y, radius in picture heights, how clear */ vec3 sunScreen{0, 0, -1}; /* xy in 0..1, z visibility */ float ghosts = 1; u32 seed = 0; float letter = 0; float shakeBlur = 0; };
float meter(const Film& f, float key = .17f); // exposure that puts the scene's log average at key
void postProcess(const Film& f, const Grade& g, int W, int H, std::vector<u8>& rgb);
