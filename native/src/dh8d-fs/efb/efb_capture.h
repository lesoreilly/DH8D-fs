#pragma once

struct NVGcontext;
struct NVGpaint;
struct NVGscissor;
struct NVGpath;
struct NVGvertex;

namespace dh8d {
namespace efb {

void capture_install(NVGcontext *vg);          // keep CPU copies of the tablet textures
void capture_frame(bool on);                   // the EFB draw that follows belongs to the tablet
void capture_begin();                          // a tablet frame is about to be replayed: clear the picture
bool capture_frame_on();
void capture_fill(const NVGpaint *paint, const NVGscissor *sc, const NVGpath *paths, int npaths);
void capture_stroke(const NVGpaint *paint, const NVGscissor *sc, const NVGpath *paths, int npaths);
void capture_triangles(const NVGpaint *paint, const NVGscissor *sc, const NVGvertex *verts, int nverts);
void capture_flush();                          // write the picture when the server is on and a client is watching
void capture_poll();                           // read taps and wheel events written by the LAN server

}  // namespace efb
}  // namespace dh8d
