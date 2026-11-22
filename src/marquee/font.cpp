#include "marquee/font.h"

#include <vector>

namespace marquee {

int Font::glyph(uint32_t code) const {
  if (code >= first && code < first + count) return first_glyph + static_cast<int>(code - first);
  size_t lo = 0, hi = map_size;
  while (lo < hi) {
    size_t mid = (lo + hi) / 2;
    if (map[mid].code < code) {
      lo = mid + 1;
    } else {
      hi = mid;
    }
  }
  if (lo < map_size && map[lo].code == code) return map[lo].glyph;
  return -1;
}

bool Font::blank(int g) const {
  for (int y = 0; y < height; ++y) {
    if (rows[g * height + y]) return false;
  }
  return true;
}

uint32_t fold_accent(uint32_t c) {
  // U+00C0..U+00FF, one entry per code point; 0 where there is no plain letter.
  static const char kLatin1[] =
      "AAAAAAACEEEEIIII"  // C0-CF (Æ -> A)
      "DNOOOOO\0OUUUUYTs"  // D0-DF (× has none, Þ -> T, ß -> s)
      "aaaaaaaceeeeiiii"  // E0-EF
      "dnooooo\0ouuuuyty";  // F0-FF
  if (c >= 0xC0 && c <= 0xFF) return static_cast<unsigned char>(kLatin1[c - 0xC0]);
  if (c >= 0x100 && c <= 0x17F) {
    // Latin Extended-A, U+0100..U+017F (from each letter's decomposition; Đ Ħ Ł Œ and the like by hand).
    static const char kExtA[] =
        "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTt"
        "UuUuUuUuUuUuWwYyYZzZzZzs";
    static_assert(sizeof(kExtA) - 1 == 0x80, "one letter per code point");
    return static_cast<unsigned char>(kExtA[c - 0x100]);
  }
  return 0;
}

uint32_t next_utf8(std::string_view s, size_t& i) {
  auto byte = [&](size_t k) { return static_cast<unsigned char>(s[k]); };
  unsigned char b = byte(i);
  int extra;
  uint32_t code;
  if (b < 0x80) {
    ++i;
    return b;
  } else if ((b & 0xE0) == 0xC0) {
    extra = 1;
    code = b & 0x1F;
  } else if ((b & 0xF0) == 0xE0) {
    extra = 2;
    code = b & 0x0F;
  } else if ((b & 0xF8) == 0xF0) {
    extra = 3;
    code = b & 0x07;
  } else {
    ++i;
    return 0xFFFD;
  }
  if (i + extra >= s.size()) {  // sequence cut short
    ++i;
    return 0xFFFD;
  }
  for (int k = 1; k <= extra; ++k) {
    unsigned char n = byte(i + k);
    if ((n & 0xC0) != 0x80) {
      ++i;
      return 0xFFFD;
    }
    code = (code << 6) | (n & 0x3F);
  }
  i += extra + 1;
  return code;
}

namespace {
std::vector<const Font*>& registry() {
  static std::vector<const Font*> fonts = {&fonts::modern4x6, &fonts::retro4x6, &fonts::icons4x6,
                                           &fonts::classic5x7, &fonts::classic5x8};
  return fonts;
}
}  // namespace

const Font* find_font(std::string_view name) {
  for (const Font* f : registry()) {
    if (name == f->name) return f;
  }
  return nullptr;
}

void register_font(const Font* font) { registry().push_back(font); }

}  // namespace marquee
