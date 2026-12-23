// post.cpp - lens and film: bloom, anamorphic streaks, flare ghosts, grade, grain, upscale.
#include "render.h"
using Img = std::vector<vec3>;
static vec3 at(const Img& a, int w, int h, float x, float y) { x = clampf(x, 0, w - 1.001f); y = clampf(y, 0, h - 1.001f); int i = int(x), j = int(y); float u = x - i, v = y - j; const vec3* p = &a[size_t(j) * w + i]; return mix(mix(p[0], p[1], u), mix(p[w], p[w + 1], u), v); }
static Img down(const Img& a, int w, int h, int& W, int& H) { W = std::max(2, w / 2); H = std::max(2, h / 2); Img r(size_t(W) * H); int ww = W; parfor(H, [&](int y) { for (int x = 0; x < ww; x++) { float fx = x * 2 + .5f, fy = y * 2 + .5f; r[size_t(y) * ww + x] = (at(a, w, h, fx, fy) * 4.f + at(a, w, h, fx - 1.5f, fy) + at(a, w, h, fx + 1.5f, fy) + at(a, w, h, fx, fy - 1.5f) + at(a, w, h, fx, fy + 1.5f)) / 8.f; } }, 8); return r; }
static vec3 filmic(vec3 c) { // ACES fit (Narkowicz/Hill style) with a soft desaturating shoulder
  auto m = [](vec3 v, const float k[9]) { return vec3(k[0] * v.x + k[1] * v.y + k[2] * v.z, k[3] * v.x + k[4] * v.y + k[5] * v.z, k[6] * v.x + k[7] * v.y + k[8] * v.z); };
  static const float A[9] = {.59719f, .35458f, .04823f, .07600f, .90834f, .01566f, .02840f, .13383f, .83777f}, B[9] = {1.60475f, -.53108f, -.07367f, -.10208f, 1.10813f, -.00605f, -.00327f, -.07276f, 1.07602f};
  c = m(c, A); vec3 a = c * (c + vec3(.0245786f)) - vec3(.000090537f), b = c * (c * .983729f + vec3(.4329510f)) + vec3(.238081f); return m(a / b, B);
}
static float enc(float c) { c = sat(c); return c <= .0031308f ? 12.92f * c : 1.055f * std::pow(c, 1 / 2.4f) - .055f; }
void postProcess(const Film& f, const Grade& g, int W, int H, std::vector<u8>& out) {
  int w = f.w, h = f.h; const Img& src = f.hdr; float ex = g.exposure;
  // Bright pass and mip-chain bloom.
  Img bp(src.size()); parfor(h, [&](int y) { for (int x = 0; x < w; x++) { vec3 c = src[size_t(y) * w + x] * ex; float m = maxc(c); c = vmin(c, vec3(60.f)); bp[size_t(y) * w + x] = c * (.15f + .85f * smooth(.8f, 2.6f, m)); } }, 8);
  std::vector<Img> lv; std::vector<std::pair<int, int>> sz; { Img cur = std::move(bp); int cw = w, ch = h; for (int i = 0; i < 6; i++) { int nw, nh; cur = down(cur, cw, ch, nw, nh); cw = nw; ch = nh; lv.push_back(cur); sz.push_back({cw, ch}); } }
  for (int i = int(lv.size()) - 2; i >= 0; i--) { auto [cw, ch] = sz[i]; auto [pw, ph] = sz[i + 1]; Img& a = lv[i]; const Img& b = lv[i + 1]; int cw2 = cw, ch2 = ch, pw2 = pw, ph2 = ph; parfor(ch2, [&](int y) { for (int x = 0; x < cw2; x++) { float u = (x + .5f) * pw2 / cw2 - .5f, v = (y + .5f) * ph2 / ch2 - .5f; a[size_t(y) * cw2 + x] = a[size_t(y) * cw2 + x] * .55f + (at(b, pw2, ph2, u - .5f, v - .5f) + at(b, pw2, ph2, u + .5f, v - .5f) + at(b, pw2, ph2, u - .5f, v + .5f) + at(b, pw2, ph2, u + .5f, v + .5f)) * .25f; } }, 8); }
  // Horizontal anamorphic streak from very hot pixels at quarter resolution.
  int sw = std::max(8, w / 4), sh = std::max(8, h / 4); Img st(size_t(sw) * sh, vec3(0.f)); if (g.streak > 0) { parfor(sh, [&](int y) { static thread_local std::vector<vec3> r; r.assign(sw, vec3(0.f)); for (int x = 0; x < sw; x++) for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) { vec3 c = src[size_t(std::min(h - 1, y * 4 + j)) * w + std::min(w - 1, x * 4 + i)] * ex; float m = maxc(c); if (m > 5) r[x] += vmin(c, vec3(80.f)) * ((m - 5) / m / 16.f); }
      vec3 a(0.f), b(0.f); vec3* o = &st[size_t(y) * sw]; for (int x = 0; x < sw; x++) { a = a * .965f + r[x] * .035f; o[x] += a; } for (int x = sw - 1; x >= 0; x--) { b = b * .965f + r[x] * .035f; o[x] += b; } }, 4); }
  out.resize(size_t(W) * H * 3); float sun = g.sunScreen.z; vec2 sp{g.sunScreen.x, g.sunScreen.y}; float asp = float(W) / H;
  parfor(H, [&](int Y) { Rng r((u64(g.seed) << 20) + Y); static thread_local std::vector<float> gr; gr.resize(W + 4); 
    for (int X = 0; X < W; X++) {
      float u = (X + .5f) / W, v = (Y + .5f) / H, dx = u - .5f, dy = v - .5f; float r2 = dx * dx * asp * asp * .25f + dy * dy; auto S = [&](float k, int c) { float su = (.5f + dx * k) * w - .5f, sv = (.5f + dy * k) * h - .5f; // Catmull-Rom upsample
        int ix = int(std::floor(su)), iy = int(std::floor(sv)); float a = su - ix, b = sv - iy; auto W4 = [](float t, float* q) { q[0] = t * (-.5f + t * (1 - .5f * t)); q[1] = 1 + t * t * (-2.5f + 1.5f * t); q[2] = t * (.5f + t * (2 - 1.5f * t)); q[3] = t * t * (-.5f + .5f * t); }; float wx[4], wy[4]; W4(a, wx); W4(b, wy); float s = 0, mn = 1e30f, mx = -1e30f; for (int j = 0; j < 4; j++) { int yy = std::clamp(iy - 1 + j, 0, h - 1); float q = 0; for (int i = 0; i < 4; i++) { float t = std::min(src[size_t(yy) * w + std::clamp(ix - 1 + i, 0, w - 1)][c], 200.f); q += t * wx[i]; if (i > 0 && i < 3 && j > 0 && j < 3) { mn = std::min(mn, t); mx = std::max(mx, t); } } s += q * wy[j]; } float e = (mx - mn) * .12f; return clampf(s, mn - e, mx + e); };
      float ca = g.ca * r2 * 4; vec3 c{S(1 - ca, 0), S(1, 1), S(1 + ca, 2)}; c = vmax(c, vec3(0.f)) * ex;
      vec3 bl = at(lv[0], sz[0].first, sz[0].second, u * sz[0].first - .5f, v * sz[0].second - .5f) * .28f; c = mix(c, bl, g.bloom); vec3 sk = at(st, sw, sh, u * sw - .5f, v * sh - .5f); c += sk * vec3(.35f, .62f, 1.f) * (g.streak * .5f);
      if (sun > 0 && g.ghosts > 0) { vec2 d{(u - sp.x) * asp, v - sp.y}; float q = len(d); c += vec3(1.f, .72f, .42f) * (sun * g.ghosts * (.10f * std::exp(-q * 3.2f) + .28f * std::exp(-q * 14.f))); c += vec3(.35f, .6f, 1.f) * (sun * g.ghosts * .07f * std::exp(-std::fabs(d.y) * 90.f) * std::exp(-std::fabs(d.x) * 1.3f));
        static const float GP[5][3] = {{-.35f, .045f, .05f}, {-.62f, .02f, .07f}, {-1.05f, .10f, .025f}, {-1.4f, .05f, .035f}, {.45f, .03f, .035f}}; for (auto& k : GP) { vec2 c0{.5f + (sp.x - .5f) * k[0], .5f + (sp.y - .5f) * k[0]}; vec2 e{(u - c0.x) * asp, v - c0.y}; float z = len(e); float ring = smooth(k[1], k[1] * .82f, z) * (.45f + .55f * smooth(k[1] * .4f, k[1], z)); c += mix(vec3(.9f, .55f, .25f), vec3(.3f, .8f, .7f), sat(-k[0])) * (ring * k[2] * sun * g.ghosts); } }
      c = c * (1 - g.vignette * smooth(.12f, .75f, r2 * 1.9f)); c = c * g.gain; if (g.flash > 0) c += vec3(1.f, .85f, .65f) * g.flash;
      c = filmic(c * 1.12f); c = {std::max(0.f, c.x), std::max(0.f, c.y), std::max(0.f, c.z)}; c = {enc(c.x), enc(c.y), enc(c.z)};
      float l = lum(c); vec3 q = vec3(l) + (c - vec3(l)) * g.sat; vec3 sh = vec3(-.022f, .004f, .026f) * g.teal, hi = vec3(.030f, .008f, -.030f) * g.teal; float ws = sqr(1 - sat(l * 1.7f)), wh = smooth(.35f, .9f, l); q += sh * (ws * smooth(0, .12f, l)) + hi * wh;
      auto con = [&](float x) { float p = .40f; x = sat(x); return sat(x < p ? p * std::pow(x / p, g.contrast) : 1 - (1 - p) * std::pow((1 - x) / (1 - p), g.contrast)); }; q = {con(q.x), con(q.y), con(q.z)};
      float n = (r.f() + r.f() + r.f() - 1.5f); gr[X] = n; float gn = X ? (n * .72f + gr[X - 1] * .5f) : n; float ga = g.grain * (.55f + .9f * (1 - std::fabs(2 * l - .9f))) * .8f; q += vec3(gn * ga) + vec3((r.f() - .5f), (r.f() - .5f), (r.f() - .5f)) * (ga * .28f); q = q * g.fade;
      u8* o = &out[3 * (size_t(Y) * W + X)]; for (int k = 0; k < 3; k++) o[k] = u8(sat(q[k]) * 255.f + r.f()); } }, 4);
}
