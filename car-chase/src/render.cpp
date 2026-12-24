#include "render.h"
#include <OpenImageDenoise/oidn.hpp>
#include <pmmintrin.h>
#include <xmmintrin.h>

// The renderer asks for noise several times at every point it hits, so here all eight corners are hashed at once. Same values as in core.h.
#ifdef __AVX2__
#include <immintrin.h>
static inline float noise8(vec3 p) {
  float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z), x = p.x - fx, y = p.y - fy, z = p.z - fz; x = x * x * (3 - 2 * x); y = y * y * (3 - 2 * y); z = z * z * (3 - 2 * z);
  const u32 X = u32(int(fx)) * 73856093u, Y = u32(int(fy)) * 19349663u, Z = u32(int(fz)) * 83492791u; const __m256i vx = _mm256_inserti128_si256(_mm256_castsi128_si256(_mm_set1_epi32(int(X))), _mm_set1_epi32(int(X + 73856093u)), 1), vy = _mm256_set1_epi64x((long long)(u64(Y + 19349663u) << 32 | Y)), vz = _mm256_broadcastsi128_si256(_mm_unpacklo_epi64(_mm_set1_epi32(int(Z)), _mm_set1_epi32(int(Z + 83492791u))));
  __m256i v = _mm256_xor_si256(_mm256_xor_si256(vx, vy), vz); v = _mm256_xor_si256(v, _mm256_srli_epi32(v, 13)); v = _mm256_mullo_epi32(v, _mm256_set1_epi32(0x5bd1e995)); v = _mm256_xor_si256(v, _mm256_srli_epi32(v, 15)); const __m256 h = _mm256_mul_ps(_mm256_cvtepi32_ps(_mm256_and_si256(v, _mm256_set1_epi32(0xffffff))), _mm256_set1_ps(1.f / 16777215.f));
  __m128 a = _mm256_castps256_ps128(h), b = _mm256_extractf128_ps(h, 1); a = _mm_add_ps(a, _mm_mul_ps(_mm_sub_ps(b, a), _mm_set1_ps(x))); const __m128 lo = _mm_moveldup_ps(a), hi = _mm_movehdup_ps(a); a = _mm_add_ps(lo, _mm_mul_ps(_mm_sub_ps(hi, lo), _mm_set1_ps(y))); const float n = _mm_cvtss_f32(a), f = _mm_cvtss_f32(_mm_movehl_ps(a, a)); return n + (f - n) * z;
}
static inline float fbm8(vec3 p, int o) { float s = 0, a = .5f, n = 0; for (int i = 0; i < o; i++) { s += a * noise8(p); n += a; a *= .5f; p = p * 2.03f + vec3(17.1f, 3.7f, 9.2f); } return s / n; }
#define vnoise noise8
#define fbm fbm8
static inline float puddle8(float x, float z) {
  float wx = x * .80f + z * .60f, wz = z * .80f - x * .60f; wx += (vnoise(vec3(x * .47f, 11, z * .47f)) - .5f) * 1.0f; wz += (vnoise(vec3(z * .47f, 23, x * .47f)) - .5f) * 1.0f;
  return vnoise(vec3(wx * .33f, 0, wz * .33f)) * .60f + vnoise(vec3(wx * .66f + wz * .66f, 5, wz * .66f - wx * .66f)) * .28f + vnoise(vec3(wz * 2.3f, 9, wx * 2.3f)) * .12f; }
#define puddle puddle8
#endif

// ---- sky -------------------------------------------------------------------
static vec2 dirToUV(vec3 d) { float u = std::atan2(d.x, -d.z) / TAU + .5f, v = std::acos(clampf(d.y, -1, 1)) * INVPI; return {u, v}; }
static vec3 uvToDir(float u, float v) { float a = (u - .5f) * TAU, s = std::sin(v * PI); return {s * std::sin(a), std::cos(v * PI), -s * std::cos(a)}; }
bool Sky::load(const std::string& file, int maxW) {
  if (!loadHDR(file, w, h, px)) { fprintf(stderr, "sky %s missing\n", file.c_str()); return false; }
  while (w > maxW) { int W = w / 2, H = h / 2; std::vector<float> n(size_t(W) * H * 3); parfor(H, [&](int y) { for (int x = 0; x < W; x++) for (int c = 0; c < 3; c++) n[3 * (size_t(y) * W + x) + c] = .25f * (px[3 * (size_t(2 * y) * w + 2 * x) + c] + px[3 * (size_t(2 * y) * w + 2 * x + 1) + c] + px[3 * (size_t(2 * y + 1) * w + 2 * x) + c] + px[3 * (size_t(2 * y + 1) * w + 2 * x + 1) + c]); }, 16); px.swap(n); w = W; h = H; }
  size_t best = 0; float bl = -1; for (size_t i = 0; i < size_t(w) * h; i++) { float l = px[3 * i] + px[3 * i + 1] + px[3 * i + 2]; if (l > bl) { bl = l; best = i; } }
  float bx = (best % w + .5f) / w, by = (best / w + .5f) / h; sunDirMap = uvToDir(bx, by);
  // Lift the sun out of the map so it can be sampled directly, and patch the hole with its surroundings.
  const float R = std::cos(rad(3.2f)), R2 = std::cos(rad(5.5f)); vec3 ring{0, 0, 0}; float rw = 0; 
  for (int pass = 0; pass < 2; pass++) for (int y = 0; y < h; y++) { float v = (y + .5f) / h; if (std::fabs(v - by) > .05f) continue; float dO = TAU / w * PI / h * std::sin(v * PI);
    for (int x = 0; x < w; x++) { vec3 d = uvToDir((x + .5f) / w, v); float c = dot(d, sunDirMap); float* p = &px[3 * (size_t(y) * w + x)];
      if (!pass) { if (c < R && c > R2) { ring += vec3(p[0], p[1], p[2]); rw++; } }
      else if (c >= R) { vec3 q{p[0], p[1], p[2]}, b = ring / std::max(rw, 1.f); vec3 ex = vmax(q - b, vec3(0.f)); sunE0 += ex * dO; float t = std::acos(clampf(c, -1, 1)) / rad(3.2f); vec3 e = d - sunDirMap * c, rim{0, 0, 0}; if (dot(e, e) > 1e-10f) { e = norm(e); for (float g : {3.35f, 3.6f, 3.9f}) { vec2 q2 = dirToUV(sunDirMap * std::cos(rad(g)) + e * std::sin(rad(g))); const float* o = &px[3 * (size_t(clampf(q2.y * h, 0, h - 1)) * w + std::min(w - 1, int((q2.x - std::floor(q2.x)) * w)))]; rim += vec3(o[0], o[1], o[2]) / 3.f; } } else rim = b; vec3 k = mix(b, rim, smooth(0, 1, t)) * (1.f + 1.5f * sqr(1 - t)); // meets the sky around it without a seam
        p[0] = k.x; p[1] = k.y; p[2] = k.z; } } }
  lw = 64; lh = 32; lo.assign(lw * lh * 3, 0); std::vector<float> n(lw * lh, 0); vec3 a{0, 0, 0}; float aw = 0;
  for (int y = 0; y < h; y++) { float sw = std::sin((y + .5f) / h * PI); for (int x = 0; x < w; x++) { int i = (y * lh / h) * lw + x * lw / w; float* p = &px[3 * (size_t(y) * w + x)]; for (int c = 0; c < 3; c++) lo[3 * i + c] += p[c]; n[i]++; if (y < h / 2) { a += vec3(p[0], p[1], p[2]) * sw; aw += sw; } } }
  auto soft = [](vec3 q) { return mix(vec3(lum(q)), q, .60f); }; for (int i = 0; i < lw * lh; i++) { vec3 q = soft(vec3(lo[3 * i], lo[3 * i + 1], lo[3 * i + 2]) / n[i]); for (int c = 0; c < 3; c++) lo[3 * i + c] = q[c]; } avg = soft(a / aw); return true;
}
void Sky::orient(float yawToSun, float g, float sunScale, vec3 st, float elev) {
  float mapYaw = std::atan2(sunDirMap.x, -sunDirMap.z); yaw = mapYaw - yawToSun; gain = g; float el = std::asin(clampf(sunDirMap.y, -1, 1)); if (elev >= 0) el = elev;
  sunDir = {std::cos(el) * std::sin(yawToSun), std::sin(el), -std::cos(el) * std::cos(yawToSun)}; sunE = sunE0 * st * (g * sunScale); vMap = std::acos(clampf(sunDirMap.y, -1, 1)) * INVPI; vSun = std::acos(clampf(sunDir.y, -1, 1)) * INVPI;
}
static vec3 bil(const std::vector<float>& p, int w, int h, float u, float v) {
  u -= std::floor(u); float x = u * w - .5f, y = clampf(v * h - .5f, 0, h - 1.001f); int x0 = int(std::floor(x)), y0 = int(y); float a = x - x0, b = y - y0; int x1 = (x0 + 1) % w; if (x0 < 0) x0 += w; int y1 = std::min(y0 + 1, h - 1);
  const float *A = &p[3 * (size_t(y0) * w + x0)], *B = &p[3 * (size_t(y0) * w + x1)], *C = &p[3 * (size_t(y1) * w + x0)], *D = &p[3 * (size_t(y1) * w + x1)]; vec3 r; for (int c = 0; c < 3; c++) r[c] = mix(mix(A[c], B[c], a), mix(C[c], D[c], a), b); return r;
}
static vec3 yawDir(vec3 d, float a) { float c = std::cos(a), s = std::sin(a); return {c * d.x - s * d.z, d.y, s * d.x + c * d.z}; }
float Sky::warp(float v) const { return v < vSun ? v * vMap / vSun : v < .5f ? vMap + (v - vSun) * (.5f - vMap) / (.5f - vSun) : v; } // slide the map so its sun glow sits on our sun
vec3 Sky::look(vec3 d) const { vec2 u = dirToUV(yawDir(d, yaw)); return bil(px, w, h, u.x, warp(u.y)) * tint * gain; }
vec3 Sky::blur(vec3 d) const { vec2 u = dirToUV(yawDir(d, yaw)); return bil(lo, lw, lh, u.x, warp(u.y)) * tint * gain; }

