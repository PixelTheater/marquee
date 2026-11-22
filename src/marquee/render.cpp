#include "marquee/render.h"

#include <cmath>

#include "marquee/rng.h"

namespace marquee {

GlyphRef FontChain::resolve(uint32_t code, const Font* preferred) const {
  const Font* first = preferred ? preferred : base_;
  int g = first->glyph(code);
  if (g >= 0) return {first, g};
  for (const Font* f : fallbacks_) {
    g = f->glyph(code);
    if (g >= 0) return {f, g};
  }
  if (uint32_t plain = fold_accent(code)) {
    g = first->glyph(plain);
    if (g >= 0) return {first, g};
  }
  g = first->glyph('?');
  return {first, g};
}

void draw_glyph(Canvas& out, int x, int y, const Font& f, int glyph, Rgb ink, bool invert) {
  const Geometry& geo = out.geometry();
  int w = invert ? geo.cell_w : f.width;
  int h = invert ? geo.cell_h : f.height;
  for (int gy = 0; gy < h; ++gy) {
    for (int gx = 0; gx < w; ++gx) {
      bool on = gx < f.width && gy < f.height && f.pixel(glyph, gx, gy);
      if (on != invert) out.set(x + gx, y + gy, ink);
    }
  }
}

namespace {
constexpr float kTau = 6.2831853f;
}

void draw_placed(Canvas& out, const std::vector<Placed>& glyphs, int dx, int dy, const DrawContext& ctx) {
  const Geometry& geo = out.geometry();
  for (const Placed& p : glyphs) {
    int x = p.x + dx, y = p.y + dy;
    if (x >= out.width() || x + geo.pitch_x() <= 0 || y >= out.height() || y + geo.pitch_y() <= 0) continue;
    const Element& e = ctx.message.elements[p.element];
    const GlyphRef& ref = ctx.refs[p.element];
    if (!ref.font || ref.glyph < 0) continue;
    const Style& st = ctx.message.styles[e.style];
    Rgb ink = scale(st.color, st.level);

    switch (st.effect) {
      case Effect::none:
        draw_glyph(out, x, y, *ref.font, ref.glyph, ink, st.invert);
        break;
      case Effect::blink:
        if (ctx.now % 800 < 500) draw_glyph(out, x, y, *ref.font, ref.glyph, ink, st.invert);
        break;
      case Effect::pulse: {
        float k = 0.3f + 0.7f * (0.5f + 0.5f * std::sin(kTau * (ctx.now % 1200) / 1200.0f));
        draw_glyph(out, x, y, *ref.font, ref.glyph, scale(ink, static_cast<uint8_t>(k * 255)), st.invert);
        break;
      }
      case Effect::rainbow:
      case Effect::sparkle: {
        // Per pixel: draw into the cell, then recolour what was drawn.
        int w = st.invert ? geo.cell_w : ref.font->width;
        int h = st.invert ? geo.cell_h : ref.font->height;
        for (int gy = 0; gy < h; ++gy) {
          for (int gx = 0; gx < w; ++gx) {
            bool on = gx < ref.font->width && gy < ref.font->height && ref.font->pixel(ref.glyph, gx, gy);
            if (on == st.invert) continue;
            int px = x + gx, py = y + gy;
            Rgb c = ink;
            if (st.effect == Effect::rainbow) {
              if (ctx.mono) {
                float k = 0.35f + 0.65f * (0.5f + 0.5f * std::sin(px * 0.35f - ctx.now * 0.006f));
                c = scale(ink, static_cast<uint8_t>(k * 255));
              } else {
                c = scale(hue(static_cast<uint8_t>(px * 8 + ctx.now / 8)), st.level);
              }
            } else if (hash(static_cast<uint32_t>(px), static_cast<uint32_t>(py), ctx.now / 90 + ctx.seed) % 100 < 14) {
              c = ctx.mono ? scale(colors::white, level::bright) : add(ink, Rgb(160, 160, 160));
            }
            out.set(px, py, c);
          }
        }
        break;
      }
    }
  }
}

}  // namespace marquee
