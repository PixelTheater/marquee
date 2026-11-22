#include <doctest.h>

#include "marquee.h"

using namespace marquee;

TEST_CASE("fonts map code points to glyphs") {
  CHECK(fonts::classic5x7.glyph('A') == 65);
  CHECK(fonts::classic5x7.glyph(0x266A) == 13);   // ♪ is CP437 13
  CHECK(fonts::classic5x7.glyph(0x00E9) == 0x82);  // é is CP437 0x82
  CHECK(fonts::classic5x7.glyph(0x4E00) == -1);
  CHECK(fonts::modern4x6.glyph('A') == 33);
  CHECK(fonts::modern4x6.glyph(0x00E9) == 109);
  CHECK(fonts::modern4x6.glyph(0x00C9) == -1);     // É: no glyph, folds to E
  CHECK(fonts::icons4x6.glyph('A') == -1);
  CHECK(fonts::icons4x6.glyph(0x2605) == 9);       // ★
}

TEST_CASE("glyph pixels read left to right, top to bottom") {
  const Font& f = fonts::classic5x7;
  int a = f.glyph('A');
  CHECK(f.pixel(a, 2, 0));    // ..#..
  CHECK_FALSE(f.pixel(a, 0, 0));
  CHECK(f.pixel(a, 0, 6));    // #...#
  CHECK(f.pixel(a, 4, 6));
  CHECK(f.blank(f.glyph(' ')));
  CHECK_FALSE(f.blank(a));
}

TEST_CASE("the 5x7 font raises descenders into seven rows") {
  const Font& f = fonts::classic5x7;
  int g = f.glyph('g');
  bool bottom = false;
  for (int x = 0; x < 5; ++x) bottom |= f.pixel(g, x, 6);
  CHECK(bottom);  // the tail is on the last row, not cut off
}

TEST_CASE("accents fold to plain letters") {
  CHECK(fold_accent(0xE9) == 'e');
  CHECK(fold_accent(0xC0) == 'A');
  CHECK(fold_accent(0x17D) == 'Z');
  CHECK(fold_accent(0x141) == 'L');
  CHECK(fold_accent(0xD7) == 0);  // ×
  CHECK(fold_accent('A') == 0);
}

TEST_CASE("UTF-8 decoding") {
  size_t i = 0;
  CHECK(next_utf8("\xC3\xA9", i) == 0xE9);
  CHECK(i == 2);
  i = 0;
  CHECK(next_utf8("\xE2\x82\xAC", i) == 0x20AC);
  i = 0;
  CHECK(next_utf8("\xF0\x9F\x98\x80", i) == 0x1F600);
  i = 0;
  CHECK(next_utf8(std::string_view("\xE2\x82", 2), i) == 0xFFFD);
  CHECK(i == 1);
}

TEST_CASE("fonts by name") {
  CHECK(find_font("retro") == &fonts::retro4x6);
  CHECK(find_font("classic8") == &fonts::classic5x8);
  CHECK(find_font("nope") == nullptr);
}

TEST_CASE("font chain falls back to icons, then plain letters, then ?") {
  FontChain chain(&fonts::modern4x6);
  GlyphRef star = chain.resolve(0x2605);
  CHECK(star.font == &fonts::icons4x6);
  GlyphRef e = chain.resolve(0xC9);  // É
  CHECK(e.font == &fonts::modern4x6);
  CHECK(e.glyph == fonts::modern4x6.glyph('E'));
  GlyphRef q = chain.resolve(0x4E00);
  CHECK(q.glyph == fonts::modern4x6.glyph('?'));
}

TEST_CASE("geometry maps virtual pixels to LEDs around the gaps") {
  Geometry g{5, 7, 1, 0, 9, 1};  // the 5x7 module
  CHECK(g.width() == 53);
  CHECK(g.height() == 7);
  CHECK(g.led_width() == 45);
  CHECK(g.led_x(0) == 0);
  CHECK(g.led_x(4) == 4);
  CHECK(g.led_x(5) == -1);  // the gap column
  CHECK(g.led_x(6) == 5);
  CHECK(g.led_x(52) == 44);
  CHECK(g.led_x(53) == -1);
  CHECK_FALSE(g.lit(5, 0));
  CHECK(g.lit(6, 6));
  Geometry two{5, 8, 1, 1, 8, 2};
  CHECK(two.height() == 17);
  CHECK(two.led_y(8) == -1);
  CHECK(two.led_y(9) == 8);
}

TEST_CASE("colours") {
  Rgb c;
  CHECK(parse_color("#ff8000", c));
  CHECK(c == Rgb(255, 128, 0));
  CHECK(parse_color("#f80", c));
  CHECK(c == Rgb(255, 136, 0));
  CHECK(parse_color("orange", c));
  CHECK_FALSE(parse_color("#12", c));
  CHECK_FALSE(parse_color("mauve", c));
  CHECK(scale(Rgb(255, 128, 0), 128) == Rgb(128, 64, 0));
  CHECK(Rgb(10, 200, 30).level() == 200);
}
