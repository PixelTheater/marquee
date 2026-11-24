// Levels: the map from perceptual levels to LED duties, and animations and transitions drawn at the level of
// their markup.

#include <doctest.h>

#include "marquee.h"

using namespace marquee;

namespace {
const Geometry kSign{5, 7, 1, 0, 9, 1};

uint8_t peak(const Canvas& c) {
  uint8_t top = 0;
  for (int i = 0; i < c.width() * c.height(); ++i) top = c.pixels()[i].level() > top ? c.pixels()[i].level() : top;
  return top;
}
}  // namespace

TEST_CASE("the level map applies gamma: the named levels as duties") {
  LevelMap m;
  CHECK(m.duty(0) == 0);
  CHECK(m.duty(level::bright) == 255);
  CHECK(m.duty(level::normal) == 91);
  CHECK(m.duty(level::dim) == 12);
  CHECK(m.duty(level::faint) == 1);
  for (int l = 1; l < 255; ++l) CHECK(m.duty(static_cast<uint8_t>(l)) <= m.duty(static_cast<uint8_t>(l + 1)));
  CHECK(LevelMap(1.0f).duty(128) == 128);  // gamma 1: duty = level
}

TEST_CASE("brightness is perceptual and goes before gamma") {
  LevelMap m;
  m.set_brightness(128);
  CHECK(m.duty(level::bright) == LevelMap().duty(128));
  CHECK(m.duty(level::bright) == 56);
  CHECK(m.duty(level::normal) == 20);
  CHECK(m.duty(level::dim) == 3);
  CHECK(m.duty(level::faint) == 1);  // the floor
  m.set_brightness(0);
  CHECK(m.duty(level::bright) == 0);
  CHECK(m.duty(Rgb(255, 255, 255)) == Rgb());
}

TEST_CASE("the floor keeps anything lit visible, and nothing else") {
  LevelMap m(2.2f, 20);
  CHECK(m.duty(1) == 1);
  CHECK(m.duty(level::bright) == 1);
  m.set_floor(3);
  CHECK(m.duty(1) == 3);
  CHECK(m.duty(0) == 0);
  m.set_brightness(255);
  CHECK(m.duty(level::normal) == 91);  // above the floor, unchanged
  m.set_floor(0);
  CHECK(m.duty(1) == 0);  // no floor: the very dimmest levels round to off
}

TEST_CASE("colour duties: each channel through gamma, the floor keeping the hue") {
  LevelMap m;
  const Rgb amber(255, 96, 0);
  CHECK(m.duty(colors::white) == Rgb(255, 255, 255));
  CHECK(m.duty(amber) == Rgb(255, 30, 0));
  CHECK(m.duty(amber).r == m.duty(amber.level()));  // the brightest channel matches the single-colour duty
  CHECK(m.duty(Rgb(24, 24, 24)) == Rgb(1, 1, 1));
  // Below the floor the brightest channel is lifted to it, and green keeps its 12% share of red's light.
  m.set_brightness(10);
  m.set_floor(8);
  CHECK(m.duty(amber) == Rgb(8, 1, 0));
  CHECK(m.duty(Rgb(0, 0, 40)) == Rgb(0, 0, 8));
  m.set_floor(1);
  CHECK(m.duty(amber) == Rgb(1, 0, 0));  // one step: red alone, as near as 8 bits get
}

TEST_CASE("an animation is drawn at the level of the {b} open at its tag") {
  Message m = Markup().parse("{b:dim}{anim:test-fill}");
  REQUIRE(m.sections.size() == 1);
  CHECK(m.sections[0].animation_level == level::dim);
  CHECK(Markup().parse("{anim:test-fill}").sections[0].animation_level == level::bright);
  CHECK(Markup().parse("{b:dim}hi{/b}{anim:test-fill}").sections[1].animation_level == level::bright);
  CHECK(Markup().parse("{b:40}{anim:meteor}{/b}{anim:test-fill}").sections[1].animation_level == level::bright);

  Player p(kSign);
  Canvas c(kSign);
  p.play("{b:dim}{anim:test-fill}", 0);
  p.update(100, c);
  CHECK(c.get(0, 0).level() == level::dim);
  p.play("{anim:test-fill}", 200);
  p.update(300, c);
  CHECK(c.get(0, 0).level() == level::bright);
  // A meteor at faint stays at faint or below all the way through.
  p.play("{b:faint}{anim:meteor}", 0);
  for (uint32_t t = 0; t < 3000; t += 50) {
    p.update(t, c);
    REQUIRE(peak(c) <= level::faint);
  }
}

TEST_CASE("a wipe's edge and the typing cursor are no brighter than the text") {
  Canvas from(kSign), to(kSign);
  const Font& f = fonts::classic5x7;
  draw_glyph(to, 0, 0, f, f.glyph('B'), scale(colors::white, level::dim));
  Canvas out(kSign);
  transition_info(find_transition("wipe")).fn({from, to, out, 0.5f, 400, f, 7});
  CHECK(peak(out) == level::dim);
  out.clear();
  transition_info(find_transition("type")).fn({from, to, out, 0.0f, 1200, f, 7});
  CHECK(out.any_lit(0, 6, 5, 1));  // the cursor
  CHECK(peak(out) == level::dim);
  // Between dark screens the edge is bright, as before.
  out.clear();
  transition_info(find_transition("wipe")).fn({from, from, out, 0.5f, 400, f, 7});
  CHECK(peak(out) == level::bright);
}
