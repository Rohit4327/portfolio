#include "model.h"
#include <mutex>
#define CGLTF_IMPLEMENTATION
#include <cgltf.h>
RTCDevice gDev = nullptr;
void initEmbree() {
  if (gDev) return; gDev = rtcNewDevice("threads=0");
  rtcSetDeviceErrorFunction(gDev, [](void*, RTCError c, const char* s) { fprintf(stderr, "embree error %d: %s\n", int(c), s); }, nullptr);
}
void Prim::quad(vec3 a, vec3 b, vec3 c, vec3 d, vec2 ta, vec2 tb, vec2 tc, vec2 td, u32 col) {
  u32 o = u32(P.size()); vec3 n = norm(cross(b - a, d - a));
  P.insert(P.end(), {a, b, c, d}); N.insert(N.end(), {n, n, n, n}); UV.insert(UV.end(), {ta, tb, tc, td}); C.insert(C.end(), {col, col, col, col}); I.insert(I.end(), {o, o + 1, o + 2, o, o + 2, o + 3});
}
void Model::transform(const mat34& m) {
  mat34 it = invTranspose(m); bool flip = det(m) < 0;
  for (auto& p : prims) { for (auto& v : p.P) v = m.pt(v); for (auto& n : p.N) n = norm(it.dir(n)); if (flip) for (size_t i = 0; i + 2 < p.I.size(); i += 3) std::swap(p.I[i + 1], p.I[i + 2]); }
  bounds();
}
void Model::mergeByMaterial() {
  std::map<int, Prim> by;
  for (auto& p : prims) { if (p.I.empty()) continue; Prim& q = by[p.mat]; size_t o = q.P.size(), n = p.P.size(); q.mat = p.mat; if (q.name.empty()) q.name = p.name;
    bool uv = !q.UV.empty() || !p.UV.empty(), c = !q.C.empty() || !p.C.empty(); if (uv) { q.UV.resize(o); if (p.UV.empty()) q.UV.resize(o + n); else q.UV.insert(q.UV.end(), p.UV.begin(), p.UV.end()); } if (c) { q.C.resize(o, 0xffffffffu); if (p.C.empty()) q.C.resize(o + n, 0xffffffffu); else q.C.insert(q.C.end(), p.C.begin(), p.C.end()); }
    q.P.insert(q.P.end(), p.P.begin(), p.P.end()); q.N.insert(q.N.end(), p.N.begin(), p.N.end()); q.I.reserve(q.I.size() + p.I.size()); for (u32 i : p.I) q.I.push_back(i + u32(o)); }
  prims.clear(); for (auto& [m, q] : by) { q.P.reserve(q.P.size() + 2); prims.push_back(std::move(q)); }
}
void Model::bounds() { box = aabb(); for (auto& p : prims) for (auto& v : p.P) box.add(v); }

static bool alphaPass(const Model* m, unsigned geom, unsigned prim, float u, float v) {
  const Prim& p = m->prims[geom]; const Material& mt = m->mats[p.mat]; if (mt.tBase < 0 || p.UV.empty()) return true;
  const u32* i = &p.I[size_t(prim) * 3]; vec2 t = p.UV[i[0]] * (1 - u - v) + p.UV[i[1]] * u + p.UV[i[2]] * v;
  return texFetch(*gTex[mt.tBase], t.x * mt.uvScale.x + mt.uvOff.x, t.y * mt.uvScale.y + mt.uvOff.y, 0).w >= mt.alphaCut;
}
static void alphaFilter(const RTCFilterFunctionNArguments* a) {
  auto* m = (const Model*)a->geometryUserPtr;
  for (unsigned i = 0; i < a->N; i++) if (a->valid[i] == -1)
    if (!alphaPass(m, RTCHitN_geomID(a->hit, a->N, i), RTCHitN_primID(a->hit, a->N, i), RTCHitN_u(a->hit, a->N, i), RTCHitN_v(a->hit, a->N, i))) a->valid[i] = 0;
}
static void neverFilter(const RTCFilterFunctionNArguments* a) { for (unsigned i = 0; i < a->N; i++) a->valid[i] = 0; }

