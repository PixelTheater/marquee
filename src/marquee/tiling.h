#pragma once
// Tiling: the boards a display is built from. A long or multi-line display is one Geometry (every cell across,
// every line down) drawn by one player; the tiling says which board each cell is on and where, so a driver can
// find the pixel each of its LEDs shows. A board can be mounted upside down, for cable routing.
//
//   Geometry g{5, 7, 1, 5, 18, 2};       // two lines of two 5x7 modules, butted
//   Tiling t = Tiling::grid(g, 9, 1);    // boards of 9 cells: 0 and 1 on the top line, 2 and 3 below
//
// A driver walks its own LEDs and reads the canvas, so it needs no other mapping:
//
//   for each board k, for each LED (x, y) on it, counted from the board's top-left as mounted:
//     Point p = t.pixel(k, x, y);
//     send canvas.get(p.x, p.y) to that LED
//
// x and y count LEDs only (the gaps between a board's cells are not counted): a 5x7 module is 45 x 7.

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "marquee/geometry.h"

namespace marquee {

struct Tile {
  uint16_t col = 0, row = 0;    // the board's top-left cell on the display
  uint16_t cols = 1, rows = 1;  // cells on the board
  bool rot180 = false;          // mounted upside down
};

struct Point {
  int x = -1, y = -1;
};

class Tiling {
 public:
  Tiling() = default;
  Tiling(const Geometry& g, std::vector<Tile> tiles) : g_(g), tiles_(std::move(tiles)) {}
  // Boards of cols x rows cells covering the display in reading order: left to right, then the next line.
  static Tiling grid(const Geometry& g, int cols, int rows);

  const Geometry& geometry() const { return g_; }
  const std::vector<Tile>& tiles() const { return tiles_; }
  size_t size() const { return tiles_.size(); }
  const Tile& operator[](size_t k) const { return tiles_[k]; }

  // True if there is a tile, every tile is inside the display and no two overlap. Cells no tile covers are
  // allowed: nothing shows there.
  bool valid() const;

  // LEDs across and down on tile k.
  int led_width(int k) const { return tiles_[k].cols * g_.cell_w; }
  int led_height(int k) const { return tiles_[k].rows * g_.cell_h; }

  // The virtual pixel that LED (x, y) of tile k shows; {-1, -1} outside the tile.
  Point pixel(int k, int x, int y) const;

  struct Led {
    int tile = -1;
    int x = -1, y = -1;  // on the board, as in pixel()
  };
  // The board LED that shows a virtual pixel; tile -1 in a gap or where no tile is.
  Led led(int x, int y) const;

  // The tile showing cell (col, row), or -1.
  int at(int col, int row) const;

 private:
  Geometry g_;
  std::vector<Tile> tiles_;
};

}  // namespace marquee
