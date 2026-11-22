#pragma once
// Colours. A canvas pixel is an Rgb with its brightness already applied: (255, 96, 0) at half brightness is
// (128, 48, 0). A single-colour display shows level(), the brightest channel.

#include <cstdint>
#include <string_view>

namespace marquee {

struct Rgb {
  uint8_t r = 0, g = 0, b = 0;

  constexpr Rgb() = default;
  constexpr Rgb(uint8_t r_, uint8_t g_, uint8_t b_) : r(r_), g(g_), b(b_) {}

  constexpr uint8_t level() const { return r > g ? (r > b ? r : b) : (g > b ? g : b); }
  constexpr bool lit() const { return r | g | b; }
  constexpr bool operator==(const Rgb& o) const { return r == o.r && g == o.g && b == o.b; }
  constexpr bool operator!=(const Rgb& o) const { return !(*this == o); }
};

// c scaled by level / 255.
constexpr Rgb scale(Rgb c, uint8_t level) {
  return Rgb(static_cast<uint8_t>((c.r * level + 127) / 255), static_cast<uint8_t>((c.g * level + 127) / 255),
             static_cast<uint8_t>((c.b * level + 127) / 255));
}

// Saturating sum.
constexpr Rgb add(Rgb a, Rgb b) {
  return Rgb(static_cast<uint8_t>(a.r + b.r > 255 ? 255 : a.r + b.r),
             static_cast<uint8_t>(a.g + b.g > 255 ? 255 : a.g + b.g),
             static_cast<uint8_t>(a.b + b.b > 255 ? 255 : a.b + b.b));
}

// Hue 0-255 around the colour wheel, full saturation and value.
Rgb hue(uint8_t h);

// Parses "#rgb", "#rrggbb" or a name (white, red, orange, amber, yellow, green, cyan, blue, purple, magenta,
// pink). Returns false if it can't.
bool parse_color(std::string_view text, Rgb& out);

namespace colors {
constexpr Rgb white{255, 255, 255};
constexpr Rgb black{0, 0, 0};
}  // namespace colors

}  // namespace marquee