// ---- smoke -----------------------------------------------------------------
void Smoke::init(vec3 lo, vec3 hi, float voxel, size_t maxVox) {
  vec3 s = hi - lo; vs = voxel; for (;;) { nx = std::max(4, int(std::ceil(s.x / vs))); ny = std::max(4, int(std::ceil(s.y / vs))); nz = std::max(4, int(std::ceil(s.z / vs))); if (size_t(nx) * ny * nz <= maxVox) break; vs *= 1.05f; } org = lo; g.assign(size_t(nx) * ny * nz, vec4{0, 1, 0, 0}); on = true;
}
static inline vec4 mix4(const vec4& a, const vec4& b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t}; }
vec4 Smoke::tri(vec3 p) const {
  vec3 q = (p - org) / vs - vec3(.5f); q.x = clampf(q.x, 0, nx - 1.001f); q.y = clampf(q.y, 0, ny - 1.001f); q.z = clampf(q.z, 0, nz - 1.001f); int x = int(q.x), y = int(q.y), z = int(q.z); float fx = q.x - x, fy = q.y - y, fz = q.z - z;
  size_t i = (size_t(z) * ny + y) * nx + x, sy = nx, sz = size_t(nx) * ny; const vec4* v = &g[i]; return mix4(mix4(mix4(v[0], v[1], fx), mix4(v[sy], v[sy + 1], fx), fy), mix4(mix4(v[sz], v[sz + 1], fx), mix4(v[sz + sy], v[sz + sy + 1], fx), fy), fz);
}
float Smoke::sun(vec3 p) const {
  vec3 q = (p - org) / vs - vec3(.5f); q.x = clampf(q.x, 0, nx - 1.001f); q.y = clampf(q.y, 0, ny - 1.001f); q.z = clampf(q.z, 0, nz - 1.001f); int x = int(q.x), y = int(q.y), z = int(q.z); float fx = q.x - x, fy = q.y - y, fz = q.z - z;
  const float* v = &clear[(size_t(z) * ny + y) * nx + x]; size_t sy = nx, sz = size_t(nx) * ny; return mix(mix(mix(v[0], v[1], fx), mix(v[sy], v[sy + 1], fx), fy), mix(mix(v[sz], v[sz + 1], fx), mix(v[sz + sy], v[sz + sy + 1], fx), fy), fz);
}
vec3 Smoke::lampAt(vec3 p) const {
  vec3 q = (p - org) / ls; q.x = clampf(q.x, 0, lx - 1.001f); q.y = clampf(q.y, 0, ly - 1.001f); q.z = clampf(q.z, 0, lz - 1.001f); int x = int(q.x), y = int(q.y), z = int(q.z); float fx = q.x - x, fy = q.y - y, fz = q.z - z;
  const vec3* v = &lamp[(size_t(z) * ly + y) * lx + x]; size_t sy = lx, sz = size_t(lx) * ly; return mix(mix(mix(v[0], v[1], fx), mix(v[sy], v[sy + 1], fx), fy), mix(mix(v[sz], v[sz + 1], fx), mix(v[sz + sy], v[sz + sy + 1], fx), fy), fz);
}
void Smoke::light(vec3 L, float sigma) { // transmittance towards the sun, marched in growing steps
  std::vector<float> s(g.size()); aabb b = box(); auto near = [&](vec3 p) { vec3 q = (p - org) / vs; return g[(size_t(std::min(nz - 1, int(q.z))) * ny + std::min(ny - 1, int(q.y))) * nx + std::min(nx - 1, int(q.x))].x; };
  parfor(nz, [&](int z) { for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) { size_t i = (size_t(z) * ny + y) * nx + x; vec3 p = org + vec3(x + .5f, y + .5f, z + .5f) * vs; float od = 0, st = vs * 1.6f; vec3 q = p + L * (st * .6f); for (int k = 0; k < 10 && b.has(q); k++) { od += near(q) * st; st *= 1.35f; q += L * st; if (od * sigma > 5) break; } s[i] = std::exp(-od * sigma); } }); for (size_t i = 0; i < s.size(); i++) g[i].y = s[i]; clear = std::move(s);
}

// ---- radiance cache --------------------------------------------------------
GICache::Cell* GICache::find(vec3 p, vec3 n, float cs, bool ins) {
  vec3 q = (p + n * (cs * .25f)) / cs; int x = int(std::floor(q.x)), y = int(std::floor(q.y)), z = int(std::floor(q.z)); float ax = std::fabs(n.x), ay = std::fabs(n.y), az = std::fabs(n.z);
  int f = ax > ay && ax > az ? (n.x > 0 ? 0 : 1) : (ay > az ? (n.y > 0 ? 2 : 3) : (n.z > 0 ? 4 : 5));
  u64 k = (u64(x & 0xfffff) | u64(y & 0xfffff) << 20 | u64(z & 0xfffff) << 40 | u64(f + 1) << 60) ^ (cs > 1 ? 0x5bd1e995ab1ULL : 0); if (!k) k = 1; u64 h = hash64(k);
  for (int i = 0; i < 12; i++) { Cell& c = t[(h + i) & mask]; u64 e = c.key.load(std::memory_order_relaxed); if (e == k) return &c; if (!e) { if (!ins) return nullptr; if (c.key.compare_exchange_strong(e, k) || e == k) return &c; } }
  return nullptr;
}
static void fadd(std::atomic<float>& a, float v) { float o = a.load(std::memory_order_relaxed); while (!a.compare_exchange_weak(o, o + v, std::memory_order_relaxed)) {} }
void GICache::add(vec3 p, vec3 n, vec3 L) { for (float cs : {FINE, COARSE}) if (Cell* c = find(p, n, cs, true)) { fadd(c->r, L.x); fadd(c->g, L.y); fadd(c->b, L.z); c->n.fetch_add(1, std::memory_order_relaxed); } }
bool GICache::get(vec3 p, vec3 n, Rng& r, vec3& E, vec3 amb) {
  vec3 T, B; basis(n, T, B);
  for (float cs : {FINE, COARSE}) { vec3 q = p + T * ((r.f() - .5f) * cs) + B * ((r.f() - .5f) * cs); if (Cell* c = find(q, n, cs, false)) { u32 k = c->n.load(std::memory_order_relaxed); if (k >= (cs < 1 ? 48u : 8u)) { float i = 1.f / k; E = {c->r.load() * i, c->g.load() * i, c->b.load() * i}; return true; } } }
  E = amb; return false;
}

// ---- shading ---------------------------------------------------------------
struct Surf { vec3 P, Ng, N, base, emis; float metal, rough, coat, coatRough, opacity, eps; u32 flags; const Inst* in; };
struct Hit { float t; unsigned geom, prim, inst; float u, v; };
struct Ctx { Renderer& R; const FrameSettings& fs; float cone; };

static inline bool trace1(RTCScene s, vec3 o, vec3 d, float tmax, float time, Hit& h, bool coh = false) {
  RTCRayHit r; r.ray.org_x = o.x; r.ray.org_y = o.y; r.ray.org_z = o.z; r.ray.dir_x = d.x; r.ray.dir_y = d.y; r.ray.dir_z = d.z; r.ray.tnear = 0; r.ray.tfar = tmax; r.ray.time = time; r.ray.mask = ~0u; r.ray.flags = 0; r.hit.geomID = RTC_INVALID_GEOMETRY_ID; r.hit.instID[0] = RTC_INVALID_GEOMETRY_ID;
  RTCIntersectArguments a; rtcInitIntersectArguments(&a); a.flags = coh ? RTC_RAY_QUERY_FLAG_COHERENT : RTC_RAY_QUERY_FLAG_INCOHERENT; rtcIntersect1(s, &r, &a);
  if (r.hit.geomID == RTC_INVALID_GEOMETRY_ID) return false; h = {r.ray.tfar, r.hit.geomID, r.hit.primID, r.hit.instID[0], r.hit.u, r.hit.v}; return true;
}
static inline bool occluded(RTCScene s, vec3 o, vec3 d, float tmax, float time) {
  RTCRay r; r.org_x = o.x; r.org_y = o.y; r.org_z = o.z; r.dir_x = d.x; r.dir_y = d.y; r.dir_z = d.z; r.tnear = 0; r.tfar = tmax; r.time = time; r.mask = ~0u; r.flags = 0; rtcOccluded1(s, &r); return r.tfar < 0;
}

