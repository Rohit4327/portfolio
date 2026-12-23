// dsp.h - the audio toolbox: noise, filters, delays, reverb. Everything is offline and written for clarity over speed.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
constexpr float SR = 48000.f, TWOPI = 6.28318531f;
inline float unit(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float ease(float a, float b, float x) { x = unit((x - a) / (b - a)); return x * x * (3 - 2 * x); }
inline float dB(float d) { return std::pow(10.f, d / 20); }
inline float hz(float midi) { return 440.f * std::pow(2.f, (midi - 69) / 12); }
inline float fall(float tau) { return std::exp(-1.f / (tau * SR)); } // per-sample factor of an exponential decay
struct Rnd { uint32_t s; explicit Rnd(uint32_t k = 1) : s((k + 7) * 2654435761u | 1) {} float u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s * 2.3283064e-10f; } float n() { return u() * 2 - 1; } float r(float a, float b) { return a + (b - a) * u(); } float g() { return (n() + n() + n()) * .58f; } int i(int n) { return int(u() * n) % n; } };
struct Stereo { std::vector<float> L, R; Stereo() {} explicit Stereo(size_t n) : L(n, 0.f), R(n, 0.f) {} size_t size() const { return L.size(); }
  void add(const Stereo& o, float g = 1) { for (size_t i = 0; i < std::min(size(), o.size()); i++) { L[i] += o.L[i] * g; R[i] += o.R[i] * g; } }
  void put(long i, float l, float r) { if (i >= 0 && size_t(i) < L.size()) { L[i] += l; R[i] += r; } } };
struct LP1 { float z = 0, k = 1; LP1() {} explicit LP1(float f) { set(f); } void set(float f) { k = 1 - std::exp(-TWOPI * std::min(f, SR * .45f) / SR); } float operator()(float x) { return z += (x - z) * k; } };
struct HP1 { LP1 l; HP1() {} explicit HP1(float f) : l(f) {} float operator()(float x) { return x - l(x); } };
struct BQ { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0; // RBJ biquads
  float operator()(float x) { float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
  void set(float B0, float B1, float B2, float A0, float A1, float A2) { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
  static BQ make(int kind, float f, float q, float gain = 0) { BQ o; float w = TWOPI * std::min(f, SR * .46f) / SR, c = std::cos(w), a = std::sin(w) / (2 * q), A = std::pow(10.f, gain / 40), sa = 2 * std::sqrt(A) * a;
    switch (kind) { case 0: o.set((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + a, -2 * c, 1 - a); break; case 1: o.set((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + a, -2 * c, 1 - a); break; case 2: o.set(a, 0, -a, 1 + a, -2 * c, 1 - a); break; case 3: o.set(1 + a * A, -2 * c, 1 - a * A, 1 + a / A, -2 * c, 1 - a / A); break;
      case 4: o.set(A * (A + 1 - (A - 1) * c + sa), 2 * A * (A - 1 - (A + 1) * c), A * (A + 1 - (A - 1) * c - sa), A + 1 + (A - 1) * c + sa, -2 * (A - 1 + (A + 1) * c), A + 1 + (A - 1) * c - sa); break;
      default: o.set(A * (A + 1 + (A - 1) * c + sa), -2 * A * (A - 1 + (A + 1) * c), A * (A + 1 + (A - 1) * c - sa), A + 1 - (A - 1) * c + sa, 2 * (A - 1 - (A + 1) * c), A + 1 - (A - 1) * c - sa); } return o; }
  static BQ lp(float f, float q = .707f) { return make(0, f, q); } static BQ hp(float f, float q = .707f) { return make(1, f, q); } static BQ bp(float f, float q) { return make(2, f, q); } static BQ peak(float f, float q, float g) { return make(3, f, q, g); } static BQ low(float f, float g) { return make(4, f, .707f, g); } static BQ high(float f, float g) { return make(5, f, .707f, g); } };
struct SVF { float a = 0, b = 0, lo = 0, bd = 0, hi = 0; void operator()(float x, float f, float q) { float g = std::tan(3.14159265f * std::min(f, SR * .42f) / SR), k = 1 / q, h = 1 / (1 + g * (g + k)); hi = (x - (g + k) * a - b) * h; bd = g * hi + a; a = g * hi + bd; lo = g * bd + b; b = g * bd + lo; } }; // stays stable while the cutoff moves
struct Mode { float y1 = 0, y2 = 0, c = 0, r2 = 0, g = 0; Mode() {} Mode(float f, float tau, float amp) { float r = std::exp(-1 / (tau * SR)), w = TWOPI * f / SR; c = 2 * r * std::cos(w); r2 = r * r; g = f > SR * .46f ? 0 : amp * std::sin(w); } float operator()(float x) { float y = g * x + c * y1 - r2 * y2; y2 = y1; y1 = y; return y; } }; // one ringing partial, an impulse gives amp * sin * exp(-t/tau)
struct Line { std::vector<float> d; int w = 0; explicit Line(int n = 4) : d(n, 0.f) {} void push(float x) { d[w] = x; if (++w == int(d.size())) w = 0; } float at(float n) const { int i = int(n), N = int(d.size()); float f = n - i; auto g = [&](int k) { int p = w - 1 - k; while (p < 0) p += N; return d[p]; }; return g(i) * (1 - f) + g(i + 1) * f; } };
struct Saw { float p = 0; float operator()(float f) { float d = f / SR; p += d; if (p >= 1) p -= 1; float y = 2 * p - 1; if (p < d) { float t = p / d; y -= t + t - t * t - 1; } else if (p > 1 - d) { float t = (p - 1) / d; y -= t * t + t + t + 1; } return y; } }; // band-limited enough
struct Room { // eight delays feeding each other through a Householder matrix
  std::vector<Line> l; float n[8], g[8]; LP1 damp[8]; HP1 dc[8]; Line preL, preR; float pre; double ph = 0; float mod;
  Room(float rt, float size, float bright, float predelay, float wobble = 0) : preL(int(predelay * SR) + 8), preR(int(predelay * SR) + 8), pre(predelay * SR), mod(wobble) { static const float N[] = {1433, 1601, 1867, 2053, 2251, 2399, 2617, 2797}; for (int i = 0; i < 8; i++) { n[i] = N[i] * size; l.emplace_back(int(n[i]) + 40); g[i] = std::pow(10.f, -3 * n[i] / (rt * SR)); damp[i].set(bright * (1 + .05f * (i - 4))); dc[i] = HP1(45); } }
  void operator()(float x, float y, float& L, float& R) { preL.push(x); preR.push(y); x = preL.at(pre); y = preR.at(pre); float o[8], s = 0; ph += .7 / SR; for (int i = 0; i < 8; i++) { o[i] = damp[i](l[i].at(n[i] + (mod > 0 ? mod * (1 + std::sin(TWOPI * float(ph) * (1 + .13f * i) + i)) : 0))) * g[i]; s += o[i]; } s *= .25f; L = R = 0; for (int i = 0; i < 8; i++) { float in = (i & 1 ? y : x) * .5f; l[i].push(dc[i](in + o[i] - s) + 1e-20f); (i & 1 ? R : L) += o[i] * (i & 2 ? -1.f : 1.f); } L *= .7f; R *= .7f; } };
inline void pan(float p, float& l, float& r) { float a = (unit(p * .5f + .5f)) * 1.5707963f; l = std::cos(a); r = std::sin(a); } // -1 left, +1 right, equal power
