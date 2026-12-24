// film.h - shots, looks and the frame builder.
#pragma once
#include "sim.h"
struct Look { const char* sky = "qwantani_late_afternoon_puresky"; float sunYaw = 0, sunEl = 24, sunScale = 1, skyGain = 1, wet = .42f, haze = .0008f, hazeH = 45, key = .205f, ev = 1, lens = .005f, warm = 0, contrast = 1.17f, sat = 1.24f, glass = 1e9f, glassN = 1; /* when water hits the front of the lens, and how much of it */ bool night = false; float lock = 0, cap = 4.6f; }; // cap: exposure ceiling, so black paint filling the frame can't blow out the street; sunYaw: world bearing of the sun, 0 = -Z, 90 = +X
struct RigLamp { int car; vec3 p, to; float I; }; // a small lamp bolted to a car next to the camera, in that car's space
struct Shot { std::string id; int set = 0; float dur = 2.2f; Look look; std::function<void(Sim&)> build; std::function<CamKey(Sim&, float, float)> cam; Curve rate{1.f}; float from = 0, /* world time of the first frame, for a second camera on the same action */ pre = 1.2f, shake = 1, bump = 1, op = 1, comp = 1, at = 0; Curve tilt{0.f}; /* shake, bump, op, comp: how much of the rig's usual tremble, knocks, operator's lag and free framing this shot gets; tilt: Dutch angle in degrees */ std::function<void(Sim&, float, Grade&)> grade; bool props = true; std::string title; int reuse = 4; bool black = false; vec4 hide{0, 0, 0, 0}; /* x0, z0, x1, z1: set pieces struck for this shot */ std::vector<RigLamp> rig; std::function<void(Sim&, float, float, std::vector<Inst>&, std::vector<std::unique_ptr<Model>>&)> extra; };
struct Clock { std::vector<float> c{0}; float r0, t0; Clock(const Shot& s) : r0(s.rate.at(0)), t0(s.from) { for (int i = 0; i < int(s.dur * 480) + 480; i++) c.push_back(c.back() + s.rate.at((i + .5f) / 480) / 480); } // film time <-> world time, the two part ways in slow motion
  float world(float f) const { if (f <= 0) return t0 + f * r0; float x = f * 480; int i = std::min(int(x), int(c.size()) - 2); return t0 + mix(c[i], c[i + 1], x - i); } float film(float w) const { w -= t0; if (w <= 0) return w / r0; size_t i = std::upper_bound(c.begin(), c.end(), w) - c.begin(); if (i >= c.size()) return (c.size() - 1) / 480.f; return (i - 1 + (w - c[i - 1]) / std::max(1e-9f, c[i] - c[i - 1])) / 480; } };
enum { R_HAND, R_ARM, R_MOUNT, R_DRONE, R_LOCKED, R_CRANE };
struct CamTrack { float f0 = 0, rate = 120; std::vector<CamKey> k; CamKey at(float f) const; };
CamTrack operate(const Shot& s, Sim& S, const std::function<float(float)>& world); // camera.cpp: puts a crew behind the storyboard camera
std::vector<Shot> shotList();
Town& theSet(int k);
CamKey aim(vec3 p, vec3 target, float fov, float roll = 0);
constexpr float FPS = 24, SHUTTER = .5f;
void drawTitle(std::vector<u8>& rgb, int W, int H, const std::string& spec, float t, float dur); // text cards, burnt in after the grade