static void surface(const Ctx& c, const Hit& h, vec3 o, vec3 d, float time, float dist, bool detail, float dither, Surf& s) {
  const Inst& in = *c.R.ids[h.inst]; const Prim& p = in.m->prims[h.geom]; const Material& m = in.m->mats[p.mat]; const u32* i = &p.I[size_t(h.prim) * 3]; float w = 1 - h.u - h.v;
  mat34 x = in.at(time), it = invTranspose(x); s.in = &in; s.flags = m.flags; s.P = o + d * h.t; s.eps = 2e-4f + 1.5e-5f * (h.t + len(s.P));
  vec3 a = p.P[i[0]], e1 = p.P[i[1]] - a, e2 = p.P[i[2]] - a; vec3 ng = cross(e1, e2); vec3 n = p.N[i[0]] * w + p.N[i[1]] * h.u + p.N[i[2]] * h.v;
  s.Ng = norm(it.dir(ng)); s.N = norm(it.dir(n)); if (dot(s.Ng, s.N) < 0) s.Ng = -s.Ng; if (dot(s.Ng, d) > 0) { s.Ng = -s.Ng; s.N = -s.N; } if (dot(s.N, d) > -.02f) s.N = norm(s.N - d * (dot(s.N, d) + .02f));
  vec3 base = m.base; s.metal = m.metal; s.rough = m.rough; s.coat = m.coat; s.coatRough = m.coatRough; s.emis = m.emis * ((m.flags & MF_BRAKE) ? in.brake : (m.flags & MF_HEAD) ? in.head : in.glow); if (m.flags & MF_DISC) { vec3 q = p.P[i[0]] * w + p.P[i[1]] * h.u + p.P[i[2]] * h.v; float r = std::hypot(q.y, q.z), k = smooth(.108f, .150f, r) * smooth(.196f, .166f, r) * (.80f + .20f * std::sin(r * 520)); s.emis = s.emis * vec3(k, k * k, k * k * k); } /* hottest where the pads run, dull red at the rims */ s.opacity = m.opacity; vec2 uv{0, 0}; float lod = 0, band = 9, along = 0;
  if (!p.UV.empty()) {
    vec2 t0 = p.UV[i[0]], t1 = p.UV[i[1]] - t0, t2 = p.UV[i[2]] - t0; uv = t0 + t1 * h.u + t2 * h.v; uv = {uv.x * m.uvScale.x + m.uvOff.x, uv.y * m.uvScale.y + m.uvOff.y};
    float ua = std::fabs(t1.x * t2.y - t1.y * t2.x) * std::fabs(m.uvScale.x * m.uvScale.y), wa = len(cross(x.dir(e1), x.dir(e2))); float cw = c.cone * dist / std::max(.12f, -dot(s.N, d));
    float k = ua > 0 && wa > 0 ? std::sqrt(ua / wa) * cw : 0; auto L = [&](int id) { const Tex& t = *gTex[id]; return k > 0 ? std::log2(std::max(1e-6f, k * std::sqrt(float(t.w) * t.h))) - (detail ? .35f : -.6f) : 0.f; };
    if (m.flags & MF_SQUARE) { // each field is laid in its own direction; around the statue the bands form a wheel
      float X = s.P.x, Z = s.P.z, r = std::sqrt(X * X + Z * Z); int cell; if (r < 21) { float n = r < 10.4f ? 8 : 16, a = (std::atan2(Z, X) / TAU + .5f) * n + .5f; cell = int(a) % int(n) + (r < 10.4f ? 50 : 100); float ring = std::min(std::fabs(r - 10.4f), 21 - r), ray = std::fabs(a - std::round(a)) * TAU * r / n; band = std::min(ring, ray); along = ring < ray ? a / n * TAU * r : r; }
      else { float gx = X / 9.4f + .5f, gz = Z / 9.4f + .5f; cell = 1000 + int(std::floor(gx)) * 37 + int(std::floor(gz)) * 101; float bx = std::fabs(gx - std::round(gx)) * 9.4f, bz = std::fabs(gz - std::round(gz)) * 9.4f; band = std::min(r - 21, std::min(bx, bz)); along = r - 21 < std::min(bx, bz) ? std::atan2(Z, X) * 21 : bx < bz ? Z : X; }
      float t = u2f(hash32(u32(cell) * 7919u + 3u)) * TAU, C = std::cos(t), N = std::sin(t); auto rot = [&](vec2 q) { return vec2{q.x * C - q.y * N, q.x * N + q.y * C}; }; uv = rot(uv); t1 = rot(t1); t2 = rot(t2); }
    if (m.flags & MF_LOOSE) { float q = vnoise(vec3(uv.x * .62f + 9, uv.y * .62f + 4, (h.inst % 61) * 1.7f)) * 6 + .22f * vnoise(vec3(uv.x * 5, uv.y * 5, 3)), f = q - std::floor(q); auto to = [&](int n) { u32 j = hash32(u32(int(q) + n) * 7919u + 13u); return vec2{uv.x + u2f(j), uv.y + u2f(hash32(j))}; };
      if (!(m.flags & MF_STONE)) uv = to(f + (dither - .5f) * .3f > .5f); else { float b = smooth(.25f, .75f, f); vec2 A = to(0), Z = to(1); if (b > 0 && b < 1) { float l = L(m.tBase) + 1; b = texSample(m.tBase, A, l, dither).y * (1 - b) > texSample(m.tBase, Z, l, dither).y * b ? 0.f : 1.f; } uv = b < .5f ? A : Z; } } // where two patches meet, whole stones win over mortar
    if (m.tBase >= 0) { vec4 q = texSample(m.tBase, uv, L(m.tBase), dither); base = base * q.xyz(); s.opacity *= q.w; }
    if (m.tMR >= 0) { vec4 q = texSample(m.tMR, uv, L(m.tMR), dither); s.rough *= q.y; s.metal *= q.z; if (m.tAO == m.tMR) base = base * mix(1.f, q.x, .6f); }
    if (m.tEmis >= 0 && maxc(m.emis) > 0) s.emis = s.emis * texSample(m.tEmis, uv, L(m.tEmis), dither).xyz();
    if (detail && m.tNorm >= 0 && ua > 0) { lod = L(m.tNorm); vec4 q = texSample(m.tNorm, uv, lod, dither); float f = 1.f / (t1.x * t2.y - t2.x * t1.y); vec3 T = x.dir(e1 * t2.y - e2 * t1.y) * f, B = x.dir(e2 * t1.x - e1 * t2.x) * f; T = norm(T - s.N * dot(T, s.N)); vec3 b2 = cross(s.N, T); if (dot(b2, B) < 0) b2 = -b2;
      float nx = (q.x * 2 - 1) * m.normScale, ny = -(q.y * 2 - 1) * m.normScale, nz = std::max(.15f, q.z * 2 - 1); vec3 nn = norm(T * nx + b2 * ny + s.N * nz); if (dot(nn, d) < -.01f) s.N = nn; }
  }
  if (band < .27f) { // travertine slabs: dark joints, pits, foot-worn middle
    float q = along / 1.15f + 500, f = std::min(q - std::floor(q), std::ceil(q) - q) * 1.15f, tone = u2f(hash32(u32(int(q)) * 31u + u32(int(s.P.x * .1f + s.P.z * .1f + 99)))), n = vnoise(vec3(s.P.x * 1.7f, 6, s.P.z * 1.7f)), pit = smooth(.70f, .80f, vnoise(s.P * 47.f)) * smooth(.4f, .7f, vnoise(s.P * 3.1f));
    base = vec3(.355f, .322f, .262f) * ((.62f + .30f * tone + .34f * n) * (.86f + .28f * vnoise(s.P * 19.f)) * (1 - .55f * pit) * mix(.42f, 1.f, std::min(smooth(.006f, .022f, f), smooth(.272f, .245f, band))) * (1.08f - .5f * band)); s.rough = .70f; if (detail) s.N = norm(s.Ng + vec3(vnoise(s.P * 13.f) - .5f, 0, vnoise(s.P * 13.f + vec3(7, 0, 3)) - .5f) * .16f); }
  if (!p.C.empty()) { vec4 q = unpackCol(p.C[i[0]]), q1 = unpackCol(p.C[i[1]]), q2 = unpackCol(p.C[i[2]]); base = base * (q.xyz() * w + q1.xyz() * h.u + q2.xyz() * h.v); }
  if (m.flags & MF_PAINT) base = base * in.tint;
  if (in.grime != 0) { const vec3 q = a + e1 * h.u + e2 * h.v; const bool body = in.grime > 0; // scraped to the primer around every dent, then the dust and spray of the streets behind it
    if ((m.flags & MF_PAINT) && !p.C.empty()) { float A = 1 - ((p.C[i[0]] >> 24) * w + (p.C[i[1]] >> 24) * h.u + (p.C[i[2]] >> 24) * h.v) * (1 / 255.f); if (A > .01f) { float n = vnoise({q.x * 5, q.y * 150, q.z * 3}) * .60f + vnoise({q.x * 31, q.y * 83, q.z * 17}) * .28f + vnoise(q * 5.f) * .27f, k = smooth(1.00f - .52f * A, 1.10f - .52f * A, n), bare = smooth(.35f, .8f, vnoise({q.x * 14, q.y * 90, q.z * 7}) * A * 1.5f); base = mix(base * (1 - .22f * A), mix(vec3(.17f, .17f, .165f), vec3(.50f, .49f, .47f), bare), k); s.metal = mix(s.metal, .75f * bare, k); s.rough = mix(s.rough + .16f * A, .42f, k); s.coat *= (1 - k) * (1 - .55f * A); } }
    if (!(m.flags & (MF_GLASS | MF_BRAKE | MF_HEAD))) { float n = vnoise(q * 2.7f) * .5f + vnoise({q.x * 9, q.y * 13, q.z * 4.5f}) * .32f + vnoise(q * 31.f) * .18f, low = body ? smooth(.92f, .16f, q.y) : .55f, k = std::fabs(in.grime) * sat(low * (.25f + 1.25f * n) + (body ? .28f * smooth(-.6f, -2.3f, q.z) * n : 0.f) - .20f); base = mix(base, vec3(.205f, .178f, .142f), .78f * k); s.rough = mix(s.rough, .85f, k); s.metal *= 1 - k; s.coat *= 1 - .92f * k; } }
  if (m.flags & MF_WEATHER) { // stains, rain streaks and splash grime on plaster
    float y = s.P.y - c.R.groundY; float st = vnoise(s.P * .45f) * .6f + vnoise(s.P * 1.7f) * .4f; float streak = vnoise(vec3(s.P.x * 2.6f, s.P.y * .22f, s.P.z * 2.6f)); float g = std::exp(-std::max(y, 0.f) * 1.1f) * (.5f + .7f * vnoise(s.P * 1.3f));
    if (m.flags & MF_BANK) { float w = y + 5.2f + .8f * (vnoise(vec3(s.P.x * .4f, 5, s.P.z * .4f)) - .5f) + .3f * (vnoise(s.P * 2.1f) - .5f); g = .4f * vnoise(s.P * .9f); base = base * ((.84f + .32f * vnoise(vec3(s.P.x * .09f, 2, s.P.z * .09f))) * mix(1.f, .60f, smooth(2.4f, 1.5f, w))); base = mix(base, vec3(.040f, .050f, .022f), .85f * smooth(1.3f, .15f, w)); s.rough = mix(s.rough, .35f, smooth(1.f, .1f, w)); }
    float k = sat(.55f * smooth(.45f, .8f, st) + .45f * smooth(.55f, .85f, streak) + .6f * g); base = base * mix(vec3(1, 1, 1), vec3(.56f, .5f, .44f), k * .75f); base = base * (.93f + .14f * st); }
  if (m.flags & MF_TERRAIN) { // Tuscan patchwork: wheat, vines in rows, olive groves, ploughed earth
    float X = s.P.x + 60 * vnoise({s.P.x * .006f, 1, s.P.z * .006f}), Z = s.P.z + 60 * vnoise({s.P.x * .006f, 7, s.P.z * .006f}); int cx = int(std::floor(X / 150)), cz = int(std::floor(Z / 110)); float bd = 1e9f, b2 = 1e9f; u32 id = 0; for (int a = -1; a < 2; a++) for (int b = -1; b < 2; b++) { u32 k = hash2(u32(cx + a), u32(cz + b)); vec2 q{(cx + a + .5f + .8f * (u2f(k) - .5f)) * 150 - X, (cz + b + .5f + .8f * (u2f(hash32(k)) - .5f)) * 110 - Z}; float l = std::sqrt(q.x * q.x + q.y * q.y); if (l < bd) { b2 = bd; bd = l; id = k; } else b2 = std::min(b2, l); }
    float t = u2f(hash32(id ^ 77)), an = u2f(hash32(id ^ 5)) * PI, row = std::cos(an) * s.P.x + std::sin(an) * s.P.z, n1 = vnoise(vec3(s.P.x * .05f, 3, s.P.z * .05f)), n2 = vnoise(vec3(s.P.x * .6f, 4, s.P.z * .6f)); vec3 q = t < .30f ? vec3(.40f, .31f, .13f) : t < .55f ? mix(vec3(.17f, .13f, .07f), vec3(.055f, .085f, .02f), smooth(-.1f, .4f, std::sin(row * 2.2f))) : t < .75f ? vec3(.115f, .125f, .05f) : t < .88f ? vec3(.17f, .115f, .07f) : vec3(.05f, .07f, .022f);
    q = q * (.75f + .3f * n1 + .3f * n2); q = mix(vec3(.028f, .042f, .015f), q, smooth(1.f, 7.f + 5 * n1, b2 - bd)); float wood = smooth(.56f, .62f, fbm(vec3(s.P.x * .0045f, 8, s.P.z * .0045f), 3)); q = mix(q, vec3(.022f, .034f, .012f) * (.5f + 1.2f * n2), wood); base = base * q; s.rough = 1; }
  if ((m.flags & MF_WET) && c.R.skid.n && s.Ng.y > .7f) base = base * (1 - .82f * sat(c.R.skid.at(s.P.x, s.P.z)));
  if ((m.flags & MF_WET) && s.Ng.y > .7f) { float n0 = puddle(s.P.x, s.P.z), lvl = puddleLine(c.fs.wet); float damp = smooth(lvl - .22f, lvl, n0), pool = smooth(lvl + .02f, lvl + .1f, n0);
    float macro = vnoise(vec3(s.P.x * .11f, 2, s.P.z * .11f)); base = base * (.86f + .28f * macro); base = base * mix(1.f, .42f, damp); s.rough = mix(s.rough, mix(.34f, .045f, pool), damp); s.N = norm(mix(s.N, vec3(0, 1, 0), pool * .93f)); }
  if (m.flags & MF_WATER) { const float tm = c.R.clock; float foam = 0; auto H = [&](float X, float Z) { float y = .55f * vnoise(vec3(X * .55f + tm * .16f, tm * .42f, Z * .8f)) + .3f * vnoise(vec3(X * 1.7f + 3, 1 + tm * .8f, Z * 2.3f)) + .15f * vnoise(vec3(X * 5.1f, 2 + tm * 1.5f, Z * 6.3f)); for (const vec4& g : c.R.rings) { float a = tm - g.z; if (a <= 0 || a > 14) continue; float r = std::hypot(X - g.x, Z - g.y), front = 1.2f + 3.1f * a; if (r > front + 3) continue; float env = std::exp(-sqr((r - front * .72f) / (.7f + front * .34f))) / std::sqrt(1 + .35f * r); y += g.w * env * std::sin(2.9f * r - 6.2f * a); } return y; };
    for (const vec4& g : c.R.rings) { float a = tm - g.z; if (a <= 0 || a > 14) continue; float r = std::hypot(s.P.x - g.x, s.P.z - g.y) + 1.6f * (vnoise(vec3(s.P.x * .7f, a * .3f, s.P.z * .7f)) - .5f), R1 = (1.6f + 7.4f * (1 - std::exp(-a * 1.0f))) * std::sqrt(g.w), th = std::atan2(s.P.z - g.y, s.P.x - g.x); R1 *= .72f + .56f * vnoise(vec3(std::cos(th) * 4.2f, std::sin(th) * 4.2f, 7 + r * .16f)); float k = smooth(R1, R1 * .50f, r) * std::exp(-a * .16f), sr = .52f + .10f * a, fx = g.x + (s.P.x - g.x) * sr, fz = g.y + (s.P.z - g.y) * sr; auto web = [&](float q, float o) { return 1 - std::fabs(2 * vnoise(vec3(fx * q + .9f * vnoise(vec3(fx * 1.3f, o, fz * 1.3f)), o + a * .35f, fz * q)) - 1); }; const float w1 = web(1.7f, 4), w2 = web(4.6f, 11), lace = .58f * w1 * w1 * w1 + .42f * w2 * w2; foam = std::max(foam, .86f * smooth(0.f, .42f, lace - 1 + .98f * k)); } /* foam is a net: threads around open water, drawn out along the way it was thrown */ if (foam > 0) base = mix(base, vec3(.60f, .66f, .67f), foam); s.rough = foam; float e = .08f, a0 = H(s.P.x, s.P.z); s.N = norm(vec3((a0 - H(s.P.x + e, s.P.z)) * .55f, e, (a0 - H(s.P.x, s.P.z + e)) * .55f)); if (dot(s.N, d) > -.02f) s.N = norm(s.N - d * (dot(s.N, d) + .02f)); }
  s.base = vec3(sat(base.x), sat(base.y), sat(base.z)); s.rough = clampf(s.rough, .03f, 1); s.metal = sat(s.metal);
}
static inline float schlick(float f0, float c) { float x = 1 - sat(c), y = x * x; return f0 + (1 - f0) * y * y * x; }
static inline vec3 schlick(vec3 f0, float c) { float x = 1 - sat(c), y = x * x * x * x * x; return f0 + (vec3(1, 1, 1) - f0) * y; }
static inline vec3 schlickR(vec3 f0, float c, float rough) { float x = 1 - sat(c), y = x * x * x * x * x; return f0 + (vmax(vec3(1 - rough), f0) - f0) * y; } // rough ground must not turn into a mirror at grazing angles
static inline float D_ggx(float nh, float a) { float a2 = a * a, d = nh * nh * (a2 - 1) + 1; return a2 / (PI * d * d + 1e-12f); }
static inline float V_smith(float nv, float nl, float a) { float a2 = a * a; return .5f / (nl * std::sqrt(nv * nv * (1 - a2) + a2) + nv * std::sqrt(nl * nl * (1 - a2) + a2) + 1e-7f); }
static vec3 sampleVNDF(vec3 V, float a, vec2 u) { vec3 v = norm(vec3(a * V.x, a * V.y, V.z)); float ph = TAU * u.x, z = (1 - u.y) * (1 + v.z) - v.z, s = std::sqrt(sat(1 - z * z)); vec3 h{s * std::cos(ph) + v.x, s * std::sin(ph) + v.y, z + v.z}; return norm(vec3(a * h.x, a * h.y, std::max(1e-6f, h.z))); }
static vec3 ggxReflect(vec3 N, vec3 V, float a, vec2 u, float& w) { vec3 t, b; basis(N, t, b); vec3 v{dot(V, t), dot(V, b), dot(V, N)}; v.z = std::max(v.z, 1e-3f); vec3 h = sampleVNDF(v, a, u); vec3 l = h * (2 * dot(v, h)) - v; if (l.z <= 0) { w = 0; return N; } float a2 = a * a; w = 2 * l.z / (l.z + std::sqrt(a2 + (1 - a2) * l.z * l.z)); w = std::min(w, 1.f); return norm(t * l.x + b * l.y + N * l.z); }

