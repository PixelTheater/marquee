// Test patterns for bringing up a display: they show whether the column, row and cell mapping is right and
// whether every LED and brightness step works. Durations of 0 mean one full pass.

#include "marquee/animation.h"
#include "marquee/message.h"

namespace marquee {
namespace animations {

namespace {

constexpr uint32_t kStepMs = 250;

// One LED column at a time, left to right, skipping the gaps.
class TestCols : public Animation {
 public:
  void begin(const Geometry& g, uint32_t) override { g_ = g; }
  void render(uint32_t ms, Canvas& out) override {
    out.clear();
    int k = static_cast<int>(ms / kStepMs) % g_.led_width();
    int x = (k / g_.cell_w) * g_.pitch_x() + k % g_.cell_w;
    for (int y = 0; y < out.height(); ++y) out.set(x, y, scale(colors::white, level::bright));
  }
  uint32_t natural_ms() const override { return g_.led_width() * kStepMs; }

 private:
  Geometry g_;
};

// One LED row at a time, top to bottom.
class TestRows : public Animation {
 public:
  void begin(const Geometry& g, uint32_t) override { g_ = g; }
  void render(uint32_t ms, Canvas& out) override {
    out.clear();
    int k = static_cast<int>(ms / kStepMs) % g_.led_height();
    int y = (k / g_.cell_h) * g_.pitch_y() + k % g_.cell_h;
    for (int x = 0; x < out.width(); ++x) out.set(x, y, scale(colors::white, level::bright));
  }
  uint32_t natural_ms() const override { return g_.led_height() * kStepMs; }

 private:
  Geometry g_;
};

// One whole cell at a time, in reading order.
class TestCells : public Animation {
 public:
  void begin(const Geometry& g, uint32_t) override { g_ = g; }
  void render(uint32_t ms, Canvas& out) override {
    out.clear();
    int k = static_cast<int>(ms / (2 * kStepMs)) % g_.cells();
    int x0 = g_.cell_left(k % g_.cols), y0 = g_.cell_top(k / g_.cols);
    for (int y = y0; y < y0 + g_.cell_h; ++y) {
      for (int x = x0; x < x0 + g_.cell_w; ++x) out.set(x, y, scale(colors::white, level::bright));
    }
  }
  uint32_t natural_ms() const override { return g_.cells() * 2 * kStepMs; }

 private:
  Geometry g_;
};

// Every LED on. Mind the supply: this is the largest current the display can draw.
class TestFill : public Animation {
 public:
  void render(uint32_t, Canvas& out) override { out.clear(scale(colors::white, level::bright)); }
};

// A ramp from dark on the left to full on the right, for checking brightness steps and gamma.
class TestLevels : public Animation {
 public:
  void begin(const Geometry& g, uint32_t) override { g_ = g; }
  void render(uint32_t, Canvas& out) override {
    out.clear();
    int n = g_.led_width();
    for (int x = 0; x < out.width(); ++x) {
      int lx = g_.led_x(x);
      if (lx < 0) continue;
      uint8_t lv = static_cast<uint8_t>(n > 1 ? 255 * lx / (n - 1) : 255);
      for (int y = 0; y < out.height(); ++y) out.set(x, y, scale(colors::white, lv));
    }
  }

 private:
  Geometry g_;
};

}  // namespace

std::unique_ptr<Animation> make_test_cols() { return std::unique_ptr<Animation>(new TestCols()); }
std::unique_ptr<Animation> make_test_rows() { return std::unique_ptr<Animation>(new TestRows()); }
std::unique_ptr<Animation> make_test_cells() { return std::unique_ptr<Animation>(new TestCells()); }
std::unique_ptr<Animation> make_test_fill() { return std::unique_ptr<Animation>(new TestFill()); }
std::unique_ptr<Animation> make_test_levels() { return std::unique_ptr<Animation>(new TestLevels()); }

}  // namespace animations
}  // namespace marquee
