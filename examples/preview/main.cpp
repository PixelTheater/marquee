// Desktop preview: plays a message and writes an animated GIF of the display, or shows it in the terminal.
//
//   pio run -e preview
//   .pio/build/preview/program [options] "markup"
//   .pio/build/preview/program [options] --zone 0,0,9,1 "markup" --zone 0,1,9,1 "markup"
//
// Options:
//   --display NAME     the display to draw (default sign: one 5x7 module, 9 cells); see kDisplays
//   --zone C,R,W,H M   a zone of W x H cells from cell (C, R) playing markup M; repeat for more zones
//   --font NAME        base font (default: classic for 7-row cells, classic8 for 8, modern for 6)
//   --color            draw colours as they are (default for rgb32); otherwise one orange LED colour
//   --out FILE.gif     write a GIF (default preview.gif)
//   --ansi             play it in the terminal instead, in real time
//   --fps N            frames per second (default 25)
//   --max S            stop after S seconds even if the message isn't done (default 60)
//   --dot N            pixels per LED in the GIF (default 6)
//   --bright N         show it as the LEDs would at brightness N (0-255), through a LevelMap: gamma 2.2 and
//                      the floor, then back to screen levels. Without it, the levels as marquee draws them.
//   --floor N          the LevelMap's floor (default 1); implies --bright 255 if --bright isn't given
//
//   .pio/build/preview/program --fonts FILE.js
// writes the built-in fonts and the accent folding as a script, for the font specimens and the type tester in
// docs/index.html (docs/build.sh runs it).

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include "gif.h"
#include "marquee.h"

using namespace marquee;

