#pragma once
// Zones: parts of one display, each with a player of its own, such as a clock on the top line and a ticker
// below, or a label beside a scroll. A zone is a rectangle of cells. Its player sees a display of just those
// cells, with the same cell size and gaps, so its text lines up with the rest of the display.
//
//   marquee::Geometry g{5, 7, 1, 5, 18, 2};
//   marquee::Zones zones(g);
//   zones.add({0, 0, 18, 1}).play("{align:center}12:45", now);
//   zones.add({0, 1, 18, 1}).play("{mode:scroll}the news, scrolling by", now);
//   ...each frame:  zones.update(now, canvas); driver.show(canvas);
//   ...when zones[1].done(), play its next message.

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "marquee/canvas.h"
#include "marquee/geometry.h"
#include "marquee/player.h"

namespace marquee {

class Zones {
 public:
  explicit Zones(const Geometry& g) : g_(g) {}

  const Geometry& geometry() const { return g_; }
  // Adds a zone and returns its player, which stays valid as long as the Zones. Zones shouldn't overlap: where
  // they do, the one added last shows.
  Player& add(const CellRect& cells, const Font* font = &fonts::classic5x7);
  size_t size() const { return zones_.size(); }
  Player& operator[](size_t i) { return *zones_[i].player; }
  const CellRect& cells(size_t i) const { return zones_[i].cells; }

  // Draws each zone's frame for `now` in its place. Cells outside every zone stay dark.
  void update(uint32_t now, Canvas& out);
  // True once every zone's player is done.
  bool done() const;

 private:
  struct Zone {
    CellRect cells;
    std::unique_ptr<Player> player;
    Canvas canvas;
  };
  Geometry g_;
  std::vector<Zone> zones_;
};

}  // namespace marquee