void Model::commit(bool dynamic, RTCBuildQuality q) { static const bool dry = getenv("CHASE_DRY"); if (dry) { bounds(); return; } /* measuring only, nothing will be drawn */
  initEmbree(); if (bvh) rtcReleaseScene(bvh); bvh = rtcNewScene(gDev); bounds();
  if (dynamic) rtcSetSceneFlags(bvh, RTC_SCENE_FLAG_DYNAMIC); rtcSetSceneBuildQuality(bvh, dynamic ? RTC_BUILD_QUALITY_LOW : q);
  for (auto& p : prims) {
    p.P.reserve(p.P.size() + 2); RTCGeometry g = rtcNewGeometry(gDev, RTC_GEOMETRY_TYPE_TRIANGLE);
    if (!p.P1.empty()) { p.P1.reserve(p.P1.size() + 2); rtcSetGeometryTimeStepCount(g, 2); rtcSetSharedGeometryBuffer(g, RTC_BUFFER_TYPE_VERTEX, 1, RTC_FORMAT_FLOAT3, p.P1.data(), 0, 12, p.P1.size()); }
    rtcSetSharedGeometryBuffer(g, RTC_BUFFER_TYPE_VERTEX, 0, RTC_FORMAT_FLOAT3, p.P.data(), 0, 12, p.P.size());
    rtcSetSharedGeometryBuffer(g, RTC_BUFFER_TYPE_INDEX, 0, RTC_FORMAT_UINT3, p.I.data(), 0, 12, p.I.size() / 3);
    const Material& m = mats[p.mat]; rtcSetGeometryUserData(g, this);
    if (m.flags & MF_ALPHATEST) { rtcSetGeometryIntersectFilterFunction(g, alphaFilter); rtcSetGeometryOccludedFilterFunction(g, alphaFilter); }
    else if (m.flags & (MF_GLASS | MF_NOSHADOW)) rtcSetGeometryOccludedFilterFunction(g, neverFilter);
    if (dynamic) rtcSetGeometryBuildQuality(g, RTC_BUILD_QUALITY_REFIT);
    rtcCommitGeometry(g); rtcAttachGeometryByID(bvh, g, unsigned(&p - &prims[0])); rtcReleaseGeometry(g);
  }
  rtcCommitScene(bvh);
}
void Model::refit() { for (unsigned i = 0; i < prims.size(); i++) { RTCGeometry g = rtcGetGeometry(bvh, i); rtcUpdateGeometryBuffer(g, RTC_BUFFER_TYPE_VERTEX, 0); if (!prims[i].P1.empty()) rtcUpdateGeometryBuffer(g, RTC_BUFFER_TYPE_VERTEX, 1); rtcCommitGeometry(g); } rtcCommitScene(bvh); }

void computeNormals(Prim& p, float) {
  p.N.assign(p.P.size(), vec3(0, 0, 0));
  for (size_t i = 0; i + 2 < p.I.size(); i += 3) { u32 a = p.I[i], b = p.I[i + 1], c = p.I[i + 2]; vec3 n = cross(p.P[b] - p.P[a], p.P[c] - p.P[a]); p.N[a] += n; p.N[b] += n; p.N[c] += n; }
  for (auto& n : p.N) n = norm(n);
}
void addBox(Prim& p, const mat34& m, vec3 h, float s, u32 col, int skip) {
  static const int F[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 2, 0}, {1, 0, 2}, {2, 0, 1}, {2, 1, 0}}; // axis, u, v
  for (int f = 0; f < 6; f++) {
    if (skip >> f & 1) continue; int ax = F[f][0], ua = F[f][1], va = F[f][2]; float sg = (f & 1) ? -1.f : 1.f;
    auto P = [&](float a, float b) { vec3 v; v[ax] = sg * h[ax]; v[ua] = a * h[ua]; v[va] = b * h[va]; return m.pt(v); };
    float U = h[ua] * 2 * s, V = h[va] * 2 * s; vec3 a = P(-1, -1), b = P(1, -1), c = P(1, 1), d = P(-1, 1); vec3 want; want[ax] = sg;
    if (dot(cross(b - a, d - a), m.dir(want)) < 0) p.quad(a, d, c, b, {0, 0}, {0, V}, {U, V}, {U, 0}, col); else p.quad(a, b, c, d, {0, 0}, {U, 0}, {U, V}, {0, V}, col);
  }
}
void addCylinder(Prim& p, const mat34& m, float r0, float r1, float h, int seg, bool caps, u32 col, float s) {
  mat34 it = invTranspose(m); u32 o = u32(p.P.size());
  for (int i = 0; i <= seg; i++) { float a = TAU * i / seg, c = std::cos(a), sn = std::sin(a); vec3 n = norm(it.dir({c, (r0 - r1) / std::max(h, 1e-4f), sn}));
    p.P.push_back(m.pt({c * r0, 0, sn * r0})); p.P.push_back(m.pt({c * r1, h, sn * r1})); p.N.push_back(n); p.N.push_back(n);
    float U = float(i) / seg * TAU * std::max(r0, r1) * s; p.UV.push_back({U, 0}); p.UV.push_back({U, h * s}); p.C.push_back(col); p.C.push_back(col); }
  for (int i = 0; i < seg; i++) { u32 a = o + i * 2; p.I.insert(p.I.end(), {a, a + 1, a + 3, a, a + 3, a + 2}); }
  if (caps) for (int k = 0; k < 2; k++) { float r = k ? r1 : r0; if (r < 1e-4f) continue; u32 c0 = u32(p.P.size()); vec3 n = norm(it.dir({0, k ? 1.f : -1.f, 0})); p.P.push_back(m.pt({0, k ? h : 0, 0})); p.N.push_back(n); p.UV.push_back({0, 0}); p.C.push_back(col);
    for (int i = 0; i <= seg; i++) { float a = TAU * i / seg; vec3 q{std::cos(a) * r, k ? h : 0, std::sin(a) * r}; p.P.push_back(m.pt(q)); p.N.push_back(n); p.UV.push_back({q.x * s, q.z * s}); p.C.push_back(col); }
    for (int i = 0; i < seg; i++) { if (k) p.I.insert(p.I.end(), {c0, c0 + 2 + i, c0 + 1 + i}); else p.I.insert(p.I.end(), {c0, c0 + 1 + i, c0 + 2 + i}); } }
}
void appendModel(Model& d, const Model& s, const mat34& m, u32 tint) {
  int mo = int(d.mats.size()); d.mats.insert(d.mats.end(), s.mats.begin(), s.mats.end()); mat34 it = invTranspose(m); bool flip = det(m) < 0;
  for (auto& p : s.prims) { d.prims.emplace_back(); Prim& q = d.prims.back(); q.mat = mo + p.mat; q.name = p.name; q.UV = p.UV; q.I = p.I; q.P.reserve(p.P.size() + 2); q.N.reserve(p.N.size());
    for (auto& v : p.P) q.P.push_back(m.pt(v)); for (auto& n : p.N) q.N.push_back(norm(it.dir(n))); q.C = p.C; if (tint != 0xffffffffu) q.C.assign(p.P.size(), tint); if (flip) for (size_t i = 0; i + 2 < q.I.size(); i += 3) std::swap(q.I[i + 1], q.I[i + 2]); }
}

