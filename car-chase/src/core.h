// core.h - math, sampling and small utilities shared by the whole film pipeline.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <tbb/blocked_range.h>
#include <tbb/parallel_for.h>

using u8 = uint8_t; using u16 = uint16_t; using u32 = uint32_t; using u64 = uint64_t;
constexpr float PI = 3.14159265358979f, TAU = 6.28318530717959f, INVPI = 0.318309886183791f;

inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline float sat(float x) { return clampf(x, 0.f, 1.f); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline float smooth(float a, float b, float x) { float t = sat((x - a) / (b - a)); return t * t * (3 - 2 * t); }
inline float sqr(float x) { return x * x; }
inline float rad(float deg) { return deg * (PI / 180.f); }

struct vec2 { float x = 0, y = 0; };
inline vec2 operator+(vec2 a, vec2 b) { return {a.x + b.x, a.y + b.y}; }
inline vec2 operator-(vec2 a, vec2 b) { return {a.x - b.x, a.y - b.y}; }
inline vec2 operator*(vec2 a, float s) { return {a.x * s, a.y * s}; }
inline float dot(vec2 a, vec2 b) { return a.x * b.x + a.y * b.y; }
inline float len(vec2 a) { return std::sqrt(dot(a, a)); }
inline vec2 norm(vec2 a) { float l = len(a); return l > 0 ? a * (1 / l) : vec2{1, 0}; }
inline vec2 perp(vec2 a) { return {-a.y, a.x}; }

struct vec3 {
  float x = 0, y = 0, z = 0;
  vec3() = default;
  constexpr vec3(float a, float b, float c) : x(a), y(b), z(c) {}
  explicit constexpr vec3(float a) : x(a), y(a), z(a) {}
  float& operator[](int i) { return (&x)[i]; }
  float operator[](int i) const { return (&x)[i]; }
};
inline vec3 operator+(vec3 a, vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline vec3 operator-(vec3 a, vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline vec3 operator*(vec3 a, vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline vec3 operator/(vec3 a, vec3 b) { return {a.x / b.x, a.y / b.y, a.z / b.z}; }
inline vec3 operator*(vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline vec3 operator*(float s, vec3 a) { return a * s; }
inline vec3 operator/(vec3 a, float s) { return a * (1.f / s); }
inline vec3 operator-(vec3 a) { return {-a.x, -a.y, -a.z}; }
inline vec3& operator+=(vec3& a, vec3 b) { a = a + b; return a; }
inline vec3& operator-=(vec3& a, vec3 b) { a = a - b; return a; }
inline vec3& operator*=(vec3& a, vec3 b) { a = a * b; return a; }
inline vec3& operator*=(vec3& a, float s) { a = a * s; return a; }
inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline vec3 cross(vec3 a, vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(vec3 a) { return std::sqrt(dot(a, a)); }
inline float len2(vec3 a) { return dot(a, a); }
inline vec3 norm(vec3 a) { float l = dot(a, a); return l > 1e-30f ? a * (1.f / std::sqrt(l)) : vec3{0, 1, 0}; }
inline vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
inline vec3 vmin(vec3 a, vec3 b) { return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}; }
inline vec3 vmax(vec3 a, vec3 b) { return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}; }
inline float lum(vec3 c) { return 0.2126f * c.x + 0.7152f * c.y + 0.0722f * c.z; }
inline float maxc(vec3 c) { return std::max(c.x, std::max(c.y, c.z)); }
inline vec3 reflect(vec3 d, vec3 n) { return d - n * (2 * dot(d, n)); }
inline vec3 vexp(vec3 a) { return {std::exp(a.x), std::exp(a.y), std::exp(a.z)}; }
inline bool finite3(vec3 a) { return std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(a.z); }
struct vec4 { float x = 0, y = 0, z = 0, w = 0; vec3 xyz() const { return {x, y, z}; } };

// Orthonormal basis around n (Duff et al. 2017).
inline void basis(vec3 n, vec3& t, vec3& b) {
  float s = std::copysign(1.f, n.z), a = -1.f / (s + n.z), c = n.x * n.y * a;
  t = {1 + s * n.x * n.x * a, s * c, -s * n.x}; b = {c, s + n.y * n.y * a, -n.y};
}

struct quat { float w = 1, x = 0, y = 0, z = 0; };
inline quat operator*(quat a, quat b) {
  return {a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
          a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w};
}
inline quat qnorm(quat q) { float l = 1.f / std::sqrt(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z); return {q.w * l, q.x * l, q.y * l, q.z * l}; }
inline quat axisAngle(vec3 a, float r) { a = norm(a); float s = std::sin(r * .5f); return {std::cos(r * .5f), a.x * s, a.y * s, a.z * s}; }
inline quat conj(quat q) { return {q.w, -q.x, -q.y, -q.z}; }
inline vec3 rot(quat q, vec3 v) { vec3 u{q.x, q.y, q.z}; vec3 t = cross(u, v) * 2.f; return v + t * q.w + cross(u, t); }
inline quat nlerp(quat a, quat b, float t) {
  float d = a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z; float s = d < 0 ? -1.f : 1.f;
  return qnorm({mix(a.w, s * b.w, t), mix(a.x, s * b.x, t), mix(a.y, s * b.y, t), mix(a.z, s * b.z, t)});
}

// Affine transform, column major: p' = c0*x + c1*y + c2*z + t.
struct mat34 {
  vec3 c0{1, 0, 0}, c1{0, 1, 0}, c2{0, 0, 1}, t{0, 0, 0};
  vec3 pt(vec3 p) const { return c0 * p.x + c1 * p.y + c2 * p.z + t; }
  vec3 dir(vec3 d) const { return c0 * d.x + c1 * d.y + c2 * d.z; }
};
inline mat34 operator*(const mat34& a, const mat34& b) { return {a.dir(b.c0), a.dir(b.c1), a.dir(b.c2), a.pt(b.t)}; }
inline float det(const mat34& m) { return dot(m.c0, cross(m.c1, m.c2)); }
// Rows of the inverse 3x3; doubles as the inverse-transpose columns for normals.
inline mat34 invTranspose(const mat34& m) { float d = 1.f / det(m); return {cross(m.c1, m.c2) * d, cross(m.c2, m.c0) * d, cross(m.c0, m.c1) * d, {0, 0, 0}}; }
inline mat34 inverse(const mat34& m) {
  mat34 it = invTranspose(m); mat34 r;
  r.c0 = {it.c0.x, it.c1.x, it.c2.x}; r.c1 = {it.c0.y, it.c1.y, it.c2.y}; r.c2 = {it.c0.z, it.c1.z, it.c2.z};
  r.t = -(r.c0 * m.t.x + r.c1 * m.t.y + r.c2 * m.t.z); return r;
}
inline mat34 translate(vec3 t) { mat34 m; m.t = t; return m; }
inline mat34 scale(vec3 s) { mat34 m; m.c0.x = s.x; m.c1.y = s.y; m.c2.z = s.z; return m; }
inline mat34 toMat(quat q, vec3 t = {0, 0, 0}) { return {rot(q, {1, 0, 0}), rot(q, {0, 1, 0}), rot(q, {0, 0, 1}), t}; }
inline mat34 rotY(float a) { return toMat(axisAngle({0, 1, 0}, a)); }
inline mat34 rotX(float a) { return toMat(axisAngle({1, 0, 0}, a)); }
inline mat34 rotZ(float a) { return toMat(axisAngle({0, 0, 1}, a)); }
inline mat34 mlerp(const mat34& a, const mat34& b, float t) { return {mix(a.c0, b.c0, t), mix(a.c1, b.c1, t), mix(a.c2, b.c2, t), mix(a.t, b.t, t)}; }
inline quat toQuat(const mat34& m) {
  vec3 a = norm(m.c0), b = norm(m.c1), c = norm(m.c2); float tr = a.x + b.y + c.z; quat q;
  if (tr > 0) { float s = std::sqrt(tr + 1) * 2; q = {.25f * s, (b.z - c.y) / s, (c.x - a.z) / s, (a.y - b.x) / s}; }
  else if (a.x > b.y && a.x > c.z) { float s = std::sqrt(1 + a.x - b.y - c.z) * 2; q = {(b.z - c.y) / s, .25f * s, (b.x + a.y) / s, (c.x + a.z) / s}; }
  else if (b.y > c.z) { float s = std::sqrt(1 + b.y - a.x - c.z) * 2; q = {(c.x - a.z) / s, (b.x + a.y) / s, .25f * s, (c.y + b.z) / s}; }
  else { float s = std::sqrt(1 + c.z - a.x - b.y) * 2; q = {(a.y - b.x) / s, (c.x + a.z) / s, (c.y + b.z) / s, .25f * s}; }
  return qnorm(q);
}
struct aabb {
  vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
  void add(vec3 p) { lo = vmin(lo, p); hi = vmax(hi, p); }
  void add(const aabb& b) { lo = vmin(lo, b.lo); hi = vmax(hi, b.hi); }
  vec3 size() const { return hi - lo; } vec3 mid() const { return (hi + lo) * .5f; }
  bool has(vec3 p) const { return p.x >= lo.x && p.y >= lo.y && p.z >= lo.z && p.x <= hi.x && p.y <= hi.y && p.z <= hi.z; }
};

// ---- hashing / random -------------------------------------------------------
inline u32 hash32(u32 x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
inline u32 hash2(u32 a, u32 b) { return hash32(a ^ (hash32(b) + 0x9e3779b9u + (a << 6) + (a >> 2))); }
inline u64 hash64(u64 x) { x ^= x >> 33; x *= 0xff51afd7ed558ccdULL; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ULL; x ^= x >> 33; return x; }
inline float u2f(u32 x) { return (x >> 8) * 0x1p-24f; }
struct Rng {
  u64 s; explicit Rng(u64 seed = 1) : s(hash64(seed + 0x9e3779b97f4a7c15ULL)) {}
  u32 u() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; u32 x = u32(((s >> 18) ^ s) >> 27); u32 r = u32(s >> 59); return (x >> r) | (x << ((-r) & 31)); }
  float f() { return u2f(u()); }
  float f(float a, float b) { return a + (b - a) * f(); }
  int i(int n) { return int(u() % u32(n)); }
  bool chance(float p) { return f() < p; }
  float g() { float a = std::max(f(), 1e-7f), b = f(); return std::sqrt(-2 * std::log(a)) * std::cos(TAU * b); }
  vec3 sphere() { float z = 2 * f() - 1, a = TAU * f(), r = std::sqrt(std::max(0.f, 1 - z * z)); return {r * std::cos(a), z, r * std::sin(a)}; }
};

// Stratified samples: precomputed Owen-scrambled (0,2) point sets + per-pixel toroidal shift.
struct SampleTable {
  static constexpr int PATS = 128, N = 64; vec2 p[PATS][N];
  static u32 rev(u32 x) { x = (x << 16) | (x >> 16); x = ((x & 0x00ff00ff) << 8) | ((x & 0xff00ff00) >> 8); x = ((x & 0x0f0f0f0f) << 4) | ((x & 0xf0f0f0f0) >> 4); x = ((x & 0x33333333) << 2) | ((x & 0xcccccccc) >> 2); return ((x & 0x55555555) << 1) | ((x & 0xaaaaaaaa) >> 1); }
  static u32 owen(u32 x, u32 seed) { x = rev(x); x += seed; x ^= x * 0x6c50b47cu; x ^= x * 0xb82f1e52u; x ^= x * 0xc7afe638u; x ^= x * 0x8d22f6e6u; return rev(x); }
  static u32 sobol2(u32 i) { u32 r = 0; for (u32 v = 1u << 31; i; i >>= 1, v ^= v >> 1) if (i & 1) r ^= v; return r; }
  SampleTable() { for (int k = 0; k < PATS; k++) for (int i = 0; i < N; i++) { u32 j = owen(i, hash2(k, 11)) ; p[k][i] = {u2f(owen(rev(i), hash2(k, 1))), u2f(owen(sobol2(i), hash2(k, 2)))}; (void)j; } }
};
extern const SampleTable gSamples;
struct Sampler {
  u32 seed; int idx; u32 dim = 0; Rng r;
  Sampler(u32 px, u32 frame, int s) : seed(hash2(px, frame)), idx(s), r((u64(seed) << 32) | u32(s * 7919 + 13)) {}
  vec2 d2() { u32 h = hash2(seed, dim++); const vec2& q = gSamples.p[h & (SampleTable::PATS - 1)][idx & (SampleTable::N - 1)]; float a = q.x + u2f(hash32(h ^ 0xa511e9b3u)), b = q.y + u2f(hash32(h ^ 0x63d83595u)); return {a - (a >= 1), b - (b >= 1)}; }
  float d1() { return d2().x; }
  float f() { return r.f(); }
};
inline vec3 cosHemi(vec3 n, vec2 u) { float r = std::sqrt(u.x), a = TAU * u.y; vec3 t, b; basis(n, t, b); return norm(t * (r * std::cos(a)) + b * (r * std::sin(a)) + n * std::sqrt(std::max(0.f, 1 - u.x))); }
inline vec2 diskSample(vec2 u) { float r = std::sqrt(u.x), a = TAU * u.y; return {r * std::cos(a), r * std::sin(a)}; }

// ---- value noise ------------------------------------------------------------
inline float vnoise(vec3 p) {
  float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z); int ix = int(fx), iy = int(fy), iz = int(fz);
  float x = p.x - fx, y = p.y - fy, z = p.z - fz; x = x * x * (3 - 2 * x); y = y * y * (3 - 2 * y); z = z * z * (3 - 2 * z);
  auto h = [](int a, int b, int c) { u32 v = u32(a) * 73856093u ^ u32(b) * 19349663u ^ u32(c) * 83492791u; v ^= v >> 13; v *= 0x5bd1e995u; v ^= v >> 15; return (v & 0xffffff) * (1.f / 16777215.f); };
  float a = mix(mix(h(ix, iy, iz), h(ix + 1, iy, iz), x), mix(h(ix, iy + 1, iz), h(ix + 1, iy + 1, iz), x), y);
  float b = mix(mix(h(ix, iy, iz + 1), h(ix + 1, iy, iz + 1), x), mix(h(ix, iy + 1, iz + 1), h(ix + 1, iy + 1, iz + 1), x), y);
  return mix(a, b, z);
}
inline float fbm(vec3 p, int o) { float s = 0, a = .5f, n = 0; for (int i = 0; i < o; i++) { s += a * vnoise(p); n += a; a *= .5f; p = p * 2.03f + vec3(17.1f, 3.7f, 9.2f); } return s / n; }

inline float puddle(float x, float z) { // where rain collects on the paving, 0..1; compare with puddleLine for the wetness of the day
  float wx = x * .80f + z * .60f, wz = z * .80f - x * .60f; wx += (vnoise(vec3(x * .47f, 11, z * .47f)) - .5f) * 1.0f; wz += (vnoise(vec3(z * .47f, 23, x * .47f)) - .5f) * 1.0f;
  return vnoise(vec3(wx * .33f, 0, wz * .33f)) * .60f + vnoise(vec3(wx * .66f + wz * .66f, 5, wz * .66f - wx * .66f)) * .28f + vnoise(vec3(wz * 2.3f, 9, wx * 2.3f)) * .12f; }
inline float puddleLine(float wet) { return mix(1.05f, .28f, wet); }

struct Timer { std::chrono::steady_clock::time_point t = std::chrono::steady_clock::now(); double s() const { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); } };
template <class F> void parfor(int n, F f, int grain = 1) { tbb::parallel_for(tbb::blocked_range<int>(0, n, grain), [&](const tbb::blocked_range<int>& r) { for (int i = r.begin(); i != r.end(); i++) f(i); }); }
std::string dataDir();
