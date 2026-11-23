#pragma once
// Animations: whole-display scenes (meteors, a space flight, test patterns). Unlike transitions they keep state
// between frames, so the player makes a fresh one each time it plays one.

#include <cstdint>
#include <memory>
#include <string_view>

#include "marquee/canvas.h"
#include "marquee/tiling.h"

namespace marquee {

class Animation {
 public:
  virtual ~Animation() = default;
  // Called before begin() with the boards the display is built from (Player::set_tiling). Only test patterns
  // need it.
  virtual void tiles(const Tiling& t) { (void)t; }
  // Called once before the first frame.
  virtual void begin(const Geometry& g, uint32_t seed) {
    (void)g;
    (void)seed;
  }
  // Draws the frame `ms` milliseconds after the start. Calls come with ms rising, at any rate.
  virtual void render(uint32_t ms, Canvas& out) = 0;
  // How long one natural run lasts on this display (after begin), or 0 to use AnimationInfo::ms.
  virtual uint32_t natural_ms() const { return 0; }
};

struct AnimationInfo {
  const char* name;
  std::unique_ptr<Animation> (*make)();
  uint32_t ms;  // default duration
};

// Index of an animation by name, or -1.
int find_animation(std::string_view name);
const AnimationInfo& animation_info(int index);
int animation_count();
// Adds an animation of your own; returns its index. Keeps the name pointer.
int add_animation(const AnimationInfo& info);

}  // namespace marquee
