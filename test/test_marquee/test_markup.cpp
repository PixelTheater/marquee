#include <doctest.h>

#include <string>

#include "marquee.h"

using namespace marquee;

namespace {
std::string text_of(const Message& m) {
  std::string s;
  for (const Element& e : m.elements) {
    if (e.kind == Element::Kind::glyph && e.value < 128) s += static_cast<char>(e.value);
    if (e.kind == Element::Kind::pause) s += '|';
  }
  return s;
}
const Style& style_of(const Message& m, size_t k) { return m.styles[m.elements[k].style]; }
}  // namespace

TEST_CASE("plain text is one section") {
  Message m = Markup().parse("Hi there");
  CHECK(text_of(m) == "Hi there");
  REQUIRE(m.sections.size() == 1);
  CHECK(m.sections[0].begin == 0);
  CHECK(m.sections[0].end == 8);
  CHECK(m.warnings.empty());
}

TEST_CASE("brightness and colour spans") {
  Message m = Markup().parse("{b}A{/b}B{b:dim}C{/}{c:#ff8000}D{/c}{b:40}E");
  CHECK(text_of(m) == "ABCDE");
  CHECK(style_of(m, 0).level == level::bright);
  CHECK(style_of(m, 0).level_set);
  CHECK(style_of(m, 1).level == level::normal);
  CHECK(style_of(m, 2).level == level::dim);
  CHECK(style_of(m, 3).color == Rgb(255, 128, 0));
  CHECK(style_of(m, 4).level == 40);
}

TEST_CASE("closing a span closes the spans opened inside it") {
  Message m = Markup().parse("{b}{c:red}x{/c}y{/b}z");
  CHECK(style_of(m, 0).color == Rgb(255, 0, 0));
  CHECK(style_of(m, 0).level == level::bright);
  CHECK(style_of(m, 1).color == colors::white);
  CHECK(style_of(m, 1).level == level::bright);
  CHECK(style_of(m, 2).level == level::normal);
}

TEST_CASE("fonts, effects and invert") {
  Message m = Markup().parse("{font:retro}a{/font}{fx:blink}b{/fx}{inv}c");
  CHECK(style_of(m, 0).font == &fonts::retro4x6);
  CHECK(style_of(m, 1).font == nullptr);
  CHECK(style_of(m, 1).effect == Effect::blink);
  CHECK(style_of(m, 2).invert);
}

TEST_CASE("literal braces and unknown tags") {
  CHECK(text_of(Markup().parse("{{x}}")) == "{x}");
  Message m = Markup().parse("a {nope} b");
  CHECK(text_of(m) == "a {nope} b");
  CHECK(m.warnings.size() == 1);
  Message u = Markup().parse("a{b");
  CHECK(text_of(u) == "a{b");
  CHECK(u.warnings.size() == 1);
}

TEST_CASE("newlines and {page} start sections that inherit settings") {
  Message m = Markup().parse("{mode:scroll}{speed:10}{align:center}a\nb{page}{mode:step}c");
  REQUIRE(m.sections.size() == 3);
  CHECK(m.sections[0].mode == Mode::scroll);
  CHECK(m.sections[0].cps == doctest::Approx(10));
  CHECK(m.sections[1].mode == Mode::scroll);
  CHECK(m.sections[1].cps == doctest::Approx(10));
  CHECK(m.sections[1].align == Align::center);
  CHECK(m.sections[2].mode == Mode::step);
  CHECK(m.sections[2].begin == 2);
}

TEST_CASE("empty lines don't make empty sections") {
  CHECK(Markup().parse("a\n\n\nb").sections.size() == 2);
}

TEST_CASE("transitions, holds and scroll range") {
  Message m = Markup().parse("{tr:slide-up:250ms}{hold:3s}x{page}{scroll:fit}y");
  REQUIRE(m.sections.size() == 2);
  CHECK(m.sections[0].transition == find_transition("slide-up"));
  CHECK(m.sections[0].transition_ms == 250);
  CHECK(m.sections[0].hold_ms == 3000);
  CHECK(m.sections[1].mode == Mode::scroll);
  CHECK(m.sections[1].range == Range::fit);
  CHECK(m.sections[1].transition == find_transition("slide-up"));
}

TEST_CASE("pauses and icons are elements") {
  Message m = Markup().parse("a{pause:1.5s}b{icon:note}");
  REQUIRE(m.elements.size() == 4);
  CHECK(m.elements[1].kind == Element::Kind::pause);
  CHECK(m.elements[1].value == 1500);
  CHECK(m.elements[3].value == 0x266A);
}

TEST_CASE("an animation is a section of its own") {
  Message m = Markup().parse("x{anim:meteor:3s}y");
  REQUIRE(m.sections.size() == 3);
  CHECK(m.sections[0].animation == -1);
  CHECK(m.sections[1].animation == find_animation("meteor"));
  CHECK(m.sections[1].animation_ms == 3000);
  CHECK(m.sections[1].begin == m.sections[1].end);
  CHECK(m.sections[2].animation == -1);
}

TEST_CASE("custom tags insert text") {
  Markup mk;
  mk.add_tag("name", [](std::string_view arg) { return arg.empty() ? std::string("Ada") : std::string(arg); });
  CHECK(text_of(mk.parse("Hi {name}!")) == "Hi Ada!");
  CHECK(text_of(mk.parse("Hi {name:Bo}")) == "Hi Bo");
}

TEST_CASE("caps emphasis, RetroText's rule") {
  Message m = Markup().parse("{emph:caps}NEW price 42 {b:faint}OK");
  CHECK(style_of(m, 0).level == level::bright);   // N
  CHECK(style_of(m, 4).level == level::dim);      // p
  CHECK(style_of(m, 10).level == level::normal);  // 4
  CHECK(style_of(m, 13).level == level::faint);   // O: set by markup, left alone
}

TEST_CASE("durations") {
  uint32_t ms = 0;
  CHECK(parse_duration("2s", ms));
  CHECK(ms == 2000);
  CHECK(parse_duration("500ms", ms));
  CHECK(ms == 500);
  CHECK(parse_duration("1.5", ms));
  CHECK(ms == 1500);
  CHECK_FALSE(parse_duration("soon", ms));
  CHECK_FALSE(parse_duration("", ms));
}

TEST_CASE("bad values warn and leave the text alone") {
  Message m = Markup().parse("{tr:zoom}{speed:fast}{font:comic}x");
  CHECK(text_of(m) == "x");
  CHECK(m.warnings.size() == 3);
}