// Direct light response: diffuse + GGX + clear coat for a light direction L covering a small angle.
static vec3 evalDirect(const Surf& s, vec3 V, vec3 L, float widen) {
  float nl = dot(s.N, L), ngl = dot(s.Ng, L); if (nl <= 0 || ngl <= 0) return {0, 0, 0}; float nv = std::max(1e-3f, dot(s.N, V)); vec3 H = norm(V + L); float nh = sat(dot(s.N, H)), vh = sat(dot(V, H));
  vec3 f0 = mix(vec3(.04f), s.base, s.metal); float a = std::max(sqr(s.rough), widen); vec3 F = schlickR(f0, vh, s.rough); vec3 r = s.base * ((1 - s.metal) * INVPI) * (vec3(1, 1, 1) - F) + F * (D_ggx(nh, a) * V_smith(nv, nl, a));
  if (s.coat > 0) { float Fc = schlick(.04f, vh) * s.coat, ac = std::max(sqr(s.coatRough), widen); r = r * (1 - Fc) + vec3(Fc * D_ggx(nh, ac) * V_smith(nv, nl, ac)); }
  return r * nl;
}
static vec3 skyAmbient(const Renderer& R, vec3 n) { return R.sky.avg * R.sky.gain * (PI * mix(.25f, .8f, n.y * .5f + .5f)); }
static float lightAtten(const Light& l, vec3 dir) { if (l.cosOut <= -1) return 1; return smooth(l.cosOut, l.cosIn, dot(-dir, l.dir)); }
// One light chosen by unshadowed contribution (reservoir), then a shadow ray.
static vec3 sampleLights(const Ctx& c, const Surf& s, vec3 V, float time, Rng& r, bool diffuseOnly) {
  const auto& Ls = c.R.lights; if (Ls.empty()) return {0, 0, 0}; float wsum = 0; vec3 pick{0, 0, 0}, pd; float pw = 0, pt = 0;
  for (const Light& l : Ls) { const vec3 e = l.p - s.P; if (dot(e, e) > sqr(l.range + l.r) || dot(s.N, e) < -l.r) continue; /* no point of this lamp can reach here */ vec3 d = e + r.sphere() * l.r; float t2 = dot(d, d); if (t2 > l.range * l.range) continue; float t = std::sqrt(t2); d = d / t; float nl = dot(s.N, d); if (nl <= 0) continue; float at = lightAtten(l, d); if (at <= 0) continue; at *= 1 - smooth(.7f, 1.f, t / l.range);
    vec3 E = l.I * (at / std::max(t2, .04f)); vec3 f = diffuseOnly ? s.base * (INVPI * nl) : evalDirect(s, V, d, sat(l.r / t)); vec3 k = E * f; float w = lum(k); if (w <= 0) continue; wsum += w; if (r.f() * wsum < w) { pick = k; pw = w; pd = d; pt = t; } }
  if (wsum <= 0) return {0, 0, 0}; vec3 L = pick * (wsum / pw); if (occluded(c.R.top, s.P + s.Ng * s.eps, pd, pt - .02f, time)) return {0, 0, 0}; return L;
}
static vec3 jitterSun(const Sky& k, vec2 u) { vec3 t, b; basis(k.sunDir, t, b); vec2 q = diskSample(u); return norm(k.sunDir + t * (q.x * k.sunRad) + b * (q.y * k.sunRad)); }
static float smokeSun(const Renderer& R, vec3 p) { if (!R.smoke.on) return 1; aabb b = R.smoke.box(); if (b.has(p)) return R.smoke.sun(p); // march into the grid for ground just outside it
  vec3 L = R.sky.sunDir; float t0 = 0, t1 = 60; for (int a = 0; a < 3; a++) { if (std::fabs(L[a]) < 1e-5f) { if (p[a] < b.lo[a] || p[a] > b.hi[a]) return 1; continue; } float x = (b.lo[a] - p[a]) / L[a], y = (b.hi[a] - p[a]) / L[a]; if (x > y) std::swap(x, y); t0 = std::max(t0, x); t1 = std::min(t1, y); } if (t0 >= t1) return 1; return R.smoke.sun(p + L * (t0 + 1e-3f)); }

