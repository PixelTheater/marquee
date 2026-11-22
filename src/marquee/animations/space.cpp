// A flight through space: parallax stars that twinkle, comets with trails, shaded planets drifting past and
// now and then a ship. After PixelTheater/RGB-message-block 57adc3d (src/space_animation.cpp), with the
// simulation in fixed 33 ms steps so it looks the same at any frame rate.

#include <cmath>
#include <vector>

#include "marquee/animation.h"
#include "marquee/rng.h"

namespace marquee {
namespace animations {

namespace {

struct Star {
  float x, y, speed;
  uint8_t level;
};
struct Comet {
  float x, y, speed;
  int trail;
  Rgb color;
  bool active;
};
struct Planet {
  float x, y, speed, size;
  Rgb color;
  bool active;
};
struct Ship {
  float x, y, speed;
  bool active;
};

class Space : public Animation {
 public:
  void begin(const Geometry& g, uint32_t seed) override {
    rng_ = Rng(seed);
    w_ = static_cast<float>(g.width());
    h_ = static_cast<float>(g.height());
    stars_.resize(static_cast<size_t>(w_ / 4) + 6);
    for (Star& s : stars_) s = {range(0, w_), range(0, h_), range(0.1f, 0.6f), static_cast<uint8_t>(30 + rng_.below(150))};
    comets_.assign(3, Comet{0, 0, 0, 0, {}, false});
    planets_.assign(2, Planet{0, 0, 0, 0, {}, false});
    ship_ = {0, 0, 0, false};
    step_ = 0;
  }

  void render(uint32_t ms, Canvas& out) override {
    while (step_ * 33 < ms) {
      advance();
      ++step_;
    }
    out.clear();
    for (const Star& s : stars_) out.set(static_cast<int>(s.x), static_cast<int>(s.y), scale(colors::white, s.level));
    for (const Planet& p : planets_) {
      if (!p.active) continue;
      float r = p.size / 2;
      for (int dy = 0; dy < static_cast<int>(p.size); ++dy) {
        for (int dx = 0; dx < static_cast<int>(p.size); ++dx) {
          float d = std::sqrt((dx - r + 0.5f) * (dx - r + 0.5f) + (dy - r + 0.5f) * (dy - r + 0.5f));
          if (d < r) out.set(static_cast<int>(p.x) + dx, static_cast<int>(p.y) + dy, scale(p.color, static_cast<uint8_t>(80 + 175 * (1 - d / r))));
        }
      }
    }
    for (const Comet& c : comets_) {
      if (!c.active) continue;
      out.set(static_cast<int>(c.x), static_cast<int>(c.y), scale(colors::white, 255));
      for (int i = 1; i <= c.trail; ++i) {
        uint8_t lv = static_cast<uint8_t>(220 * (c.trail - i + 1) / (c.trail + 1));
        out.add(static_cast<int>(c.x - c.speed * i * 0.6f), static_cast<int>(c.y), scale(c.color, lv));
      }
    }
    if (ship_.active) {
      int x = static_cast<int>(ship_.x), y = static_cast<int>(ship_.y);
      int d = ship_.speed > 0 ? 1 : -1;
      Rgb hull = scale(Rgb(200, 220, 255), 230);
      out.set(x, y, hull);
      out.set(x - d, y, hull);
      out.set(x - d, y - 1, hull);
      out.set(x - d, y + 1, hull);
      out.set(x - 2 * d, y, scale(Rgb(255, 120, 0), static_cast<uint8_t>(step_ % 4 < 2 ? 255 : 120)));  // exhaust
    }
  }

 private:
  float range(float lo, float hi) { return lo + (hi - lo) * rng_.unit(); }

  void advance() {
    for (Star& s : stars_) {
      s.x -= s.speed;
      if (s.x < 0) s = {w_, range(0, h_), range(0.1f, 0.6f), static_cast<uint8_t>(30 + rng_.below(150))};
      if (rng_.below(100) < 2) s.level = static_cast<uint8_t>(30 + rng_.below(150));
    }
    for (Comet& c : comets_) {
      if (c.active) {
        c.x += c.speed;
        if (c.x < -12) c.active = false;
      } else if (rng_.below(1000) < 6) {
        static const Rgb kTails[] = {{255, 140, 40}, {120, 180, 255}, {255, 220, 120}};
        c = {w_ + 2, range(0, h_), -range(1.0f, 2.5f), 3 + static_cast<int>(rng_.below(5)), kTails[rng_.below(3)], true};
      }
    }
    for (Planet& p : planets_) {
      if (p.active) {
        p.x -= p.speed;
        if (p.x < -p.size) p.active = false;
      } else if (rng_.below(1000) < 2) {
        static const Rgb kPlanets[] = {{255, 120, 60}, {80, 160, 255}, {200, 200, 120}, {180, 90, 255}};
        float size = static_cast<float>(2 + rng_.below(4));
        p = {w_, range(0, h_ - size + 1), range(0.1f, 0.3f), size, kPlanets[rng_.below(4)], true};
      }
    }
    if (ship_.active) {
      ship_.x += ship_.speed;
      if (ship_.x < -4 || ship_.x > w_ + 4) ship_.active = false;
    } else if (rng_.below(1000) < 3) {
      bool right = rng_.below(2) == 0;
      ship_ = {right ? -3.0f : w_ + 3, range(1, h_ - 1), right ? range(0.8f, 1.6f) : -range(0.8f, 1.6f), true};
    }
  }

  Rng rng_;
  float w_ = 0, h_ = 0;
  uint32_t step_ = 0;
  std::vector<Star> stars_;
  std::vector<Comet> comets_;
  std::vector<Planet> planets_;
  Ship ship_{};
};

}  // namespace

std::unique_ptr<Animation> make_space() { return std::unique_ptr<Animation>(new Space()); }

}  // namespace animations
}  // namespace marquee
