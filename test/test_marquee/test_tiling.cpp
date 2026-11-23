#include <doctest.h>

#include <set>
#include <tuple>

#include "marquee.h"

using namespace marquee;

namespace {
// Two lines of two 5x7 modules, butted: 18 cells across, 2 lines, the LED rows 5 pitches apart.
const Geometry kStack{5, 7, 1, 5, 18, 2};
}  // namespace

TEST_CASE("grid tiles the display in reading order") {
  Tiling t = Tiling::grid(kStack, 9, 1);
  REQUIRE(t.size() == 4);
  CHECK(t.valid());
  CHECK(t[1].col == 9);
  CHECK(t[1].row == 0);
  CHECK(t[2].col == 0);
  CHECK(t[2].row == 1);
  CHECK(t.led_width(0) == 45);
  CHECK(t.led_height(0) == 7);
  CHECK(t.at(8, 0) == 0);
  CHECK(t.at(9, 0) == 1);
  CHECK(t.at(17, 1) == 3);
  CHECK(t.at(18, 1) == -1);
}

TEST_CASE("a board's LEDs land on the display's cells, skipping the gaps") {
  Tiling t = Tiling::grid(kStack, 9, 1);
  Point p = t.pixel(0, 0, 0);
  CHECK(p.x == 0);
  CHECK(p.y == 0);
  p = t.pixel(0, 5, 0);  // second cell
  CHECK(p.x == 6);
  p = t.pixel(1, 5, 3);  // board 1, second cell: display cell 10
  CHECK(p.x == 60);
  CHECK(p.y == 3);
  p = t.pixel(2, 44, 6);  // board 2, last LED: second line, past the 5 gap rows
  CHECK(p.x == 52);
  CHECK(p.y == 18);
  CHECK(t.pixel(0, 45, 0).x == -1);
  CHECK(t.pixel(4, 0, 0).x == -1);
}

TEST_CASE("an upside-down board reads from its far corner") {
  Tiling t(kStack, {{0, 0, 9, 1}, {9, 0, 9, 1, true}});
  REQUIRE(t.valid());
  Point p = t.pixel(1, 0, 0);  // its first LED shows the display's bottom-right corner of its cells
  CHECK(p.x == 9 * 6 + 8 * 6 + 4);
  CHECK(p.y == 6);
  Tiling::Led l = t.led(p.x, p.y);
  CHECK(l.tile == 1);
  CHECK(l.x == 0);
  CHECK(l.y == 0);
  CHECK(t.led(0, 12).tile == -1);  // the second line has no boards here
}

TEST_CASE("every LED shows one pixel, and every lit pixel one LED") {
  Tiling t(kStack, {{0, 0, 9, 1}, {9, 0, 9, 1, true}, {0, 1, 9, 1, true}, {9, 1, 9, 1}});
  REQUIRE(t.valid());
  std::set<std::pair<int, int>> seen;
  for (int k = 0; k < static_cast<int>(t.size()); ++k) {
    for (int y = 0; y < t.led_height(k); ++y) {
      for (int x = 0; x < t.led_width(k); ++x) {
        Point p = t.pixel(k, x, y);
        REQUIRE(kStack.lit(p.x, p.y));
        CHECK(seen.insert({p.x, p.y}).second);
        Tiling::Led l = t.led(p.x, p.y);
        CHECK(std::tie(l.tile, l.x, l.y) == std::tie(k, x, y));
      }
    }
  }
  CHECK(static_cast<int>(seen.size()) == kStack.led_width() * kStack.led_height());
  CHECK(t.led(5, 0).tile == -1);   // a gap column
  CHECK(t.led(0, 8).tile == -1);   // a gap row between the lines
}

TEST_CASE("tilings that overlap or leave the display are not valid") {
  CHECK_FALSE(Tiling(kStack, {{0, 0, 9, 1}, {8, 0, 9, 1}}).valid());
  CHECK_FALSE(Tiling(kStack, {{10, 0, 9, 1}}).valid());
  CHECK_FALSE(Tiling(kStack, {{0, 0, 0, 1}}).valid());
  CHECK_FALSE(Tiling(kStack, {}).valid());
  CHECK(Tiling(kStack, {{9, 1, 9, 1}}).valid());  // one board, the rest of the display dark
}
