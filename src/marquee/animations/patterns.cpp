// Test patterns for bringing up a display: they show whether the column, row, cell and board mapping is right,
// whether the gaps match the hardware, and whether every LED and brightness step works. Durations of 0 mean one
// full pass.

#include <string>

#include "marquee/animation.h"
#include "marquee/message.h"
#include "marquee/render.h"

namespace marquee {
namespace animations {

namespace {

constexpr uint32_t kStepMs = 250;
constexpr uint32_t kTileMs = 1500;
constexpr uint32_t kSweepMs = 50;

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

// Each board in turn, in the tiling's order: all its LEDs faint, its number (from 1) bright from its first cell,
// and an arrow pointing up in its last cell. They are drawn the right way up on the display, so a board that
// is mounted the other way from what the tiling says shows them upside down, at the wrong end; a board in the
// wrong place lights out of turn.
class TestTiles : public Animation {
 public:
  void tiles(const Tiling& t) override { t_ = t; }
  void begin(const Geometry& g, uint32_t) override {
    if (t_.geometry() != g || !t_.valid()) t_ = Tiling::grid(g, g.cols, g.rows);
    g_ = g;
    font_ = g.cell_w >= 5 && g.cell_h >= 7 ? &fonts::classic5x7 : &fonts::modern4x6;
  }
  void render(uint32_t ms, Canvas& out) override {
    out.clear();
    if (t_.size() == 0) return;
    int k = static_cast<int>(ms / kTileMs % t_.size());
    const Tile& tile = t_[k];
    for (int y = 0; y < t_.led_height(k); ++y) {
      for (int x = 0; x < t_.led_width(k); ++x) {
        Point p = t_.pixel(k, x, y);
        out.set(p.x, p.y, scale(colors::white, level::faint));
      }
    }
    Rgb ink = scale(colors::white, level::bright);
    std::string number = std::to_string(k + 1);
    int digits = static_cast<int>(number.size());
    int top = g_.cell_top(tile.row);
    for (int i = 0; i < digits && i < tile.cols; ++i) {
      int cx = g_.cell_left(tile.col + i);
      clear_cell(out, cx, top);
      int gl = font_->glyph(static_cast<uint32_t>(number[i]));
      if (gl >= 0) draw_glyph(out, cx + (g_.cell_w - font_->width) / 2, top, *font_, gl, ink);
    }
    if (tile.cols > digits) {
      int cx = g_.cell_left(tile.col + tile.cols - 1);
      clear_cell(out, cx, top);
      int mid = g_.cell_w / 2;
      for (int y = 0; y < g_.cell_h; ++y) out.set(cx + mid, top + y, ink);  // the shaft
      for (int d = 1; d <= mid && d < g_.cell_h; ++d) {                    // the head
        out.set(cx + mid - d, top + d, ink);
        out.set(cx + mid + d, top + d, ink);
      }
    }
  }
  uint32_t natural_ms() const override { return static_cast<uint32_t>(t_.size()) * kTileMs; }

 private:
  void clear_cell(Canvas& out, int x0, int y0) const {
    for (int y = y0; y < y0 + g_.cell_h; ++y) {
      for (int x = x0; x < x0 + g_.cell_w; ++x) out.set(x, y, Rgb());
    }
  }

  Tiling t_;
  Geometry g_;
  const Font* font_ = &fonts::classic5x7;
};

// A line sweeping across every virtual column, gaps included, then down every virtual row, at one pixel per
// 50 ms. It goes dark while it crosses a gap. When gap_x and gap_y match the hardware, it moves at an even pace
// across the gaps between characters, boards and lines; a gap set too small makes it jump there, too large
// makes it stall.
class TestGaps : public Animation {
 public:
  void begin(const Geometry& g, uint32_t) override { g_ = g; }
  void render(uint32_t ms, Canvas& out) override {
    out.clear();
    int w = g_.width(), h = g_.height();
    if (w <= 0 || h <= 0) return;
    int k = static_cast<int>(ms / kSweepMs) % (w + h);
    Rgb ink = scale(colors::white, level::bright);
    if (k < w) {
      for (int y = 0; y < h; ++y) out.set(k, y, ink);
    } else {
      for (int x = 0; x < w; ++x) out.set(x, k - w, ink);
    }
  }
  uint32_t natural_ms() const override { return static_cast<uint32_t>(g_.width() + g_.height()) * kSweepMs; }

 private:
  Geometry g_;
};

}  // namespace

std::unique_ptr<Animation> make_test_cols() { return std::unique_ptr<Animation>(new TestCols()); }
std::unique_ptr<Animation> make_test_rows() { return std::unique_ptr<Animation>(new TestRows()); }
std::unique_ptr<Animation> make_test_cells() { return std::unique_ptr<Animation>(new TestCells()); }
std::unique_ptr<Animation> make_test_fill() { return std::unique_ptr<Animation>(new TestFill()); }
std::unique_ptr<Animation> make_test_levels() { return std::unique_ptr<Animation>(new TestLevels()); }
std::unique_ptr<Animation> make_test_tiles() { return std::unique_ptr<Animation>(new TestTiles()); }
std::unique_ptr<Animation> make_test_gaps() { return std::unique_ptr<Animation>(new TestGaps()); }

}  // namespace animations
}  // namespace marquee
