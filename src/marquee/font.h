#pragma once
// Bitmap fonts: fixed-size glyphs, up to 8 pixels wide, looked up by Unicode code point.

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace marquee {

// A code point outside the font's contiguous range, and the glyph it shows.
struct CodeMapEntry {
  uint32_t code;
  uint16_t glyph;
};

struct Font {
  const char* name;
  uint8_t width;          // pixels, at most 8
  uint8_t height;         // pixels
  uint32_t first;         // first code point of the contiguous range
  uint16_t count;         // code points in that range
  uint16_t first_glyph;   // glyph index of `first`
  uint16_t glyphs;        // glyphs in `rows`
  const uint8_t* rows;    // glyphs * height bytes; bit 7 is the leftmost pixel
  const CodeMapEntry* map;  // more code points, sorted by code
  uint16_t map_size;

  // Glyph index for a code point, or -1 if the font has none.
  int glyph(uint32_t code) const;

  bool pixel(int glyph, int x, int y) const {
    return (rows[glyph * height + y] >> (7 - x)) & 1;
  }

  // True if the glyph has no lit pixels.
  bool blank(int glyph) const;
};

// The unaccented letter for a Latin accented letter (é -> e, Ñ -> N), or 0.
uint32_t fold_accent(uint32_t code);

// Decodes one UTF-8 sequence from `s` at `i`, advancing `i`. Bad bytes decode as U+FFFD.
uint32_t next_utf8(std::string_view s, size_t& i);

namespace fonts {
extern const Font modern4x6;   // full-height 4x6, ASCII plus media icons and accented lowercase
extern const Font retro4x6;    // Arduboy-style 4x6 with descenders
extern const Font icons4x6;    // media and music symbols, by code point only
extern const Font classic5x7;  // CP437 character-LCD font fitted to 7 rows
extern const Font classic5x8;  // the same with descenders in an 8th row, for 6x8 cells
}  // namespace fonts

// Looks a font up by name ("modern", "retro", "icons", "classic", "classic8" or a registered one).
const Font* find_font(std::string_view name);

// Makes a font available to find_font() and the markup's {font:name} tag. Keeps the pointer.
void register_font(const Font* font);

}  // namespace marquee
