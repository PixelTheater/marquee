#pragma once
// A frame of virtual pixels (gaps included). Drawing outside it is clipped.

#include <vector>

#include "marquee/color.h"
#include "marquee/geometry.h"

namespace marquee {

class Canvas {
 public:
  Canvas() = default;
  explicit Canvas(const Geometry& g) { resize(g); }

  void resize(const Geometry& g);
  const Geometry& geometry() const { return g_; }
  int width() const { return w_; }
  int height() const { return h_; }

  void clear(Rgb c = {}) { px_.assign(px_.size(), c); }
  void set(int x, int y, Rgb c) {
    if (x >= 0 && y >= 0 && x < w_ && y < h_) px_[y * w_ + x] = c;
  }
  void add(int x, int y, Rgb c) {
    if (x >= 0 && y >= 0 && x < w_ && y < h_) px_[y * w_ + x] = marquee::add(px_[y * w_ + x], c);
  }
  Rgb get(int x, int y) const { return (x >= 0 && y >= 0 && x < w_ && y < h_) ? px_[y * w_ + x] : Rgb(); }

  // Every pixel scaled by keep / 255 (fades, trails).
  void fade(uint8_t keep);
  // Copies src with its origin at (dx, dy); pixels outside this canvas are dropped.
  void draw(const Canvas& src, int dx = 0, int dy = 0);
  // True if any pixel in the rectangle is lit.
  bool any_lit(int x, int y, int w, int h) const;

  const Rgb* pixels() const { return px_.data(); }
  Rgb* pixels() { return px_.data(); }
  bool operator==(const Canvas& o) const { return w_ == o.w_ && h_ == o.h_ && px_ == o.px_; }

 private:
  Geometry g_;
  int w_ = 0, h_ = 0;
  std::vector<Rgb> px_;
};

}  // namespace marquee
