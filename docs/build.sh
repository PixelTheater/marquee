#!/usr/bin/env bash
# Rebuilds what docs/index.html shows, from the library's own code through the desktop preview:
#   docs/gifs/*.gif   every animation on the page
#   docs/fonts.js     the fonts and the accent folding, for the font specimens and the type tester
# Both are generated and git-ignored. Then open docs/index.html in a browser. The pages workflow runs this to
# publish the site, and the README shows some of the GIFs from there.
#
#   docs/build.sh
#
# The page's captions quote the markup below; when you change one, change the other.

set -euo pipefail
cd "$(dirname "$0")/.."

PIO="${PIO:-$(command -v pio || echo "$HOME/.platformio/penv/bin/pio")}"
"$PIO" run -e preview -s
P=.pio/build/preview/program

"$P" --fonts docs/fonts.js

mkdir -p docs/gifs
rm -f docs/gifs/*.gif
gif() {
  local name=$1
  shift
  "$P" --out "docs/gifs/$name.gif" "$@" >/dev/null
}

# The top of the page.
gif hero --display sign2 "{tr:flip}{align:center}{b}marquee{/b}{page}{tr:type}{align:center}text for LED signs{page}{tr:slide-up}{align:center}{fx:sparkle}fonts{/fx} {b}transitions{/b}"

# Displays.
gif disp-sign --display sign "{tr:slide-up}{align:center}one 5x7{page}{align:center}module"
gif disp-sign2 --display sign2 "{mode:scroll}{speed:8}Two modules on the Pico carrier: 18 characters"
gif disp-6x8 --display 6x8 "{tr:flip}{align:center}6x8 cell{page}{tr:type}gjpqy fit"
gif disp-rgb32 --display rgb32 "{tr:dissolve}{c:#ff3060}RGB{/c} {c:cyan}message{/c} {c:yellow}block{/c}{page}{tr:slide-left}{c:orange}32 cells of{/c} {fx:rainbow}5x7 WS2812{/fx}"
gif disp-retrotext --display retrotext "{mode:scroll}{speed:8}{emph:caps}RetroText: 4x6 cells, the MODERN font, 18 characters"

# Lines and boards.
gif disp-stack4 --display stack4 "{tr:slide-up}{hold:2.5s}{align:center}Two lines of two 5x7 modules{page}{tr:flip}{valign:bottom}{align:center}{b}bottom line{/b}"
gif zones --display stack4 --zone 0,0,18,1 "{align:center}{b}12:45{/b} {b:dim}Mon 23 Nov" --zone 0,1,18,1 "{mode:scroll}{speed:8}{emph:caps}The NEWS ticker runs along the BOTTOM line while the clock stays put"
gif disp-rgb2 --display rgb2 "{tr:dissolve}{hold:2.5s}{c:cyan}Two lines of{/c} {c:orange}RGB blocks{/c}{page}{tr:slide-up}{valign:bottom}{fx:rainbow}bottom line{/fx}"

# Fonts.
gif fonts-demo --display sign "{tr:slide-up}{hold:1.4s}{align:center}classic{page}{font:modern}{align:center}modern{page}{font:retro}{align:center}retro{page}{align:center}{icon:note}{icon:heart}{icon:star}{icon:play}{icon:sun}"

# Modes.
gif mode-pages --display sign "Words wrap into pages that fit nine cells"
gif mode-scroll --display sign "{mode:scroll}{speed:7}Smooth scroll glides across the gaps"
gif mode-step --display sign "{mode:step}{speed:5}Step mode jumps a cell at a time"
gif mode-fit --display sign "{scroll:fit}{speed:6}Fit holds, scrolls the overflow, holds"
gif mode-pause --display sign "{mode:scroll}{speed:8}Scroll, then{pause:1.5s} wait"
gif mode-roll --display stack4 "{mode:roll}{hold:1.2s}{speed:24}Roll moves the lines up through the gap between the boards, and holds each line"

# Transitions: each one from HELLO to world.
for t in cut fade slide-left slide-right slide-up slide-down wipe type dissolve flip; do
  gif "tr-$t" --display sign "{tr:$t}{hold:1.2s}{align:center}{b}HELLO{/b}{page}{align:center}world"
done

# Effects and brightness.
gif fx-blink --display sign "{hold:3s}{align:center}{fx:blink}ALERT{/fx}"
gif fx-pulse --display sign "{hold:3s}{align:center}{fx:pulse}glow{/fx}"
gif fx-sparkle --display sign "{hold:3s}{align:center}{fx:sparkle}sparkle{/fx}"
gif fx-rainbow --display sign "{hold:3s}{align:center}{fx:rainbow}rainbow{/fx}"
gif fx-rainbow-rgb --display rgb32 --max 4 "{hold:3s}{align:center}{fx:rainbow}rainbow on colour LEDs{/fx}"
gif fx-invert --display sign "{hold:3s}{align:center}{inv} INVERT {/inv}"
gif fx-levels --display sign "{hold:3s}{b}ON{/b} {b:dim}dim{/b}"
# Levels through a LevelMap and back, as the LEDs would show them.
for b in 255 128 40; do
  gif "lv-$b" --display sign2 --bright "$b" "{hold:3s}{align:center}{b}ON{/b} {b:normal}ON{/b} {b:dim}ON{/b} {b:faint}ON"
done
gif anim-meteor-dim --display sign2 "{b:dim}{anim:meteor:7s}"

gif fx-emph --display sign2 "{mode:scroll}{speed:8}{emph:caps}The NEW price is 42 today, says the SIGN"

# Animations and test patterns.
gif anim-meteor --display sign2 "{anim:meteor:7s}"
gif anim-space --display rgb32 --max 10 "{anim:space:9s}"
gif anim-space-mono --display sign2 --max 10 "{anim:space:9s}"
gif anim-test-cells --display sign "{anim:test-cells}"
gif anim-test-cols --display sign --max 6 "{anim:test-cols}"
gif anim-test-levels --display sign "{anim:test-levels:2s}"
gif anim-test-gaps --display stack "{anim:test-gaps}"
gif anim-test-tiles --display stack4 "{anim:test-tiles}"

# Every GIF the page shows is made above, and every one made above is on the page.
status=0
used=$(grep -o 'src="gifs/[^"]*\.gif"' docs/index.html | sed 's/^src="gifs\///; s/"$//' | sort -u)
made=$(cd docs/gifs && ls -- *.gif | sort)
for f in $(comm -23 <(echo "$used") <(echo "$made")); do echo "docs/index.html shows $f, which build.sh doesn't make" >&2; status=1; done
for f in $(comm -13 <(echo "$used") <(echo "$made")); do echo "build.sh makes $f, which docs/index.html doesn't show" >&2; status=1; done
readme=$(grep -o 'pixeltheater\.github\.io/marquee/gifs/[^"]*\.gif' README.md | sed 's/.*\///' | sort -u)
for f in $(comm -23 <(echo "$readme") <(echo "$made")); do echo "README.md shows $f, which build.sh doesn't make" >&2; status=1; done
echo "$(echo "$made" | wc -l | tr -d ' ') GIFs ($(du -sh docs/gifs | cut -f1)) and docs/fonts.js"
exit $status
