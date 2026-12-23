#include "texture.h"
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <turbojpeg.h>
#include <mutex>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_JPEG_DUMMY
#include <stb/stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb/stb_image_write.h>

const SampleTable gSamples;
std::vector<std::unique_ptr<Tex>> gTex;
static std::mutex gTexMx; static std::unordered_map<std::string, int> gTexIdx;
std::string dataDir() { const char* e = getenv("CHASE_DATA"); return e ? e : "data"; }

static bool decode(const u8* b, size_t n, int& w, int& h, std::vector<u8>& out) {
  if (n > 3 && b[0] == 0xFF && b[1] == 0xD8) {
    tjhandle tj = tjInitDecompress(); int ss, cs;
    if (tjDecompressHeader3(tj, b, n, &w, &h, &ss, &cs) == 0 && cs != TJCS_CMYK && cs != TJCS_YCCK) {
      out.resize(size_t(w) * h * 4); int r = tjDecompress2(tj, b, n, out.data(), w, 0, h, TJPF_RGBA, TJFLAG_FASTDCT);
      if (r == 0 || tjGetErrorCode(tj) == TJERR_WARNING) { tjDestroy(tj); return true; }
    }
    tjDestroy(tj);
  }
  int c; u8* p = stbi_load_from_memory(b, int(n), &w, &h, &c, 4); if (!p) return false;
  out.assign(p, p + size_t(w) * h * 4); stbi_image_free(p); return true;
}
static std::vector<u8> halve(const std::vector<u8>& s, int w, int h) {
  int W = std::max(1, w / 2), H = std::max(1, h / 2); std::vector<u8> d(size_t(W) * H * 4);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) for (int c = 0; c < 4; c++) {
    int x0 = std::min(x * 2, w - 1), x1 = std::min(x * 2 + 1, w - 1), y0 = std::min(y * 2, h - 1), y1 = std::min(y * 2 + 1, h - 1);
    d[4 * (size_t(y) * W + x) + c] = u8((s[4 * (size_t(y0) * w + x0) + c] + s[4 * (size_t(y0) * w + x1) + c] + s[4 * (size_t(y1) * w + x0) + c] + s[4 * (size_t(y1) * w + x1) + c] + 2) >> 2);
  }
  return d;
}
static void buildMips(Tex& t, int w, int h, std::vector<u8> px, int maxRes) {
  while (std::max(w, h) > maxRes) { px = halve(px, w, h); w = std::max(1, w / 2); h = std::max(1, h / 2); }
  t.w = w; t.h = h; t.levels = 0; t.own.clear(); u32 o = 0;
  for (;;) { t.off[t.levels++] = o; t.own.insert(t.own.end(), px.begin(), px.end()); o += u32(w) * h; if ((w == 1 && h == 1) || t.levels == 16) break; px = halve(px, w, h); w = std::max(1, w / 2); h = std::max(1, h / 2); }
  t.data = t.own.data();
}
struct CacheHdr { u32 magic, w, h, levels; u32 off[16]; };
static bool mapCache(const std::string& f, Tex& t) {
  int fd = open(f.c_str(), O_RDONLY); if (fd < 0) return false; struct stat st; fstat(fd, &st);
  if (st.st_size < (long)sizeof(CacheHdr)) { close(fd); return false; }
  void* m = mmap(nullptr, st.st_size, PROT_READ, MAP_SHARED, fd, 0); close(fd); if (m == MAP_FAILED) return false;
  auto* h = (const CacheHdr*)m; if (h->magic != 0x43544558) { munmap(m, st.st_size); return false; }
  t.w = h->w; t.h = h->h; t.levels = h->levels; for (int i = 0; i < 16; i++) t.off[i] = h->off[i]; t.data = (const u8*)m + sizeof(CacheHdr); return true;
}
static int addTex(std::unique_ptr<Tex> t, const std::string& key) { std::lock_guard<std::mutex> l(gTexMx); auto it = gTexIdx.find(key); if (it != gTexIdx.end()) return it->second; if (gTex.capacity() < 8192) gTex.reserve(8192); gTex.push_back(std::move(t)); return gTexIdx[key] = int(gTex.size()) - 1; }

int texFromMemory(const std::string& key0, const u8* bytes, size_t n, bool srgb, int maxRes) {
  std::string key = key0 + (srgb ? "|s|" : "|l|") + std::to_string(maxRes);
  { std::lock_guard<std::mutex> l(gTexMx); auto it = gTexIdx.find(key); if (it != gTexIdx.end()) return it->second; }
  u64 h = 1469598103934665603ULL; for (char c : key) h = (h ^ u8(c)) * 1099511628211ULL; h ^= hash64(n);
  char f[64]; snprintf(f, 64, "/cache/%016llx.ctex", (unsigned long long)h); std::string cf = dataDir() + f;
  auto t = std::make_unique<Tex>(); t->srgb = srgb; t->name = key0;
  if (!mapCache(cf, *t)) {
    int w, hh; std::vector<u8> px; if (!decode(bytes, n, w, hh, px)) { fprintf(stderr, "texture decode failed: %s\n", key0.c_str()); return -1; }
    buildMips(*t, w, hh, std::move(px), maxRes);
    CacheHdr hd{0x43544558, u32(t->w), u32(t->h), u32(t->levels), {}}; for (int i = 0; i < 16; i++) hd.off[i] = t->off[i];
    std::string tmp = cf + "." + std::to_string(getpid()) + "." + std::to_string(size_t(t.get())); if (FILE* o = fopen(tmp.c_str(), "wb")) { fwrite(&hd, sizeof hd, 1, o); fwrite(t->own.data(), 1, t->own.size(), o); fclose(o); rename(tmp.c_str(), cf.c_str()); Tex m; m.srgb = srgb; m.name = key0; if (mapCache(cf, m)) { *t = std::move(m); } }
  }
  return addTex(std::move(t), key);
}
static bool readAll(const std::string& p, std::vector<u8>& b) { FILE* f = fopen(p.c_str(), "rb"); if (!f) return false; fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); b.resize(n); size_t r = fread(b.data(), 1, n, f); fclose(f); return long(r) == n; }
int texFromFile(const std::string& path, bool srgb, int maxRes) {
  std::string key = path + (srgb ? "|s|" : "|l|") + std::to_string(maxRes);
  { std::lock_guard<std::mutex> l(gTexMx); auto it = gTexIdx.find(key); if (it != gTexIdx.end()) return it->second; }
  std::vector<u8> b; if (!readAll(path, b)) { fprintf(stderr, "missing texture %s\n", path.c_str()); return -1; }
  return texFromMemory(path, b.data(), b.size(), srgb, maxRes);
}
int texFromPixels(const std::string& name, int w, int h, std::vector<u8> rgba, bool srgb) { auto t = std::make_unique<Tex>(); t->srgb = srgb; t->name = name; buildMips(*t, w, h, std::move(rgba), 1 << 14); return addTex(std::move(t), name + "|px"); }
bool writePNG(const std::string& p, int w, int h, const u8* rgb) { stbi_write_png_compression_level = 4; return stbi_write_png(p.c_str(), w, h, 3, rgb, w * 3) != 0; }
bool loadHDR(const std::string& p, int& w, int& h, std::vector<float>& rgb) { int c; float* f = stbi_loadf(p.c_str(), &w, &h, &c, 3); if (!f) return false; rgb.assign(f, f + size_t(w) * h * 3); stbi_image_free(f); return true; }
bool loadImage8(const std::string& p, int& w, int& h, std::vector<u8>& out) { std::vector<u8> b; return readAll(p, b) && decode(b.data(), b.size(), w, h, out); }
