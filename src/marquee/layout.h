#pragma once
// Layout: where each character of a section goes, either as pages word-wrapped to the display or as one long
// strip for scrolling. Characters sit on the cell grid: one character per cell, one cell pitch apart.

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
// split. Spaces at a line break are dropped.
std::vector<Page> paginate(const Message& m, const Section& s, const Geometry& g);

struct Strip {
  struct Pause {
    int x;        // strip position of the character after the pause
    uint32_t ms;
  };
  std::vector<Placed> glyphs;  // x from 0, one pitch per character; y is the first cell row
  int width = 0;               // characters * pitch
  std::vector<Pause> pauses;
};

Strip make_strip(const Message& m, const Section& s, const Geometry& g);

}  // namespace marquee
