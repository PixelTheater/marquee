# Changelog

What changed in each version of marquee. Versions follow [semantic versioning](https://semver.org/); while
the major version is 0, a minor version may change the API.

## [Unreleased]

### Added
- The docs site, https://pixeltheater.github.io/marquee/: the overview and the API guide (`docs/api.html`).
  GitHub Actions builds it and publishes it on every push to `main`, and runs the tests on every pull request.
- README: links to the site, and some of its GIFs.

## [0.1.1] - 2026-12-12

### Added
- `marquee/version.h`: `MARQUEE_VERSION` and its major, minor and patch numbers, included by `marquee.h`. A test
  checks it against `library.json`.
- This changelog.

### Changed
- `LICENSE` is the plain MIT text, so GitHub recognises it. The note that the fonts keep their own licences is
  in the README.

## [0.1.0] - 2026-12-11

The first public version.

- Fonts: `classic` 5×7 and `classic8` 5×8 (code page 437), `modern`, `retro` and `icons` 4×6, read as UTF-8
  with a fallback font and unaccented letters for missing characters.
- Markup: spans for brightness, colour, font, effect and inverse; icons, pauses, pages and animations in the
  text; section settings for mode, speed, hold, alignment, transitions and emphasis; tags of your own.
- Modes: pages, scroll, step and roll, on one line or several.
- Ten transitions; the effects `blink`, `pulse`, `sparkle` and `rainbow`; the `meteor` and `space` animations
  and seven test patterns for bringing up a display.
- Playback with `Player`, `Playlist` and `Zones`; the display model with `Geometry`, `Canvas` and `Tiling` (the
  boards a display is made of); `LevelMap` from levels to LED duties, with gamma, brightness and a floor.
- The desktop preview (GIFs and the terminal) and the overview page's build script.

[Unreleased]: https://github.com/PixelTheater/marquee/compare/v0.1.1...HEAD
[0.1.1]: https://github.com/PixelTheater/marquee/compare/v0.1.0...v0.1.1
[0.1.0]: https://github.com/PixelTheater/marquee/releases/tag/v0.1.0
