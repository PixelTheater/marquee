#pragma once
// The player shows a message over time. Call update() with the current time as often as you redraw; it draws
// the frame for that moment into a canvas, which the display driver then shows. It never reads a clock or
// waits, so it runs the same on a microcontroller, in a test or in the desktop preview.
//
//   marquee::Player player(geometry);
//   player.play("Hello {b}WORLD{/b}", now);
//   ...each frame:  player.update(now, canvas); driver.show(canvas);
//   ...when player.done(), play the next message.

#include <cstdint>
#include <memory>
#include <string_view>
#include <vector>

#include "marquee/animation.h"
#include "marquee/canvas.h"
#include "marquee/layout.h"
#include "marquee/markup.h"
#include "marquee/render.h"
#include "marquee/tiling.h"

namespace marquee {

// Scroll and roll timing as a pure function of the time since it began: holds, travel and {pause} stops.
class ScrollPlan {
 public:
  ScrollPlan() = default;
  ScrollPlan(const Strip& strip, const Section& s, const Geometry& g);
  float start() const { return start_; }
  float end() const { return end_; }
  uint32_t duration() const { return duration_; }
  // Strip offset (virtual pixels along the travel) at `ms` after the scroll began; clamps at the end.
  float offset(uint32_t ms) const;

 private:
  struct Stop {
    float at;
    uint32_t ms;
  };
  float start_ = 0, end_ = 0, speed_ = 0;  // speed in pixels per millisecond
  int pitch_ = 1;
  bool step_ = false;
  uint32_t hold_start_ = 0, hold_end_ = 0, duration_ = 0;
  std::vector<Stop> stops_;
};

class Player {
 public:
  explicit Player(const Geometry& g, const Font* font = &fonts::classic5x7);

  const Geometry& geometry() const { return g_; }
  Markup& markup() { return markup_; }       // add your own tags here
  Defaults& defaults() { return defaults_; } // what a message starts with
  FontChain& fonts() { return fonts_; }      // the base font and fallbacks
  void set_monochrome(bool mono) { mono_ = mono; }
  void set_seed(uint32_t seed) { seed_ = seed; }
  // The boards the display is built from, for the test-tiles pattern (by default one board, the whole display).
  // False, and unchanged, if the tiling is for another geometry or isn't valid().
  bool set_tiling(const Tiling& t);
  const Tiling& tiling() const { return tiling_; }

  // Starts a message; the first screen comes in with its section's transition, from whatever was showing.
  void play(std::string_view markup, uint32_t now);
  void play(Message message, uint32_t now);
  // Ends the current section (page, scroll or animation) early.
  void skip(uint32_t now);

  // Draws the frame for `now` into out (resized to the geometry if it isn't).
  void update(uint32_t now, Canvas& out);

  // True once the whole message has been shown; the last frame stays up until the next play().
  bool done() const { return done_; }
  const Message& message() const { return msg_; }
  int section() const { return sec_; }
  int page() const { return page_; }

 private:
  enum class Phase : uint8_t { idle, enter, hold, run };

  void begin_section(uint32_t at);
  void begin_page(uint32_t at);
  void enter(uint32_t at, Phase next);
  void finish_phase(uint32_t at);
  void end_section(uint32_t at);
  void draw_content(uint32_t now, uint32_t rel, Canvas& out);
  uint32_t page_hold(const Page& p, const Section& s) const;
  DrawContext context(uint32_t now) const { return {msg_, refs_, now, mono_, seed_}; }

  Geometry g_;
  Tiling tiling_;
  Markup markup_;
  Defaults defaults_;
  FontChain fonts_;
  bool mono_ = false;
  uint32_t seed_ = 1;

  Message msg_;
  std::vector<GlyphRef> refs_;
  int sec_ = -1, page_ = 0;
  bool done_ = true;
  Phase phase_ = Phase::idle, after_enter_ = Phase::idle;
  uint32_t phase_start_ = 0, phase_len_ = 0, content_start_ = 0, run_len_ = 0;
  int tr_ = 0;

  std::vector<Page> pages_;
  Strip strip_;
  ScrollPlan plan_;
  std::unique_ptr<Animation> anim_;

  Canvas from_, to_, last_;
};

}  // namespace marquee