namespace {

struct Display {
  const char* name;
  Geometry geometry;
  int board_cols, board_rows;  // cells on one board, for the test-tiles pattern
  const char* font;
  bool color;
};

const Display kDisplays[] = {
    {"sign", {5, 7, 1, 0, 9, 1}, 9, 1, "classic", false},       // one RP2354 5x7 module
    {"sign2", {5, 7, 1, 0, 18, 1}, 9, 1, "classic", false},     // two modules on the Pico carrier
    {"stack", {5, 7, 1, 5, 9, 2}, 9, 1, "classic", false},      // two modules stacked, butted: 5 gap rows
    {"stack4", {5, 7, 1, 5, 18, 2}, 9, 1, "classic", false},    // two lines of two modules
    {"6x8", {6, 8, 1, 0, 8, 1}, 8, 1, "classic8", false},       // the planned 6x8 module
    {"rgb32", {5, 7, 0, 0, 32, 1}, 4, 1, "classic", true},      // RGB-message-block
    // Two lines of four RGB-message-blocks. The gaps are read off the product render, not measured.
    {"rgb2", {5, 7, 1, 3, 16, 2}, 4, 1, "classic", true},
    {"retrotext", {4, 6, 0, 0, 18, 1}, 6, 1, "modern", false},  // RetroText, three boards
};

struct ZoneArg {
  CellRect cells;
  std::string markup;
};

const Rgb kLed{255, 110, 0};  // orange 0402s
const Rgb kOff{28, 14, 8};    // an unlit LED, so the grid shows
const Rgb kBack{6, 6, 6};

Rgb led_color(Rgb px, bool color) {
  if (!color) {
    uint8_t lv = px.level();
    return lv ? add(kOff, scale(kLed, lv)) : kOff;
  }
  return px.lit() ? add(kOff, px) : kOff;
}

// Palette: 0 background, 1..255 a ramp (single colour) or a 6x7x6 cube (colour).
void make_palette(bool color, uint8_t pal[256 * 3]) {
  std::memset(pal, 0, 256 * 3);
  pal[0] = kBack.r;
  pal[1] = kBack.g;
  pal[2] = kBack.b;
  for (int i = 1; i < 256; ++i) {
    Rgb c;
    if (!color) {
      c = led_color(Rgb(static_cast<uint8_t>((i - 1) * 255 / 254), 0, 0), false);
    } else if (i - 1 < 252) {
      int k = i - 1;
      c = Rgb(static_cast<uint8_t>(k / 42 * 51), static_cast<uint8_t>(k / 6 % 7 * 42), static_cast<uint8_t>(k % 6 * 51));
      c = add(kOff, c);
    } else {
      c = kOff;
    }
    pal[i * 3] = c.r;
    pal[i * 3 + 1] = c.g;
    pal[i * 3 + 2] = c.b;
  }
}

// What an LED at the map's duty looks like on a screen: the duty back through the inverse gamma.
Rgb as_shown(Rgb px, const LevelMap& m, bool color) {
  auto back = [&](uint8_t d) {
    return static_cast<uint8_t>(std::lround(255.0 * std::pow(d / 255.0, 1.0 / m.gamma())));
  };
  if (!color) {
    uint8_t s = back(m.duty(px.level()));
    return Rgb(s, s, s);
  }
  Rgb d = m.duty(px);
  return Rgb(back(d.r), back(d.g), back(d.b));
}

void show_through(Canvas& c, const LevelMap& m, bool color) {
  Rgb* p = c.pixels();
  for (int i = 0; i < c.width() * c.height(); ++i) p[i] = as_shown(p[i], m, color);
}

uint8_t index_of(Rgb px, bool color) {
  if (!color) return static_cast<uint8_t>(1 + px.level() * 254 / 255);
  if (!px.lit()) return 253;
  int r = (px.r + 25) / 51, g = (px.g + 21) / 42, b = (px.b + 25) / 51;
  return static_cast<uint8_t>(1 + r * 42 + g * 6 + b);
}

// LEDs as round dots on a dark board; gap pixels are bare board.
void raster(const Canvas& c, int dot, bool color, std::vector<uint8_t>& out, int& w, int& h) {
  const Geometry& g = c.geometry();
  w = c.width() * dot;
  h = c.height() * dot;
  out.assign(static_cast<size_t>(w) * h, 0);
  float r = dot * 0.42f;
  for (int y = 0; y < c.height(); ++y) {
    for (int x = 0; x < c.width(); ++x) {
      if (!g.lit(x, y)) continue;
      uint8_t idx = index_of(c.get(x, y), color);
      for (int py = 0; py < dot; ++py) {
        for (int px = 0; px < dot; ++px) {
          float dx = px + 0.5f - dot / 2.0f, dy = py + 0.5f - dot / 2.0f;
          if (dx * dx + dy * dy <= r * r) out[(y * dot + py) * w + x * dot + px] = idx;
        }
      }
    }
  }
}

void ansi_frame(const Canvas& c, bool color) {
  const Geometry& g = c.geometry();
  std::string s = "\x1b[H";
  for (int y = 0; y < c.height(); ++y) {
    for (int x = 0; x < c.width(); ++x) {
      if (!g.lit(x, y)) {
        s += "\x1b[0m ";
        continue;
      }
      Rgb p = led_color(c.get(x, y), color);
      char buf[48];
      std::snprintf(buf, sizeof(buf), "\x1b[38;2;%d;%d;%dm\xE2\x97\x8F", p.r, p.g, p.b);  // ●
      s += buf;
    }
    s += "\x1b[0m\n";
  }
  std::fputs(s.c_str(), stdout);
  std::fflush(stdout);
}

// window.MARQUEE = {fonts: {name: {w, h, first, count, firstGlyph, glyphs, rows, map}}, fold: {code: letter}}:
// the fields of Font, and fold_accent() for every code point it folds.
int write_fonts(const char* path) {
  static const char* const kNames[] = {"classic", "classic8", "modern", "retro", "icons"};
  std::FILE* f = std::fopen(path, "w");
  if (!f) {
    std::fprintf(stderr, "can't write %s\n", path);
    return 1;
  }
  std::fputs("// Generated by examples/preview (program --fonts) from marquee's fonts. Don't edit.\n", f);
  std::fputs("window.MARQUEE = {\"fonts\": {", f);
  bool first_font = true;
  for (const char* name : kNames) {
    const Font* font = find_font(name);
    if (!font) {
      std::fprintf(stderr, "no font named %s\n", name);
      std::fclose(f);
      return 1;
    }
    std::fprintf(f, "%s\n\"%s\": {\"w\": %d, \"h\": %d, \"first\": %u, \"count\": %u, \"firstGlyph\": %u, \"glyphs\": %u,",
                 first_font ? "" : ",", name, font->width, font->height, static_cast<unsigned>(font->first),
                 font->count, font->first_glyph, font->glyphs);
    first_font = false;
    std::fputs("\n \"rows\": [", f);
    for (int i = 0; i < font->glyphs * font->height; ++i) std::fprintf(f, "%s%u", i ? "," : "", font->rows[i]);
    std::fputs("],\n \"map\": [", f);
    for (int i = 0; i < font->map_size; ++i) {
      std::fprintf(f, "%s[%u,%u]", i ? "," : "", static_cast<unsigned>(font->map[i].code), font->map[i].glyph);
    }
    std::fputs("]}", f);
  }
  std::fputs("},\n\"fold\": {", f);
  bool first_fold = true;
  for (uint32_t c = 0x80; c < 0x10000; ++c) {
    uint32_t plain = fold_accent(c);
    if (!plain) continue;
    std::fprintf(f, "%s\"%u\":%u", first_fold ? "" : ",", static_cast<unsigned>(c), static_cast<unsigned>(plain));
    first_fold = false;
  }
  std::fputs("}};\n", f);
  bool ok = std::fclose(f) == 0;
  if (!ok) std::fprintf(stderr, "can't write %s\n", path);
  return ok ? 0 : 1;
}

int usage() {
  std::string names;
  for (const Display& d : kDisplays) names += std::string(names.empty() ? "" : "|") + d.name;
  std::fprintf(stderr,
               "usage: program [--display %s] [--font NAME] [--color]\n"
               "               [--out FILE.gif | --ansi] [--fps N] [--max S] [--dot N]\n"
               "               [--bright N] [--floor N] \"markup\"\n"
               "       program [options] --zone C,R,W,H \"markup\" [--zone ...]\n"
               "       program --fonts FILE.js\n",
               names.c_str());
  return 2;
}

}  // namespace

