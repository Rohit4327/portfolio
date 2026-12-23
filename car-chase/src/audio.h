// audio.h - what the picture hands over to the sound department.
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
constexpr int CR = 240; // control steps per second of film
enum { V_HERO, V_SUV, V_SEDAN, V_EVOQUE, V_BIKE, V_OTHER };
struct Wheels { int kind = 0; std::vector<std::array<float, 3>> p; std::vector<float> rpm, thr, brk, slip, v, air, dead, back; }; // p: position as heard from the camera, x right, y up, -z ahead
struct Hit { float t; int type; float k, rate; std::array<float, 3> p; };
struct Scene { std::string id; int set = 0; bool black = false; float t0 = 0, dur = 0; std::vector<float> rate, up; std::vector<Wheels> cars; std::vector<Hit> hits; };
struct Reel { float dur = 0; std::vector<Scene> scenes; bool save(const std::string& f) const; bool load(const std::string& f); };
