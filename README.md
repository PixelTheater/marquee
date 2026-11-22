# marquee

Fonts, markup, scrolling, transitions and animations for LED character displays: the 5×7 and 6×8 modules of
the RP2354 message sign, the WS2812 cells of RGB-message-block, RetroText's 4×6 boards, or a plain matrix.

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

Drawing happens in virtual pixels, which include the gaps. Text that scrolls one virtual pixel per step moves at
an even pace across the gap between cells, as it would on a sign with LEDs there. The driver maps virtual pixels
to LEDs with `geometry.led_x(x)` and `led_y(y)`, which return -1 in a gap.

A canvas pixel is an `Rgb` with its brightness already applied. A single-colour display shows `level()`, its
brightest channel. Call `player.set_monochrome(true)` on such a display, so effects that only change colour
change brightness instead.

## Markup

Plain text with `{tags}`. A newline or `{page}` starts a new section. Each section inherits the settings of the
one before, so tags at the start of a message apply to all of it.

**Spans** close with `{/name}` or `{/}`. Closing a span also closes any span opened inside it.

| Tag | Does |
|---|---|
| `{b}` `{b:dim}` `{b:40}` | brightness: `bright` (the default for `{b}`), `normal`, `dim`, `faint` or 0–255 |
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
| `{anim:meteor:5s}` | plays an animation as a section of its own |
| `{{` `}}` | a literal `{` or `}` |

**Section settings** apply to the whole section they are in:

| Tag | Does |
|---|---|
| `{mode:pages}` | word-wrapped to the display, a page at a time (the default; `static` is the same) |
| `{mode:scroll}` | smooth scrolling, a virtual pixel at a time |
| `{mode:step}` | scrolling a whole cell at a time |
| `{scroll:through}` | scroll in from the right edge and out past the left (the default) |
| `{scroll:fit}` | start flush left, scroll until the end is flush right, hold at both ends |
| `{speed:8}` | characters per second: scroll speed, step rate, and the reading speed that sets page time |
| `{hold:3s}` | time per page (otherwise from the reading speed, at least 1.5 s); for `fit`, the hold at each end |
| `{align:center}` | `left`, `center` or `right`, for pages |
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

## Animations

`meteor`, `space`, and test patterns for bringing up a display: `test-cols` and `test-rows` (one LED column or
row at a time), `test-cells`, `test-fill` (every LED on: the largest current the display draws) and
`test-levels` (a brightness ramp). Add your own with `add_animation()`.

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

The licence texts are in [LICENSES/](LICENSES/).

## Desktop preview

```bash
pio run -e preview
.pio/build/preview/program --display sign2 --out hello.gif "{tr:flip}Hello {b}WORLD{/b}"
.pio/build/preview/program --ansi "{mode:scroll}Watch it in the terminal"
```

`--display` is `sign`, `sign2`, `6x8`, `rgb32` or `retrotext`. Run it with no arguments for the other options.

## Overview page

[docs/index.html](docs/index.html) shows the library on one page:
- every display, mode, transition, effect and animation as a GIF;
- a specimen of each font, and a type tester;
- the markup reference;
- where the code came from.

The GIFs and the font data are generated and git-ignored, so build them first, then open the page in a browser:

```bash
docs/build.sh    # docs/gifs/ (36 GIFs, about 7 MB) and docs/fonts.js, from the preview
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
