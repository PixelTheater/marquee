#pragma once
// Drawing characters: which font shows a code point, and how a styled character lands on the canvas.

#include <cstdint>
#include <vector>

#include "marquee/canvas.h"
#include "marquee/font.h"
#include "marquee/layout.h"
#include "marquee/message.h"

namespace marquee {

struct GlyphRef {
  const Font* font = nullptr;
  int glyph = -1;  // -1: nothing to draw
};

// Finds a glyph for a code point: the style's font (or the base font), then each fallback font, then the
// unaccented letter, then '?'.
class FontChain {
 public:
  explicit FontChain(const Font* base = &fonts::classic5x7) : base_(base) {}
  void set_base(const Font* f) { base_ = f; }
  const Font* base() const { return base_; }
  void set_fallbacks(std::vector<const Font*> f) { fallbacks_ = std::move(f); }
  GlyphRef resolve(uint32_t code, const Font* preferred = nullptr) const;

 private:
  const Font* base_;
  std::vector<const Font*> fallbacks_ = {&fonts::icons4x6};
};

// A glyph with its top-left at (x, y). Inverted: the cell is lit and the glyph is dark.
void draw_glyph(Canvas& out, int x, int y, const Font& f, int glyph, Rgb ink, bool invert = false);

struct DrawContext {
  const Message& message;
  const std::vector<GlyphRef>& refs;  // per element
  uint32_t now;                       // for effects
  bool mono;                          // single-colour display: rainbow becomes a brightness wave
  uint32_t seed;
};

// Draws placed characters shifted by (dx, dy), with their styles and effects.
void draw_placed(Canvas& out, const std::vector<Placed>& glyphs, int dx, int dy, const DrawContext& ctx);

}  // namespace marquee
