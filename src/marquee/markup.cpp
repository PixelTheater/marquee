#include "marquee/markup.h"

#include <cstdlib>

#include "marquee/animation.h"
#include "marquee/transition.h"

namespace marquee {

namespace {

std::string_view trim(std::string_view s) {
  while (!s.empty() && s.front() == ' ') s.remove_prefix(1);
  while (!s.empty() && s.back() == ' ') s.remove_suffix(1);
  return s;
}

bool parse_number(std::string_view s, float& out) {
  if (s.empty() || s.size() > 15) return false;
  char buf[16];
  s.copy(buf, s.size());
  buf[s.size()] = 0;
  char* end = nullptr;
  float v = std::strtof(buf, &end);
  if (end != buf + s.size()) return false;
  out = v;
  return true;
}

// Splits "name:rest" at the first colon.
std::pair<std::string_view, std::string_view> split(std::string_view s) {
  size_t c = s.find(':');
  if (c == std::string_view::npos) return {trim(s), {}};
  return {trim(s.substr(0, c)), trim(s.substr(c + 1))};
}

struct Icon {
  const char* name;
  uint32_t code;
};
const Icon kIcons[] = {
    {"play", 0x25B6},   {"pause", 0x23F8},  {"stop", 0x23F9},    {"next", 0x23ED},   {"prev", 0x23EE},
    {"ff", 0x23E9},     {"rew", 0x23EA},    {"shuffle", 0x1F500}, {"repeat", 0x1F501}, {"record", 0x23FA},
    {"reload", 0x21BB}, {"heart", 0x2665},  {"note", 0x266A},    {"notes", 0x266B},  {"radio", 0x1F4FB},
    {"vol", 0x1F50A},   {"mute", 0x1F507},  {"star", 0x2605},    {"left", 0x25C0},   {"right", 0x25B6},
    {"up", 0x2191},     {"down", 0x2193},   {"degree", 0x00B0},  {"smile", 0x263A},  {"sun", 0x263C},
    {"bullet", 0x2022}, {"block", 0x2588},  {"diamond", 0x2666}, {"spade", 0x2660}, {"club", 0x2663},
};

class Parser {
 public:
  Parser(const Defaults& d, const std::vector<std::pair<std::string, Markup::TagFn>>& tags) : tags_(tags) {
    style_ = d.style;
    m_.styles.push_back(style_);
    section_ = d.section;
    section_.begin = 0;
    section_.animation = -1;
    section_.animation_ms = 0;
    section_.animation_level = level::bright;
  }

  Message run(std::string_view text) {
    size_t i = 0;
    while (i < text.size()) {
      char c = text[i];
      if (c == '{') {
        if (i + 1 < text.size() && text[i + 1] == '{') {
          glyph('{');
          i += 2;
          continue;
        }
        size_t close = text.find('}', i + 1);
        size_t reopen = text.find('{', i + 1);
        if (close == std::string_view::npos || (reopen != std::string_view::npos && reopen < close)) {
          warn("unclosed '{' kept as text");
          glyph('{');
          ++i;
          continue;
        }
        std::string_view body = text.substr(i + 1, close - i - 1);
        if (!tag(body)) {
          warn("unknown tag {" + std::string(body) + "} kept as text");
          plain(text.substr(i, close - i + 1));
        }
        i = close + 1;
      } else if (c == '}' && i + 1 < text.size() && text[i + 1] == '}') {
        glyph('}');
        i += 2;
      } else if (c == '\n') {
        page_break();
        ++i;
      } else if (c == '\r') {
        ++i;
      } else {
        uint32_t cp = next_utf8(text, i);
        glyph(cp == '\t' ? ' ' : cp);
      }
    }
    end_section();
    emphasis();
    return std::move(m_);
  }

 private:
  struct Open {
    char kind;  // 'b' brightness, 'c' colour, 'f' font, 'x' effect, 'i' invert
    Style before;
  };

  void warn(std::string w) { m_.warnings.push_back(std::move(w)); }

  uint8_t intern(const Style& s) {
    for (size_t k = 0; k < m_.styles.size(); ++k) {
      if (m_.styles[k] == s) return static_cast<uint8_t>(k);
    }
    if (m_.styles.size() >= 256) {
      warn("more than 256 styles; reusing the last");
      return 255;
    }
    m_.styles.push_back(s);
    return static_cast<uint8_t>(m_.styles.size() - 1);
  }

  void glyph(uint32_t cp) {
    Element e;
    e.kind = Element::Kind::glyph;
    e.style = intern(style_);
    e.value = cp;
    m_.elements.push_back(e);
  }

  void plain(std::string_view s) {
    size_t i = 0;
    while (i < s.size()) {
      uint32_t cp = next_utf8(s, i);
      glyph(cp == '\n' || cp == '\t' ? ' ' : cp);
    }
  }

  void end_section() {
    section_.end = static_cast<uint32_t>(m_.elements.size());
    if (section_.end > section_.begin || section_.animation >= 0) m_.sections.push_back(section_);
  }