// ---- glTF ------------------------------------------------------------------
static int gltfTex(const cgltf_data* d, const cgltf_texture_view& tv, bool srgb, int maxRes, const std::string& path, Material* m) {
  if (!tv.texture) return -1; const cgltf_image* im = tv.texture->image; if (!im) return -1;
  if (tv.has_transform && m) { m->uvScale = {tv.transform.scale[0], tv.transform.scale[1]}; m->uvOff = {tv.transform.offset[0], tv.transform.offset[1]}; }
  if (im->buffer_view) { const u8* b = (const u8*)im->buffer_view->buffer->data + im->buffer_view->offset; return texFromMemory(path + "#" + std::to_string(im - d->images), b, im->buffer_view->size, srgb, maxRes); }
  if (im->uri && strncmp(im->uri, "data:", 5)) { std::string u = im->uri; cgltf_decode_uri(u.data()); u.resize(strlen(u.c_str())); return texFromFile(path.substr(0, path.find_last_of('/') + 1) + u, srgb, maxRes); }
  return -1;
}
std::unique_ptr<Model> loadGLTF(const std::string& path, int maxTex) {
  cgltf_options o{}; cgltf_data* d = nullptr; if (cgltf_parse_file(&o, path.c_str(), &d) != cgltf_result_success || cgltf_load_buffers(&o, d, path.c_str()) != cgltf_result_success) { fprintf(stderr, "cannot load %s\n", path.c_str()); return nullptr; }
  auto M = std::make_unique<Model>(); M->name = path; M->mats.resize(d->materials_count + 1);
  parfor(int(d->materials_count), [&](int i) {
    const cgltf_material& g = d->materials[i]; Material& m = M->mats[i]; m.name = g.name ? g.name : "";
    if (g.has_pbr_metallic_roughness) { auto& p = g.pbr_metallic_roughness; m.base = {p.base_color_factor[0], p.base_color_factor[1], p.base_color_factor[2]}; m.opacity = p.base_color_factor[3]; m.metal = p.metallic_factor; m.rough = p.roughness_factor;
      m.tBase = gltfTex(d, p.base_color_texture, true, maxTex, path, &m); m.tMR = gltfTex(d, p.metallic_roughness_texture, false, maxTex, path, nullptr); }
    else if (g.has_pbr_specular_glossiness) { auto& p = g.pbr_specular_glossiness; m.base = {p.diffuse_factor[0], p.diffuse_factor[1], p.diffuse_factor[2]}; m.opacity = p.diffuse_factor[3]; m.rough = 1 - p.glossiness_factor * .8f; m.metal = 0; m.tBase = gltfTex(d, p.diffuse_texture, true, maxTex, path, &m); }
    m.tNorm = gltfTex(d, g.normal_texture, false, maxTex, path, nullptr); if (m.tNorm >= 0) m.normScale = g.normal_texture.scale;
    m.tEmis = gltfTex(d, g.emissive_texture, true, maxTex, path, nullptr); float es = g.has_emissive_strength ? g.emissive_strength.emissive_strength : 1; m.emis = vec3(g.emissive_factor[0], g.emissive_factor[1], g.emissive_factor[2]) * es;
    if (g.has_clearcoat) { m.coat = g.clearcoat.clearcoat_factor; m.coatRough = std::max(.01f, g.clearcoat.clearcoat_roughness_factor); }
    if (g.has_transmission && g.transmission.transmission_factor > .5f) m.flags |= MF_GLASS;
    if (g.alpha_mode == cgltf_alpha_mode_mask) { m.flags |= MF_ALPHATEST; m.alphaCut = g.alpha_cutoff; }
    if (g.alpha_mode == cgltf_alpha_mode_blend) { if (m.tBase >= 0 && m.opacity > .9f) { m.flags |= MF_ALPHATEST; m.alphaCut = .4f; } else m.flags |= MF_GLASS; }
  });
  struct Job { const cgltf_primitive* p; mat34 m; const char* name; }; std::vector<Job> jobs;
  for (size_t i = 0; i < d->nodes_count; i++) { const cgltf_node& n = d->nodes[i]; if (!n.mesh) continue; float w[16]; cgltf_node_transform_world(&n, w); mat34 m; m.c0 = {w[0], w[1], w[2]}; m.c1 = {w[4], w[5], w[6]}; m.c2 = {w[8], w[9], w[10]}; m.t = {w[12], w[13], w[14]};
    for (size_t k = 0; k < n.mesh->primitives_count; k++) if (n.mesh->primitives[k].type == cgltf_primitive_type_triangles) jobs.push_back({&n.mesh->primitives[k], m, n.name ? n.name : (n.mesh->name ? n.mesh->name : "")}); }
  M->prims.resize(jobs.size());
  parfor(int(jobs.size()), [&](int j) {
    const cgltf_primitive& g = *jobs[j].p; Prim& p = M->prims[j]; const mat34& m = jobs[j].m; p.name = jobs[j].name; p.mat = g.material ? int(g.material - d->materials) : int(d->materials_count);
    for (size_t a = 0; a < g.attributes_count; a++) { const cgltf_attribute& at = g.attributes[a]; size_t n = at.data->count;
      if (at.type == cgltf_attribute_type_position) { p.P.resize(n); cgltf_accessor_unpack_floats(at.data, &p.P[0].x, n * 3); }
      else if (at.type == cgltf_attribute_type_normal) { p.N.resize(n); cgltf_accessor_unpack_floats(at.data, &p.N[0].x, n * 3); }
      else if (at.type == cgltf_attribute_type_texcoord && at.index == 0) { p.UV.resize(n); cgltf_accessor_unpack_floats(at.data, &p.UV[0].x, n * 2); }
      else if (at.type == cgltf_attribute_type_color && at.index == 0) { p.C.resize(n); for (size_t i = 0; i < n; i++) { float c[4] = {1, 1, 1, 1}; cgltf_accessor_read_float(at.data, i, c, 4); p.C[i] = packCol({c[0], c[1], c[2]}, 1); } } }
    if (g.indices) { p.I.resize(g.indices->count / 3 * 3); for (size_t i = 0; i < p.I.size(); i++) p.I[i] = u32(cgltf_accessor_read_index(g.indices, i)); } else { p.I.resize(p.P.size() / 3 * 3); for (size_t i = 0; i < p.I.size(); i++) p.I[i] = u32(i); }
    if (p.N.size() != p.P.size()) computeNormals(p); if (p.UV.size() != p.P.size()) p.UV.clear(); if (p.C.size() != p.P.size()) p.C.clear();
    mat34 it = invTranspose(m); for (auto& v : p.P) v = m.pt(v); for (auto& n : p.N) n = norm(it.dir(n)); if (det(m) < 0) for (size_t i = 0; i + 2 < p.I.size(); i += 3) std::swap(p.I[i + 1], p.I[i + 2]);
  });
  std::erase_if(M->prims, [](const Prim& p) { return p.I.empty(); });
  M->bounds(); cgltf_free(d); return M;
}
