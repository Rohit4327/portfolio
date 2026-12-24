// score.cpp - the score. An open source music model (ACE-Step 1.5) played the takes; this file is the producer. It matches their sound, cuts them to the film's bars, and writes the joins, the builds, the silences and the slow motion.
// 150 beats a minute in F minor. A bar is 1.6 s and every act of the film starts on one, so every drop lands on a cut.
#include "sound.h"
#include <cstring>
#include <functional>
#include <map>
std::string dataDir();
namespace {
constexpr double S16 = .1, BAR = 1.6;
using Notes = std::vector<float>;

// ---- small synthesizers for what happens between the takes
struct Synth { size_t N; Stereo drums, low, tune, air, wet, clapw; std::vector<float> pump; Rnd r{11}; std::vector<double> kicks; Stereo kickS, softS, clapS, snareS, crashS; std::vector<Stereo> hatS, openS;
  explicit Synth(size_t n) : N(n), drums(n), low(n), tune(n), air(n), wet(n), clapw(n), pump(n, 1.f) {
    auto make = [&](float len, auto fn) { Stereo o(size_t(len * SR)); for (size_t i = 0; i < o.size(); i++) { float l = 0, q = 0, x = i / SR; fn(x, l, q); float e = std::min(1.f, (len - x) / .004f); o.L[i] = l * e; o.R[i] = q * e; } return o; };
    double ph = 0; Rnd z(5); LP1 a(6500); HP1 h(1800); kickS = make(.42f, [&](float x, float& l, float& q) { ph += (43.65f + 210 * std::exp(-x / .014f) + 62 * std::exp(-x / .055f)) / SR; float b = std::sin(TWOPI * float(ph - std::floor(ph))) * std::exp(-x / .21f), c = h(a(z.n())) * std::exp(-x / .0035f); l = q = std::tanh((b * 1.05f + c * .75f) * 2.9f) * .80f; });
    ph = 0; softS = make(.5f, [&](float x, float& l, float& q) { ph += (43.65f + 48 * std::exp(-x / .03f)) / SR; l = q = std::tanh(std::sin(TWOPI * float(ph - std::floor(ph))) * std::exp(-x / .18f) * 1.4f) * .8f; });
    { BQ b = BQ::bp(1500, .7f), c = BQ::bp(1750, .7f); HP1 u(700), v(700); clapS = make(.42f, [&](float x, float& l, float& q) { float e = std::exp(-x / .004f) + (x > .010f ? std::exp(-(x - .010f) / .004f) : 0) + (x > .021f ? std::exp(-(x - .021f) / .075f) : 0); l = std::tanh(u(b(z.n())) * e * 4.2f) * .62f; q = std::tanh(v(c(z.n())) * e * 4.2f) * .62f; }); }
    { Mode m1(196, .055f, .7f), m2(331, .04f, .5f); BQ b = BQ::hp(1400), c = BQ::hp(1400); bool on = true; snareS = make(.34f, [&](float x, float& l, float& q) { float t = (m1(on ? 9.f : 0) + m2(on ? 9.f : 0)); on = false; float e = .85f * std::exp(-x / .085f) + .8f * std::exp(-x / .008f); l = std::tanh((t + b(z.n()) * e) * 1.9f) * .72f; q = std::tanh((t + c(z.n()) * e) * 1.9f) * .72f; }); }
    for (int k = 0; k < 4; k++) { BQ b = BQ::hp(8200 + 400 * k), c = BQ::hp(8300 + 300 * k); hatS.push_back(make(.07f, [&](float x, float& l, float& q) { float e = std::exp(-x / (.013f + .003f * k)); l = b(z.n()) * e * .55f; q = c(z.n()) * e * .55f; })); BQ d = BQ::hp(6800), f = BQ::hp(6900); openS.push_back(make(.26f, [&](float x, float& l, float& q) { float e = std::exp(-x / .085f) * std::min(1.f, x / .001f); l = d(z.n()) * e * .50f; q = f(z.n()) * e * .50f; })); }
    { BQ b = BQ::hp(3800), c = BQ::hp(4100); std::vector<Mode> M, Q; for (int i = 0; i < 160; i++) (i & 1 ? M : Q).push_back(Mode(2600 * std::pow(5.f, z.u()), z.r(.25f, 1.1f), .02f * z.r(.4f, 1.3f))); bool on = true; crashS = make(3.f, [&](float x, float& l, float& q) { float s = 0, w = 0, i = on ? 3.f : 0; on = false; for (auto& m : M) s += m(i + z.n() * .25f * std::exp(-x / .04f)); for (auto& m : Q) w += m(i + z.n() * .25f * std::exp(-x / .04f)); float e = .34f * std::exp(-x / .5f) + .10f * std::exp(-x / 1.3f); l = s + b(z.n()) * e; q = w + c(z.n()) * e; }); } }
  static double at(double bar, double six = 0) { return (bar * 16 + six) * S16; }
  void lay(Stereo& b, const Stereo& s, double t, float g, float p = 0, float send = 0) { long i0 = std::lround(t * SR); float l, q; pan(p, l, q); l *= 1.414f * g; q *= 1.414f * g; for (size_t i = 0; i < s.size(); i++) { b.put(i0 + long(i), s.L[i] * l, s.R[i] * q); if (send > 0) wet.put(i0 + long(i), s.L[i] * l * send, s.R[i] * q * send); } }
  void kick(double t, float v = 1, bool duck = true) { lay(drums, kickS, t, v); if (duck) kicks.push_back(t); }
  void soft(double t, float v = 1) { lay(drums, softS, t, v); }
  void clap(double t, float v = 1) { lay(drums, clapS, t, v, 0, .22f); } void snare(double t, float v = 1) { lay(drums, snareS, t, v, 0, .16f); }
  void hat(double t, float v, float p = .15f) { lay(drums, hatS[r.i(4)], t, v * r.r(.9f, 1.08f), p); } void open(double t, float v) { lay(drums, openS[r.i(4)], t, v, -.1f); } void crash(double t, float v = .8f) { lay(drums, crashS, t, v, .1f, .25f); }
  // a voice of detuned saws through a moving low pass. env: cutoff = base + amount * exp(-x / decay)
  void saws(Stereo& bus, double t, float dur, const Notes& notes, float v, float base, float amount, float decay, float send, int V = 7, float spread = 1, float atk = .004f, float rel = .06f, float hp = 160, float drive = 1, std::function<float(float)> sweep = {}) {
    int n = int((dur + rel * 4) * SR), K = int(notes.size()) * V; std::vector<Saw> s(K); std::vector<float> w(K), pl(K), pr(K); static const float D[] = {0, -11, 12, -20, 19, -31, 30}; for (int k = 0; k < K; k++) { s[k].p = r.u(); int j = k % V; w[k] = hz(notes[k / V]) * std::pow(2.f, D[j] * spread * .62f / 1200); float p = j == 0 ? 0 : (j & 1 ? -1 : 1) * (.35f + .11f * j) * std::min(1.f, spread); pan(p, pl[k], pr[k]); float g = j == 0 ? 1.f : .62f; pl[k] *= g; pr[k] *= g; }
    SVF a, b; HP1 h(hp), h2(hp); long i0 = std::lround(t * SR); float g = v * .20f / std::sqrt(float(K) / 7), fc = 0; for (int i = 0; i < n; i++) { long j = i0 + i; if (j >= long(N)) break; float x = i / SR; if (i % 16 == 0) fc = clampF((base + amount * std::exp(-x / decay)) * (sweep ? sweep(x / dur) : 1.f), 60, 17000); float l = 0, q = 0; for (int k = 0; k < K; k++) { float y = s[k](w[k]); l += y * pl[k]; q += y * pr[k]; } a(l, fc, .85f); b(q, fc, .85f); float e = std::min(1.f, x / atk) * (x > dur ? std::exp(-(x - dur) / rel) : 1); l = h(a.lo); q = h2(b.lo); if (drive > 1) { l = std::tanh(l * drive * .5f) * 1.6f / std::sqrt(drive); q = std::tanh(q * drive * .5f) * 1.6f / std::sqrt(drive); } l *= e * g; q *= e * g; bus.put(j, l, q); if (send > 0) wet.put(j, l * send, q * send); } }
  static float clampF(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
  void riser(double t0, double t1, float v) { long i0 = std::lround(t0 * SR), n = long((t1 - t0) * SR); SVF a, b; Saw s, u; float g; for (long i = 0; i < n; i++) { float x = float(i) / n; g = x * x * v; float f = 240 * std::pow(34.f, x); a(r.n(), f, 1.4f); b(r.n(), f * 1.05f, 1.4f); float w = 87.3f * std::pow(4.f, x), y = (s(w) + u(w * 1.008f)) * .10f * (.7f + .3f * std::sin(TWOPI * x * x * 34)); air.put(i0 + i, (a.bd * .34f + y) * g, (b.bd * .34f + y) * g); wet.put(i0 + i, a.bd * .12f * g, b.bd * .12f * g); } }
  void falls(double t, float len, float v) { long i0 = std::lround(t * SR); int n = int(len * SR); SVF a, b; for (int i = 0; i < n; i++) { float x = float(i) / n, g = (1 - x) * (1 - x) * v; float f = 9000 * std::pow(.03f, x); a(r.n(), f, 1.1f); b(r.n(), f, 1.1f); air.put(i0 + i, a.bd * .30f * g, b.bd * .30f * g); } }
  void bend(double t, double len, float v) { long i0 = std::lround(t * SR); double ph = 0; int n = int(std::min(2.4, len + .5) * SR); for (int i = 0; i < n; i++) { float x = i / SR; ph += (31 + 52 * std::exp(-x / .35f)) / SR; float y = std::sin(TWOPI * float(ph - std::floor(ph))) * std::min(1.f, x / .03f) * std::exp(-x / .8f) * std::min(1.f, (n - i) / (.2f * SR)) * .62f * v; air.put(i0 + i, y, y); } falls(t, .9f, .5f * v); double up = std::min(.7, len * .45); riser(t + len - up, t + len, .75f * v); } // time slows down: the floor drops away, and something pulls it back up to speed
  void boom(double t, float v) { long i0 = std::lround(t * SR); double ph = 0; for (int i = 0; i < int(2.6f * SR); i++) { float x = i / SR; ph += (33 + 60 * std::exp(-x / .12f)) / SR; float y = std::tanh(std::sin(TWOPI * float(ph - std::floor(ph))) * std::exp(-x / .75f) * 1.6f) * .75f * v; drums.put(i0 + i, y, y); } crash(t, .8f * v); }
  void build(double b0, double b1, float v) { double len = b1 - b0; for (double x = 0; x < len * 16 - 1e-6;) { double u = x / (len * 16); snare(at(b0) + x * S16, float(v * (.35 + .65 * u))); x += u < .25 ? 4 : u < .5 ? 2 : u < .8 ? 1 : .5; } riser(at(b0), at(b1), v); }
  void finish(Stereo& out) { for (double k : kicks) { if (k < 0) continue; long i0 = std::lround(k * SR); for (int i = -96; i < int(.30f * SR); i++) { long j = i0 + i; if (j < 0 || j >= long(N)) continue; float x = i / SR, g = x < 0 ? .5f : .06f + .94f * ease(.015f, .26f, x); pump[j] = std::min(pump[j], g); } }
    Room big(2.4f, 1.6f, 5200, .022f, 6); float l, q; for (size_t i = 0; i < N; i++) { float p = pump[i], p2 = lerp(1.f, p, .75f); big(wet.L[i], wet.R[i], l, q); auto mixd = [&](const std::vector<float>& d, const std::vector<float>& b, const std::vector<float>& t, const std::vector<float>& a, float w) { return std::tanh((d[i] * .78f + b[i] * p * .74f + t[i] * p2 * .92f + a[i] * lerp(1.f, p, .5f) * .85f + w * .60f * p2) * .95f); }; out.L[i] += mixd(drums.L, low.L, tune.L, air.L, l) * .92f; out.R[i] += mixd(drums.R, low.R, tune.R, air.R, q) * .92f; } } };

// ---- the takes
struct Take { Stereo s; double lead = 0; float have[10] = {}; std::vector<float> loud; }; // lead: how late its first beat is in the file; have: energy per octave; loud: level of each bar
struct Source { const char* name; double lead; };
const Source TAKES[] = {{"street", 0}, {"rave", -.019}, {"hybrid", .017}, {"techno", .078}};
bool readWav(const std::string& p, Stereo& o) { FILE* f = fopen(p.c_str(), "rb"); if (!f) return false; std::vector<uint8_t> b; uint8_t t[65536]; size_t n; while ((n = fread(t, 1, sizeof t, f)) > 0) b.insert(b.end(), t, t + n); fclose(f); if (b.size() < 44 || memcmp(b.data(), "RIFF", 4)) return false; auto u4 = [&](size_t i) { uint32_t v; memcpy(&v, &b[i], 4); return v; }; auto u2 = [&](size_t i) { uint16_t v; memcpy(&v, &b[i], 2); return v; }; int fmt = 1, ch = 2, bits = 16; for (size_t i = 12; i + 8 <= b.size();) { size_t len = u4(i + 4); if (!memcmp(&b[i], "fmt ", 4) && i + 24 <= b.size()) { fmt = u2(i + 8); ch = u2(i + 10); bits = u2(i + 22); if (u4(i + 12) != uint32_t(SR)) return false; if (fmt == 0xFFFE) fmt = u2(i + 32); }
    if (!memcmp(&b[i], "data", 4)) { len = std::min(len, b.size() - i - 8); size_t w = bits / 8, m = len / (w * ch); o = Stereo(m); const uint8_t* d = &b[i + 8]; for (size_t k = 0; k < m; k++) for (int c = 0; c < 2; c++) { const uint8_t* q = d + (k * ch + std::min(c, ch - 1)) * w; float x; if (fmt == 3) memcpy(&x, q, 4); else if (w == 2) x = int16_t(q[0] | q[1] << 8) / 32768.f; else x = (int32_t(uint32_t(q[0]) << 8 | uint32_t(q[1]) << 16 | uint32_t(q[2]) << 24) >> 8) / 8388608.f; (c ? o.R : o.L)[k] = x; } return true; } i += 8 + len + (len & 1); } return false; }
void octaves(const Stereo& s, size_t a, size_t b, double* e) { for (int k = 0; k < 10; k++) { BQ f = BQ::bp(31.25f * float(1 << k), 1.41f); double z = 0; for (size_t i = a; i < b; i++) { float y = f((s.L[i] + s.R[i]) * .5f); z += y * y; } e[k] = z; } }
void study(Take& t) { size_t bar = size_t(BAR * SR), n = t.s.size() / bar; std::vector<std::pair<float, size_t>> v; for (size_t k = 0; k < n; k++) { double z = 1e-9; for (size_t i = k * bar; i < (k + 1) * bar; i++) z += t.s.L[i] * t.s.L[i] + t.s.R[i] * t.s.R[i]; t.loud.push_back(float(10 * std::log10(z / (2 * bar)))); v.push_back({t.loud.back(), k}); } std::sort(v.rbegin(), v.rend()); double e[10] = {}, all = 0; size_t use = std::min<size_t>(12, n); for (size_t j = 0; j < use; j++) { double q[10]; octaves(t.s, v[j * n / 2 / use].second * bar, (v[j * n / 2 / use].second + 1) * bar, q); for (int k = 0; k < 10; k++) { e[k] += q[k]; all += q[k]; } } for (int k = 0; k < 10; k++) t.have[k] = float(10 * std::log10(e[k] / all + 1e-9)); }

enum { CUT, THROW, STOP, STUT }; // how a part leaves: straight, into the hall, like a tape running down, or chopped finer and finer
struct Part { double at, len; const char* take; double from; float loud = -11; int out = CUT; float lp0 = 0, lp1 = 0, hp0 = 0, hp1 = 0; }; // film bar, length in bars, take, its bar, LUFS, exit, filters in Hz moving from the first to the second
struct Deck { size_t N; Stereo mus, hall; std::map<std::string, Take> T; explicit Deck(size_t n) : N(n), mus(n), hall(n) {}
  bool load() { for (auto& q : TAKES) { Take t; if (!readWav(dataDir() + "/music/" + q.name + ".wav", t.s)) { fprintf(stderr, "no take called %s\n", q.name); continue; } t.lead = q.lead; study(t); T[q.name] = std::move(t); } if (T.empty()) return false;
    float want[10] = {}; for (auto& [n, t] : T) for (int k = 0; k < 10; k++) want[k] += t.have[k] / T.size(); // seven recordings, one record: pull each take six tenths of the way to the average
    for (auto& [n, t] : T) { printf("  %-9s", n.c_str()); for (int k = 0; k < 10; k++) { float g = std::clamp((want[k] - t.have[k]) * .6f, -4.f, 4.f); printf(" %5.1f(%+.1f)", t.have[k], g); if (std::fabs(g) < .3f) continue; float f = 31.25f * float(1 << k); for (auto* v : {&t.s.L, &t.s.R}) { BQ b = k == 0 ? BQ::low(45, g) : k == 9 ? BQ::high(11000, g) : BQ::peak(f, 1.1f, g); for (float& x : *v) x = b(x); } } puts(""); BQ m = BQ::hp(110), o = BQ::hp(110); for (size_t i = 0; i < t.s.size(); i++) { float c = (t.s.L[i] + t.s.R[i]) * .5f, d = o(m((t.s.L[i] - t.s.R[i]) * .5f)); t.s.L[i] = c + d; t.s.R[i] = c - d; } } return true; } // and the bass in the middle
  void play(const Part& p) { auto it = T.find(p.take); if (it == T.end()) return; const Take& k = it->second; const long X = long(.010f * SR), PRE = long(.014f * SR); long a = std::lround(p.at * BAR * SR), n = std::lround(p.len * BAR * SR), beat = long(.4f * SR); double q = (p.from * BAR + k.lead) * SR - PRE; Stereo c(n + X), raw(n);
    auto rd = [&](const std::vector<float>& v, double i) { long j = long(std::floor(i)); float f = float(i - j); return j < 0 || j + 1 >= long(v.size()) ? 0.f : v[j] * (1 - f) + v[j + 1] * f; };
    for (long i = 0; i < n + X; i++) { double w = q; float g = 1; long left = n - i; if (p.out == STOP && left < beat) { float y = unit(1 - float(left) / beat); g = std::min(1.f, (1 - y) * 4); w = q; q += std::pow(1 - y, 1.4f); } else if (p.out == STUT && left < 2 * beat) { long r = 2 * beat - left, len = r < beat ? beat / 2 : r < beat * 3 / 2 ? beat / 4 : beat / 8; long base = 0, m = r % len; w = q - r + base + m; g = std::min(1.f, std::min(m, len - m) / (.0015f * SR)); q += 1; } else q += 1; c.L[i] = rd(k.s.L, w) * g; c.R[i] = rd(k.s.R, w) * g; }
    for (long i = 0; i < n; i++) { raw.L[i] = c.L[i]; raw.R[i] = c.R[i]; } float have = loudness(raw), g = dB(std::clamp(p.loud - have, -14.f, 14.f)); printf("  %6.2f +%-5g %-9s bar %-5g %6.1f LUFS, %+.1f dB\n", p.at, p.len, p.take, p.from, have, p.loud - have);
    SVF l, r, u, v; for (long i = 0; i < n + X; i++) { float x = unit(float(i) / n), e = std::min(1.f, float(i) / X), f = i < n ? 1.f : 1 - float(i - n) / X; float y = c.L[i], z = c.R[i]; if (p.lp0 > 0) { float fc = p.lp0 * std::pow(p.lp1 / p.lp0, x); l(y, fc, .9f); r(z, fc, .9f); y = l.lo; z = r.lo; } if (p.hp0 > 0) { float fc = p.hp0 * std::pow(p.hp1 / p.hp0, x); u(y, fc, .8f); v(z, fc, .8f); y = u.hi; z = v.hi; } float o = g * std::sin(e * 1.5708f) * std::sin(f * 1.5708f); y *= o; z *= o; mus.put(a - PRE + i, y, z); if (p.out == THROW && n - i < beat) { float t = unit(1 - float(n - i) / beat); hall.put(a - PRE + i, y * t * .55f, z * t * .55f); } } }
  void hush(double b0, double b1) { long a = std::lround(b0 * BAR * SR), b = std::lround(b1 * BAR * SR) - long(.014f * SR); for (long i = std::max(0L, a); i < std::min(b, long(N)); i++) { float g = std::max(0.f, 1 - (i - a) / (.010f * SR)); mus.L[i] *= g; mus.R[i] *= g; } }
  void swell(double b0, double b1, float d0, float d1) { long a = std::lround(b0 * BAR * SR), b = std::lround(b1 * BAR * SR); for (long i = std::max(0L, a); i < std::min(b, long(N)); i++) { float g = dB(lerp(d0, d1, float(i - a) / (b - a))); mus.L[i] *= g; mus.R[i] *= g; } }
  void slow(const Reel& R) { std::vector<float> u(N, 0.f); for (auto& s : R.scenes) if (!s.black) for (size_t i = 0; i < s.rate.size(); i++) { size_t a = size_t((s.t0 + i / double(CR)) * SR), b = std::min(N, a + size_t(SR / CR) + 1); float x = unit((.80f - s.rate[i]) / .45f); for (size_t j = a; j < b; j++) u[j] = x; } // when the picture slows down the track goes under water with it
    LP1 z(9); SVF l, r; HP1 hl(500), hr(500); for (size_t i = 0; i < N; i++) { float x = z(u[i]); if (x < .004f && u[i] <= 0) { l(mus.L[i], 18000, .8f); r(mus.R[i], 18000, .8f); continue; } float fc = 18000 * std::pow(420.f / 18000, x), m = unit(x * 8); hall.put(long(i), hl(mus.L[i]) * x * .30f, hr(mus.R[i]) * x * .30f); l(mus.L[i], fc, .8f + .5f * x); r(mus.R[i], fc, .8f + .5f * x); mus.L[i] = lerp(mus.L[i], l.lo, m); mus.R[i] = lerp(mus.R[i], r.lo, m); } }
};
}

void score(const Reel& R, Stereo& out) { Deck d(out.size()); if (!d.load()) { fprintf(stderr, "the takes are missing, the film stays without music\n"); return; } Synth s(out.size()); auto at = [](double b, double k = 0) { return Synth::at(b, k); };
  const std::vector<Part> P = {
    // the town asleep: the club is three streets away, and somebody keeps opening the door
    {0, 5.5, "street", 6, -14, CUT, 170, 520}, {5.5, .5, "street", 20, -9.5, CUT}, {6, 1.5, "street", 12, -13, CUT, 560, 1300}, {7.5, .5, "street", 26, -9.5, CUT}, {8, 1.5, "street", 14, -13, CUT, 1400, 9000}, {9.5, .5, "street", 30, -9.5, STUT},
    // the alley
    {10, 16, "street", 16, -10}, {26, 3, "street", 33, -12, STUT},
    // the market
    {29, 15, "techno", 16, -10, THROW},
    // the long street: half the speed, twice the weight
    {44, 8, "hybrid", 16, -9.5}, {52, 2, "hybrid", 30, -9.5, STOP},
    // the river, and the climb to the square
    {54, 10, "techno", 40, -10.5}, {64, 3, "rave", 13, -12, THROW},
    // the square: five of them
    {67, 20, "rave", 16, -9.5, THROW},
    // the arcade
    {87, 10, "techno", 20, -10, STOP},
    // the steps
    {97, 11, "hybrid", 40, -10, STUT},
    // the tunnel
    {108, 13, "hybrid", 20, -10, THROW},
    // the embankment, with two explosions in the middle of it
    {121, 7, "rave", 16, -9.5, CUT}, {128, 4, "rave", 12, -11, STUT}, {132, 7, "rave", 24, -9.5, STOP},
    // the roadblock
    {139, 7, "hybrid", 33, -14, CUT}, {146, 5, "rave", 11, -11, THROW}, {154, 6, "hybrid", 40, -9, THROW},
    // the hills
    {160, 16, "rave", 32, -9.5, THROW},
    {176, 11.5, "rave", 0, -13, CUT, 6000, 500}};
  for (auto& p : P) d.play(p);
  d.hush(28.75, 29); d.hush(66.75, 67); d.hush(150.75, 154); d.slow(R);
  for (double b : {5.5, 7.5, 9.5}) s.boom(at(b), .55f); for (double b : {10., 29., 44., 54., 67., 87., 97., 108., 121., 132., 139., 154., 160.}) s.boom(at(b), .8f);
  s.build(26, 28.75, .8f); s.build(64.5, 66.75, .8f); s.riser(at(42), at(44), .8f); s.riser(at(52), at(54), .7f); s.riser(at(85), at(87), .7f); s.riser(at(95), at(97), .7f); s.riser(at(106), at(108), .8f); s.riser(at(119), at(121), .8f); s.build(148.5, 150.75, .9f); s.falls(at(151), 4.5f, .9f); s.riser(at(158.5), at(160), .8f);
  for (auto& q : R.scenes) if (!q.black) for (size_t i = 1; i < q.rate.size(); i++) if (q.rate[i] < .62f && (q.rate[i - 1] >= .62f || i == 1)) { size_t j = i; float lo = 1; while (j < q.rate.size() && q.rate[j] < .62f) lo = std::min(lo, q.rate[j++]); double len = (j - i) / double(CR); if (len > .9) s.bend(q.t0 + i / double(CR), len, unit((.72f - lo) / .3f)); i = j; }
  // the bus: takes, hall and joins together, then a little glue
  Stereo fx(out.size()); s.finish(fx); Room hall(3.2f, 1.7f, 5200, .02f, 6); float e = 0, l, r; const float up = 1 - fall(.012f), dn = 1 - fall(.16f); for (size_t i = 0; i < out.size(); i++) { hall(d.hall.L[i], d.hall.R[i], l, r); float x = d.mus.L[i] + l * .8f + fx.L[i] * .62f, y = d.mus.R[i] + r * .8f + fx.R[i] * .62f, k = std::max(std::fabs(x), std::fabs(y)); e += (k - e) * (k > e ? up : dn); float g = e > .5f ? std::pow(e / .5f, -.45f) : 1; out.L[i] += std::tanh(x * g * 1.05f); out.R[i] += std::tanh(y * g * 1.05f); } }
