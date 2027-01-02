#include "efb_raster.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace dh8d {
namespace efb {
namespace raster {

namespace {

int g_w = 0, g_h = 0;
std::vector<unsigned char> g_fb;      // device pixels, row 0 = y 0 of the draw calls
std::vector<unsigned char> g_top;     // row 0 = top of the tablet

struct Tex { int type = 0, w = 0, h = 0; std::vector<unsigned char> px; };
std::vector<Tex> g_tex;

Tex *tex_of(int id) {
  if (id <= 0) return nullptr;
  if (id >= (int)g_tex.size()) g_tex.resize((size_t)id + 1);
  return &g_tex[(size_t)id];
}

float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

void blend(int x, int y, float r, float g, float b, float a) {
  if ((unsigned)x >= (unsigned)g_w || (unsigned)y >= (unsigned)g_h || a <= 0.001f) return;
  unsigned char *d = &g_fb[((size_t)y * g_w + x) * 4];
  const float ia = 1.f - a;
  d[0] = (unsigned char)clampf(r * a * 255.f + d[0] * ia + 0.5f, 0, 255);
  d[1] = (unsigned char)clampf(g * a * 255.f + d[1] * ia + 0.5f, 0, 255);
  d[2] = (unsigned char)clampf(b * a * 255.f + d[2] * ia + 0.5f, 0, 255);
  d[3] = (unsigned char)clampf(a * 255.f + d[3] * ia + 0.5f, 0, 255);
}

bool scissor_ok(const Scissor &sc, float x, float y) {
  if (sc.extent[0] <= 0.f || sc.extent[1] <= 0.f) return true;
  // Axis-aligned scissor is the common tablet clip. A rotated scissor is treated as its extent box.
  const float cx = sc.xform[4], cy = sc.xform[5];
  return std::fabs(x - cx) <= sc.extent[0] + 0.5f && std::fabs(y - cy) <= sc.extent[1] + 0.5f;
}

void sample_tex(const Tex &t, float u, float v, float out[4]) {
  if (t.w <= 0 || t.h <= 0 || t.px.empty()) { out[0] = out[1] = out[2] = out[3] = 0; return; }
  u = u - std::floor(u); v = v - std::floor(v);
  int x = (int)(u * t.w); if (x >= t.w) x = t.w - 1; if (x < 0) x = 0;
  int y = (int)(v * t.h); if (y >= t.h) y = t.h - 1; if (y < 0) y = 0;
  const unsigned char *p = &t.px[((size_t)y * t.w + x) * 4];
  out[0] = p[0] / 255.f; out[1] = p[1] / 255.f; out[2] = p[2] / 255.f; out[3] = p[3] / 255.f;
}

void paint_at(const Paint &p, float x, float y, float u, float v, float out[4]) {
  if (p.image > 0) {
    Tex *t = tex_of(p.image);
    if (t && !t->px.empty()) {
      // Image paints carry texture coordinates on the vertices. Fall back to the paint box when they are unused.
      float uu = u, vv = v;
      if (uu == 0.f && vv == 0.f && p.extent[0] > 0.f && p.extent[1] > 0.f) {
        uu = (x - p.xform[4]) / p.extent[0];
        vv = (y - p.xform[5]) / p.extent[1];
      }
      sample_tex(*t, uu, vv, out);
      out[0] *= p.inner[0]; out[1] *= p.inner[1]; out[2] *= p.inner[2]; out[3] *= p.inner[3];
      return;
    }
  }
  out[0] = p.inner[0]; out[1] = p.inner[1]; out[2] = p.inner[2]; out[3] = p.inner[3];
}

void tri(const Paint &p, const Scissor &sc, const Vertex &a, const Vertex &b, const Vertex &c) {
  const float minx = std::floor(std::min(a.x, std::min(b.x, c.x)));
  const float maxx = std::ceil(std::max(a.x, std::max(b.x, c.x)));
  const float miny = std::floor(std::min(a.y, std::min(b.y, c.y)));
  const float maxy = std::ceil(std::max(a.y, std::max(b.y, c.y)));
  const float den = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
  if (std::fabs(den) < 1e-6f) return;
  const int x0 = (int)std::max(0.f, minx), x1 = (int)std::min((float)g_w - 1, maxx);
  const int y0 = (int)std::max(0.f, miny), y1 = (int)std::min((float)g_h - 1, maxy);
  for (int y = y0; y <= y1; y++) {
    for (int x = x0; x <= x1; x++) {
      const float px = x + 0.5f, py = y + 0.5f;
      if (!scissor_ok(sc, px, py)) continue;
      const float w0 = ((b.y - c.y) * (px - c.x) + (c.x - b.x) * (py - c.y)) / den;
      const float w1 = ((c.y - a.y) * (px - c.x) + (a.x - c.x) * (py - c.y)) / den;
      const float w2 = 1.f - w0 - w1;
      if (w0 < -0.001f || w1 < -0.001f || w2 < -0.001f) continue;
      float col[4];
      paint_at(p, px, py, a.u * w0 + b.u * w1 + c.u * w2, a.v * w0 + b.v * w1 + c.v * w2, col);
      blend(x, y, col[0], col[1], col[2], col[3]);
    }
  }
}

void fan(const Paint &p, const Scissor &sc, const Vertex *v, int n) {
  if (!v || n < 3) return;
  for (int i = 1; i + 1 < n; i++) tri(p, sc, v[0], v[i], v[i + 1]);
}

void strip(const Paint &p, const Scissor &sc, const Vertex *v, int n) {
  if (!v || n < 3) return;
  for (int i = 0; i + 2 < n; i++) {
    if (i & 1) tri(p, sc, v[i + 1], v[i], v[i + 2]);
    else tri(p, sc, v[i], v[i + 1], v[i + 2]);
  }
}

void poly_fill(const Paint &p, const Scissor &sc, const Vertex *v, int n) {
  if (!v || n < 3) return;
  float miny = v[0].y, maxy = v[0].y;
  for (int i = 1; i < n; i++) { miny = std::min(miny, v[i].y); maxy = std::max(maxy, v[i].y); }
  const int y0 = (int)std::max(0.f, std::floor(miny)), y1 = (int)std::min((float)g_h - 1, std::ceil(maxy));
  std::vector<float> xs;
  for (int y = y0; y <= y1; y++) {
    const float py = y + 0.5f;
    xs.clear();
    for (int i = 0, j = n - 1; i < n; j = i++) {
      const float yA = v[j].y, yB = v[i].y;
      if ((yA <= py && yB > py) || (yB <= py && yA > py)) {
        const float t = (py - yA) / (yB - yA);
        xs.push_back(v[j].x + t * (v[i].x - v[j].x));
      }
    }
    std::sort(xs.begin(), xs.end());
    for (size_t k = 0; k + 1 < xs.size(); k += 2) {
      int xa = (int)std::ceil(xs[k] - 0.5f), xb = (int)std::floor(xs[k + 1] - 0.5f);
      if (xa < 0) xa = 0;
      if (xb >= g_w) xb = g_w - 1;
      for (int x = xa; x <= xb; x++) {
        if (!scissor_ok(sc, x + 0.5f, py)) continue;
        float col[4];
        paint_at(p, x + 0.5f, py, 0, 0, col);
        blend(x, y, col[0], col[1], col[2], col[3]);
      }
    }
  }
}

// ---- baseline JPEG, 4:4:4 ------------------------------------------------------------------------------------------------
const unsigned char kZig[64] = {
  0,1,8,16,9,2,3,10,17,24,32,25,18,11,4,5,12,19,26,33,40,48,41,34,27,20,13,6,7,14,21,28,
  35,42,49,56,57,50,43,36,29,22,15,23,30,37,44,51,58,59,52,45,38,31,39,46,53,60,61,54,47,55,62,63};
const unsigned char kQY[64] = {
  16,11,10,16,24,40,51,61,12,12,14,19,26,58,60,55,14,13,16,24,40,57,69,56,14,17,22,29,51,87,80,62,
  18,22,37,56,68,109,103,77,24,35,55,64,81,104,113,92,49,64,78,87,103,121,120,101,72,92,95,98,112,100,103,99};
const unsigned char kQC[64] = {
  17,18,24,47,99,99,99,99,18,21,26,66,99,99,99,99,24,26,56,99,99,99,99,99,47,66,99,99,99,99,99,99,
  99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99};

struct Bits { std::vector<unsigned char> &o; unsigned buf = 0; int n = 0;
  explicit Bits(std::vector<unsigned char> &out) : o(out) {}
  void put(int v, int len) {
    buf = (buf << len) | (v & ((1 << len) - 1)); n += len;
    while (n >= 8) { n -= 8; unsigned char b = (unsigned char)((buf >> n) & 255); o.push_back(b); if (b == 0xFF) o.push_back(0); }
  }
  void flush() { if (n) put(0x7F, 8 - n); }
};

// Standard JPEG Huffman tables.
const unsigned char kDcLumaBits[16] = {0,1,5,1,1,1,1,1,1,0,0,0,0,0,0,0};
const unsigned char kDcLumaVal[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
const unsigned char kDcChromBits[16] = {0,3,1,1,1,1,1,1,1,1,1,0,0,0,0,0};
const unsigned char kDcChromVal[12] = {0,1,2,3,4,5,6,7,8,9,10,11};
const unsigned char kAcLumaBits[16] = {0,2,1,3,3,2,4,3,5,5,4,4,0,0,1,0x7d};
const unsigned char kAcLumaVal[162] = {
  0x01,0x02,0x03,0x00,0x04,0x11,0x05,0x12,0x21,0x31,0x41,0x06,0x13,0x51,0x61,0x07,0x22,0x71,0x14,0x32,0x81,0x91,0xa1,0x08,
  0x23,0x42,0xb1,0xc1,0x15,0x52,0xd1,0xf0,0x24,0x33,0x62,0x72,0x82,0x09,0x0a,0x16,0x17,0x18,0x19,0x1a,0x25,0x26,0x27,0x28,
  0x29,0x2a,0x34,0x35,0x36,0x37,0x38,0x39,0x3a,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4a,0x53,0x54,0x55,0x56,0x57,0x58,0x59,
  0x5a,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6a,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7a,0x83,0x84,0x85,0x86,0x87,0x88,0x89,
  0x8a,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9a,0xa2,0xa3,0xa4,0xa5,0xa6,0xa7,0xa8,0xa9,0xaa,0xb2,0xb3,0xb4,0xb5,0xb6,
  0xb7,0xb8,0xb9,0xba,0xc2,0xc3,0xc4,0xc5,0xc6,0xc7,0xc8,0xc9,0xca,0xd2,0xd3,0xd4,0xd5,0xd6,0xd7,0xd8,0xd9,0xda,0xe1,0xe2,
  0xe3,0xe4,0xe5,0xe6,0xe7,0xe8,0xe9,0xea,0xf1,0xf2,0xf3,0xf4,0xf5,0xf6,0xf7,0xf8,0xf9,0xfa};
const unsigned char kAcChromBits[16] = {0,2,1,2,4,4,3,4,7,5,4,4,0,1,2,0x77};
const unsigned char kAcChromVal[162] = {
  0x00,0x01,0x02,0x03,0x11,0x04,0x05,0x21,0x31,0x06,0x12,0x41,0x51,0x07,0x61,0x71,0x13,0x22,0x32,0x81,0x08,0x14,0x42,0x91,
  0xa1,0xb1,0xc1,0x09,0x23,0x33,0x52,0xf0,0x15,0x62,0x72,0xd1,0x0a,0x16,0x24,0x34,0xe1,0x25,0xf1,0x17,0x18,0x19,0x1a,0x26,
  0x27,0x28,0x29,0x2a,0x35,0x36,0x37,0x38,0x39,0x3a,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4a,0x53,0x54,0x55,0x56,0x57,0x58,
  0x59,0x5a,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6a,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7a,0x82,0x83,0x84,0x85,0x86,0x87,
  0x88,0x89,0x8a,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9a,0xa2,0xa3,0xa4,0xa5,0xa6,0xa7,0xa8,0xa9,0xaa,0xb2,0xb3,0xb4,
  0xb5,0xb6,0xb7,0xb8,0xb9,0xba,0xc2,0xc3,0xc4,0xc5,0xc6,0xc7,0xc8,0xc9,0xca,0xd2,0xd3,0xd4,0xd5,0xd6,0xd7,0xd8,0xd9,0xda,
  0xe2,0xe3,0xe4,0xe5,0xe6,0xe7,0xe8,0xe9,0xea,0xf2,0xf3,0xf4,0xf5,0xf6,0xf7,0xf8,0xf9,0xfa};

struct Huff { int code[256]; int len[256]; };
void build_huff(Huff &h, const unsigned char *bits, const unsigned char *val, int nval) {
  std::memset(&h, 0, sizeof h);
  int code = 0, k = 0;
  for (int len = 1; len <= 16; len++) {
    for (int i = 0; i < bits[len - 1]; i++) { h.code[val[k]] = code++; h.len[val[k]] = len; k++; }
    code <<= 1;
  }
  (void)nval;
}

int bit_len(int v) { int n = 0; v = v < 0 ? -v : v; while (v) { n++; v >>= 1; } return n; }

void dct8(float *b) {
  for (int i = 0; i < 8; i++) {
    float *r = b + i * 8;
    const float a0 = r[0], a1 = r[1], a2 = r[2], a3 = r[3], a4 = r[4], a5 = r[5], a6 = r[6], a7 = r[7];
    const float t0 = a0 + a7, t1 = a1 + a6, t2 = a2 + a5, t3 = a3 + a4;
    const float t4 = a0 - a7, t5 = a1 - a6, t6 = a2 - a5, t7 = a3 - a4;
    const float u0 = t0 + t3, u1 = t1 + t2, u2 = t0 - t3, u3 = t1 - t2;
    r[0] = u0 + u1; r[4] = u0 - u1;
    r[2] = u2 * 0.9238795f + u3 * 0.3826834f; r[6] = u3 * 0.9238795f - u2 * 0.3826834f;
    r[1] = t4 * 0.9807853f + t5 * 0.8314696f + t6 * 0.5555702f + t7 * 0.1950903f;
    r[3] = t4 * 0.8314696f - t5 * 0.1950903f - t6 * 0.9807853f - t7 * 0.5555702f;
    r[5] = t4 * 0.5555702f - t5 * 0.9807853f + t6 * 0.1950903f + t7 * 0.8314696f;
    r[7] = t4 * 0.1950903f - t5 * 0.5555702f + t6 * 0.8314696f - t7 * 0.9807853f;
  }
  for (int i = 0; i < 8; i++) {
    const float a0 = b[i], a1 = b[8 + i], a2 = b[16 + i], a3 = b[24 + i], a4 = b[32 + i], a5 = b[40 + i], a6 = b[48 + i], a7 = b[56 + i];
    const float t0 = a0 + a7, t1 = a1 + a6, t2 = a2 + a5, t3 = a3 + a4;
    const float t4 = a0 - a7, t5 = a1 - a6, t6 = a2 - a5, t7 = a3 - a4;
    const float u0 = t0 + t3, u1 = t1 + t2, u2 = t0 - t3, u3 = t1 - t2;
    b[i] = (u0 + u1) * 0.125f; b[32 + i] = (u0 - u1) * 0.125f;
    b[16 + i] = (u2 * 0.9238795f + u3 * 0.3826834f) * 0.125f;
    b[48 + i] = (u3 * 0.9238795f - u2 * 0.3826834f) * 0.125f;
    b[8 + i] = (t4 * 0.9807853f + t5 * 0.8314696f + t6 * 0.5555702f + t7 * 0.1950903f) * 0.125f;
    b[24 + i] = (t4 * 0.8314696f - t5 * 0.1950903f - t6 * 0.9807853f - t7 * 0.5555702f) * 0.125f;
    b[40 + i] = (t4 * 0.5555702f - t5 * 0.9807853f + t6 * 0.1950903f + t7 * 0.8314696f) * 0.125f;
    b[56 + i] = (t4 * 0.1950903f - t5 * 0.5555702f + t6 * 0.8314696f - t7 * 0.9807853f) * 0.125f;
  }
}

void emit_block(Bits &bits, float *blk, const unsigned char *qt, const Huff &dc, const Huff &ac, int &prev) {
  dct8(blk);
  int zz[64];
  for (int i = 0; i < 64; i++) {
    const int q = qt[kZig[i]] ? qt[kZig[i]] : 1;
    zz[i] = (int)std::lround(blk[kZig[i]] / q);
  }
  int diff = zz[0] - prev; prev = zz[0];
  int n = bit_len(diff);
  bits.put(dc.code[n], dc.len[n]);
  if (n) bits.put(diff < 0 ? diff - 1 : diff, n);
  int zeros = 0;
  for (int i = 1; i < 64; i++) {
    if (!zz[i]) { zeros++; continue; }
    while (zeros > 15) { bits.put(ac.code[0xF0], ac.len[0xF0]); zeros -= 16; }
    n = bit_len(zz[i]);
    const int sym = (zeros << 4) | n;
    bits.put(ac.code[sym], ac.len[sym]);
    bits.put(zz[i] < 0 ? zz[i] - 1 : zz[i], n);
    zeros = 0;
  }
  if (zeros) bits.put(ac.code[0], ac.len[0]);
}

void marker(std::vector<unsigned char> &o, unsigned char m) { o.push_back(0xFF); o.push_back(m); }
void word(std::vector<unsigned char> &o, int v) { o.push_back((unsigned char)(v >> 8)); o.push_back((unsigned char)v); }

}  // namespace

void reset(int w, int h) {
  g_w = w > 0 ? w : 0; g_h = h > 0 ? h : 0;
  g_fb.assign((size_t)g_w * g_h * 4, 0);
  g_top.assign(g_fb.size(), 0);
}
void clear(float r, float g, float b, float a) {
  const unsigned char R = (unsigned char)clampf(r * 255.f, 0, 255), G = (unsigned char)clampf(g * 255.f, 0, 255);
  const unsigned char B = (unsigned char)clampf(b * 255.f, 0, 255), A = (unsigned char)clampf(a * 255.f, 0, 255);
  for (size_t i = 0; i < g_fb.size(); i += 4) { g_fb[i] = R; g_fb[i + 1] = G; g_fb[i + 2] = B; g_fb[i + 3] = A; }
}
void texture_set(int id, int type, int w, int h, const unsigned char *data) {
  Tex *t = tex_of(id);
  if (!t || w <= 0 || h <= 0) return;
  t->type = type; t->w = w; t->h = h;
  t->px.assign((size_t)w * h * 4, 255);
  if (!data) return;
  if (type == 1) {   // alpha
    for (int i = 0; i < w * h; i++) { t->px[i * 4] = t->px[i * 4 + 1] = t->px[i * 4 + 2] = 255; t->px[i * 4 + 3] = data[i]; }
  } else {
    std::memcpy(t->px.data(), data, (size_t)w * h * 4);
  }
}
void texture_update(int id, int x, int y, int w, int h, const unsigned char *data) {
  Tex *t = tex_of(id);
  if (!t || !data || t->px.empty()) return;
  for (int row = 0; row < h; row++) {
    const int yy = y + row;
    if (yy < 0 || yy >= t->h) continue;
    for (int col = 0; col < w; col++) {
      const int xx = x + col;
      if (xx < 0 || xx >= t->w) continue;
      unsigned char *d = &t->px[((size_t)yy * t->w + xx) * 4];
      if (t->type == 1) { d[0] = d[1] = d[2] = 255; d[3] = data[row * w + col]; }
      else std::memcpy(d, data + ((size_t)row * w + col) * 4, 4);
    }
  }
}
void texture_drop(int id) {
  Tex *t = tex_of(id);
  if (t) { t->px.clear(); t->w = t->h = 0; }
}
void fill(const Paint &p, const Scissor &sc, const Path *paths, int npaths) {
  if (!paths) return;
  for (int i = 0; i < npaths; i++) {
    if (paths[i].convex) fan(p, sc, paths[i].fill, paths[i].nfill);
    else poly_fill(p, sc, paths[i].fill, paths[i].nfill);
    strip(p, sc, paths[i].stroke, paths[i].nstroke);
  }
}
void stroke(const Paint &p, const Scissor &sc, const Path *paths, int npaths) {
  if (!paths) return;
  for (int i = 0; i < npaths; i++) strip(p, sc, paths[i].stroke, paths[i].nstroke);
}
void triangles(const Paint &p, const Scissor &sc, const Vertex *v, int n) {
  if (!v) return;
  for (int i = 0; i + 2 < n; i += 3) tri(p, sc, v[i], v[i + 1], v[i + 2]);
}
const unsigned char *pixels() {
  if (g_w <= 0 || g_h <= 0) return nullptr;
  // The gauge maps tablet y = 0 to the top of the cockpit texture after its y flip. The draw-call y grows upward in that
  // buffer, so the picture served to the iPad is flipped to put the tablet top on row 0.
  for (int y = 0; y < g_h; y++)
    std::memcpy(&g_top[(size_t)y * g_w * 4], &g_fb[(size_t)(g_h - 1 - y) * g_w * 4], (size_t)g_w * 4);
  return g_top.data();
}
int width() { return g_w; }
int height() { return g_h; }

bool jpeg(std::vector<unsigned char> &out, int quality) {
  const unsigned char *src = pixels();
  if (!src || g_w <= 0 || g_h <= 0) return false;
  if (quality < 20) quality = 20;
  if (quality > 95) quality = 95;
  unsigned char qy[64], qc[64];
  const int scale = quality < 50 ? 5000 / quality : 200 - quality * 2;
  for (int i = 0; i < 64; i++) {
    int y = (kQY[i] * scale + 50) / 100; if (y < 1) y = 1; if (y > 255) y = 255; qy[i] = (unsigned char)y;
    int c = (kQC[i] * scale + 50) / 100; if (c < 1) c = 1; if (c > 255) c = 255; qc[i] = (unsigned char)c;
  }
  out.clear();
  marker(out, 0xD8);
  marker(out, 0xE0); word(out, 16); const char *jf = "JFIF"; out.insert(out.end(), jf, jf + 5); out.push_back(1); out.push_back(1); out.push_back(0); word(out, 1); word(out, 1); out.push_back(0); out.push_back(0);
  marker(out, 0xDB); word(out, 67); out.push_back(0); for (int i = 0; i < 64; i++) out.push_back(qy[kZig[i]]);
  marker(out, 0xDB); word(out, 67); out.push_back(1); for (int i = 0; i < 64; i++) out.push_back(qc[kZig[i]]);
  marker(out, 0xC0); word(out, 17); out.push_back(8); word(out, g_h); word(out, g_w); out.push_back(3);
  out.push_back(1); out.push_back(0x11); out.push_back(0);
  out.push_back(2); out.push_back(0x11); out.push_back(1);
  out.push_back(3); out.push_back(0x11); out.push_back(1);
  auto dht = [&](unsigned char id, const unsigned char *bits, const unsigned char *val, int n) {
    marker(out, 0xC4); word(out, 2 + 1 + 16 + n); out.push_back(id);
    for (int i = 0; i < 16; i++) out.push_back(bits[i]);
    for (int i = 0; i < n; i++) out.push_back(val[i]);
  };
  dht(0x00, kDcLumaBits, kDcLumaVal, 12);
  dht(0x10, kAcLumaBits, kAcLumaVal, 162);
  dht(0x01, kDcChromBits, kDcChromVal, 12);
  dht(0x11, kAcChromBits, kAcChromVal, 162);
  marker(out, 0xDA); word(out, 12); out.push_back(3);
  out.push_back(1); out.push_back(0x00); out.push_back(2); out.push_back(0x11); out.push_back(3); out.push_back(0x11);
  out.push_back(0); out.push_back(63); out.push_back(0);

  Huff dcY, acY, dcC, acC;
  build_huff(dcY, kDcLumaBits, kDcLumaVal, 12);
  build_huff(acY, kAcLumaBits, kAcLumaVal, 162);
  build_huff(dcC, kDcChromBits, kDcChromVal, 12);
  build_huff(acC, kAcChromBits, kAcChromVal, 162);
  Bits bits(out);
  int prevY = 0, prevCb = 0, prevCr = 0;
  float by[64], bcb[64], bcr[64];
  for (int y0 = 0; y0 < g_h; y0 += 8) {
    for (int x0 = 0; x0 < g_w; x0 += 8) {
      for (int y = 0; y < 8; y++) {
        const int yy = std::min(g_h - 1, y0 + y);
        for (int x = 0; x < 8; x++) {
          const int xx = std::min(g_w - 1, x0 + x);
          const unsigned char *p = src + ((size_t)yy * g_w + xx) * 4;
          const float r = p[0], g = p[1], b = p[2];
          by[y * 8 + x] = 0.299f * r + 0.587f * g + 0.114f * b - 128.f;
          bcb[y * 8 + x] = -0.168736f * r - 0.331264f * g + 0.5f * b;
          bcr[y * 8 + x] = 0.5f * r - 0.418688f * g - 0.081312f * b;
        }
      }
      emit_block(bits, by, qy, dcY, acY, prevY);
      emit_block(bits, bcb, qc, dcC, acC, prevCb);
      emit_block(bits, bcr, qc, dcC, acC, prevCr);
    }
  }
  bits.flush();
  marker(out, 0xD9);
  return out.size() > 100;
}

}  // namespace raster
}  // namespace efb
}  // namespace dh8d
