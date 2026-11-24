#include "marquee/transition.h"

#include <vector>

#include "marquee/render.h"
#include "marquee/rng.h"

namespace marquee {

namespace {

constexpr uint16_t kTypeCellMs = 40;

int round_to_int(float v) { return static_cast<int>(v + 0.5f); }

// Cells in reading order, up to and including the last one with anything lit.
int typed_cells(const Canvas& c) {
  const Geometry& g = c.geometry();
  int last = -1;
  for (int r = 0; r < g.rows; ++r) {
    for (int col = 0; col < g.cols; ++col) {
      if (c.any_lit(g.cell_left(col), g.cell_top(r), g.cell_w, g.cell_h)) last = r * g.cols + col;
    }
  }
  return last + 1;
}

void copy_cell(const Canvas& src, Canvas& out, int col, int row) {
  const Geometry& g = src.geometry();
  int x0 = g.cell_left(col), y0 = g.cell_top(row);
  for (int y = y0; y < y0 + g.cell_h; ++y) {
    for (int x = x0; x < x0 + g.cell_w; ++x) out.set(x, y, src.get(x, y));
  }
}

Rgb brightest(const Canvas& c, int col, int row) {
  const Geometry& g = c.geometry();
  Rgb best;
  for (int y = g.cell_top(row); y < g.cell_top(row) + g.cell_h; ++y) {
    for (int x = g.cell_left(col); x < g.cell_left(col) + g.cell_w; ++x) {
      Rgb p = c.get(x, y);
      if (p.level() > best.level()) best = p;
    }
  }
  return best;
}

// White at the level of the brightest pixel on either screen, so a cursor or edge is no brighter than the
// text it brings in ({b:dim} text gets a dim edge); bright if both screens are dark.
Rgb edge_ink(const Canvas& a, const Canvas& b) {
  uint8_t top = 0;
  for (const Canvas* c : {&a, &b}) {
    const Rgb* p = c->pixels();
    for (int i = 0; i < c->width() * c->height(); ++i) top = p[i].level() > top ? p[i].level() : top;
  }
  return scale(colors::white, top ? top : level::bright);
}

void cursor(Canvas& out, const Font& f, int col, int row, Rgb ink) {
  const Geometry& g = out.geometry();
  int x = g.cell_left(col), y = g.cell_top(row);
  int u = f.glyph('_');
  if (u >= 0 && !f.blank(u)) {
    draw_glyph(out, x, y, f, u, ink);
  } else {
    for (int gx = 0; gx < g.cell_w; ++gx) out.set(x + gx, y + g.cell_h - 1, ink);
  }
}

void cut(const TransitionFrame& f) { f.out.draw(f.to); }

void fade(const TransitionFrame& f) {
  if (f.t < 0.5f) {
    f.out.draw(f.from);
    f.out.fade(static_cast<uint8_t>((1.0f - 2.0f * f.t) * 255));
  } else {
    f.out.draw(f.to);
    f.out.fade(static_cast<uint8_t>((2.0f * f.t - 1.0f) * 255));
  }
}

// The new screen pushes the old one out; it moves a whole display (gap included) so cells line up at the end.
void slide(const TransitionFrame& f, int dir_x, int dir_y) {
  const Geometry& g = f.to.geometry();
  int span_x = g.cols * g.pitch_x();
  int span_y = g.height() + 2;  // two blank rows between the old and new text, as in RGB-message-block
  int off_x = round_to_int(f.t * span_x) * dir_x;
  int off_y = round_to_int(f.t * span_y) * dir_y;
  f.out.clear();
  f.out.draw(f.from, -off_x, -off_y);
  f.out.draw(f.to, dir_x * span_x - off_x, dir_y * span_y - off_y);
}
void slide_left(const TransitionFrame& f) { slide(f, 1, 0); }
void slide_right(const TransitionFrame& f) { slide(f, -1, 0); }
void slide_up(const TransitionFrame& f) { slide(f, 0, 1); }
void slide_down(const TransitionFrame& f) { slide(f, 0, -1); }

// A bright edge sweeps left to right, leaving the new screen behind it.
void wipe(const TransitionFrame& f) {
  int w = f.to.width();
  int edge = round_to_int(f.t * (w + 1)) - 1;
  Rgb ink = edge_ink(f.from, f.to);
  for (int y = 0; y < f.to.height(); ++y) {
    for (int x = 0; x < w; ++x) f.out.set(x, y, x < edge ? f.to.get(x, y) : f.from.get(x, y));
    if (f.t > 0.0f && f.t < 1.0f && edge >= 0 && edge < w) f.out.set(edge, y, ink);
  }
}

// RGB-message-block's cursor wipe: types the new screen a cell at a time behind a cursor, then blinks it.
void type(const TransitionFrame& f) {
  const Geometry& g = f.to.geometry();
  int n = typed_cells(f.to);
  f.out.clear();
  if (n == 0) return;
  float elapsed = f.t * f.ms;
  float per = static_cast<float>(kTypeCellMs);
  if (n * per > f.ms * 0.7f) per = f.ms * 0.7f / n;
  int shown = elapsed < n * per ? static_cast<int>(elapsed / per) : n;
  for (int k = 0; k < shown; ++k) copy_cell(f.to, f.out, k % g.cols, k / g.cols);
  if (f.t >= 1.0f || shown >= g.cells()) return;
  bool on = shown < n || static_cast<int>((elapsed - n * per) / 200.0f) % 2 == 0;
  if (on) cursor(f.out, f.font, shown % g.cols, shown / g.cols, edge_ink(f.to, f.to));
}

// Each pixel switches at its own random moment.
void dissolve(const TransitionFrame& f) {
  for (int y = 0; y < f.to.height(); ++y) {
    for (int x = 0; x < f.to.width(); ++x) {
      float r = (hash(static_cast<uint32_t>(x), static_cast<uint32_t>(y), f.seed) >> 8) * (1.0f / 16777216.0f);
      f.out.set(x, y, r < f.t ? f.to.get(x, y) : f.from.get(x, y));
    }
  }
}

// Split-flap: each cell spins through random letters before landing, left to right.
void flip(const TransitionFrame& f) {
  const Geometry& g = f.to.geometry();
  f.out.clear();
  int tick = static_cast<int>(f.t * f.ms / 60.0f);
  for (int r = 0; r < g.rows; ++r) {
    for (int c = 0; c < g.cols; ++c) {
      Rgb ink = brightest(f.to, c, r);
      Rgb old_ink = brightest(f.from, c, r);
      if (!ink.lit() && !old_ink.lit()) continue;
      float start = 0.4f * (g.cols > 1 ? static_cast<float>(c) / (g.cols - 1) : 0.0f) + 0.1f * r / g.rows;
      if (f.t <= start) {
        copy_cell(f.from, f.out, c, r);
      } else if (f.t >= start + 0.45f || f.t >= 1.0f) {
        copy_cell(f.to, f.out, c, r);
      } else {
        uint32_t code = 33 + hash(static_cast<uint32_t>(r * g.cols + c), static_cast<uint32_t>(tick), f.seed) % 94;
        int gl = f.font.glyph(code);
        if (gl >= 0) draw_glyph(f.out, g.cell_left(c), g.cell_top(r), f.font, gl, ink.lit() ? ink : old_ink);
      }
    }
  }
}

std::vector<TransitionInfo>& registry() {
  static std::vector<TransitionInfo> list = {
      {"cut", cut, 0, 0},
      {"fade", fade, 600, 0},
      {"slide-left", slide_left, 450, 0},
      {"slide-right", slide_right, 450, 0},
      {"slide-up", slide_up, 360, 0},
      {"slide-down", slide_down, 360, 0},
      {"wipe", wipe, 400, 0},
      {"type", type, 1200, kTypeCellMs},
      {"dissolve", dissolve, 700, 0},
      {"flip", flip, 1200, 0},
  };
  return list;
}

}  // namespace

int find_transition(std::string_view name) {
  auto& list = registry();
  for (size_t i = 0; i < list.size(); ++i) {
    if (name == list[i].name) return static_cast<int>(i);
  }
  return -1;
}

const TransitionInfo& transition_info(int index) {
  auto& list = registry();
  return list[index >= 0 && index < static_cast<int>(list.size()) ? index : 0];
}

int transition_count() { return static_cast<int>(registry().size()); }

int add_transition(const TransitionInfo& info) {
  registry().push_back(info);
  return static_cast<int>(registry().size() - 1);
}

uint32_t transition_ms(int index, const Canvas& to, uint16_t override_ms) {
  if (override_ms) return override_ms;
  const TransitionInfo& info = transition_info(index);
  return info.ms + (info.ms_per_cell ? info.ms_per_cell * static_cast<uint32_t>(typed_cells(to)) : 0);
}

}  // namespace marquee
