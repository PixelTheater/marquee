#include "marquee/color.h"

namespace marquee {

Rgb hue(uint8_t h) {
  uint8_t region = h / 43;
  uint8_t rem = static_cast<uint8_t>((h - region * 43) * 6);
  uint8_t up = rem, down = static_cast<uint8_t>(255 - rem);
  switch (region) {
    case 0: return {255, up, 0};
    case 1: return {down, 255, 0};
    case 2: return {0, 255, up};
    case 3: return {0, down, 255};
    case 4: return {up, 0, 255};
    default: return {255, 0, down};
  }
}

namespace {
int hex_digit(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}
}  // namespace

bool parse_color(std::string_view t, Rgb& out) {
  if (!t.empty() && t[0] == '#') {
    t.remove_prefix(1);
    int d[6];
    if (t.size() != 3 && t.size() != 6) return false;
    for (size_t i = 0; i < t.size(); ++i) {
      d[i] = hex_digit(t[i]);
      if (d[i] < 0) return false;
    }
    if (t.size() == 3) {
      out = Rgb(static_cast<uint8_t>(d[0] * 17), static_cast<uint8_t>(d[1] * 17), static_cast<uint8_t>(d[2] * 17));
    } else {
      out = Rgb(static_cast<uint8_t>(d[0] * 16 + d[1]), static_cast<uint8_t>(d[2] * 16 + d[3]),
                static_cast<uint8_t>(d[4] * 16 + d[5]));
    }
    return true;
  }
  struct Named {
    const char* name;
    Rgb color;
  };
  static const Named kNames[] = {
      {"white", {255, 255, 255}}, {"red", {255, 0, 0}},     {"orange", {255, 96, 0}},  {"amber", {255, 160, 0}},
      {"yellow", {255, 230, 0}},  {"green", {0, 255, 0}},   {"cyan", {0, 255, 255}},   {"blue", {0, 64, 255}},
      {"purple", {160, 0, 255}},  {"magenta", {255, 0, 200}}, {"pink", {255, 80, 160}},
  };
  for (const Named& n : kNames) {
    if (t == n.name) {
      out = n.color;
      return true;
    }
  }
  return false;
}

}  // namespace marquee
