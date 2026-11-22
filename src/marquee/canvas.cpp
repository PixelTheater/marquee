#include "marquee/canvas.h"

namespace marquee {

void Canvas::resize(const Geometry& g) {
  g_ = g;
  w_ = g.width();
  h_ = g.height();
  px_.assign(static_cast<size_t>(w_) * h_, Rgb());
}

void Canvas::fade(uint8_t keep) {
  for (Rgb& p : px_) p = scale(p, keep);
}

void Canvas::draw(const Canvas& src, int dx, int dy) {
  for (int y = 0; y < src.h_; ++y) {
    int ty = y + dy;
    if (ty < 0 || ty >= h_) continue;
    for (int x = 0; x < src.w_; ++x) {
      int tx = x + dx;
      if (tx < 0 || tx >= w_) continue;
      px_[ty * w_ + tx] = src.px_[y * src.w_ + x];
    }
  }
}

bool Canvas::any_lit(int x, int y, int w, int h) const {
  for (int yy = y; yy < y + h; ++yy) {
    for (int xx = x; xx < x + w; ++xx) {
      if (get(xx, yy).lit()) return true;
    }
  }
  return false;
}

}  // namespace marquee
