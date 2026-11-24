# marquee: notes for agents

A C++17 library for LED character displays: fonts, markup, layout, a player, transitions, effects and
animations. It is shared by the RP2354 message sign firmware and, later, RGB-message-block. It's public, MIT.

## Rules
- **No hardware and no platform calls in `src/`.** No Arduino.h, no `millis()`, no `delay()`, no FastLED. Time
  comes in as an argument; drawing goes into a `Canvas`. That is what lets the tests and the preview run on the
  desktop, and the same code run on every board.
- **Deterministic.** Randomness comes from `Rng` or `hash()` with a seed, never `rand()`. Animations step their
  simulation in fixed time steps, so a frame depends only on its time, not the frame rate.
- **Transitions keep no state.** A transition is a function of (from, to, t). Anything with state is an
  animation.
- **Fonts are data.** Rows of `0b...` bytes, bit 7 = leftmost pixel, with a comment per glyph. Edit them by hand.
  A new font gets a provenance comment at the top and, when it comes from elsewhere, its licence in `LICENSES/`.
  Nothing without a clear licence goes in: this repo is public.
- C++17, `-Wall -Wextra -Wpedantic` clean. `std::vector` and `std::string` are fine (RP2350, ESP32), no
  exceptions or RTTI needed.

## Checks
- `pio test -e native`: the doctest suite in `test/test_marquee/`. Add a test with every change in behaviour.
- `pio run -e preview`, then `.pio/build/preview/program --out x.gif "markup"`: look at the GIF for anything
  visual (a transition, an effect, an animation).
- `docs/build.sh` after a visual change, or a new font, transition, effect or animation. It rebuilds the
  overview page's GIFs and font data, and fails if the page and the script list different GIFs. The page's
  captions quote the script's markup, so change both. A new item gets a GIF there and a card in
  `docs/index.html`.

## Layout
- `src/marquee.h`: the umbrella header.
- `src/marquee/`:
  - `font`, `fonts/`: fonts and lookup.
  - `geometry`, `canvas`, `color`, `tiling`: the display model; the tiling maps cells to the boards they are on.
  - `levels`: the named levels, and `LevelMap`, which every driver uses to turn levels into duties.
  - `message`, `markup`: parsing.
  - `layout`: pages and strips.
  - `render`: glyphs and effects.
  - `transition`, `animation`, `animations/`: transitions and animations.
  - `player`, `playlist`, `zones`: playback; zones give parts of a display a player each.
- `examples/preview/`: the desktop preview and its GIF writer. `--fonts FILE.js` dumps the fonts for the page.
- `docs/`:
  - `index.html`: the overview page, hand-written;
  - `build.sh`: makes its GIFs (`docs/gifs/`) and `docs/fonts.js`. Both are git-ignored.
- `README.md`: the user-facing reference (markup tags, transitions, fonts, provenance). Keep it in step with the
  code.

## Commits
Imperative, with an area prefix: `fonts:`, `markup:`, `player:`, `levels:`, `transitions:`, `animations:`,
`preview:`, `test:`, `docs:`, `build:`.
