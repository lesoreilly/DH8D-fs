#include "efb_capture.h"
#include "efb_raster.h"
#include "efb.h"
#include "../../gfx/gfx.h"
#include "../../sys/misc/work_file.h"
#include "../../core/core_int.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace dh8d {
namespace efb {

namespace {

bool g_frame = false;
bool g_ready = false;
double g_wrote = -9;
int g_seq = 0;
int g_in_seq = -1;
std::vector<unsigned char> g_jpg;

raster::Paint paint_of(const NVGpaint *p) {
  raster::Paint o{};
  if (!p) return o;
  for (int i = 0; i < 6; i++) o.xform[i] = p->xform[i];
  o.extent[0] = p->extent[0]; o.extent[1] = p->extent[1];
  o.radius = p->radius; o.feather = p->feather;
  o.inner[0] = p->innerColor.r; o.inner[1] = p->innerColor.g; o.inner[2] = p->innerColor.b; o.inner[3] = p->innerColor.a;
  o.outer[0] = p->outerColor.r; o.outer[1] = p->outerColor.g; o.outer[2] = p->outerColor.b; o.outer[3] = p->outerColor.a;
  o.image = p->image;
  return o;
}
raster::Scissor sc_of(const NVGscissor *s) {
  raster::Scissor o{};
  if (!s) return o;
  for (int i = 0; i < 6; i++) o.xform[i] = s->xform[i];
  o.extent[0] = s->extent[0]; o.extent[1] = s->extent[1];
  return o;
}
void paths_of(const NVGpath *in, int n, std::vector<raster::Path> &out, std::vector<raster::Vertex> &fill, std::vector<raster::Vertex> &stroke) {
  out.resize((size_t)n);
  fill.clear(); stroke.clear();
  for (int i = 0; i < n; i++) {
    const int f0 = (int)fill.size(), s0 = (int)stroke.size();
    for (int k = 0; k < in[i].nfill; k++) fill.push_back({in[i].fill[k].x, in[i].fill[k].y, in[i].fill[k].u, in[i].fill[k].v});
    for (int k = 0; k < in[i].nstroke; k++) stroke.push_back({in[i].stroke[k].x, in[i].stroke[k].y, in[i].stroke[k].u, in[i].stroke[k].v});
    out[(size_t)i] = {in[i].nfill ? fill.data() + f0 : nullptr, in[i].nfill, in[i].nstroke ? stroke.data() + s0 : nullptr, in[i].nstroke, in[i].convex};
  }
  // Pointers into fill/stroke stay valid until the next paths_of call, and the draw uses them before that.
  for (int i = 0, f = 0, s = 0; i < n; i++) {
    out[(size_t)i].fill = out[(size_t)i].nfill ? fill.data() + f : nullptr;
    out[(size_t)i].stroke = out[(size_t)i].nstroke ? stroke.data() + s : nullptr;
    f += out[(size_t)i].nfill; s += out[(size_t)i].nstroke;
  }
}

bool watching() {
  FILE *f = dh8::misc::open_work_file("dh8d_efb_web.live", "rb");
  if (!f) return false;
  char b[32] = {};
  const size_t n = std::fread(b, 1, sizeof b - 1, f);
  std::fclose(f);
  if (!n) return false;
  static char last[32] = {};
  static double seen = -9;
  if (std::strcmp(last, b) != 0) { std::snprintf(last, sizeof last, "%s", b); seen = dh8::run_time(); }
  return dh8::run_time() - seen < 4.0;
}

void write_bytes(const char *name, const void *data, size_t n) {
  FILE *f = dh8::misc::open_work_file(name, "wb");
  if (!f) return;
  if (n) std::fwrite(data, 1, n, f);
  std::fclose(f);
}

// Texture copies: NanoVG uploads decoded images, chart pixels, and font atlases through these calls.
// Signatures match MSFS 2024 NVGparams. Create takes the SDK debugName.
using CreateTex = int (*)(unsigned long long, int, int, int, int, const unsigned char *, const char *);
using UpdateTex = int (*)(unsigned long long, int, int, int, int, int, const unsigned char *);
using DeleteTex = int (*)(unsigned long long, int);
CreateTex g_create = nullptr;
UpdateTex g_update = nullptr;
DeleteTex g_delete = nullptr;

int on_create(unsigned long long u, int type, int w, int h, int flags, const unsigned char *data, const char *debugName) {
  const int id = g_create ? g_create(u, type, w, h, flags, data, debugName) : 0;
  if (id > 0) raster::texture_set(id, type == 1 || type == 0x01 ? 1 : 2, w, h, data);
  return id;
}
int on_update(unsigned long long u, int image, int x, int y, int w, int h, const unsigned char *data) {
  const int ok = g_update ? g_update(u, image, x, y, w, h, data) : 0;
  raster::texture_update(image, x, y, w, h, data);
  return ok;
}
int on_delete(unsigned long long u, int image) {
  raster::texture_drop(image);
  return g_delete ? g_delete(u, image) : 0;
}

}  // namespace

void capture_install(NVGcontext *vg) {
  if (!vg) return;
  NVGparams *p = nvgInternalParams(vg);
  if (!p || g_create) return;
  raster::reset(1536, 1024);
  g_create = p->renderCreateTexture;
  g_update = p->renderUpdateTexture;
  g_delete = p->renderDeleteTexture;
  p->renderCreateTexture = on_create;
  p->renderUpdateTexture = on_update;
  p->renderDeleteTexture = on_delete;
}

void capture_frame(bool on) { g_frame = on; }
void capture_begin() {
  if (!SET.web_on) return;
  if (!g_ready) { raster::reset(1536, 1024); g_ready = true; }
  raster::clear(0, 0, 0, 1);
  g_frame = true;
}
bool capture_frame_on() { return g_frame && SET.web_on; }

void capture_fill(const NVGpaint *paint, const NVGscissor *sc, const NVGpath *paths, int npaths) {
  if (!capture_frame_on() || !paths || npaths <= 0) return;
  std::vector<raster::Path> ps; std::vector<raster::Vertex> fill, stroke;
  paths_of(paths, npaths, ps, fill, stroke);
  raster::fill(paint_of(paint), sc_of(sc), ps.data(), npaths);
}
void capture_stroke(const NVGpaint *paint, const NVGscissor *sc, const NVGpath *paths, int npaths) {
  if (!capture_frame_on() || !paths || npaths <= 0) return;
  std::vector<raster::Path> ps; std::vector<raster::Vertex> fill, stroke;
  paths_of(paths, npaths, ps, fill, stroke);
  raster::stroke(paint_of(paint), sc_of(sc), ps.data(), npaths);
}
void capture_triangles(const NVGpaint *paint, const NVGscissor *sc, const NVGvertex *verts, int nverts) {
  if (!capture_frame_on() || !verts || nverts < 3) return;
  std::vector<raster::Vertex> v((size_t)nverts);
  for (int i = 0; i < nverts; i++) v[(size_t)i] = {verts[i].x, verts[i].y, verts[i].u, verts[i].v};
  raster::triangles(paint_of(paint), sc_of(sc), v.data(), nverts);
}

void capture_flush() {
  if (!SET.web_on || !watching()) return;
  const double now = dh8::run_time();
  if (now - g_wrote < 0.12) return;
  if (!raster::jpeg(g_jpg, 72)) return;
  write_bytes("dh8d_efb_web.jpg", g_jpg.data(), g_jpg.size());
  char meta[64];
  const int n = std::snprintf(meta, sizeof meta, "%d %d %d\n", ++g_seq, raster::width(), raster::height());
  if (n > 0) write_bytes("dh8d_efb_web.seq", meta, (size_t)n);
  g_wrote = now;
}

void capture_poll() {
  if (!SET.web_on) return;
  // The first look only remembers the last seq, so a file left from an earlier flight is not replayed.
  // No file yet means this flight has sent nothing, and the first tap must still be taken.
  static bool primed = false;
  FILE *f = dh8::misc::open_work_file("dh8d_efb_web.in", "rb");
  if (!f) { primed = true; return; }
  char buf[4096];
  const size_t n = std::fread(buf, 1, sizeof buf - 1, f);
  std::fclose(f);
  buf[n] = 0;
  int seq = 0, high = g_in_seq;
  char *line = buf;
  while (line && *line) {
    char *nl = std::strchr(line, '\n');
    if (nl) *nl = 0;
    int got = 0;
    if (std::sscanf(line, "seq %d", &got) == 1) seq = got;
    else if (seq > 0) {
      if (seq > high) high = seq;
      if (primed && seq > g_in_seq) {
        float x = 0, y = 0; int w = 0;
        if (std::sscanf(line, "tap %f %f", &x, &y) == 2) push_tap(x, y);
        else if (std::sscanf(line, "down %f %f", &x, &y) == 2) { push_tap(x, y); set_held(true, x, y); }
        else if (std::sscanf(line, "move %f %f", &x, &y) == 2) set_held(true, x, y);
        else if (std::sscanf(line, "up %f %f", &x, &y) == 2) set_held(false, x, y);
        else if (std::sscanf(line, "wheel %f %f %d", &x, &y, &w) == 3 && w) push_wheel(x, y, w);
      }
    }
    line = nl ? nl + 1 : nullptr;
  }
  if (high > g_in_seq) g_in_seq = high;
  primed = true;
}

}  // namespace efb
}  // namespace dh8d
