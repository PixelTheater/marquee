#pragma once
// Markup: plain text with {tags}. README.md lists them all.
//
//   Hello {b}WORLD{/b} in {c:orange}orange{/c}{pause:1s}, {fx:blink}now{/fx} {icon:note}
//   {mode:scroll}{speed:8}A line that scrolls{page}{tr:slide-up}{align:center}Next page
//
// Spans ({b}, {c}, {font}, {fx}, {inv}) close with {/name} or {/}. A page break ({page} or a newline) starts a
// new section, which inherits the settings of the one before. Settings tags ({mode}, {tr}, {speed}, {align},
// {hold}, {scroll}, {emph}) apply to the whole section they are in. {{ and }} are a literal { and }. A tag that
// isn't understood stays in the text as typed, and is listed in Message::warnings.

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "marquee/message.h"

namespace marquee {

// What a message starts with before any tags.
struct Defaults {
  Section section;  // mode, alignment, range, speed, transition, hold, emphasis
  Style style;
};

class Markup {
 public:
  // A tag of your own, such as {time} or {temp:outside}: returns the text to show in its place.
  using TagFn = std::function<std::string(std::string_view arg)>;

  void add_tag(std::string name, TagFn fn);
  Message parse(std::string_view text, const Defaults& defaults = {}) const;

 private:
  std::vector<std::pair<std::string, TagFn>> tags_;
};

// "2s", "1.5s", "500ms" or a bare number of seconds.
bool parse_duration(std::string_view text, uint32_t& ms);

// Code point for an icon name ("note", "play", "heart", ...), or 0.
uint32_t icon_code(std::string_view name);

}  // namespace marquee
