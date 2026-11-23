#pragma once
// Display geometry: a grid of character cells with unlit gaps between them.
//
// Drawing happens in virtual pixels, which include the gaps, so text moving one virtual pixel per step moves at
// an even pace across the physical gap. The driver maps virtual pixels to LEDs with led_x() and led_y(), which
// return -1 in a gap.
//
// Examples:
//   the RP2354 5x7 module:  {5, 7, 1, 0, 9, 1}  (9 cells, one LED-less column between cells)
//   two modules chained:    {5, 7, 1, 0, 18, 1}
//   RGB-message-block:      {5, 7, 0, 0, 32, 1}
//   a plain 32x8 matrix:    {32, 8, 0, 0, 1, 1}
//   two lines of two 5x7 modules, butted: {5, 7, 1, 5, 18, 2}  (the boards put the LED rows 5 pitches apart)
//
// A display built from several boards is still one geometry; a Tiling (tiling.h) says which board each cell is
// on.

#include <cstdint>

namespace marquee {

// A rectangle of cells: a zone of the display (zones.h).
struct CellRect {
  uint16_t col = 0, row = 0;    // top-left cell
  uint16_t cols = 1, rows = 1;  // size in cells
};

struct Geometry {
  uint8_t cell_w = 5;   // lit pixels across a cell
  uint8_t cell_h = 7;   // lit pixels down a cell
  uint8_t gap_x = 0;    // unlit virtual pixels between cells across
  uint8_t gap_y = 0;    // unlit virtual pixels between cell rows
  uint16_t cols = 1;    // cells across
  uint16_t rows = 1;    // cells down

  constexpr int pitch_x() const { return cell_w + gap_x; }
  constexpr int pitch_y() const { return cell_h + gap_y; }
  constexpr int width() const { return cols * pitch_x() - gap_x; }    // virtual pixels
  constexpr int height() const { return rows * pitch_y() - gap_y; }   // virtual pixels
  constexpr int cells() const { return cols * rows; }
  constexpr int led_width() const { return cols * cell_w; }
  constexpr int led_height() const { return rows * cell_h; }

  constexpr int cell_left(int col) const { return col * pitch_x(); }
  constexpr int cell_top(int row) const { return row * pitch_y(); }

  constexpr bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < width() && y < height(); }
  constexpr bool lit(int x, int y) const {
    return inside(x, y) && x % pitch_x() < cell_w && y % pitch_y() < cell_h;
  }

  // LED column for a virtual x, or -1 in a gap or outside.
  constexpr int led_x(int x) const {
    return (x < 0 || x >= width() || x % pitch_x() >= cell_w) ? -1 : (x / pitch_x()) * cell_w + x % pitch_x();
  }
  constexpr int led_y(int y) const {
    return (y < 0 || y >= height() || y % pitch_y() >= cell_h) ? -1 : (y / pitch_y()) * cell_h + y % pitch_y();
  }

  // The same cells and gaps, cols x rows of them (a zone, or one board of the display).
  constexpr Geometry part(uint16_t c, uint16_t r) const {
    Geometry g = *this;
    g.cols = c;
    g.rows = r;
    return g;
  }

  constexpr bool operator==(const Geometry& o) const {
    return cell_w == o.cell_w && cell_h == o.cell_h && gap_x == o.gap_x && gap_y == o.gap_y && cols == o.cols &&
           rows == o.rows;
  }
  constexpr bool operator!=(const Geometry& o) const { return !(*this == o); }
};

}  // namespace marquee