// Outgoing radiance at a secondary hit: sun + lights + cached bounce light.
static vec3 radianceAt(const Ctx& c, const Surf& s, vec3 d, float time, Rng& r) {
  Renderer& R = c.R; vec3 V = -d; vec3 L = s.emis; if (s.flags & (MF_GLASS | MF_WATER)) { float F = schlick(.04f, dot(s.N, V)); vec3 q = reflect(d, s.N); return L + R.sky.blur(q) * F + s.base * R.sky.avg * R.sky.gain * .12f; }
  vec3 alb = s.base * (1 - s.metal) + s.base * (s.metal * .6f); float nl = dot(s.N, R.sky.sunDir), gl = dot(s.Ng, R.sky.sunDir);
  if (nl > 0 && gl > 0 && maxc(R.sky.sunE) > 0) { vec3 sd = jitterSun(R.sky, {r.f(), r.f()}); if (!occluded(R.top, s.P + s.Ng * s.eps, sd, 1e4f, time)) L += alb * R.sky.sunE * (nl * INVPI * smokeSun(R, s.P)); }
  if ((s.flags & (MF_CLOTH | MF_LEAF)) && gl < 0 && !occluded(R.top, s.P - s.Ng * s.eps, R.sky.sunDir, 1e4f, time)) L += alb * R.sky.sunE * (-gl * INVPI * .42f);
  L += sampleLights(c, s, V, time, r, true); vec3 E; vec3 amb = skyAmbient(R, s.N) * .5f; if (s.in->stat) R.gi.get(s.P, s.Ng, r, E, amb); else { vec3 g{s.P.x, R.groundY + .02f, s.P.z}; if (R.gi.get(g, {0, 1, 0}, r, E, amb)) E = E * .8f; else E = amb * .6f; } L += alb * E * INVPI;
  if (s.coat > 0 || s.metal > .5f) { float F = s.coat > 0 ? schlick(.04f, dot(s.N, V)) : .5f; vec3 q = reflect(d, s.N); L += R.sky.blur(q) * (F * (q.y > .1f ? .7f : .2f)); }
  return L;
}
static vec3 indirect(const Ctx& c, vec3 o, vec3 d, float time, float dist, bool mirror, Rng& r, vec3* alb = nullptr) {
  Hit h; if (!trace1(c.R.top, o, d, 1e5f, time, h)) { if (alb) *alb = {1, 1, 1}; return mirror ? c.R.sky.look(d) : c.R.sky.blur(d); }
  Surf s; surface(c, h, o, d, time, dist + h.t, mirror, r.f(), s); if (alb) *alb = s.base; vec3 L = radianceAt(c, s, d, time, r);
  if (!mirror && !s.in->stat) L = mix(vec3(lum(L)), L, .2f) * .55f; // tamed colour bleed: a sunlit lime green car would otherwise paint every wall it passes
  if (c.fs.haze > 0 && h.t > 20) { float T = std::exp(-c.fs.haze * h.t); L = L * T + c.R.sky.avg * c.R.sky.gain * (1 - T); } return L;
}

bool Renderer::sees(vec3 a, vec3 b, float t) const { vec3 d = b - a; float l = len(d); return l < .05f || !occluded(top, a, d / l, l - .03f, t); }
CamKey Renderer::camAt(float t) const { if (fs.camKeys < 2) return fs.cam[0]; float f = t * (fs.camKeys - 1); int i = std::min(int(f), fs.camKeys - 2); f -= i; const CamKey &a = fs.cam[i], &b = fs.cam[i + 1]; return {mix(a.p, b.p, f), nlerp(a.q, b.q, f), mix(a.fov, b.fov, f), mix(a.focus, b.focus, f)}; }
void Renderer::setStatic(std::vector<Inst> s) { for (auto g : statG) rtcReleaseGeometry(g); statG.clear(); stat = std::move(s); initEmbree();
  for (auto& i : stat) { i.stat = true; RTCGeometry g = rtcNewGeometry(gDev, RTC_GEOMETRY_TYPE_INSTANCE); rtcSetGeometryInstancedScene(g, i.m->bvh); rtcSetGeometryTimeStepCount(g, 1); rtcSetGeometryTransform(g, 0, RTC_FORMAT_FLOAT3X4_COLUMN_MAJOR, &i.key[0]); rtcCommitGeometry(g); statG.push_back(g); } }
void Renderer::build() {
  if (top) rtcReleaseScene(top); top = rtcNewScene(gDev); rtcSetSceneBuildQuality(top, RTC_BUILD_QUALITY_MEDIUM); ids.clear(); unsigned id = 0; for (size_t i = 0; i < stat.size(); i++) { rtcAttachGeometryByID(top, statG[i], id++); ids.push_back(&stat[i]); }
  for (auto& i : dyn) { RTCGeometry g = rtcNewGeometry(gDev, RTC_GEOMETRY_TYPE_INSTANCE); rtcSetGeometryInstancedScene(g, i.m->bvh); rtcSetGeometryTimeStepCount(g, unsigned(i.key.size())); for (unsigned k = 0; k < i.key.size(); k++) rtcSetGeometryTransform(g, k, RTC_FORMAT_FLOAT3X4_COLUMN_MAJOR, &i.key[k]); rtcCommitGeometry(g); rtcAttachGeometryByID(top, g, id++); rtcReleaseGeometry(g); ids.push_back(&i); }
  rtcCommitScene(top);
}
void Renderer::train(const std::vector<std::array<CamKey, 1>>& cams, int paths, u32 seed) {
  if (gi.t.empty()) gi.init(22); Ctx c{*this, fs, 2.f / fs.h}; int B = 4096;
  parfor((paths + B - 1) / B, [&](int b) { _MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON); _MM_SET_DENORMALS_ZERO_MODE(_MM_DENORMALS_ZERO_ON); Rng r((u64(seed) << 32) + b + 1);
    for (int i = 0; i < B; i++) { const CamKey& k = cams[r.i(int(cams.size()))][0]; float th = std::tan(rad(k.fov) * .5f), as = float(fs.w) / fs.h; vec3 d = norm(rot(k.q, {(2 * r.f() - 1) * th * as * 1.25f, (2 * r.f() - 1) * th * 1.3f, -1})), o = k.p; float dist = 0; Hit h; bool ok = false; Surf s;
      for (int g = 0; g < 4; g++) { if (!trace1(top, o, d, 1e5f, .5f, h)) break; dist += h.t; surface(c, h, o, d, .5f, dist, false, .5f, s); if (s.flags & MF_GLASS) { o = s.P + d * .002f; continue; } ok = true; break; } if (!ok) continue;
      for (int dep = 0; dep < 5; dep++) { vec3 n = s.Ng; vec3 w = cosHemi(n, {r.f(), r.f()}); vec3 so = s.P + n * s.eps, x = s.P; bool st = s.in->stat; vec3 L; bool hit = trace1(top, so, w, 1e5f, .5f, h); if (!hit) L = sky.blur(w); else { dist += h.t; surface(c, h, so, w, .5f, dist, false, .5f, s); L = radianceAt(c, s, w, .5f, r); }
        float m = maxc(L), cap = 12.f * (maxc(sky.sunE) * .1f + maxc(sky.avg) * sky.gain); if (m > cap) L = L * (cap / m); if (st && finite3(L)) gi.add(x, n, L * PI); if (!hit) break; } } });
}

void Renderer::lightSmoke(float sigma) {
  if (!smoke.on) return; smoke.light(sky.sunDir, sigma); const Smoke& S = smoke; const int K = 4; int nx = S.nx / K + 2, ny = S.ny / K + 2, nz = S.nz / K + 2; std::vector<float> v(size_t(nx) * ny * nz);
  parfor(nz, [&](int z) { for (int x = 0; x < nx; x++) { float hi = (ny - 1) * K * S.vs, floor = -1e9f; vec3 o = S.org + vec3(x, 0, z) * (K * S.vs); Hit h; if (trace1(top, o + vec3(0, hi, 0), {0, -1, 0}, hi + .5f, .5f, h)) floor = o.y + hi - h.t + .06f; for (int y = 0; y < ny; y++) { vec3 q = o + vec3(0, y * K * S.vs + .05f, 0); q.y = std::max(q.y, floor); v[(size_t(z) * ny + y) * nx + x] = occluded(top, q, sky.sunDir, 1e4f, .5f) ? 0.f : 1.f; } } }); // samples under the road are lifted onto it
  parfor(S.nz, [&](int z) { float fz = (z + .5f) / K; int k = int(fz); fz -= k; for (int y = 0; y < S.ny; y++) { float fy = (y + .5f) / K; int j = int(fy); fy -= j; for (int x = 0; x < S.nx; x++) { float fx = (x + .5f) / K; int i = int(fx); fx -= i; auto A = [&](int a, int b, int c) { return v[(size_t(k + c) * ny + j + b) * nx + i + a]; }; float t = mix(mix(mix(A(0, 0, 0), A(1, 0, 0), fx), mix(A(0, 1, 0), A(1, 1, 0), fx), fy), mix(mix(A(0, 0, 1), A(1, 0, 1), fx), mix(A(0, 1, 1), A(1, 1, 1), fx), fy), fz); smoke.g[(size_t(z) * S.ny + y) * S.nx + x].y *= t; } } });
  smoke.lx = 0; if (lights.empty()) return; const float s = 2 * S.vs; const int ax = S.nx / 2 + 2, ay = S.ny / 2 + 2, az = S.nz / 2 + 2; smoke.lamp.resize(size_t(ax) * ay * az); smoke.ls = s; smoke.ly = ay; smoke.lz = az;
  parfor(az, [&](int z) { for (int y = 0; y < ay; y++) for (int x = 0; x < ax; x++) { vec3 q = S.org + vec3(x, y, z) * s, li{0, 0, 0}; for (const Light& l : lights) { vec3 e = l.p - q; float r2 = dot(e, e); if (r2 < l.range * l.range) li += l.I * (lightAtten(l, norm(e)) * .08f / std::max(r2, .3f)); } smoke.lamp[(size_t(z) * ay + y) * ax + x] = li; } }); smoke.lx = ax;
}

