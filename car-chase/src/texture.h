// texture.h - 8-bit RGBA textures with mip chains and a memory-mapped disk cache.
#pragma once
#include "core.h"
struct Tex {
  int w = 0, h = 0, levels = 0; bool srgb = false; const u8* data = nullptr; std::array<u32, 16> off{};
  std::vector<u8> own; std::string name;
};
extern std::vector<std::unique_ptr<Tex>> gTex;
int texFromFile(const std::string& path, bool srgb, int maxRes = 2048);
int texFromMemory(const std::string& key, const u8* bytes, size_t n, bool srgb, int maxRes = 2048);
int texFromPixels(const std::string& name, int w, int h, std::vector<u8> rgba, bool srgb);

inline float srgb2lin(float c) { return c * (c * (c * 0.305306011f + 0.682171111f) + 0.012522878f); }
// Bilinear fetch from one mip; the caller dithers lod so mips blend across samples.
inline vec4 texFetch(const Tex& t, float u, float v, int lv) {
  lv = lv < 0 ? 0 : (lv >= t.levels ? t.levels - 1 : lv);
  int w = std::max(1, t.w >> lv), h = std::max(1, t.h >> lv); const u8* d = t.data + size_t(t.off[lv]) * 4;
  u -= std::floor(u); v -= std::floor(v);
  float x = u * w - .5f, y = v * h - .5f; float fx = std::floor(x), fy = std::floor(y); int x0 = int(fx), y0 = int(fy); float a = x - fx, b = y - fy;
  int x1 = x0 + 1, y1 = y0 + 1; if (x0 < 0) x0 += w; if (y0 < 0) y0 += h; if (x1 >= w) x1 -= w; if (y1 >= h) y1 -= h;
  x0 = std::min(x0, w - 1); y0 = std::min(y0, h - 1); x1 = std::max(0, std::min(x1, w - 1)); y1 = std::max(0, std::min(y1, h - 1));
  const u8 *p = d + 4 * (size_t(y0) * w + x0), *q = d + 4 * (size_t(y0) * w + x1), *r = d + 4 * (size_t(y1) * w + x0), *s = d + 4 * (size_t(y1) * w + x1);
  float w0 = (1 - a) * (1 - b) / 255.f, w1 = a * (1 - b) / 255.f, w2 = (1 - a) * b / 255.f, w3 = a * b / 255.f;
  return {p[0] * w0 + q[0] * w1 + r[0] * w2 + s[0] * w3, p[1] * w0 + q[1] * w1 + r[1] * w2 + s[1] * w3, p[2] * w0 + q[2] * w1 + r[2] * w2 + s[2] * w3, p[3] * w0 + q[3] * w1 + r[3] * w2 + s[3] * w3};
}
inline vec4 texSample(int id, vec2 uv, float lod, float dither) {
  const Tex& t = *gTex[id]; vec4 c = texFetch(t, uv.x, uv.y, int(std::floor(std::max(0.f, lod + dither))));
  if (t.srgb) { c.x = srgb2lin(c.x); c.y = srgb2lin(c.y); c.z = srgb2lin(c.z); } return c;
}
bool writePNG(const std::string& path, int w, int h, const u8* rgb);
bool loadHDR(const std::string& path, int& w, int& h, std::vector<float>& rgb);
bool loadImage8(const std::string& path, int& w, int& h, std::vector<u8>& rgba);
