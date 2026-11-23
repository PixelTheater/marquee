// Displays of more than one line: rolls, vertical alignment, zones, and the board and gap test patterns.

#include <doctest.h>

#include "marquee.h"

using namespace marquee;

namespace {
// Two lines of one 5x7 module, butted (what the Pico carrier's two ports can drive), and of two modules.
const Geometry kTwoLines{5, 7, 1, 5, 9, 2};
const Geometry kStack{5, 7, 1, 5, 18, 2};

bool cell_lit(const Canvas& c, int col, int row) {
  const Geometry& g = c.geometry();
  return c.any_lit(g.cell_left(col), g.cell_top(row), g.cell_w, g.cell_h);
}

ScrollPlan roll_plan(const char* text) {
  Message m = Markup().parse(text);
  const Section& s = m.sections[0];
  return ScrollPlan(make_roll(m, s, kTwoLines), s, kTwoLines);
}
}  // namespace

TEST_CASE("a roll stacks word-wrapped lines a line pitch apart") {
  Message m = Markup().parse("{mode:roll}{align:right}one two three");
  REQUIRE(m.sections[0].mode == Mode::roll);
  Strip st = make_roll(m, m.sections[0], kTwoLines);
  CHECK(st.length == 24);           // two lines of 7 + 5 gap rows
  CHECK(st.glyphs[0].x == 12);      // "one two", right-aligned: 2 cells in
  CHECK(st.glyphs.back().y == 12);  // "three" on the next line
}

TEST_CASE("a roll moves up a line every cols / cps seconds, through the gap rows") {
  // 9 cps on 9 cells is a line a second: 12 virtual pixels, 7 rows of LEDs and 5 of gap.
  ScrollPlan p = roll_plan("{mode:roll}{speed:9}one two three");
  CHECK(p.start() == doctest::Approx(-24));
  CHECK(p.end() == doctest::Approx(24));
  CHECK(p.duration() == 4000);
  CHECK(p.offset(1000) == doctest::Approx(-12));
  CHECK(p.offset(1250) == doctest::Approx(-9));
  CHECK(p.offset(2000) == doctest::Approx(0));
}

TEST_CASE("roll fit holds with the first lines in view, then with the last") {
  ScrollPlan p = roll_plan("{mode:roll}{scroll:fit}{hold:1s}{speed:9}aaaa bbbb cccc dddd eeee");
  CHECK(p.start() == doctest::Approx(0));
  CHECK(p.end() == doctest::Approx(12));  // three lines, two in view
  CHECK(p.duration() == 3000);
  CHECK(p.offset(500) == doctest::Approx(0));
  CHECK(p.offset(1500) == doctest::Approx(6));
  CHECK(p.offset(2500) == doctest::Approx(12));
}

TEST_CASE("a roll with a hold stops each time the lines are in place") {
  ScrollPlan p = roll_plan("{mode:roll}{hold:1s}{speed:9}one two three");
  CHECK(p.duration() == 4000 + 3 * 1000);  // stops with "one" below, both lines in view, "three" on top
  CHECK(p.offset(1000) == doctest::Approx(-12));
  CHECK(p.offset(1999) == doctest::Approx(-12));
  CHECK(p.offset(2500) == doctest::Approx(-6));
  CHECK(p.offset(3500) == doctest::Approx(0));
  CHECK(p.offset(5500) == doctest::Approx(12));
  CHECK(p.offset(6500) == doctest::Approx(18));
}

TEST_CASE("a pause in a roll stops it with its line on the bottom line") {
  ScrollPlan p = roll_plan("{mode:roll}{speed:9}aaaa bbbb{pause:2s} cccc");
  CHECK(p.offset(1000) == doctest::Approx(-12));
  CHECK(p.offset(2900) == doctest::Approx(-12));
  CHECK(p.offset(3500) == doctest::Approx(-6));
}

TEST_CASE("the player draws a roll moving up") {
  Player player(kTwoLines);
  Canvas c(kTwoLines);
  player.play("{mode:roll}{speed:9}one two three", 0);
  player.update(1000, c);
  CHECK_FALSE(cell_lit(c, 0, 0));
  CHECK(cell_lit(c, 0, 1));  // "one" on the bottom line
  player.update(2000, c);
  CHECK(cell_lit(c, 0, 0));  // "one" on top
  CHECK(cell_lit(c, 0, 1));  // "three" below
  CHECK_FALSE(c.any_lit(0, 7, c.width(), 5));
}

