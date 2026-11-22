// Meteors with fading trails over drifting two-speed stars. Ported from PixelTheater/retrotext 56046f3
// (src/MeteorAnimation.cpp); the simulation runs in fixed 50 ms steps, as the original ran at 20 frames a second.

#include <vector>

#include "marquee/animation.h"
#include "marquee/message.h"
#include "marquee/rng.h"

namespace marquee {
namespace animations {

namespace {

class Meteor : public Animation {
 public:
  void begin(const Geometry& g, uint32_t seed) override {
    Rng rng(seed);
    w_ = g.width();
    h_ = g.height();
    meteors_.assign(9, 0.0f);
    stars_.assign(static_cast<size_t>(24 * (w_ / 72.0f) + 8), 0.0f);
    for (float& m : meteors_) m = -10.0f - static_cast<float>(rng.below(40));
    for (float& s : stars_) s = static_cast<float>(rng.below(static_cast<uint32_t>(w_ + 20)));
    step_ = 0;
  }

  void render(uint32_t ms, Canvas& out) override {
    while (step_ * 50 < ms) {
      advance();
      ++step_;
    }
    out.clear();
    Rgb star_slow = scale(colors::white, 14);
    Rgb star_fast = scale(colors::white, 40);
    for (size_t i = 0; i < stars_.size(); ++i) {
      int x = static_cast<int>(stars_[i]);
      out.set(x, static_cast<int>(i % h_), i % 2 == 0 ? star_slow : star_fast);
    }
    for (size_t m = 0; m < meteors_.size(); ++m) {
      int x = static_cast<int>(meteors_[m]);
      int y = static_cast<int>(m % h_);
      int trail = 3 + static_cast<int>(m / 2);
      for (int t = 0; t < trail; ++t) {
        int lv = level::bright - t * 30;
        if (lv > 20) out.set(x - t, y, scale(Rgb(255, 220, 160), static_cast<uint8_t>(lv)));
      }
    }
  }

 private:
  void advance() {
    for (size_t m = 0; m < meteors_.size(); ++m) {
      meteors_[m] += 1.0f + m * 0.2f;
      if (meteors_[m] > w_ + 10) meteors_[m] = -15.0f - m * 5.0f;
    }
    for (size_t i = 0; i < stars_.size(); ++i) {
      stars_[i] -= i % 2 == 0 ? 0.2f : 0.5f;
      if (stars_[i] < -10) stars_[i] = static_cast<float>(w_ + 10);
    }
  }

  int w_ = 0, h_ = 1;
  uint32_t step_ = 0;
  std::vector<float> meteors_, stars_;
};

}  // namespace

std::unique_ptr<Animation> make_meteor() { return std::unique_ptr<Animation>(new Meteor()); }

}  // namespace animations
}  // namespace marquee
