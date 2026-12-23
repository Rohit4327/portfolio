// audio.cpp - reading and writing the notes taken while replaying the film.
#include "audio.h"
#include <cstdio>
namespace { struct IO { FILE* f; bool w, ok = true; void raw(void* p, size_t n) { if (n) ok &= (w ? fwrite(p, 1, n, f) : fread(p, 1, n, f)) == n; } template <class T> void pod(T& x) { raw(&x, sizeof(T)); }
  template <class T> void vec(std::vector<T>& v) { uint32_t n = uint32_t(v.size()); pod(n); if (!ok || n > 100000000) { ok = false; return; } v.resize(n); raw(v.data(), n * sizeof(T)); } void str(std::string& s) { uint32_t n = uint32_t(s.size()); pod(n); if (!ok || n > 1000) { ok = false; return; } s.resize(n); raw(s.data(), n); } };
void reel(IO& q, Reel& R) { q.pod(R.dur); uint32_t n = uint32_t(R.scenes.size()); q.pod(n); if (n > 10000) { q.ok = false; return; } R.scenes.resize(n); for (auto& s : R.scenes) { q.str(s.id); q.pod(s.set); q.pod(s.black); q.pod(s.t0); q.pod(s.dur); q.vec(s.rate); q.vec(s.up); q.vec(s.hits); uint32_t m = uint32_t(s.cars.size()); q.pod(m); if (!q.ok || m > 100) { q.ok = false; return; } s.cars.resize(m); for (auto& c : s.cars) { q.pod(c.kind); q.vec(c.p); for (auto* v : {&c.rpm, &c.thr, &c.brk, &c.slip, &c.v, &c.air, &c.dead, &c.back}) q.vec(*v); } } } }
bool Reel::save(const std::string& f) const { FILE* h = fopen(f.c_str(), "wb"); if (!h) return false; IO q{h, true}; reel(q, const_cast<Reel&>(*this)); return fclose(h) == 0 && q.ok; }
bool Reel::load(const std::string& f) { FILE* h = fopen(f.c_str(), "rb"); if (!h) return false; IO q{h, false}; reel(q, *this); fclose(h); return q.ok; }
