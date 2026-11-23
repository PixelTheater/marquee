#pragma once
// Layout: where each character of a section goes: as pages word-wrapped to the display, as one long strip for
// scrolling, or as a column of word-wrapped lines for rolling up. Characters sit on the cell grid: one character
// per cell, one cell pitch apart.

#include <cstdint>
#include <vector>

#include "marquee/geometry.h"
#include "marquee/message.h"

namespace marquee {

struct Placed {
  int x, y;          // top-left of the character's cell, in virtual pixels
  uint32_t element;  // index into Message::elements
};

struct Page {
  std::vector<Placed> glyphs;
  uint32_t chars = 0;     // characters on the page, spaces included (for the reading time)
  uint32_t pause_ms = 0;  // {pause} tags inside the page
};

// Word-wraps a section into pages of geometry.rows lines of geometry.cols cells. Words longer than a line are
// split. Spaces at a line break are dropped. A page with fewer lines than the display sits where the section's
// valign puts it.
std::vector<Page> paginate(const Message& m, const Section& s, const Geometry& g);

// What a scroll or roll moves past the display: the characters, laid out from 0 along the direction of travel.
struct Strip {
  struct Pause {
    int at;       // position along the strip of the text after the pause
    uint32_t ms;
  };
  std::vector<Placed> glyphs;
  int length = 0;  // along the direction of travel, in virtual pixels
  std::vector<Pause> pauses;
};

// One line of characters for a scroll: x from 0, a pitch apart; y is the top of the line valign picks.
Strip make_strip(const Message& m, const Section& s, const Geometry& g);

// Word-wrapped lines for a roll, as for pages: line k at y = k * pitch_y, aligned across by the section's align.
// A pause takes effect at the end of its line.
Strip make_roll(const Message& m, const Section& s, const Geometry& g);

}  // namespace marquee