struct PState { vec3 thr, L, alb, nrm; float depth, time, dist; u32 px; bool aov; vec3 wp; float wd; int uid; };
struct ShRay { vec3 o, d, c; float time; u32 id; };
struct InRay { vec3 o, d, w; float time, dist; u32 id; bool mirror; };

// Single-scatter haze with one shadowed sample per path: this is where the light shafts come from.
static void applyHaze(const Ctx& c, vec3 o, vec3 d, float t, float time, PState& p, Rng& r, std::vector<ShRay>& sq, u32 id) {
  const auto& f = c.fs; if (f.haze <= 0) return; const Sky& k = c.R.sky; bool far = t > 5e4f; float tm = std::min(t, 4000.f), sg = f.haze * std::exp(-std::max(0.f, o.y) / f.hazeH), kh = d.y / f.hazeH; float od = std::fabs(kh * tm) < 1e-3f ? sg * tm : sg * (1 - std::exp(-std::max(-6.f, kh * tm))) / kh; od = std::min(od, 5.f) * (far ? .55f : 1.f);
  float T = std::exp(-od), cs = dot(d, k.sunDir), g = f.hazeG; float ph = (1 - g * g) / (4 * PI * std::pow(1 + g * g - 2 * g * cs, 1.5f)); vec3 amb = k.blur(norm(vec3(d.x, std::max(.06f, std::fabs(d.y)), d.z))) * f.hazeTint; p.L += p.thr * amb * (1 - T); vec3 sc = p.thr * k.sunE * f.hazeTint * ((1 - T) * ph * .55f); sg = std::max(od / tm, 1e-7f);
  if (f.shafts) { float x = -std::log(1 - r.f() * (1 - T)) / std::max(sg, 1e-7f); x = std::min(x, tm * .999f); vec3 q = o + d * x; sq.push_back({q, k.sunDir, sc * smokeSun(c.R, q), time, id}); } else p.L += sc * .5f;
  p.thr = p.thr * T;
}
// The air between the camera and a puff of smoke dims it and lays its own glow over it, exactly as it does for everything else at that distance.
static void veil(const Ctx& c, vec3 o, vec3 d, float t, float cover, vec3& L, PState& p, Rng& r, std::vector<ShRay>& sq, u32 id) {
  const auto& f = c.fs; if (f.haze <= 0 || cover < .004f || t < 1) return; const Sky& k = c.R.sky; float sg = f.haze * std::exp(-std::max(0.f, o.y) / f.hazeH), kh = d.y / f.hazeH; float od = std::min(5.f, std::fabs(kh * t) < 1e-3f ? sg * t : sg * (1 - std::exp(-std::max(-6.f, kh * t))) / kh);
  float T = std::exp(-od), cs = dot(d, k.sunDir), g = f.hazeG; float ph = (1 - g * g) / (4 * PI * std::pow(1 + g * g - 2 * g * cs, 1.5f)); vec3 amb = k.blur(norm(vec3(d.x, std::max(.06f, std::fabs(d.y)), d.z))) * f.hazeTint; L = L * T + amb * ((1 - T) * cover); vec3 sc = p.thr * k.sunE * f.hazeTint * ((1 - T) * ph * .55f * cover); sg = std::max(od / t, 1e-7f);
  if (f.shafts) { float x = std::min(-std::log(1 - r.f() * (1 - T)) / sg, t * .999f); vec3 q = o + d * x; sq.push_back({q, k.sunDir, sc, p.time, id}); } else p.L += sc * .5f;
}
static void applySmoke(const Ctx& c, vec3 o, vec3 d, float t, PState& p, Rng& r, std::vector<ShRay>& sq, u32 id) {
  const Smoke& S = c.R.smoke; if (!S.on) return; aabb b = S.box(); float t0 = 0, t1 = t; for (int a = 0; a < 3; a++) { float inv = 1.f / (std::fabs(d[a]) < 1e-6f ? 1e-6f : d[a]), x = (b.lo[a] - o[a]) * inv, y = (b.hi[a] - o[a]) * inv; if (x > y) std::swap(x, y); t0 = std::max(t0, x); t1 = std::min(t1, y); } if (t0 >= t1) return;
  float step = std::max(S.vs * 1.1f, (t1 - t0) / (S.strands > 0 ? 130 : 48)); const Sky& k = c.R.sky; float cs = dot(d, k.sunDir), g1 = .55f, g2 = -.15f; auto hg = [&](float g) { return (1 - g * g) / (4 * PI * std::pow(1 + g * g - 2 * g * cs, 1.5f)); }; vec3 sun = k.sunE * ((hg(g1) * .6f + hg(g2) * .4f) * 1.6f + .075f * S.foam), amb = mix(vec3(lum(k.avg)), k.avg, .45f) * k.gain * .85f; const float sh0 = mix(.50f, .16f, S.foam), sh1 = mix(.62f, .86f, S.foam), sh2 = mix(.9f, 1.6f, S.foam), sh3 = mix(.80f, .50f, S.foam); /* open sky reaches the skin of a cloud, not its inside; dense spray shows that most */ float T = 1; vec3 L{0, 0, 0}; float maxA = 0, far = 0;
  for (float x = t0 + step * r.f(); x < t1; x += step) { vec3 q = o + d * x; vec4 v = S.tri(q); float dn = v.x, ht = v.z, sT = v.y; if (dn <= 1e-3f && ht <= 1e-3f) continue; float a = 1 - std::exp(-dn * step), soot = sat(v.w / std::max(dn, 1e-3f)); vec3 al = mix(S.albedo, vec3(.045f, .040f, .036f), soot); float up = S.tri(q + vec3(0, .55f, 0)).x; vec3 li = al * (1 - .42f * S.strands) * (sun * sT + amb * ((sh0 + sh1 * std::exp(-up * sh2)) * (sh3 + (1 - sh3) * sT)));
    if (S.lx) li += al * S.lampAt(q);
    if (ht > .02f && S.fireGain > 0) { float h = std::min(ht / std::max(dn, .4f), 1.6f); li += vec3(1.f, .34f * h, .07f * h * h) * (S.fireGain * h * h * (.35f + .65f * h)); a = std::max(a, 1 - std::exp(-ht * step * 1.2f)); }
    L += li * (T * a); far += T * a * x; T *= 1 - a; maxA = 1 - T; if (T < .01f) { T = 0; break; } }
  if (maxA > 0) veil(c, o, d, far / maxA, maxA, L, p, r, sq, id); p.L += p.thr * L; p.thr = p.thr * T; if (maxA > 0) { p.alb = p.alb * T + vec3(.7f) * (1 - T); }
}

