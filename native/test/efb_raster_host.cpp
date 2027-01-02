// Host check of the tablet raster and JPEG writer. Build:
//   g++ -std=c++20 -O2 -I native/src/dh8d-fs/efb native/src/dh8d-fs/efb/efb_raster.cpp native/test/efb_raster_host.cpp -o /tmp/efb_raster_host
#include "efb_raster.h"
#include <cstdio>
#include <fstream>

int main() {
  using namespace dh8d::efb::raster;
  reset(64, 32);
  clear(0, 0, 0, 1);
  Paint p{};
  p.inner[0] = 1; p.inner[1] = 0; p.inner[2] = 0; p.inner[3] = 1;
  Scissor sc{};
  Vertex v[4] = {{4, 4, 0, 0}, {28, 4, 0, 0}, {28, 20, 0, 0}, {4, 20, 0, 0}};
  Path path{v, 4, nullptr, 0, 1};
  fill(p, sc, &path, 1);
  const unsigned char *px = pixels();
  if (!px) { std::fprintf(stderr, "no pixels\n"); return 1; }
  // After the y flip, device y=4 is near the bottom of a 32 px picture. The red block must be present somewhere.
  int red = 0;
  for (int i = 0; i < 64 * 32; i++) if (px[i * 4] > 200 && px[i * 4 + 1] < 40 && px[i * 4 + 2] < 40) red++;
  std::vector<unsigned char> jpg;
  if (!jpeg(jpg, 80) || jpg.size() < 100 || jpg[0] != 0xFF || jpg[1] != 0xD8) { std::fprintf(stderr, "jpeg failed\n"); return 1; }
  std::ofstream f("/tmp/efb_raster_host.jpg", std::ios::binary);
  f.write((const char *)jpg.data(), (std::streamsize)jpg.size());
  std::printf("red pixels %d jpeg %zu\n", red, jpg.size());
  return red > 50 ? 0 : 1;
}