  void page_break() {
    end_section();
    section_.begin = static_cast<uint32_t>(m_.elements.size());
    section_.animation = -1;
    section_.animation_ms = 0;
    section_.animation_level = level::bright;
  }

  void open(char kind) { stack_.push_back({kind, style_}); }

  bool close(std::string_view name) {
    if (stack_.empty()) {
      warn("closing tag with nothing open");
      return true;
    }
    char kind = 0;
    if (name.empty()) {
      kind = stack_.back().kind;
    } else {
      kind = span_kind(name);
      if (!kind) return false;
    }
    for (size_t k = stack_.size(); k-- > 0;) {
      if (stack_[k].kind == kind) {
        style_ = stack_[k].before;
        stack_.resize(k);
        return true;
      }
    }
    warn("closing {/" + std::string(name) + "} that was not open");
    return true;
  }

  static char span_kind(std::string_view n) {
    if (n == "b" || n == "bright") return 'b';
    if (n == "c" || n == "color" || n == "colour") return 'c';
    if (n == "f" || n == "font") return 'f';
    if (n == "fx") return 'x';
    if (n == "inv" || n == "invert") return 'i';
    return 0;
  }

  bool duration_arg(std::string_view arg, uint32_t& ms, const char* tag) {
    if (parse_duration(arg, ms)) return true;
    warn(std::string("{") + tag + "} needs a duration such as 2s or 500ms, got '" + std::string(arg) + "'");
    return false;
  }

  // Returns false if the tag isn't known (the caller keeps it as text).
  bool tag(std::string_view body) {
    body = trim(body);
    if (!body.empty() && body[0] == '/') return close(trim(body.substr(1)));
    auto [name, arg] = split(body);

    switch (span_kind(name)) {
      case 'b': {
        open('b');
        uint8_t lv = level::bright;
        if (!arg.empty() && !level_arg(arg, lv)) warn("{b} level '" + std::string(arg) + "' not understood");
        style_.level = lv;
        style_.level_set = true;
        return true;
      }
      case 'c': {
        Rgb c;
        if (!parse_color(arg, c)) {
          warn("{c} colour '" + std::string(arg) + "' not understood");
          open('c');
          return true;
        }
        open('c');
        style_.color = c;
        return true;
      }
      case 'f': {
        const Font* f = find_font(arg);
        open('f');
        if (f) {
          style_.font = f;
        } else {
          warn("no font named '" + std::string(arg) + "'");
        }
        return true;
      }
      case 'x': {
        open('x');
        if (arg == "blink") {
          style_.effect = Effect::blink;
        } else if (arg == "pulse") {
          style_.effect = Effect::pulse;
        } else if (arg == "sparkle") {
          style_.effect = Effect::sparkle;
        } else if (arg == "rainbow") {
          style_.effect = Effect::rainbow;
        } else if (arg == "none" || arg.empty()) {
          style_.effect = Effect::none;
        } else {
          warn("no effect named '" + std::string(arg) + "'");
        }
        return true;
      }
      case 'i':
        open('i');
        style_.invert = true;
        return true;
      default:
        break;
    }

    if (name == "pause") {
      uint32_t ms;
      if (duration_arg(arg, ms, "pause")) {
        Element e;
        e.kind = Element::Kind::pause;
        e.value = ms;
        m_.elements.push_back(e);
      }
      return true;
    }
    if (name == "page") {
      page_break();
      return true;
    }
    if (name == "mode") {
      if (arg == "pages" || arg == "static") {
        section_.mode = Mode::pages;
      } else if (arg == "scroll") {
        section_.mode = Mode::scroll;
      } else if (arg == "step") {
        section_.mode = Mode::step;
      } else if (arg == "roll") {
        section_.mode = Mode::roll;
      } else {
        warn("no mode named '" + std::string(arg) + "'");
      }
      return true;
    }
    if (name == "scroll") {
      if (arg == "through" || arg.empty()) {
        section_.range = Range::through;
      } else if (arg == "fit") {
        section_.range = Range::fit;
      } else {
        warn("{scroll} takes through or fit, got '" + std::string(arg) + "'");
        return true;
      }
      if (section_.mode == Mode::pages) section_.mode = Mode::scroll;
      return true;
    }
    if (name == "tr" || name == "transition") {
      auto [tname, tdur] = split(arg);
      int t = find_transition(tname);
      if (t < 0) {
        warn("no transition named '" + std::string(tname) + "'");
        return true;
      }
      section_.transition = static_cast<int16_t>(t);
      section_.transition_ms = 0;
      uint32_t ms;
      if (!tdur.empty() && duration_arg(tdur, ms, "tr")) section_.transition_ms = static_cast<uint16_t>(ms > 65535 ? 65535 : ms);
      return true;
    }
    if (name == "speed") {
      float v;
      if (parse_number(arg, v) && v > 0) {
        section_.cps = v;
      } else {
        warn("{speed} takes characters per second, got '" + std::string(arg) + "'");
      }
      return true;
    }
    if (name == "align") {
      if (arg == "left") {
        section_.align = Align::left;
      } else if (arg == "center" || arg == "centre") {
        section_.align = Align::center;
      } else if (arg == "right") {
        section_.align = Align::right;
      } else {
        warn("{align} takes left, center or right, got '" + std::string(arg) + "'");
      }
      return true;
    }
    if (name == "valign") {
      if (arg == "top") {
        section_.valign = VAlign::top;
      } else if (arg == "middle" || arg == "center" || arg == "centre") {
        section_.valign = VAlign::middle;
      } else if (arg == "bottom") {
        section_.valign = VAlign::bottom;
      } else {
        warn("{valign} takes top, middle or bottom, got '" + std::string(arg) + "'");
      }
      return true;
    }
    if (name == "hold") {
      uint32_t ms;
      if (duration_arg(arg, ms, "hold")) section_.hold_ms = ms;
      return true;
    }
    if (name == "emph") {
      if (arg == "caps") {
        section_.emphasis = Emphasis::caps;
      } else if (arg == "none" || arg == "off") {
        section_.emphasis = Emphasis::none;
      } else {
        warn("{emph} takes caps or none, got '" + std::string(arg) + "'");
      }
      return true;
    }
    if (name == "anim") {
      auto [aname, adur] = split(arg);
      int a = find_animation(aname);
      if (a < 0) {
        warn("no animation named '" + std::string(aname) + "'");
        return true;
      }
      // An animation is a section of its own.
      if (m_.elements.size() > section_.begin) page_break();
      section_.animation = static_cast<int16_t>(a);
      uint32_t ms = 0;
      if (!adur.empty()) duration_arg(adur, ms, "anim");
      section_.animation_ms = ms;
      // A {b} open at the tag dims the animation; without one it draws at its own levels.
      section_.animation_level = style_.level_set ? style_.level : level::bright;
      page_break();
      return true;
    }
    if (name == "icon") {
      uint32_t code = icon_code(arg);
      if (code) {
        glyph(code);
      } else {
        warn("no icon named '" + std::string(arg) + "'");
      }
      return true;
    }
    for (const auto& t : tags_) {
      if (name == t.first) {
        plain(t.second(arg));
        return true;
      }
    }
    return false;
  }