static void shadePrimary(const Ctx& c, PState& p, vec3 o, vec3 d, bool hit, Hit h, Sampler& S, u32 id, std::vector<ShRay>& sq, std::vector<InRay>& iq) {
  Renderer& R = c.R; Rng& r = S.r; const Sky& k = R.sky; float dist = 0; vec3 aThr{1, 1, 1}; bool smokeDone = false; int panes = 0;
  auto media = [&](float t) { if (!smokeDone) { vec3 a0 = p.alb; applySmoke(c, o, d, t, p, r, sq, id); if (!p.aov) p.alb = a0; } };
  auto tiled = [&](const Hit& q) { const Inst& in = *R.ids[q.inst]; return (in.m->mats[in.m->prims[q.geom].mat].flags & MF_TILES) != 0; };
  if (hit && tiled(h)) { const float pa = c.cone / .75f, px = .235f / (pa * h.t); if (px < 7) { // a clay tile two pixels wide would snap into focus as the camera nears; a lens lets neighbours blur into each other and gives the relief its contrast slowly
      const Inst& in = *R.ids[h.inst]; p.wp = o + d * h.t; p.wd = h.t; p.uid = in.stat ? -2 : in.uid; float k2 = 1.35f * pa * (1 - smooth(3.5f, 7.f, px)); vec3 X = norm(cross(d, std::fabs(d.y) > .95f ? vec3(1, 0, 0) : vec3(0, 1, 0))), Y = cross(X, d), d2 = norm(d + X * ((r.f() + r.f() - 1) * k2) + Y * ((r.f() + r.f() - 1) * k2)); Hit q; if (trace1(R.top, o, d2, 1e5f, p.time, q) && std::fabs(q.t - h.t) < .03f * h.t && tiled(q)) { h = q; d = d2; } } }
  for (int pass = 0; pass < 10; pass++) {
    if (!hit) { media(1e5f); applyHaze(c, o, d, 1e5f, p.time, p, r, sq, id); p.L += p.thr * k.look(d); vec3 a = vexp(k.blur(d) * -1.f); if (!p.aov) { p.alb += aThr * vec3(1 - a.x, 1 - a.y, 1 - a.z); p.nrm += -d * .3f; p.aov = true; p.depth = 1e5f; } return; }
    dist += h.t; Surf s; surface(c, h, o, d, p.time, dist, true, S.f(), s); vec3 V = -d; if (p.uid == -3) { p.wp = s.P; p.wd = dist; p.uid = s.in->stat ? -2 : s.in->uid; }
    if (s.flags & MF_GLASS) { // thin window: reflect or pass straight through
      if (panes < 2) media(h.t); if (h.t > 1.5f) applyHaze(c, o, d, h.t, p.time, p, r, sq, id); // the air in front of the pane
      float F = schlick(.045f, std::fabs(dot(s.N, d))); F = std::min(1.f, 2 * F / (1 + F)); if (dot(s.N, k.sunDir) > 0) { vec3 H = norm(V + k.sunDir); p.L += p.thr * k.sunE * std::min(60.f, D_ggx(sat(dot(s.N, H)), .02f) * .25f * F); }
      if (panes++ < 2) { vec3 q = reflect(d, s.N); if (dot(q, s.Ng) < 0) q = reflect(d, s.Ng); iq.push_back({s.P + s.Ng * s.eps, q, p.thr * F, p.time, dist, id, true}); if (!p.aov) { p.alb += aThr * F; p.nrm += s.N * .5f; if (panes == 1) p.depth = dist; } }
      vec3 tr = mix(vec3(1, 1, 1), s.base, sat(s.opacity * 1.2f)) * (1 - F) * .94f; p.L += p.thr * s.emis; p.thr = p.thr * tr; aThr = aThr * tr; if (maxc(aThr) < .02f) { if (!p.aov) { p.nrm += s.N * .5f; p.aov = true; } return; } o = s.P + d * (s.eps * 2); hit = trace1(R.top, o, d, 1e5f, p.time, h); continue; }
    media(h.t); { vec3 o2 = o; applyHaze(c, o2, d, h.t, p.time, p, r, sq, id); }
    p.L += p.thr * s.emis; float nv = std::max(1e-3f, dot(s.N, V)); vec3 so = s.P + s.Ng * s.eps;
    if (s.flags & MF_WATER) { float F = schlick(.02f, nv) * (1 - .92f * s.rough); vec3 q = reflect(d, s.N); if (q.y < .02f) { q.y = .02f; q = norm(q); } if (!p.aov) { p.alb += aThr * (.3f + .6f * F); p.nrm += s.N; p.aov = true; p.depth = dist; } p.L += p.thr * s.base * (skyAmbient(R, {0, 1, 0}) * INVPI + k.sunE * (sat(k.sunDir.y) * .12f)) * (1 - F); vec3 H = norm(V + k.sunDir); sq.push_back({so, jitterSun(k, S.d2()), p.thr * k.sunE * std::min(80.f, D_ggx(sat(dot(s.N, H)), .012f) * .25f * F), p.time, id}); vec3 rt = p.thr * F; if (R.smoke.on) { PState m = p; m.L = {0, 0, 0}; m.thr = rt; applySmoke(c, so, q, 60, m, r, sq, id); p.L += m.L; rt = m.thr; } iq.push_back({so, q, rt, p.time, dist, id, true}); return; }
    vec3 f0 = mix(vec3(.04f), s.base, s.metal); float Fc = s.coat > 0 ? schlick(.04f, nv) * s.coat : 0; vec3 F = schlickR(f0, nv, s.rough);
    if (!p.aov) { p.alb += aThr * mix(s.base, vec3(1, 1, 1), sat(Fc + (s.metal > .5f ? 0 : .3f * F.x * (1 - s.rough)))); p.nrm += s.N; p.aov = true; if (p.depth <= 0) p.depth = dist; }
    if (maxc(k.sunE) > 0 && dot(s.Ng, k.sunDir) > 0) { vec3 f = evalDirect(s, V, k.sunDir, k.sunRad * 1.6f); if (maxc(f) > 0) { f = vmin(f, vec3(40.f)); sq.push_back({so, jitterSun(k, S.d2()), p.thr * f * k.sunE * smokeSun(R, s.P), p.time, id}); } }
    if ((s.flags & (MF_CLOTH | MF_LEAF)) && dot(s.Ng, k.sunDir) < 0) sq.push_back({s.P - s.Ng * s.eps, jitterSun(k, S.d2()), p.thr * s.base * k.sunE * ((s.flags & MF_LEAF ? vec3(.40f, .50f, .15f) : vec3(.50f, .46f, .40f)) * (-INVPI * dot(s.Ng, k.sunDir))), p.time, id});
    p.L += p.thr * sampleLights(c, s, V, p.time, r, false);
    if (Fc > 0) { float w; vec3 q = ggxReflect(s.N, V, sqr(s.coatRough), S.d2(), w); if (w > 0 && dot(q, s.Ng) > 0) iq.push_back({so, q, p.thr * (Fc * w), p.time, dist, id, true}); }
    float a = sqr(s.rough); float ls = lum(F) * (1 - .5f * a), ld = lum(s.base) * (1 - s.metal); float ps = s.metal > .95f ? 1.f : clampf(ls / (ls + ld + 1e-6f), s.rough > .75f ? .06f : .18f, .92f); vec3 th = p.thr * (1 - Fc);
    if (S.f() < ps) { float w; vec3 q = ggxReflect(s.N, V, a, S.d2(), w); if (w > 0 && dot(q, s.Ng) > 0) iq.push_back({so, q, th * F * (w / ps), p.time, dist, id, s.rough < .35f}); }
    else { vec3 q = cosHemi(s.N, S.d2()); if (dot(q, s.Ng) > 0) iq.push_back({so, q, th * s.base * (vec3(1, 1, 1) - F) * ((1 - s.metal) / (1 - ps)), p.time, dist, id, false}); }
    return;
  }
}

