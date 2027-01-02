#pragma once
#include <cstdint>
#include <vector>

// CPU picture of the tablet draw calls. No simulator headers: the host test builds this file alone.
namespace dh8d {
namespace efb {
namespace raster {

struct Paint {
  float xform[6];
  float extent[2];
  float radius;
  float feather;
  float inner[4];
  float outer[4];
  int image;
};
struct Vertex { float x, y, u, v; };
struct Path {
  const Vertex *fill;
  int nfill;
  const Vertex *stroke;
  int nstroke;
  int convex;
};
struct Scissor {
  float xform[6];
  float extent[2];
};

void reset(int w, int h);
void clear(float r, float g, float b, float a);
void texture_set(int id, int type, int w, int h, const unsigned char *data);
void texture_update(int id, int x, int y, int w, int h, const unsigned char *data);
void texture_drop(int id);
void fill(const Paint &p, const Scissor &sc, const Path *paths, int npaths);
void stroke(const Paint &p, const Scissor &sc, const Path *paths, int npaths);
void triangles(const Paint &p, const Scissor &sc, const Vertex *v, int n);
// Row 0 of the returned pixels is the top of the tablet, after the gauge y flip.
const unsigned char *pixels();
int width();
int height();
bool jpeg(std::vector<unsigned char> &out, int quality);

}  // namespace raster
}  // namespace efb
}  // namespace dh8d
