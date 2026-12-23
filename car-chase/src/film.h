// film.h - shots, looks and the frame builder.
#pragma once
#include "sim.h"
struct Look { const char* sky = "qwantani_late_afternoon_puresky"; float sunYaw = 0, sunEl = 24, sunScale = 1, skyGain = 1, wet = .42f, haze = .0012f, hazeH = 45, key = .17f, ev = 1, lens = .005f, warm = 0, contrast = 1.1f, sat = 1.05f; bool night = false; float lock = 0, cap = 3.4f; }; // cap: exposure ceiling, so black paint filling the frame can't blow out the street; sunYaw: world bearing of the sun, 0 = -Z, 90 = +X
struct Shot { std::string id; int set = 0; float dur = 2.2f; Look look; std::function<void(Sim&)> build; std::function<CamKey(Sim&, float, float)> cam; Curve rate{1.f}; float pre = 1.2f, shake = .25f, bump = 1; std::function<void(Sim&, float, Grade&)> grade; bool props = true; std::string title; int reuse = 4; bool black = false; std::function<void(Sim&, float, float, std::vector<Inst>&, std::vector<std::unique_ptr<Model>>&)> extra; };
std::vector<Shot> shotList();
Town& theSet(int k);
CamKey aim(vec3 p, vec3 target, float fov, float roll = 0);
constexpr float FPS = 24, SHUTTER = .5f;
void drawTitle(std::vector<u8>& rgb, int W, int H, const std::string& spec, float t, float dur); // text cards, burnt in after the grade
