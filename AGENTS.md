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
  - `version`: `MARQUEE_VERSION`, which must match `library.json`.
- `examples/preview/`: the desktop preview and its GIF writer. `--fonts FILE.js` dumps the fonts for the page.
- `docs/`: the site, https://pixeltheater.github.io/marquee/.
  - `index.html`: the overview page, hand-written;
  - `api.html`: the API guide, hand-written: the layers, where the driver takes over, tiling, levels, settings
    and the extension points. Its code examples are the real API: when one of them changes, change the page.
  - `build.sh`: makes the overview's GIFs (`docs/gifs/`) and `docs/fonts.js`. Both are git-ignored. It fails if
    the README shows a GIF it doesn't make.
- `.github/workflows/pages.yml`: on every PR, runs the tests and builds the site; on `main`, also publishes it.
- `README.md`: the user-facing reference (markup tags, transitions, fonts, provenance). Keep it in step with the
  code.

## Commits
Imperative, with an area prefix: `fonts:`, `markup:`, `player:`, `levels:`, `transitions:`, `animations:`,
`preview:`, `test:`, `docs:`, `build:`, `release:`.

Work on a branch and open a PR; the `pages` workflow runs the tests and builds the site on it. Every change
someone using the library would notice adds a line under `[Unreleased]` in `CHANGELOG.md`, in the same PR.

## Releases
Semantic versions, tagged `vX.Y.Z`. While the major version is 0, a minor version may change the API. Projects
pin a tag in `lib_deps`, so a change reaches them only in a release.
1. In `CHANGELOG.md`, turn `[Unreleased]` into the new version and date, start an empty `[Unreleased]`, and
   update the compare links at the bottom.
2. Set the version in `library.json` and `src/marquee/version.h`; `pio test -e native` checks that they match.
3. Set the tag in README's `lib_deps` line.
4. Commit as `release: X.Y.Z` and merge it like any PR. Then tag the merged commit on `main` with
   `git tag -a vX.Y.Z` and push the tag.
5. `gh release create vX.Y.Z --title "marquee X.Y.Z"`, with that version's changelog section as the notes.
6. Point the projects that use marquee at the new tag: the RP2354 sign firmware so far.
