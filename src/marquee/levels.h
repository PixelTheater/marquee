#pragma once
// Levels: how bright things are drawn, and how a driver turns that into LED duties.
//
// Everything marquee draws is in perceptual levels, 0-255: 128 looks about half as bright as 255, as on a
// screen. LEDs are linear in their duty (PWM on time, or a WS2812's 8-bit value), so a driver needs gamma to
// show those levels. LevelMap is that step, the same for every driver, so a level looks the same on a scanned
// 5x7 module and on FastLED pixels:
//
//   marquee::LevelMap levels;           // gamma 2.2, full brightness, floor 1
//   levels.set_brightness(96);          // the user's setting, perceptual: 128 is half as bright
//   duty[i] = levels.duty(px.level());  // a single-colour display
//   leds[i] = levels.duty(px);          // RGB: copy r, g, b into the CRGB, and leave FastLED's brightness at 255
//
// The floor is the lowest duty anything lit gets, so faint text stays visible at low brightness. Use the
// dimmest duty the hardware shows evenly. At low brightness 8-bit duties run out and the named levels meet at
// the floor one by one: with the floor at 1, faint is 1 at every brightness, dim from brightness 98 down,
// normal from 39 and bright from 24. At 128 they are 56, 20, 3 and 1.

#include <cstdint>

#include "marquee/color.h"

namespace marquee {

// The named levels for {b:...}.
namespace level {
constexpr uint8_t bright = 255;
constexpr uint8_t normal = 160;
constexpr uint8_t dim = 64;
constexpr uint8_t faint = 24;
}  // namespace level

class LevelMap {
 public:
  explicit LevelMap(float gamma = 2.2f, uint8_t brightness = 255, uint8_t floor = 1);

  // 0-255, perceptual, applied before gamma. 0 turns everything off, floor included.
  void set_brightness(uint8_t b);
  void set_gamma(float g);
  void set_floor(uint8_t f);
  uint8_t brightness() const { return brightness_; }
  float gamma() const { return gamma_; }
  uint8_t floor() const { return floor_; }

  // The duty for a level: 0 for 0, at least floor() for anything lit (while brightness is above 0).
  uint8_t duty(uint8_t level) const {
    if (!level || !brightness_) return 0;
    uint8_t d = static_cast<uint8_t>((lin_[level] + 128) >> 8);
    return d < floor_ ? floor_ : d;
  }
  // Each channel's duty. The floor lifts the brightest channel only, and the others with it in proportion, so
  // a dim colour keeps its hue as far as 8 bits allow.
  Rgb duty(Rgb px) const;

 private:
  void build();

  float gamma_;
  uint8_t brightness_;
  uint8_t floor_;
  uint16_t lin_[256];  // light for each level, brightness and gamma applied, in 1/256ths of a duty step
};

}  // namespace marquee
