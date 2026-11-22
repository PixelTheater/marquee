#include <doctest.h>

#include "marquee.h"

using namespace marquee;

namespace {
const Geometry kSign{5, 7, 1, 0, 9, 1};

Strip strip_of(const char* text, Section& s) {
  static Message m;
  m = Markup().parse(text);
  s = m.sections[0];
  return make_strip(m, s, kSign);
}

bool cell_lit(const Canvas& c, int col) { return c.any_lit(kSign.cell_left(col), 0, kSign.cell_w, kSign.cell_h); }
}  // namespace

TEST_CASE("scroll through: in from the right, out past the left") {
  Section s;
  Strip st = strip_of("{mode:scroll}{speed:6}abc", s);
  ScrollPlan p(st, s, kSign);
  // 6 chars/s at a 6-pixel pitch is 36 px/s; the trip is 54 + 18 = 72 px.
  CHECK(p.start() == doctest::Approx(-54));
  CHECK(p.end() == doctest::Approx(18));
  CHECK(p.duration() == 2000);
  CHECK(p.offset(0) == doctest::Approx(-54));
  CHECK(p.offset(1000) == doctest::Approx(-18));
  CHECK(p.offset(9999) == doctest::Approx(18));
}

TEST_CASE("a pause stops the scroll once the text before it is on the display") {
  Section s;
  Strip st = strip_of("{mode:scroll}{speed:6}ab{pause:2s}c", s);
  ScrollPlan p(st, s, kSign);
  CHECK(p.duration() == 4000);
  CHECK(p.offset(1000) == doctest::Approx(-42));  // stopped where 'c' would enter
  CHECK(p.offset(2300) == doctest::Approx(-42));
  CHECK(p.offset(2400) == doctest::Approx(-42 + 66.67 * 0.036).epsilon(0.01));
}

TEST_CASE("step mode moves a whole cell at a time") {
  Section s;
  Strip st = strip_of("{mode:step}{speed:6}abc", s);
  ScrollPlan p(st, s, kSign);
  CHECK(p.offset(1000) == doctest::Approx(-18));
  CHECK(p.offset(1150) == doctest::Approx(-18));
  CHECK(p.offset(1170) == doctest::Approx(-12));
}

TEST_CASE("scroll fit: holds, travels the overflow, holds") {
  Section s;
  Strip st = strip_of("{scroll:fit}{speed:6}ABCDEFGHIJKL", s);
  ScrollPlan p(st, s, kSign);
  CHECK(p.start() == doctest::Approx(0));
  CHECK(p.end() == doctest::Approx(18));
  CHECK(p.duration() == 2500);
  CHECK(p.offset(500) == doctest::Approx(0));
  CHECK(p.offset(1250) == doctest::Approx(9));
  CHECK(p.offset(2400) == doctest::Approx(18));
}

TEST_CASE("pages: each page holds for its reading time, then the next") {
  Player player(kSign);
  Canvas c(kSign);
  player.play("Hello world", 0);
  player.update(0, c);
  CHECK(player.page() == 0);
  CHECK(cell_lit(c, 0));
  CHECK_FALSE(cell_lit(c, 6));
  player.update(1499, c);
  CHECK(player.page() == 0);
  player.update(1500, c);
  CHECK(player.page() == 1);
  CHECK_FALSE(player.done());
  player.update(3000, c);
  CHECK(player.done());
  CHECK(cell_lit(c, 0));  // the last page stays up
}

TEST_CASE("update catches up when calls are far apart") {
  Player player(kSign);
  Canvas c(kSign);
  player.play("one\ntwo\nthree", 0);
  player.update(4600, c);
  CHECK(player.section() == 2);
}

TEST_CASE("a fade passes through dark") {
  Player player(kSign);
  Canvas c(kSign);
  player.play("{tr:fade}A", 0);
  player.update(300, c);
  CHECK_FALSE(c.any_lit(0, 0, c.width(), c.height()));
  player.update(450, c);
  Rgb mid = c.get(2, 0);  // 'A' top centre
  CHECK(mid.level() > 40);
  CHECK(mid.level() < 120);
  player.update(700, c);
  CHECK(c.get(2, 0).level() == level::normal);
}

TEST_CASE("an animation section runs for its time") {
  Player player(kSign);
  Canvas c(kSign);
  player.play("{anim:test-fill:1s}", 0);
  player.update(500, c);
  CHECK(c.get(0, 0).level() == 255);
  CHECK_FALSE(player.done());
  player.update(1000, c);
  CHECK(player.done());
}

TEST_CASE("test-cols has one pass per LED column") {
  Player player(kSign);
  Canvas c(kSign);
  player.play("{anim:test-cols}", 0);
  player.update(250 * 5, c);  // the sixth LED column is past the gap
  CHECK(c.get(6, 3).lit());
  CHECK_FALSE(c.get(5, 3).lit());
  player.update(250 * 45, c);
  CHECK(player.done());
}

TEST_CASE("skip ends the page early") {
  Player player(kSign);
  Canvas c(kSign);
  player.play("one\ntwo", 0);
  player.update(10, c);
  player.skip(20);
  player.update(30, c);
  CHECK(player.section() == 1);
}

TEST_CASE("an empty message is done at once") {
  Player player(kSign);
  player.play("", 0);
  CHECK(player.done());
}

TEST_CASE("playlist order") {
  Playlist list;
  list.add("a");
  list.add("b");
  Rng rng(3);
  CHECK(list.next(rng) == "a");
  CHECK(list.next(rng) == "b");
  CHECK(list.next(rng) == "a");
  list.set_order(Playlist::Order::shuffle);
  std::string last = list.next(rng);
  for (int i = 0; i < 20; ++i) {
    std::string n = list.next(rng);
    CHECK(n != last);
    last = n;
  }
}
