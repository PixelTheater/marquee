#include "marquee/layout.h"

#include <algorithm>

namespace marquee {

namespace {

struct Line {
  std::vector<uint32_t> elems;  // glyph elements, spaces included
  uint32_t pause_ms = 0;
};

bool is_space(const Element& e) { return e.kind == Element::Kind::glyph && e.value == ' '; }

std::vector<Line> wrap(const Message& m, const Section& s, size_t width) {
  std::vector<Line> lines;
  Line cur;
  std::vector<uint32_t> word, spaces;
  bool any = false;

  auto flush = [&]() {
    if (word.empty()) return;
    size_t need = (cur.elems.empty() ? 0 : spaces.size()) + word.size();
    if (cur.elems.size() + need <= width) {
      if (!cur.elems.empty()) cur.elems.insert(cur.elems.end(), spaces.begin(), spaces.end());
      cur.elems.insert(cur.elems.end(), word.begin(), word.end());
    } else {
      if (!cur.elems.empty()) {
        lines.push_back(cur);
        cur = Line();
      }
      size_t at = 0;
      while (word.size() - at > width) {
        Line part;
        part.elems.assign(word.begin() + at, word.begin() + at + width);
        lines.push_back(part);
        at += width;
      }
      cur.elems.assign(word.begin() + at, word.end());
    }
    word.clear();
    spaces.clear();
  };

  for (uint32_t k = s.begin; k < s.end; ++k) {
    const Element& e = m.elements[k];
    any = true;
    if (e.kind == Element::Kind::pause) {
      flush();
      cur.pause_ms += e.value;
    } else if (is_space(e)) {
      flush();
      spaces.push_back(k);
    } else {
      word.push_back(k);
    }
  }
  flush();
  if (!cur.elems.empty() || cur.pause_ms || (lines.empty() && any)) lines.push_back(cur);
  return lines;
}

// The first line used by `lines` lines of text on a display of `rows`.
int first_line(VAlign v, int rows, int lines) {
  int spare = rows > lines ? rows - lines : 0;
  if (v == VAlign::middle) return spare / 2;
  if (v == VAlign::bottom) return spare;
  return 0;
}

int pad_for(Align a, int cols, int len) {
  if (a == Align::center) return (cols - len) / 2;
  if (a == Align::right) return cols - len;
  return 0;
}

}  // namespace

std::vector<Page> paginate(const Message& m, const Section& s, const Geometry& g) {
  std::vector<Page> pages;
  std::vector<Line> lines = wrap(m, s, g.cols);
  for (size_t first = 0; first < lines.size(); first += g.rows) {
    Page p;
    size_t n = std::min<size_t>(g.rows, lines.size() - first);
    int top = first_line(s.valign, g.rows, static_cast<int>(n));
    for (size_t r = 0; r < n; ++r) {
      const Line& line = lines[first + r];
      int len = static_cast<int>(line.elems.size());
      int pad = pad_for(s.align, g.cols, len);
      for (int c = 0; c < len; ++c) {
        p.glyphs.push_back({g.cell_left(pad + c), g.cell_top(top + static_cast<int>(r)), line.elems[c]});
      }
      p.chars += static_cast<uint32_t>(len);
      p.pause_ms += line.pause_ms;
    }
    pages.push_back(std::move(p));
  }
  return pages;
}

Strip make_strip(const Message& m, const Section& s, const Geometry& g) {
  Strip st;
  int x = 0;
  int y = g.cell_top(first_line(s.valign, g.rows, 1));
  for (uint32_t k = s.begin; k < s.end; ++k) {
    const Element& e = m.elements[k];
    if (e.kind == Element::Kind::pause) {
      st.pauses.push_back({x, e.value});
    } else {
      st.glyphs.push_back({x, y, k});
      x += g.pitch_x();
    }
  }
  st.length = x;
  return st;
}

Strip make_roll(const Message& m, const Section& s, const Geometry& g) {
  Strip st;
  std::vector<Line> lines = wrap(m, s, g.cols);
  for (size_t r = 0; r < lines.size(); ++r) {
    const Line& line = lines[r];
    int len = static_cast<int>(line.elems.size());
    int pad = pad_for(s.align, g.cols, len);
    int y = static_cast<int>(r) * g.pitch_y();
    for (int c = 0; c < len; ++c) st.glyphs.push_back({g.cell_left(pad + c), y, line.elems[c]});
    if (line.pause_ms) st.pauses.push_back({y + g.pitch_y(), line.pause_ms});
  }
  st.length = static_cast<int>(lines.size()) * g.pitch_y();
  return st;
}

}  // namespace marquee
