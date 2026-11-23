#include <doctest.h>

#include "marquee.h"

using namespace marquee;

namespace {
const Geometry kSign{5, 7, 1, 0, 9, 1};
}

TEST_CASE("pages wrap at word boundaries") {
  Message m = Markup().parse("Hello world again");
  auto pages = paginate(m, m.sections[0], kSign);
  REQUIRE(pages.size() == 3);
  CHECK(pages[0].glyphs.size() == 5);
  CHECK(pages[0].glyphs[0].x == 0);
  CHECK(pages[0].glyphs[1].x == 6);
  CHECK(pages[0].glyphs[4].x == 24);
  CHECK(pages[1].glyphs[0].element == 6);  // 'w'
}

TEST_CASE("words that fit share a line") {
  Message m = Markup().parse("Hi you all");
  auto pages = paginate(m, m.sections[0], kSign);
  REQUIRE(pages.size() == 2);
  CHECK(pages[0].chars == 6);  // "Hi you"
  CHECK(pages[1].chars == 3);
}

TEST_CASE("alignment") {
  Message c = Markup().parse("{align:center}Hi");
  CHECK(paginate(c, c.sections[0], kSign)[0].glyphs[0].x == 18);  // (9 - 2) / 2 = 3 cells in
  Message r = Markup().parse("{align:right}Hi");
  CHECK(paginate(r, r.sections[0], kSign)[0].glyphs[0].x == 42);
}

TEST_CASE("a word longer than the display is split") {
  Message m = Markup().parse("ABCDEFGHIJKL");
  auto pages = paginate(m, m.sections[0], kSign);
  REQUIRE(pages.size() == 2);
  CHECK(pages[0].chars == 9);
  CHECK(pages[1].chars == 3);
}

TEST_CASE("two-row displays put two lines on a page") {
  Geometry g{5, 7, 1, 1, 9, 2};
  Message m = Markup().parse("one two three");
  auto pages = paginate(m, m.sections[0], g);
  REQUIRE(pages.size() == 1);
  CHECK(pages[0].glyphs.back().y == 8);
}

TEST_CASE("pauses add to the page's time") {
  Message m = Markup().parse("a{pause:1s} b");
  CHECK(paginate(m, m.sections[0], kSign)[0].pause_ms == 1000);
}

TEST_CASE("strips place characters a pitch apart and record pauses") {
  Message m = Markup().parse("ab{pause:2s}c");
  Strip s = make_strip(m, m.sections[0], kSign);
  REQUIRE(s.glyphs.size() == 3);
  CHECK(s.glyphs[2].x == 12);
  CHECK(s.length == 18);
  REQUIRE(s.pauses.size() == 1);
  CHECK(s.pauses[0].at == 12);
  CHECK(s.pauses[0].ms == 2000);
}