  static bool level_arg(std::string_view a, uint8_t& out) {
    if (a == "bright") {
      out = level::bright;
    } else if (a == "normal") {
      out = level::normal;
    } else if (a == "dim") {
      out = level::dim;
    } else if (a == "faint") {
      out = level::faint;
    } else {
      float v;
      if (!parse_number(a, v) || v < 0 || v > 255) return false;
      out = static_cast<uint8_t>(v);
    }
    return true;
  }

  // RetroText's rule, applied per word to characters whose level the markup didn't set.
  void emphasis() {
    for (const Section& s : m_.sections) {
      if (s.emphasis != Emphasis::caps) continue;
      uint32_t k = s.begin;
      while (k < s.end) {
        auto is_space = [&](uint32_t j) {
          const Element& e = m_.elements[j];
          return e.kind != Element::Kind::glyph || e.value == ' ';
        };
        if (is_space(k)) {
          ++k;
          continue;
        }
        uint32_t w = k;
        int letters = 0, upper = 0, digits = 0;
        while (w < s.end && !is_space(w)) {
          uint32_t c = m_.elements[w].value;
          if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7)) {
            ++letters;
            ++upper;
          } else if ((c >= 'a' && c <= 'z') || (c >= 0xDF && c <= 0xFF && c != 0xF7)) {
            ++letters;
          } else if (c >= '0' && c <= '9') {
            ++digits;
          }
          ++w;
        }
        uint8_t lv = level::dim;
        if (letters >= 2 && upper == letters) {
          lv = level::bright;
        } else if (digits > 0 && letters == 0) {
          lv = level::normal;
        }
        for (uint32_t j = k; j < w; ++j) {
          Element& e = m_.elements[j];
          Style st = m_.styles[e.style];
          if (st.level_set) continue;
          st.level = lv;
          st.level_set = true;
          e.style = intern(st);
        }
        k = w;
      }
    }
  }

  const std::vector<std::pair<std::string, Markup::TagFn>>& tags_;
  Message m_;
  Style style_;
  Section section_;
  std::vector<Open> stack_;
};

}  // namespace

void Markup::add_tag(std::string name, TagFn fn) { tags_.emplace_back(std::move(name), std::move(fn)); }

Message Markup::parse(std::string_view text, const Defaults& defaults) const {
  return Parser(defaults, tags_).run(text);
}

bool parse_duration(std::string_view t, uint32_t& ms) {
  t = trim(t);
  float scale = 1000.0f;
  if (t.size() > 2 && t.substr(t.size() - 2) == "ms") {
    scale = 1.0f;
    t.remove_suffix(2);
  } else if (t.size() > 1 && t.back() == 's') {
    t.remove_suffix(1);
  }
  float v;
  if (!parse_number(t, v) || v < 0 || v * scale > 4.0e9f) return false;
  ms = static_cast<uint32_t>(v * scale + 0.5f);
  return true;
}

uint32_t icon_code(std::string_view name) {
  for (const Icon& i : kIcons) {
    if (name == i.name) return i.code;
  }
  return 0;
}

}  // namespace marquee