int main(int argc, char** argv) {
  const Display* display = &kDisplays[0];
  const char* font_name = nullptr;
  const char* out_path = "preview.gif";
  bool color = false, color_set = false, ansi = false;
  int fps = 25, dot = 6;
  float max_s = 60;
  int bright = -1, floor = -1;
  std::string text;
  std::vector<ZoneArg> zone_args;
  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    auto value = [&]() -> const char* { return i + 1 < argc ? argv[++i] : nullptr; };
    if (a == "--display") {
      const char* v = value();
      display = nullptr;
      for (const Display& d : kDisplays) {
        if (v && std::strcmp(v, d.name) == 0) display = &d;
      }
      if (!display) return usage();
    } else if (a == "--zone") {
      const char* r = value();
      const char* m = value();
      int c0, r0, w0, h0;
      if (!r || !m || std::sscanf(r, "%d,%d,%d,%d", &c0, &r0, &w0, &h0) != 4 || c0 < 0 || r0 < 0 || w0 < 1 ||
          h0 < 1) {
        return usage();
      }
      zone_args.push_back({{static_cast<uint16_t>(c0), static_cast<uint16_t>(r0), static_cast<uint16_t>(w0),
                            static_cast<uint16_t>(h0)},
                           m});
    } else if (a == "--fonts") {
      const char* v = value();
      return v ? write_fonts(v) : usage();
    } else if (a == "--font") {
      font_name = value();
    } else if (a == "--color") {
      color = color_set = true;
    } else if (a == "--out") {
      out_path = value();
    } else if (a == "--ansi") {
      ansi = true;
    } else if (a == "--fps") {
      const char* v = value();
      fps = v ? std::atoi(v) : 0;
    } else if (a == "--max") {
      const char* v = value();
      max_s = v ? static_cast<float>(std::atof(v)) : 0;
    } else if (a == "--dot") {
      const char* v = value();
      dot = v ? std::atoi(v) : 0;
    } else if (a == "--bright") {
      const char* v = value();
      bright = v ? std::atoi(v) : -2;
    } else if (a == "--floor") {
      const char* v = value();
      floor = v ? std::atoi(v) : -2;
    } else if (a.size() > 1 && a[0] == '-' && a[1] == '-') {
      return usage();
    } else {
      text = a;
    }
  }
  if ((text.empty() == zone_args.empty()) || fps <= 0 || fps > 100 || dot <= 1 || !out_path) return usage();
  if (bright < -1 || bright > 255 || floor < -1 || floor > 255) return usage();
  bool through_map = bright >= 0 || floor >= 0;
  LevelMap levels(2.2f, static_cast<uint8_t>(bright >= 0 ? bright : 255), static_cast<uint8_t>(floor >= 0 ? floor : 1));
  if (!color_set) color = display->color;
  const Geometry& geom = display->geometry;
  for (const ZoneArg& z : zone_args) {
    if (z.cells.col + z.cells.cols > geom.cols || z.cells.row + z.cells.rows > geom.rows) {
      std::fprintf(stderr, "zone %d,%d,%d,%d is outside the %dx%d display\n", z.cells.col, z.cells.row,
                   z.cells.cols, z.cells.rows, geom.cols, geom.rows);
      return 2;
    }
  }

  const Font* font = find_font(font_name ? font_name : display->font);
  if (!font) {
    std::fprintf(stderr, "no font named %s\n", font_name);
    return 2;
  }
  // One player for the whole display, or one per zone.
  Player player(geom, font);
  Zones zones(geom);
  player.set_monochrome(!color);
  player.set_tiling(Tiling::grid(geom, display->board_cols, display->board_rows));
  auto warn = [](const Player& p) {
    for (const std::string& w : p.message().warnings) std::fprintf(stderr, "warning: %s\n", w.c_str());
  };
  if (zone_args.empty()) {
    player.play(text, 0);
    warn(player);
  }
  for (const ZoneArg& z : zone_args) {
    Player& zp = zones.add(z.cells, font);
    zp.set_monochrome(!color);
    zp.play(z.markup, 0);
    warn(zp);
  }
  bool use_zones = !zone_args.empty();

  Canvas canvas(geom);
  uint32_t step = 1000 / fps;
  uint32_t limit = static_cast<uint32_t>(max_s * 1000);
  uint32_t end = 0;  // a second after done, so the last screen shows
  gif::Writer gw;
  std::vector<uint8_t> px;
  int w = 0, h = 0;
  if (ansi) std::fputs("\x1b[2J", stdout);
  int frames = 0;
  for (uint32_t now = 0; now <= limit; now += step) {
    if (use_zones) {
      zones.update(now, canvas);
    } else {
      player.update(now, canvas);
    }
    if (through_map) show_through(canvas, levels, color);
    if (ansi) {
      ansi_frame(canvas, color);
      std::this_thread::sleep_for(std::chrono::milliseconds(step));
    } else {
      raster(canvas, dot, color, px, w, h);
      if (frames == 0) {
        uint8_t pal[256 * 3];
        make_palette(color, pal);
        if (!gw.open(out_path, w, h, pal)) {
          std::fprintf(stderr, "can't write %s\n", out_path);
          return 1;
        }
      }
      gw.frame(px, static_cast<int>(step / 10));
    }
    ++frames;
    if ((use_zones ? zones.done() : player.done()) && !end) end = now + 1000;
    if (end && now >= end) break;
  }
  if (!ansi) {
    gw.close();
    std::printf("%s: %d frames, %.1f s, %dx%d\n", out_path, frames, frames * step / 1000.0, w, h);
  }
  return 0;
}