void Renderer::render(Film& f) {
  Timer tm; int W = fs.w, H = fs.h; f.w = W; f.h = H; size_t N = size_t(W) * H; f.hdr.assign(N, vec3(0.f)); f.albedo.assign(N, vec3(0.f)); f.normal.assign(N, vec3(0.f)); f.depth.assign(N, 0); f.seen.assign(N, Seen{{0, 0, 0}, 0, 9, -3}); if (gi.t.empty()) gi.init(16);
  const int B = 32; int tx = (W + B - 1) / B, ty = (H + B - 1) / B, spp = fs.spp; float fovT = std::tan(rad(fs.cam[0].fov) * .5f); Ctx c{*this, fs, 2 * fovT / H * .75f};
  parfor(tx * ty, [&](int ti) {
    _MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON); _MM_SET_DENORMALS_ZERO_MODE(_MM_DENORMALS_ZERO_ON);
    int x0 = (ti % tx) * B, y0 = (ti / tx) * B; static thread_local std::vector<PState> P; static thread_local std::vector<ShRay> sq; static thread_local std::vector<InRay> iq; P.clear(); sq.clear(); iq.clear();
    alignas(64) RTCRayHit16 rh; alignas(64) int valid[16]; RTCIntersectArguments ia; rtcInitIntersectArguments(&ia); ia.flags = RTC_RAY_QUERY_FLAG_COHERENT;
    for (int by = y0; by < std::min(y0 + B, H); by += 4) for (int bx = x0; bx < std::min(x0 + B, W); bx += 4) for (int s = 0; s < spp; s++) {
      PState pp[16]; vec3 O[16], D[16]; std::unique_ptr<Sampler> dummy; alignas(16) unsigned char sb[16 * sizeof(Sampler)]; Sampler* S = (Sampler*)sb;
      for (int j = 0; j < 16; j++) { int x = bx + (j & 3), y = by + (j >> 2); bool in = x < W && y < H; valid[j] = in ? -1 : 0; if (!in) { x = std::min(x, W - 1); y = std::min(y, H - 1); } u32 px = u32(y) * W + x; new (&S[j]) Sampler(px, fs.seed, s); vec2 a = S[j].d2(), l = S[j].d2(); float time = (s + S[j].d1()) / spp; 
        CamKey k = camAt(time); float th = std::tan(rad(k.fov) * .5f); vec3 dl = norm(vec3{((x + a.x) / W * 2 - 1) * th * W / H, (1 - (y + a.y) / H * 2) * th, -1}); vec3 oo = k.p, dd; if (fs.lensR > 0) { vec2 q = diskSample(l); vec3 lp{q.x * fs.lensR / fs.anam, q.y * fs.lensR, 0}; vec3 fp = dl * (k.focus / -dl.z); dd = rot(k.q, norm(fp - lp)); oo = k.p + rot(k.q, lp); } else dd = rot(k.q, dl);
        O[j] = oo; D[j] = dd; pp[j] = {{1, 1, 1}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, 0, time, 0, px, false, {0, 0, 0}, 0, -3};
        rh.ray.org_x[j] = oo.x; rh.ray.org_y[j] = oo.y; rh.ray.org_z[j] = oo.z; rh.ray.dir_x[j] = dd.x; rh.ray.dir_y[j] = dd.y; rh.ray.dir_z[j] = dd.z; rh.ray.tnear[j] = .02f; rh.ray.tfar[j] = 1e5f; rh.ray.time[j] = time; rh.ray.mask[j] = ~0u; rh.ray.flags[j] = 0; rh.hit.geomID[j] = RTC_INVALID_GEOMETRY_ID; rh.hit.instID[0][j] = RTC_INVALID_GEOMETRY_ID; }
      rtcIntersect16(valid, top, &rh, &ia);
      for (int j = 0; j < 16; j++) if (valid[j]) { u32 id = u32(P.size()); P.push_back(pp[j]); bool hit = rh.hit.geomID[j] != RTC_INVALID_GEOMETRY_ID; Hit h{rh.ray.tfar[j], rh.hit.geomID[j], rh.hit.primID[j], rh.hit.instID[0][j], rh.hit.u[j], rh.hit.v[j]}; shadePrimary(c, P[id], O[j], D[j], hit, h, S[j], id, sq, iq); } }
    alignas(64) RTCRay16 q; RTCOccludedArguments oa; rtcInitOccludedArguments(&oa); oa.flags = RTC_RAY_QUERY_FLAG_COHERENT;
    for (size_t i = 0; i < sq.size(); i += 16) { int n = int(std::min<size_t>(16, sq.size() - i)); for (int j = 0; j < 16; j++) { valid[j] = j < n ? -1 : 0; const ShRay& a = sq[i + std::min(j, n - 1)]; q.org_x[j] = a.o.x; q.org_y[j] = a.o.y; q.org_z[j] = a.o.z; q.dir_x[j] = a.d.x; q.dir_y[j] = a.d.y; q.dir_z[j] = a.d.z; q.tnear[j] = 0; q.tfar[j] = 1e4f; q.time[j] = a.time; q.mask[j] = ~0u; q.flags[j] = 0; }
      rtcOccluded16(valid, top, &q, &oa); for (int j = 0; j < n; j++) if (q.tfar[j] >= 0) P[sq[i + j].id].L += sq[i + j].c; }
    float cap = 6.f * (maxc(sky.sunE) * .32f + maxc(sky.avg) * sky.gain * 2);
    for (size_t i = 0; i < iq.size(); i++) { const InRay& a = iq[i]; Rng r((u64(P[a.id].px) << 24) ^ (u64(fs.seed) * 0x9E3779B1ull) ^ (i * 7919)); vec3 L = indirect(c, a.o, a.d, a.time, a.dist, a.mirror, r); float m = maxc(L); if (m > cap) L = L * (cap / m); if (finite3(L)) P[a.id].L += a.w * L; }
    float is = 1.f / spp; for (const PState& p : P) { vec3 L = finite3(p.L) ? p.L : vec3(0.f); f.hdr[p.px] += L * is; f.albedo[p.px] += p.alb * is; f.normal[p.px] += p.nrm * is; f.depth[p.px] += p.depth * is; Seen& e = f.seen[p.px]; if (std::fabs(p.time - .5f) < std::fabs(e.tau - .5f)) e = {p.wp, p.wd, p.time, p.uid}; } });
  tTrace = tm.s();
}
// Bare geometry for the breakdown reel: grey clay in plain light with every triangle edge about a pixel wide, moving things in green.
size_t Renderer::triangles() const { size_t n = 0; for (auto* l : {&stat, &dyn}) for (auto& i : *l) for (auto& p : i.m->prims) n += p.tris(); return n; }
void Renderer::clay(Film& f) const {
  const int W = fs.w, H = fs.h, Q = 3; f.w = W; f.h = H; f.hdr.assign(size_t(W) * H, vec3(0.f)); f.depth.assign(size_t(W) * H, 1e5f); const CamKey k = camAt(.5f); const float th = std::tan(rad(k.fov) * .5f); const vec3 sun = maxc(sky.sunE) > 0 ? sky.sunDir : norm(vec3(.3f, .9f, .2f));
  auto dir = [&](float x, float y) { return rot(k.q, vec3{(x / W * 2 - 1) * th * W / H, (1 - y / H * 2) * th, -1}); };
  parfor(H, [&](int y) { for (int x = 0; x < W; x++) { vec3 sum{0, 0, 0}; for (int q = 0; q < Q * Q; q++) { const float X = x + (q % Q + .5f) / Q, Y = y + (q / Q + .5f) / Q; const vec3 d = norm(dir(X, Y)), air = mix(vec3(.105f, .115f, .13f), vec3(.045f, .05f, .06f), sat(d.y * 2.5f)); Hit h; if (!trace1(top, k.p, d, 1e5f, .5f, h, true)) { sum += air; continue; }
      const Inst& in = *ids[h.inst]; const Prim& p = in.m->prims[h.geom]; const u32* i = &p.I[size_t(h.prim) * 3]; const mat34 M = in.at(.5f); auto at = [&](int j) { return M.pt(p.P1.empty() ? p.P[i[j]] : mix(p.P[i[j]], p.P1[i[j]], .5f)); }; const vec3 a = at(0), e1 = at(1) - a, e2 = at(2) - a, n = cross(e1, e2); const float nn = std::max(1e-20f, dot(n, n));
      auto bary = [&](vec3 r, float* b) { vec3 P = k.p + r * (dot(a - k.p, n) / dot(r, n)) - a; b[1] = dot(cross(P, e2), n) / nn; b[2] = dot(cross(e1, P), n) / nn; b[0] = 1 - b[1] - b[2]; }; float b[3], u[3], v[3], e = 1e9f, hi = 1e9f; bary(d, b); bary(dir(X + .25f, Y), u); bary(dir(X, Y + .25f), v);
      for (int j = 0; j < 3; j++) { float g = 4 * std::hypot(u[j] - b[j], v[j] - b[j]); if (std::isfinite(g) && g > 0) { e = std::min(e, std::max(0.f, b[j]) / g); hi = std::min(hi, 1 / g); } } const bool live = !in.stat; vec3 m = norm(n); if (dot(m, d) > 0) m = -m;
      vec3 c = (live ? vec3(.24f, .27f, .20f) : vec3(.24f, .25f, .27f)) * (.30f + .20f * m.y + .75f * sat(dot(m, sun))); c = mix(c, live ? vec3(.42f, .90f, .04f) : vec3(.52f, .58f, .66f), sat(1.15f - e) * sat(hi * .16f) * (live ? .85f : .55f)); sum += mix(air, c, .25f + .75f * std::exp(-h.t * .0030f)); }
    f.hdr[size_t(y) * W + x] = sum / float(Q * Q); } });
}
// Temporal steadying: follow each pixel's surface back one frame and blend the finished picture found there, to calm denoiser flicker.
static CamKey camOf(const FrameSettings& fs, float t) { if (fs.camKeys < 2) return fs.cam[0]; float f = t * (fs.camKeys - 1); int i = std::min(int(f), fs.camKeys - 2); f -= i; const CamKey &a = fs.cam[i], &b = fs.cam[i + 1]; return {mix(a.p, b.p, f), nlerp(a.q, b.q, f), mix(a.fov, b.fov, f), mix(a.focus, b.focus, f)}; }
static bool toPix(const CamKey& k, int W, int H, vec3 p, float& x, float& y) { vec3 d = rot(conj(k.q), p - k.p); if (-d.z < .05f) return false; float th = std::tan(rad(k.fov) * .5f), z = -d.z; x = (d.x / (z * th * W / H) * .5f + .5f) * W; y = (.5f - d.y / (z * th) * .5f) * H; return true; }
static mat34 keyAt(const std::vector<mat34>& k, float t) { if (k.size() == 1) return k[0]; float f = t * (k.size() - 1); int i = std::min(int(f), int(k.size()) - 2); return mlerp(k[i], k[i + 1], f - i); }
void Renderer::accumulate(Film& f, int most) {
  int W = f.w, H = f.h; size_t N = size_t(W) * H; History& h = hist; const std::vector<vec3>& I = f.hdr; std::vector<vec3> out = I; std::vector<float> cnt(N, 1.f); std::unordered_map<int, std::vector<mat34>> now; for (auto& i : dyn) if (i.uid >= 0) now[i.uid] = i.key;
  if (h.ok && h.w == W && h.h == H && most > 1) { std::unordered_map<int, std::pair<const std::vector<mat34>*, const std::vector<mat34>*>> mv; for (auto& [u, k] : now) { auto it = h.key.find(u); if (it != h.key.end()) mv[u] = {&k, &it->second}; }
    parfor(H, [&](int y) { for (int x = 0; x < W; x++) { size_t i = size_t(y) * W + x; const Seen& s = f.seen[i]; vec3 q = s.p; float want; if (s.uid == -1 || s.uid == -3) continue; /* the sky carries no noise, reusing it only drags ghosts of lamps and roofs along */ { bool edge = false; static const int DX[] = {1, -1, 0, 0}, DY[] = {0, 0, 1, -1}; for (int k = 0; k < 4; k++) { int X = std::clamp(x + DX[k], 0, W - 1), Y = std::clamp(y + DY[k], 0, H - 1); const Seen& e = f.seen[size_t(Y) * W + X]; edge |= e.uid != s.uid || std::fabs(e.dist - s.dist) > .06f * s.dist + .1f; } if (edge) continue; } float mx, my; 
      { if (s.uid >= 0) { auto it = mv.find(s.uid); if (it == mv.end()) continue; q = keyAt(*it->second.second, s.tau).pt(inverse(keyAt(*it->second.first, s.tau)).pt(s.p)); } CamKey a = camOf(fs, s.tau), b = camOf(h.fs, s.tau); float x0, y0, x1, y1; if (!toPix(a, W, H, s.p, x0, y0) || !toPix(b, W, H, q, x1, y1)) continue; mx = x1 - x0; my = y1 - y0; want = len(q - b.p); }
      float u = x + mx, v = y + my; int ix = int(std::floor(u)), iy = int(std::floor(v)); if (ix < 0 || iy < 0 || ix + 1 >= W || iy + 1 >= H) continue; float a = u - ix, b = v - iy; vec3 c{0, 0, 0}; float w = 0, n = 0; for (int k = 0; k < 4; k++) { size_t j = size_t(iy + (k >> 1)) * W + ix + (k & 1); const Seen& e = h.seen[j]; if (e.uid != s.uid || (want > 0 && std::fabs(e.dist - want) > .03f * want + .05f)) continue; float z = ((k & 1) ? a : 1 - a) * ((k >> 1) ? b : 1 - b); c += h.I[j] * z; n += h.n[j] * z; w += z; } if (w < .25f) continue; c = c / w; n /= w;
      vec3 lo{1e9f, 1e9f, 1e9f}, hi{0, 0, 0}; for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int X = std::clamp(x + dx, 0, W - 1), Y = std::clamp(y + dy, 0, H - 1); const vec3& t = I[size_t(Y) * W + X]; lo = vmin(lo, t); hi = vmax(hi, t); } vec3 pad = (hi + lo) * .04f; c = vmin(vmax(c, lo - pad), hi + pad);
      float sp = std::hypot(mx, my), cap = mix(float(most), 1.35f, smooth(5, 28, sp)); n = std::min(n + 1, cap); out[i] = mix(c, I[i], 1 / n); cnt[i] = n; } }, 4); }
  f.hdr = out; h.I = std::move(out); h.n = std::move(cnt); h.seen = f.seen; h.w = W; h.h = H; h.fs = fs; h.key = std::move(now); h.ok = true;
}
void Renderer::denoise(Film& f, int quality) { if (const char* q = getenv("DNQ")) quality = atoi(q); // guides are denoised first, so the colour pass can trust their edges
  Timer tm; static oidn::DeviceRef dev; static oidn::FilterRef flt, fa, fn; static int cw = 0, ch = 0, cq = 0; static std::vector<vec3> col, alb, nrm, out; static const bool pre = !getenv("NOPRE");
  if (!dev) { dev = oidn::newDevice(oidn::DeviceType::CPU); dev.set("setAffinity", false); dev.commit(); } size_t N = size_t(f.w) * f.h;
  if (cw != f.w || ch != f.h || cq != quality) { col.resize(N); alb.resize(N); nrm.resize(N); out.resize(N); auto F3 = oidn::Format::Float3; flt = dev.newFilter("RT"); flt.setImage("color", col.data(), F3, f.w, f.h); flt.setImage("albedo", alb.data(), F3, f.w, f.h); flt.setImage("normal", nrm.data(), F3, f.w, f.h); flt.setImage("output", out.data(), F3, f.w, f.h); flt.set("hdr", true); flt.set("cleanAux", pre); flt.set("quality", oidn::Quality(quality)); flt.commit();
    fa = dev.newFilter("RT"); fa.setImage("albedo", alb.data(), F3, f.w, f.h); fa.setImage("output", alb.data(), F3, f.w, f.h); fa.set("quality", oidn::Quality(4)); fa.commit(); fn = dev.newFilter("RT"); fn.setImage("normal", nrm.data(), F3, f.w, f.h); fn.setImage("output", nrm.data(), F3, f.w, f.h); fn.set("quality", oidn::Quality(4)); fn.commit(); cw = f.w; ch = f.h; cq = quality; }
  col = f.hdr; for (size_t i = 0; i < N; i++) { alb[i] = {sat(f.albedo[i].x), sat(f.albedo[i].y), sat(f.albedo[i].z)}; nrm[i] = f.normal[i]; } if (pre) { fa.execute(); fn.execute(); } flt.execute(); const char* e; if (dev.getError(e) != oidn::Error::None) fprintf(stderr, "oidn: %s\n", e); f.hdr = out; tDenoise = tm.s();
}
