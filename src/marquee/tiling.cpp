#include "marquee/tiling.h"

namespace marquee {

Tiling Tiling::grid(const Geometry& g, int cols, int rows) {
  std::vector<Tile> tiles;
  if (cols > 0 && rows > 0) {
    for (int r = 0; r + rows <= g.rows; r += rows) {
      for (int c = 0; c + cols <= g.cols; c += cols) {
        Tile t;
        t.col = static_cast<uint16_t>(c);
        t.row = static_cast<uint16_t>(r);
        t.cols = static_cast<uint16_t>(cols);
        t.rows = static_cast<uint16_t>(rows);
        tiles.push_back(t);
      }
    }
  }
  return Tiling(g, std::move(tiles));
}

bool Tiling::valid() const {
  if (tiles_.empty()) return false;
  std::vector<uint8_t> used(static_cast<size_t>(g_.cells()), 0);
  for (const Tile& t : tiles_) {
    if (t.cols == 0 || t.rows == 0 || t.col + t.cols > g_.cols || t.row + t.rows > g_.rows) return false;
    for (int r = t.row; r < t.row + t.rows; ++r) {
      for (int c = t.col; c < t.col + t.cols; ++c) {
        uint8_t& u = used[static_cast<size_t>(r) * g_.cols + c];
        if (u) return false;
        u = 1;
      }
    }
  }
  return true;
}

Point Tiling::pixel(int k, int x, int y) const {
  if (k < 0 || k >= static_cast<int>(tiles_.size())) return {};
  const Tile& t = tiles_[k];
  int w = led_width(k), h = led_height(k);
  if (x < 0 || y < 0 || x >= w || y >= h) return {};
  if (t.rot180) {
    x = w - 1 - x;
    y = h - 1 - y;
  }
  return {g_.cell_left(t.col + x / g_.cell_w) + x % g_.cell_w, g_.cell_top(t.row + y / g_.cell_h) + y % g_.cell_h};
}

Tiling::Led Tiling::led(int x, int y) const {
  int lx = g_.led_x(x), ly = g_.led_y(y);
  if (lx < 0 || ly < 0) return {};
  int k = at(lx / g_.cell_w, ly / g_.cell_h);
  if (k < 0) return {};
  const Tile& t = tiles_[k];
  int bx = lx - t.col * g_.cell_w, by = ly - t.row * g_.cell_h;
  if (t.rot180) {
    bx = led_width(k) - 1 - bx;
    by = led_height(k) - 1 - by;
  }
  return {k, bx, by};
}

int Tiling::at(int col, int row) const {
  for (size_t k = 0; k < tiles_.size(); ++k) {
    const Tile& t = tiles_[k];
    if (col >= t.col && col < t.col + t.cols && row >= t.row && row < t.row + t.rows) return static_cast<int>(k);
  }
  return -1;
}

}  // namespace marquee
