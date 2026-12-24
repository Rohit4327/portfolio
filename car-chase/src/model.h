// model.h - meshes, materials and the glTF loader.
#pragma once
#include <embree4/rtcore.h>
#include "texture.h"
enum MatFlags : u32 {
  MF_ALPHATEST = 1, MF_GLASS = 2, MF_PAINT = 4, MF_WEATHER = 8, MF_WET = 16, MF_NOSHADOW = 32, MF_STONE = 64, MF_WATER = 128, MF_BRAKE = 256, MF_HEAD = 512, MF_LEAF = 1024, MF_CLOTH = 2048, MF_TERRAIN = 4096, MF_LOOSE = 8192 /* no courses or joints: the texture may be shuffled so it never repeats */, MF_BANK = 16384 /* river wall with tide marks */, MF_SQUARE = 32768 /* cobbles in fields between bands of pale stone */, MF_TILES = 65536 /* roof tiles: relief that a lens cannot resolve from far away */, MF_DISC = 131072 /* brake disc: glows by its radius */
};
struct Material {
  std::string name; vec3 base{1, 1, 1}; float metal = 0, rough = 1, coat = 0, coatRough = .02f, normScale = 1, alphaCut = .5f, opacity = 1, flake = 0;
  vec3 emis{0, 0, 0}; int tBase = -1, tNorm = -1, tMR = -1, tEmis = -1, tAO = -1; vec2 uvScale{1, 1}, uvOff{0, 0}; u32 flags = 0;
};
struct Prim { // one Embree geometry
  std::vector<vec3> P, N; std::vector<vec2> UV; std::vector<u32> I, C; std::vector<vec3> P1; // P1: second motion key (optional)
  int mat = 0; std::string name;
  size_t tris() const { return I.size() / 3; }
  void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec2 ta, vec2 tb, vec2 tc, vec2 td, u32 col = 0xffffffffu);
};
struct Model {
  std::string name; std::vector<Prim> prims; std::vector<Material> mats; aabb box; RTCScene bvh = nullptr;
  Model() = default; Model(Model&& o) noexcept { *this = std::move(o); }
  Model& operator=(Model&& o) noexcept { std::swap(name, o.name); std::swap(prims, o.prims); std::swap(mats, o.mats); std::swap(box, o.box); std::swap(bvh, o.bvh); return *this; }
  ~Model() { if (bvh) rtcReleaseScene(bvh); }
  int mat(const Material& m) { mats.push_back(m); return int(mats.size()) - 1; }
  Prim& prim(int material) { for (auto& p : prims) if (p.mat == material) return p; prims.emplace_back(); prims.back().mat = material; return prims.back(); }
  void transform(const mat34& m); void bounds(); size_t tris() const { size_t n = 0; for (auto& p : prims) n += p.tris(); return n; }
  void mergeByMaterial(); // fewer, larger geometries trace faster
  void commit(bool dynamic = false, RTCBuildQuality q = RTC_BUILD_QUALITY_MEDIUM);
  void refit(); // after editing vertices of a dynamic model
};
extern RTCDevice gDev;
void initEmbree();
std::unique_ptr<Model> loadGLTF(const std::string& path, int maxTex = 2048);
void computeNormals(Prim& p, float creaseDeg = 50);
void addBox(Prim& p, const mat34& m, vec3 half, float uvPerMeter = 1, u32 col = 0xffffffffu, int skipMask = 0);
void addCylinder(Prim& p, const mat34& m, float r0, float r1, float h, int seg, bool caps = true, u32 col = 0xffffffffu, float uvPerMeter = 1);
void appendModel(Model& dst, const Model& src, const mat34& m, u32 tint = 0xffffffffu);
inline u32 packCol(vec3 c, float a = 1) { auto q = [](float v) { return u32(sat(v) * 255.f + .5f); }; return q(c.x) | (q(c.y) << 8) | (q(c.z) << 16) | (q(a) << 24); }
inline vec4 unpackCol(u32 c) { constexpr float k = 1 / 255.f; return {(c & 255) * k, ((c >> 8) & 255) * k, ((c >> 16) & 255) * k, (c >> 24) * k}; }
