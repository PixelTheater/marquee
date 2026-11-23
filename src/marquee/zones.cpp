#include "marquee/zones.h"

namespace marquee {

Player& Zones::add(const CellRect& cells, const Font* font) {
  Geometry part = g_.part(cells.cols, cells.rows);
  Zone z;
  z.cells = cells;
  z.player.reset(new Player(part, font));
  z.canvas.resize(part);
  zones_.push_back(std::move(z));
  return *zones_.back().player;
}

void Zones::update(uint32_t now, Canvas& out) {
  if (out.width() != g_.width() || out.height() != g_.height()) out.resize(g_);
  out.clear();
  for (Zone& z : zones_) {
    z.player->update(now, z.canvas);
    out.draw(z.canvas, g_.cell_left(z.cells.col), g_.cell_top(z.cells.row));
  }
}

bool Zones::done() const {
  for (const Zone& z : zones_) {
    if (!z.player->done()) return false;
  }
  return true;
}

}  // namespace marquee
