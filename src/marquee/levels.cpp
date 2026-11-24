#include "marquee/levels.h"

#include <cmath>

namespace marquee {

LevelMap::LevelMap(float gamma, uint8_t brightness, uint8_t floor)
    : gamma_(gamma), brightness_(brightness), floor_(floor) {
  build();
}

void LevelMap::set_brightness(uint8_t b) {
  brightness_ = b;
  build();
}

void LevelMap::set_gamma(float g) {
  gamma_ = g;
  build();
}

void LevelMap::set_floor(uint8_t f) { floor_ = f; }

void LevelMap::build() {
  float g = gamma_ > 0.1f ? gamma_ : 0.1f;
  for (int i = 0; i < 256; ++i) {
    float v = std::pow(i * brightness_ / (255.0f * 255.0f), g);
    lin_[i] = static_cast<uint16_t>(std::lround(v * 255.0f * 256.0f));
  }
}

Rgb LevelMap::duty(Rgb px) const {
  if (!px.lit() || !brightness_) return Rgb();
  uint32_t r = lin_[px.r], g = lin_[px.g], b = lin_[px.b];
  uint32_t top = r > g ? (r > b ? r : b) : (g > b ? g : b);
  uint32_t d = (top + 128) >> 8;
  if (d >= floor_) {
    return Rgb(static_cast<uint8_t>((r + 128) >> 8), static_cast<uint8_t>((g + 128) >> 8),
               static_cast<uint8_t>((b + 128) >> 8));
  }
  // Below the floor: the brightest channel goes to the floor, the others keep their share of its light,
  // (c / brightest) ^ gamma. That share doesn't depend on brightness, so it comes from the levels themselves.
  uint8_t most = px.level();
  auto part = [&](uint8_t c) -> uint8_t {
    if (c == most) return floor_;
    if (!c) return 0;
    float share = std::pow(static_cast<float>(c) / most, gamma_ > 0.1f ? gamma_ : 0.1f);
    return static_cast<uint8_t>(std::lround(share * floor_));
  };
  return Rgb(part(px.r), part(px.g), part(px.b));
}

}  // namespace marquee
