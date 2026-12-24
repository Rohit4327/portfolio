// film.h - shots, looks and the frame builder.
#pragma once
#include "sim.h"
struct Look { const char* sky = "qwantani_late_afternoon_puresky"; float sunYaw = 0, sunEl = 24, sunScale = 1, skyGain = 1, wet = .42f, haze = .0012f, hazeH = 45, key = .17f, ev = 1, lens = .005f, warm = 0, contrast = 1.1f, sat = 1.05f; bool night = false; float lock = 0, cap = 3.4f; }; // cap: exposure ceiling, so black paint filling the frame can't blow out the street; sunYaw: world bearing of the sun, 0 = -Z, 90 = +X
struct RigLamp { int car; vec3 p, to; float I; }; // a small lamp bolted to a car next to the camera, in that car's space
struct Shot { std::string id; int set = 0; float dur = 2.2f; Look look; std::function<void(Sim&)> build; std::function<CamKey(Sim&, float, float)> cam; Curve rate{1.f}; float pre = 1.2f, shake = .25f, bump = 1; std::function<void(Sim&, float, Grade&)> grade; bool props = true; std::string title; int reuse = 4; bool black = false; vec4 hide{0, 0, 0, 0}; /* x0, z0, x1, z1: set pieces struck for this shot */ std::vector<RigLamp> rig; std::function<void(Sim&, float, float, std::vector<Inst>&, std::vector<std::unique_ptr<Model>>&)> extra; };
struct Clock { std::vector<float> c{0}; float r0; Clock(const Shot& s) : r0(s.rate.at(0)) { for (int i = 0; i < int(s.dur * 480) + 480; i++) c.push_back(c.back() + s.rate.at((i + .5f) / 480) / 480); } // film time <-> world time, the two part ways in slow motion
  float world(float f) const { if (f <= 0) return f * r0; float x = f * 480; int i = std::min(int(x), int(c.size()) - 2); return mix(c[i], c[i + 1], x - i); } float film(float w) const { if (w <= 0) return w / r0; size_t i = std::upper_bound(c.begin(), c.end(), w) - c.begin(); if (i >= c.size()) return (c.size() - 1) / 480.f; return (i - 1 + (w - c[i - 1]) / std::max(1e-9f, c[i] - c[i - 1])) / 480; } };
std::vector<Shot> shotList();
Town& theSet(int k);
CamKey aim(vec3 p, vec3 target, float fov, float roll = 0);
constexpr float FPS = 24, SHUTTER = .5f;
void drawTitle(std::vector<u8>& rgb, int W, int H, const std::string& spec, float t, float dur); // text cards, burnt in after the grade