TEST_CASE("valign places short pages and the scroll line") {
  Message b = Markup().parse("{valign:bottom}Hi");
  CHECK(paginate(b, b.sections[0], kTwoLines)[0].glyphs[0].y == 12);
  Geometry three{5, 7, 1, 5, 9, 3};
  Message m = Markup().parse("{valign:middle}Hi");
  CHECK(paginate(m, m.sections[0], three)[0].glyphs[0].y == 12);
  Message two = Markup().parse("{valign:middle}aaaa bbbb cccc dddd");  // two lines on three: no middle, so top
  CHECK(paginate(two, two.sections[0], three)[0].glyphs[0].y == 0);
  Message s = Markup().parse("{mode:scroll}{valign:bottom}ab");
  CHECK(make_strip(s, s.sections[0], kTwoLines).glyphs[0].y == 12);
  Message t = Markup().parse("{mode:scroll}ab");
  CHECK(make_strip(t, t.sections[0], kTwoLines).glyphs[0].y == 0);  // top, as before
  CHECK(Markup().parse("{valign:up}x").warnings.size() == 1);
}

TEST_CASE("zones each play their own message in their own cells") {
  Zones zones(kTwoLines);
  zones.add({0, 0, 9, 1}).play("A", 0);
  zones.add({0, 1, 9, 1}).play("{mode:scroll}{speed:9}B", 0);
  REQUIRE(zones.size() == 2);
  CHECK(zones[1].geometry() == kTwoLines.part(9, 1));
  Canvas c;
  zones.update(500, c);
  CHECK(c.width() == kTwoLines.width());
  CHECK(cell_lit(c, 0, 0));        // "A" stays
  CHECK_FALSE(cell_lit(c, 0, 1));  // "B" is halfway across the line below
  CHECK(c.any_lit(0, 12, c.width(), 7));
  // The scroll zone draws exactly what a player of one line draws, a line lower.
  Player one(kTwoLines.part(9, 1));
  Canvas d;
  one.play("{mode:scroll}{speed:9}B", 0);
  for (uint32_t now : {600u, 900u, 1400u}) {
    zones.update(now, c);
    one.update(now, d);
    for (int y = 0; y < d.height(); ++y) {
      for (int x = 0; x < d.width(); ++x) REQUIRE(c.get(x, y + 12) == d.get(x, y));
    }
  }
  CHECK_FALSE(zones.done());
  zones.update(10000, c);
  CHECK(zones.done());
}

TEST_CASE("the player takes a tiling only for its own geometry") {
  Player p(kStack);
  CHECK(p.tiling().size() == 1);  // the whole display, until told
  CHECK_FALSE(p.set_tiling(Tiling::grid(kTwoLines, 9, 1)));
  CHECK_FALSE(p.set_tiling(Tiling(kStack, {{0, 0, 10, 1}, {9, 0, 9, 1}})));
  CHECK(p.set_tiling(Tiling::grid(kStack, 9, 1)));
  CHECK(p.tiling().size() == 4);
}

TEST_CASE("test-tiles lights each board in turn with its number and an arrow") {
  Player p(kStack);
  REQUIRE(p.set_tiling(Tiling(kStack, {{0, 0, 9, 1}, {9, 0, 9, 1, true}, {0, 1, 9, 1}, {9, 1, 9, 1}})));
  Canvas c(kStack);
  p.play("{anim:test-tiles}", 0);
  p.update(0, c);
  CHECK(cell_lit(c, 0, 0));
  CHECK_FALSE(cell_lit(c, 9, 0));
  CHECK_FALSE(cell_lit(c, 0, 1));
  CHECK(c.get(2, 0).level() == level::bright);       // "1"
  CHECK(c.get(0, 3).level() == 0);                   // ...dark around it
  CHECK(c.get(20, 3).level() == level::faint);       // the rest of the board faint
  for (int y = 0; y < 7; ++y) CHECK(c.get(8 * 6 + 2, y).level() == level::bright);  // the arrow's shaft
  // Board 2 is upside down, but is drawn the right way up on the display: the driver turns it.
  p.update(1500, c);
  CHECK_FALSE(cell_lit(c, 0, 0));
  CHECK(cell_lit(c, 9, 0));
  CHECK(c.get(9 * 6 + 2, 0).level() == level::bright);
  p.update(4600, c);
  CHECK(cell_lit(c, 9, 1));
  CHECK_FALSE(p.done());
  p.update(6000, c);
  CHECK(p.done());
}

TEST_CASE("test-gaps sweeps every virtual column and row, gaps included") {
  Player p(kTwoLines);
  Canvas c(kTwoLines);
  p.play("{anim:test-gaps}", 0);
  p.update(0, c);
  CHECK(c.get(0, 0).lit());
  CHECK(c.get(0, 18).lit());
  CHECK_FALSE(c.get(1, 0).lit());
  p.update(250, c);
  CHECK(c.get(5, 0).lit());  // the gap column: nothing shows on the display, but it takes its turn
  p.update(53 * 50 + 8 * 50, c);
  CHECK(c.get(10, 8).lit());  // a gap row between the lines
  CHECK_FALSE(c.get(10, 7).lit());
  p.update((53 + 19) * 50, c);
  CHECK(p.done());
}
