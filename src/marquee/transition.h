#pragma once
// Transitions: how one screen gives way to the next. A transition only draws: given the old frame, the new
// frame and the progress t (0 to 1), it fills `out`. It keeps no state, so any transition works with any
// content and can be checked at any t.

#include <cstdint>
#include <string_view>

#include "marquee/canvas.h"
#include "marquee/font.h"

namespace marquee {

struct TransitionFrame {
  const Canvas& from;   // what was showing (frozen)
  const Canvas& to;     // what comes next (drawn fresh each frame)
  Canvas& out;
  float t;              // 0 = all `from`, 1 = all `to`
  uint32_t ms;          // the transition's whole duration
  const Font& font;     // for transitions that draw glyphs (the cursor, the flip's spinning letters)
  uint32_t seed;
};

using TransitionFn = void (*)(const TransitionFrame&);

struct TransitionInfo {
  const char* name;
  TransitionFn fn;
  uint16_t ms;            // default duration
  uint16_t ms_per_cell;   // added per non-blank cell of the new screen (the typewriter's typing)
};

// Index of a transition by name, or -1. Index 0 is "cut".
int find_transition(std::string_view name);
const TransitionInfo& transition_info(int index);
int transition_count();
// Adds a transition of your own; returns its index. Keeps the name pointer.
int add_transition(const TransitionInfo& info);

// Duration for a screen, from the transition's defaults; `override_ms` wins when it is not 0.
uint32_t transition_ms(int index, const Canvas& to, uint16_t override_ms);

}  // namespace marquee
