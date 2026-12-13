# marquee

Fonts, markup, scrolling, transitions and animations for LED character displays: the 5×7 and 6×8 modules of
the RP2354 message sign, the WS2812 cells of RGB-message-block, RetroText's 4×6 boards, or a plain matrix.

<img src="https://pixeltheater.github.io/marquee/gifs/hero.gif" alt="Two 5x7 modules: 'marquee' flips in letter by letter, 'text for LED signs' is typed behind a cursor, then 'fonts transitions' slides up with sparkle" width="642">

**[The overview](https://pixeltheater.github.io/marquee/)** shows every display, mode, transition, effect and
animation as a GIF, with the font specimens and a type tester. **[The API guide](https://pixeltheater.github.io/marquee/api.html)**
maps how the library is put together and where your driver takes over. Every GIF here and there comes from the
desktop preview, drawn by the library's own code.

marquee has no hardware code. It draws each frame into a `Canvas`, and your display driver shows the canvas.
It never reads a clock or waits: you pass the time in. So the same code runs on an RP2350, an ESP32, in the
tests and in the desktop preview.

```cpp
#include <marquee.h>

marquee::Geometry geometry{5, 7, 1, 0, 9, 1};   // 9 cells of 5x7, one unlit column between cells
marquee::Player player(geometry);
marquee::Canvas canvas(geometry);

player.play("{tr:flip}Hello {b}WORLD{/b}{page}{mode:scroll}and a line that scrolls by", millis());

void loop() {
  player.update(millis(), canvas);   // draws the frame for this moment
  my_driver.show(canvas);            // yours: map canvas pixels to LEDs
  if (player.done()) player.play(next_message(), millis());
}
```

## Installing

With PlatformIO, in `platformio.ini`:

```ini
lib_deps = https://github.com/PixelTheater/marquee.git#v0.1.1
```

Elsewhere, add `src/` to the include path and compile every `.cpp` under `src/`, as C++17. `MARQUEE_VERSION`
(from `marquee.h`) says which version you have, and [CHANGELOG.md](CHANGELOG.md) what changed in each.

## Displays

A `Geometry` is a grid of character cells with unlit gaps between them:

| Display | Geometry `{cell_w, cell_h, gap_x, gap_y, cols, rows}` |
|---|---|
| RP2354 5×7 module | `{5, 7, 1, 0, 9, 1}` |
| two modules chained | `{5, 7, 1, 0, 18, 1}` |
| 6×8 module | `{6, 8, 1, 0, 8, 1}` |
| RGB-message-block | `{5, 7, 0, 0, 32, 1}` |
| RetroText, three boards | `{4, 6, 0, 0, 18, 1}` |
| a 32×8 matrix | `{32, 8, 0, 0, 1, 1}` |
| two lines of two 5×7 modules, butted | `{5, 7, 1, 5, 18, 2}` |

<img src="https://pixeltheater.github.io/marquee/gifs/disp-rgb32.gif" alt="RGB-message-block, 32 colour cells: 'RGB message block' dissolves in, then '32 cells of 5x7 WS2812' slides in, part of it in a rainbow" width="642">

Drawing happens in virtual pixels, which include the gaps. Text that scrolls one virtual pixel per step moves at
an even pace across the gap between cells, as it would on a sign with LEDs there. The driver maps virtual pixels
to LEDs with `geometry.led_x(x)` and `led_y(y)`, which return -1 in a gap.

A canvas pixel is an `Rgb` with its brightness already applied. A single-colour display shows `level()`, its
brightest channel. Call `player.set_monochrome(true)` on such a display, so effects that only change colour
change brightness instead.

## Levels and brightness

Levels are perceptual, 0–255, as on a screen: 128 looks about half as bright as 255. The named levels are
`bright` 255, `normal` 160 (text without a `{b}`), `dim` 64 and `faint` 24. LEDs are linear in their duty, so
the driver needs gamma to show them. A `LevelMap` does that, the same way for every driver, so a level looks
the same on a scanned 5×7 module and on FastLED pixels:

```cpp
marquee::LevelMap levels;            // gamma 2.2, brightness 255, floor 1
levels.set_brightness(96);           // the user's setting, also perceptual

duty[i] = levels.duty(px.level());   // a single-colour display
marquee::Rgb d = levels.duty(px);    // RGB: each channel
leds[i] = CRGB(d.r, d.g, d.b);       // leave FastLED's own brightness at 255
```

Brightness goes before gamma, so it dims the way the levels do. FastLED's `setBrightness()` scales after, in
duty: at 128 it looks about 73% as bright, not half.

The floor is the lowest duty anything lit gets, so faint text stays visible at low brightness. Set it to the
dimmest duty the hardware shows evenly. At low brightness 8-bit duties run out and the named levels meet at the
floor one by one:

| Brightness | bright | normal | dim | faint |
|---|---|---|---|---|
| 255 | 255 | 91 | 12 | 1 |
| 128 | 56 | 20 | 3 | 1 |
| 40 | 4 | 2 | 1 | 1 |

On an RGB display the floor lifts a colour's brightest channel, and the others keep their share of its light,
so a dim colour keeps its hue as far as 8 bits allow.

An animation draws at its own levels, up to `bright`. A `{b}` open at its tag scales it: `{b:dim}{anim:meteor}`
is a meteor no brighter than dim text. A wipe's edge and the typing cursor are as bright as the brightest text
on either screen.

The preview's `--bright N` shows what the LEDs show at that brightness: through a `LevelMap` and back.

## Long and multi-line displays

Boards side by side or stacked are still one display: every cell across, every line down. `gap_y` comes from
how the boards are mounted: butted 5×7 boards put their LED rows about 11.7 pitches apart, so 5 gap rows. One
player draws the whole display, so pages wrap across the lines, and transitions and animations use the full
height.

A `Tiling` says which board each cell is on, so the driver can find the pixel each of its LEDs shows.
`Tiling::grid(g, 9, 1)` makes boards of 9 cells in reading order. Give a `Tile` of your own for anything else,
with `rot180` for a board mounted upside down. The driver walks its own LEDs, counted from the board's top-left
as mounted, gaps not counted:

```cpp
marquee::Geometry g{5, 7, 1, 5, 18, 2};
marquee::Tiling tiles = marquee::Tiling::grid(g, 9, 1);   // boards 0 and 1 on top, 2 and 3 below
player.set_tiling(tiles);                                 // for {anim:test-tiles}

// A scan that wants each module's 45 x 7 levels:
for (size_t k = 0; k < tiles.size(); ++k)
  for (int y = 0; y < 7; ++y)
    for (int x = 0; x < 45; ++x) {
      marquee::Point p = tiles.pixel(k, x, y);
      duty[k][y * 45 + x] = levels.duty(canvas.get(p.x, p.y).level());
    }

// FastLED, for blocks of 4 characters wired a character at a time, 35 LEDs each, row by row:
for (int i = 0; i < NUM_LEDS; ++i) {
  int k = i / 140, c = i % 140 / 35, y = i % 35 / 5, x = i % 5;   // block, character, row, column
  marquee::Point p = tiles.pixel(k, c * 5 + x, y);
  marquee::Rgb d = levels.duty(canvas.get(p.x, p.y));
  leds[i] = CRGB(d.r, d.g, d.b);
}
```

`tiles.led(x, y)` goes the other way, from a virtual pixel to a board and LED.

`Zones` split the display between players, each on a rectangle of cells with the same cell size and gaps:

```cpp
marquee::Zones zones(g);
zones.add({0, 0, 18, 1}).play("{align:center}12:45", now);           // a clock on the top line
zones.add({0, 1, 18, 1}).play("{mode:scroll}the news ...", now);     // a ticker below
// each frame:
zones.update(now, canvas);
if (zones[1].done()) zones[1].play(next_headline(), now);
```

<img src="https://pixeltheater.github.io/marquee/gifs/zones.gif" alt="Two lines of two 5x7 modules: a clock on the top line, a news ticker scrolling along the bottom" width="642">

For multi-line text there is also `{mode:roll}` and `{valign}` (below), and two test patterns for bringing up a
display built from boards: `test-tiles` and `test-gaps`.

## Markup

Plain text with `{tags}`. A newline or `{page}` starts a new section. Each section inherits the settings of the
one before, so tags at the start of a message apply to all of it.

**Spans** close with `{/name}` or `{/}`. Closing a span also closes any span opened inside it.

| Tag | Does |
|---|---|
| `{b}` `{b:dim}` `{b:40}` | brightness: `bright` (the default for `{b}`), `normal`, `dim`, `faint` or 0–255; also dims an `{anim}` inside it |
| `{c:orange}` `{c:#ff8000}` | colour: `#rgb`, `#rrggbb` or white, red, orange, amber, yellow, green, cyan, blue, purple, magenta, pink |
| `{font:retro}` | font: `classic`, `classic8`, `modern`, `retro`, `icons` or one you registered |
| `{fx:blink}` | effect: `blink`, `pulse`, `sparkle`, `rainbow` |
| `{inv}` | inverted: a lit cell with a dark character |

**In the text:**

| Tag | Does |
|---|---|
| `{pause:2s}` | stops a scroll for 2 s once the text before it is on the display; on a page, adds to its time |
| `{icon:note}` | a symbol: play, pause, stop, next, prev, ff, rew, shuffle, repeat, record, reload, heart, note, notes, radio, vol, mute, star, left, right, up, down, degree, smile, sun, bullet, block, diamond, spade, club |
| `{page}` | page break (a newline does the same) |
| `{anim:meteor:5s}` | plays an animation as a section of its own, scaled by the `{b}` level open at the tag |
| `{{` `}}` | a literal `{` or `}` |

**Section settings** apply to the whole section they are in:

| Tag | Does |
|---|---|
| `{mode:pages}` | word-wrapped to the display, a page at a time (the default; `static` is the same) |
| `{mode:scroll}` | smooth scrolling, a virtual pixel at a time |
| `{mode:step}` | scrolling a whole cell at a time |
| `{mode:roll}` | word-wrapped lines moving up a virtual pixel at a time, through the gaps between lines |
| `{scroll:through}` | scroll in from the right edge and out past the left (the default); a roll comes in from below and goes out past the top |
| `{scroll:fit}` | start flush left, scroll until the end is flush right, hold at both ends; a roll starts and ends with the display full |
| `{speed:8}` | characters per second: scroll speed, step rate, the reading speed that sets page time; a roll moves a line every `cols / speed` seconds |
| `{hold:3s}` | time per page (otherwise from the reading speed, at least 1.5 s); for `fit`, the hold at each end; for a roll, a stop each time the lines line up with the display's lines |
| `{align:center}` | `left`, `center` or `right`, for pages and rolls |
| `{valign:bottom}` | `top` (the default), `middle` or `bottom`: where a page with fewer lines than the display goes, and the line a scroll runs on |
| `{tr:slide-up}` `{tr:fade:1s}` | the transition into each page, or into the scroll |
| `{emph:caps}` | RetroText's rule: ALL-CAPS words bright, numbers normal, other words dim (`{emph:none}` ends it) |

A tag that isn't understood stays in the text as typed and is listed in `message.warnings`. Add tags of your own
with `player.markup().add_tag("time", fn)`: `fn` gets the argument after the colon and returns text.

Text is UTF-8. A character missing from the font comes from a fallback font (the icons, by default), then as
its unaccented letter (É shows as E), then as `?`.

## Transitions

`cut`, `fade`, `slide-left`, `slide-right`, `slide-up`, `slide-down`, `wipe`, `type` (typed behind a cursor,
which then blinks), `dissolve` and `flip` (each cell spins through letters before landing, left to right).

A transition only draws: given the old frame, the new frame and the progress `t`, it fills the output. It keeps
no state, so every transition works with every kind of content. Add your own with `add_transition()`.

<img src="https://pixeltheater.github.io/marquee/gifs/tr-flip.gif" alt="flip: HELLO to world, each cell spinning through letters" width="318"> <img src="https://pixeltheater.github.io/marquee/gifs/tr-type.gif" alt="type: HELLO to world, typed behind a cursor" width="318">
<img src="https://pixeltheater.github.io/marquee/gifs/tr-dissolve.gif" alt="dissolve: HELLO to world" width="318"> <img src="https://pixeltheater.github.io/marquee/gifs/tr-slide-up.gif" alt="slide-up: HELLO to world" width="318">

## Animations

<img src="https://pixeltheater.github.io/marquee/gifs/anim-meteor.gif" alt="the meteor animation on two 5x7 modules" width="642">

`meteor`, `space`, and test patterns for bringing up a display:
- `test-cols` and `test-rows`: one LED column or row at a time;
- `test-cells`: one cell at a time, in reading order;
- `test-fill`: every LED on, the largest current the display draws;
- `test-levels`: a brightness ramp, for checking gamma and the floor;
- `test-tiles`: each board of the player's tiling in turn, with its number and an arrow pointing up. A board
  mounted the other way from what the tiling says shows them upside down at the wrong end; one in the wrong
  place lights out of turn;
- `test-gaps`: a line sweeping every virtual column, then every row, gaps included. It crosses the gaps between
  characters, boards and lines at an even pace only if `gap_x` and `gap_y` match the hardware.

Add your own with `add_animation()`.

## Fonts

All fonts are bitmaps up to 8 pixels wide, one byte per row with bit 7 the leftmost pixel. Edit the `0b...`
rows in `src/marquee/fonts/` directly.

| Font | Size | Characters | From |
|---|---|---|---|
| `classic` | 5×7 | code page 437: ASCII, accented letters, symbols, box drawing | Adafruit GFX `glcdfont.c` (BSD); descenders raised one row to fit 7 rows |
| `classic8` | 5×8 | the same, descenders in an 8th row (for 6×8 cells) | Adafruit GFX `glcdfont.c` (BSD) |
| `modern` | 4×6 | ASCII, media icons, accented lowercase | radio-retrofit-asc-tuner, after filmote/Font4x6 (BSD-3-Clause) |
| `retro` | 4×6 | ASCII | retrotext; drawn by roseumteam, MIT via ninakali/flourish-pc |
| `icons` | 4×6 | 12 media and music symbols | radio-retrofit-asc-tuner (MIT) |

The fonts keep their own licences as well as marquee's MIT licence. The texts are in [LICENSES/](LICENSES/), and
each font file says at the top where it came from.

## Desktop preview

```bash
pio run -e preview
.pio/build/preview/program --display sign2 --out hello.gif "{tr:flip}Hello {b}WORLD{/b}"
.pio/build/preview/program --ansi "{mode:scroll}Watch it in the terminal"
```

`--display` is `sign`, `sign2`, `stack` (two modules stacked), `stack4` (two lines of two), `6x8`, `rgb32`, `rgb2`
(two lines of four RGB-message-blocks, with gaps read off the product render) or `retrotext`. `--zone C,R,W,H
"markup"`, repeated, plays a zone each instead of one message:

```bash
.pio/build/preview/program --display stack4 --zone 0,0,18,1 "{align:center}12:45" --zone 0,1,18,1 "{mode:scroll}news"
```

`--bright N` (and `--floor N`) shows the display as the LEDs would show it at that brightness, through a
`LevelMap`. Without it, the GIF shows the levels as marquee draws them. Run it with no arguments for the other
options.

## Docs site

[pixeltheater.github.io/marquee](https://pixeltheater.github.io/marquee/) is `docs/`: the overview
([docs/index.html](docs/index.html)) and the API guide ([docs/api.html](docs/api.html)). GitHub Actions builds
it and publishes it on every push to `main` (`.github/workflows/pages.yml`). The overview shows the library on
one page:
- every display, mode, transition, effect and animation as a GIF;
- a specimen of each font, and a type tester;
- the markup reference;
- where the code came from.

The GIFs and the font data are generated and git-ignored. To see the pages locally, build them first, then open
`docs/index.html`. The GIFs in this README come from the site, so a GIF renamed in `build.sh` is renamed here too;
`build.sh` checks that.

```bash
docs/build.sh    # docs/gifs/ (46 GIFs, about 11 MB) and docs/fonts.js, from the preview
```

## Tests

```bash
pio test -e native
```

## Where it came from

marquee gathers the text handling from three earlier projects, and changes how it fits together:

- **PixelTheater/retrotext** at `56046f3` (2025-09-22), the firmware for the IS31FL3737 sign:
  - the retro 4×6 font;
  - the three scroll styles (now `scroll`, `step` and `pages`, plus `fit`);
  - highlight spans and the caps-brightness rule (now markup);
  - the meteor animation.
- **PixelTheater/RGB-message-block** at `57adc3d` (2025-08-17):
  - line slide and cursor wipe (now the `slide-up` and `type` transitions);
  - word wrapping into lines (now pages);
  - the space animation;
  - the stories (now a `Playlist`).
- **somebox/radio-retrofit-asc-tuner**:
  - the modern 4×6 font with its media icons, accented letters and UTF-8 map, at `c44f17d`;
  - the icon font and the first `<f:m>`-style markup, at `537fd5c`.

**What changed:**
- Transitions only draw. They no longer own the story, the timing, the colours, word wrapping, `FastLED.show()`
  and `delay()`.
- Time is passed in, so nothing blocks.
- Styles are per character, from markup, not one global colour mode.
- Any number of cells, with real gaps.
- One canvas serves both colour and single-colour displays.
- The 5×7 font is Adafruit's classic font rather than the Matrix Orbital table, which has no stated licence.
