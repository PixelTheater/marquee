#pragma once
// A small animated-GIF writer: 8-bit indexed frames, LZW-compressed, looping. Enough for the preview.

#include <cstdint>
#include <cstdio>
#include <vector>

namespace gif {

class Writer {
 public:
  // palette: 256 RGB triples.
  bool open(const char* path, int w, int h, const uint8_t palette[256 * 3]) {
    f_ = std::fopen(path, "wb");
    if (!f_) return false;
    w_ = w;
    h_ = h;
    std::fwrite("GIF89a", 1, 6, f_);
    word(w);
    word(h);
    put(0xF7);  // global colour table, 8 bits
    put(0);
    put(0);
    std::fwrite(palette, 1, 256 * 3, f_);
    // Loop forever (NETSCAPE2.0).
    const uint8_t loop[] = {0x21, 0xFF, 0x0B, 'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0', 3, 1, 0, 0, 0};
    std::fwrite(loop, 1, sizeof(loop), f_);
    return true;
  }

  // pixels: w * h palette indexes; delay in hundredths of a second.
  void frame(const std::vector<uint8_t>& pixels, int delay_cs) {
    const uint8_t gce[] = {0x21, 0xF9, 4, 0, static_cast<uint8_t>(delay_cs & 0xFF),
                           static_cast<uint8_t>(delay_cs >> 8), 0, 0};
    std::fwrite(gce, 1, sizeof(gce), f_);
    put(0x2C);
    word(0);
    word(0);
    word(w_);
    word(h_);
    put(0);
    put(8);  // minimum code size
    lzw(pixels);
    put(0);  // end of image data
  }

  void close() {
    if (!f_) return;
    put(0x3B);
    std::fclose(f_);
    f_ = nullptr;
  }

  ~Writer() { close(); }

 private:
  void put(uint8_t b) { std::fputc(b, f_); }
  void word(int v) {
    put(static_cast<uint8_t>(v & 0xFF));
    put(static_cast<uint8_t>((v >> 8) & 0xFF));
  }

  // Codes go out LSB first, packed into sub-blocks of up to 255 bytes.
  void emit(int code, int bits) {
    acc_ |= static_cast<uint32_t>(code) << nbits_;
    nbits_ += bits;
    while (nbits_ >= 8) {
      block_.push_back(static_cast<uint8_t>(acc_ & 0xFF));
      acc_ >>= 8;
      nbits_ -= 8;
      if (block_.size() == 255) flush_block();
    }
  }
  void flush_block() {
    if (block_.empty()) return;
    put(static_cast<uint8_t>(block_.size()));
    std::fwrite(block_.data(), 1, block_.size(), f_);
    block_.clear();
  }

  void lzw(const std::vector<uint8_t>& px) {
    const int clear = 256, eoi = 257;
    // Dictionary as a trie: next[code * 256 + byte] = code, or 0 for none.
    std::vector<uint16_t> next(4096 * 256, 0);
    int size = 9, avail = 258;
    acc_ = 0;
    nbits_ = 0;
    emit(clear, size);
    int cur = px.empty() ? 0 : px[0];
    for (size_t i = 1; i < px.size(); ++i) {
      uint8_t b = px[i];
      uint16_t n = next[cur * 256 + b];
      if (n) {
        cur = n;
        continue;
      }
      emit(cur, size);
      if (avail < 4096) {
        next[cur * 256 + b] = static_cast<uint16_t>(avail++);
        if (avail > (1 << size) && size < 12) ++size;
      } else {
        emit(clear, size);
        std::fill(next.begin(), next.end(), 0);
        size = 9;
        avail = 258;
      }
      cur = b;
    }
    emit(cur, size);
    // The decoder adds an entry for the last code too, and may need a wider code for the end marker.
    if (avail >= (1 << size) && size < 12) ++size;
    emit(eoi, size);
    if (nbits_ > 0) emit(0, 8 - nbits_);
    flush_block();
  }

  std::FILE* f_ = nullptr;
  int w_ = 0, h_ = 0;
  uint32_t acc_ = 0;
  int nbits_ = 0;
  std::vector<uint8_t> block_;
};

}  // namespace gif
