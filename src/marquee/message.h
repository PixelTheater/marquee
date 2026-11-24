#pragma once
// A parsed message: styled characters and pauses, split into sections at page breaks. Each section says how
// it is shown (mode, transition, speed, alignment, hold), or that it is an animation instead of text.

#include <cstdint>
#include <string>
#include <vector>

#include "marquee/color.h"
#include "marquee/font.h"
#include "marquee/levels.h"

namespace marquee {

enum class Effect : uint8_t { none, blink, pulse, sparkle, rainbow };

struct Style {
  const Font* font = nullptr;  // nullptr: the player's font
  Rgb color = colors::white;
  uint8_t level = level::normal;
  Effect effect = Effect::none;
  bool invert = false;      // lit cell, unlit glyph
  bool level_set = false;   // level came from markup, so emphasis rules leave it alone

  bool operator==(const Style& o) const {
    return font == o.font && color == o.color && level == o.level && effect == o.effect && invert == o.invert &&
           level_set == o.level_set;
  }
};

enum class Mode : uint8_t {
  pages,   // word-wrapped to the display, a page at a time (text that fits is simply shown)
  scroll,  // smooth, a virtual pixel at a time
  step,    // a whole cell at a time
  roll,    // word-wrapped lines moving up a virtual pixel at a time, through the gaps between lines
};

enum class Align : uint8_t { left, center, right };

// Which lines a page with fewer lines than the display uses, and the line a scroll runs on.
enum class VAlign : uint8_t { top, middle, bottom };

enum class Range : uint8_t {
  through,  // scroll in from the right edge and out past the left
  fit,      // start flush left, stop when the end is flush right, hold at both ends
};

enum class Emphasis : uint8_t {
  none,
  caps,  // RetroText's rule: ALL-CAPS words bright, numbers normal, everything else dim
};

struct Element {
  enum class Kind : uint8_t { glyph, pause };
  Kind kind = Kind::glyph;
  uint8_t style = 0;   // index into Message::styles
  uint32_t value = 0;  // glyph: code point; pause: milliseconds
};

struct Section {
  uint32_t begin = 0, end = 0;   // element range [begin, end)
  Mode mode = Mode::pages;
  Align align = Align::left;
  VAlign valign = VAlign::top;
  Range range = Range::through;
  Emphasis emphasis = Emphasis::none;
  float cps = 6.0f;              // characters per second: scroll speed, step rate, reading speed for pages
                                 // and rolls (a roll moves a line every cols / cps seconds)
  int16_t transition = 0;        // how each page (or the scroll) comes in: index from find_transition()
  uint16_t transition_ms = 0;    // 0: that transition's own default
  uint32_t hold_ms = 0;          // pages: time per page, 0 = from the reading speed; fit scroll: at each end;
                                 // roll: at each line (and at each end for fit)
  int16_t animation = -1;        // >= 0: this section plays that animation instead of text
  uint32_t animation_ms = 0;     // 0: the animation's own default
  uint8_t animation_level = level::bright;  // the {b} level at the {anim} tag: the animation is scaled by
                                            // level / 255, so {b:dim}{anim:meteor} is a dim meteor
};

struct Message {
  std::vector<Element> elements;
  std::vector<Style> styles;
  std::vector<Section> sections;
  std::vector<std::string> warnings;   // tags that were not understood, kept as text or ignored
};

}  // namespace marquee
