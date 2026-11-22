#pragma once
// A list of messages (markup strings) to play one after another, in order or shuffled.

#include <string>
#include <vector>

#include "marquee/rng.h"

namespace marquee {

class Playlist {
 public:
  enum class Order { in_order, shuffle };

  void add(std::string markup) { items_.push_back(std::move(markup)); }
  void clear() {
    items_.clear();
    next_ = 0;
    last_ = -1;
  }
  size_t size() const { return items_.size(); }
  bool empty() const { return items_.empty(); }
  const std::string& at(size_t i) const { return items_[i]; }
  void set_order(Order o) { order_ = o; }

  // The next message. Shuffle never plays the same one twice in a row. Call only when not empty.
  const std::string& next(Rng& rng) {
    int i;
    if (order_ == Order::shuffle && items_.size() > 1) {
      do {
        i = static_cast<int>(rng.below(static_cast<uint32_t>(items_.size())));
      } while (i == last_);
    } else {
      i = static_cast<int>(next_ % items_.size());
      next_ = (next_ + 1) % items_.size();
    }
    last_ = i;
    return items_[i];
  }

 private:
  std::vector<std::string> items_;
  Order order_ = Order::in_order;
  size_t next_ = 0;
  int last_ = -1;
};

}  // namespace marquee
