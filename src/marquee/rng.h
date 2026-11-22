#pragma once
// Small deterministic random numbers, so a seed gives the same frames on every platform.

#include <cstdint>

namespace marquee {

class Rng {
 public:
  explicit Rng(uint32_t seed = 1) : s_(seed ? seed : 0x9E3779B9u) {}
  uint32_t next() {
    s_ ^= s_ << 13;
    s_ ^= s_ >> 17;
    s_ ^= s_ << 5;
    return s_;
  }
  // 0 <= value < n (n > 0)
  uint32_t below(uint32_t n) { return next() % n; }
  // 0 <= value < 1
  float unit() { return (next() >> 8) * (1.0f / 16777216.0f); }

 private:
  uint32_t s_;
};

// A stateless hash of a few integers, for per-pixel or per-cell randomness that doesn't depend on draw order.
constexpr uint32_t hash(uint32_t a, uint32_t b = 0, uint32_t c = 0) {
  uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u ^ (c + 0x165667B1u) * 0xC2B2AE3Du;
  h ^= h >> 15;
  h *= 0x2C1B3C6Du;
  h ^= h >> 12;
  h *= 0x297A2D39u;
  h ^= h >> 15;
  return h;
}

}  // namespace marquee
