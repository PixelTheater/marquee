#include <doctest.h>

#include "marquee.h"

using namespace marquee;

namespace {
const Geometry kSign{5, 7, 1, 0, 9, 1};

Canvas screen(char ch, int col) {
  Canvas c(kSign);
  const Font& f = fonts::classic5x7;
  draw_glyph(c, kSign.cell_left(col), 0, f, f.glyph(static_cast<uint32_t>(ch)), Rgb(200, 100, 0));
  return c;
}

Canvas run(int index, const Canvas& from, const Canvas& to, float t) {
  Canvas out(kSign);
  uint32_t ms = transition_ms(index, to, 0);
  transition_info(index).fn({from, to, out, t, ms ? ms : 1, fonts::classic5x7, 7});
  return out;
}
}  // namespace

TEST_CASE("every transition starts at the old screen and ends at the new one") {
  Canvas from = screen('A', 0), to = screen('B', 2);
  for (int i = 0; i < transition_count(); ++i) {
    std::string name = transition_info(i).name;
    CAPTURE(name);
    CHECK(run(i, from, to, 1.0f) == to);
    if (name == "cut" || name == "type") continue;  // cut has no start; type starts blank
    CHECK(run(i, from, to, 0.0f) == from);
  }
}

TEST_CASE("type starts blank and shows a cursor while typing") {
  Canvas from = screen('A', 0), to = screen('B', 2);
  int i = find_transition("type");
  Canvas start = run(i, from, to, 0.0f);
  CHECK_FALSE(start.any_lit(kSign.cell_left(1), 0, 5, 7));
  CHECK(start.any_lit(kSign.cell_left(0), 6, 5, 1));  // the cursor in cell 0
}

TEST_CASE("slide-left is halfway across at t = 0.5") {
  Canvas from = screen('A', 0), to = screen('B', 0);
  Canvas mid = run(find_transition("slide-left"), from, to, 0.5f);
  // The new 'B' (cell 0) has moved in to the middle of the 54-pixel span: x = 27.
  CHECK(mid.get(27, 0) == to.get(0, 0));
}

TEST_CASE("the typewriter takes longer for longer screens") {
  int i = find_transition("type");
  CHECK(transition_ms(i, screen('A', 8), 0) > transition_ms(i, screen('A', 0), 0));
  CHECK(transition_ms(i, screen('A', 8), 999) == 999);
}

TEST_CASE("names") {
  CHECK(find_transition("cut") == 0);
  CHECK(find_transition("flip") > 0);
  CHECK(find_transition("zoom") == -1);
  CHECK(find_animation("meteor") >= 0);
}

TEST_CASE("animations draw without trouble on odd sizes") {
  Geometry tiny{5, 7, 1, 0, 1, 1};
  for (int i = 0; i < animation_count(); ++i) {
    CAPTURE(animation_info(i).name);
    auto a = animation_info(i).make();
    a->begin(tiny, 5);
    Canvas c(tiny);
    for (uint32_t ms = 0; ms < 20000; ms += 333) a->render(ms, c);
    CHECK(c.width() == tiny.width());
  }
}
