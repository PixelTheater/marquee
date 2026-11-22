// Icons 4x6: media and music symbols, reached by Unicode code point only (no ASCII range).
//
// From radio-retrofit-asc-tuner (somebox, MIT), legacy/include/display/fonts/icon_font4x6.h at 537fd5c, where
// they sat on ASCII punctuation ('!' was the note). Used as a fallback font: the modern font's own icons win
// where both have one.
//
// Format: one byte per row, bit 7 = leftmost pixel. Edit the 1s and 0s directly.

#include "marquee/font.h"

namespace marquee {
namespace fonts {

namespace {

const uint8_t kRows[] = {
    // [0] ♪ eighth note
    0b00010000,
    0b00110000,
    0b01110000,
    0b01100000,
    0b01000000,
    0b01000000,
    // [1] ♫ beamed eighth notes
    0b01010000,
    0b11110000,
    0b11100000,
    0b11000000,
    0b10000000,
    0b10000000,
    // [2] ► black right-pointing pointer
    0b10000000,
    0b11000000,
    0b11100000,
    0b11100000,
    0b11000000,
    0b10000000,
    // [3] ⏸ double vertical bar
    0b11010000,
    0b11010000,
    0b11010000,
    0b11010000,
    0b11010000,
    0b11010000,
    // [4] ⏹ black square for stop
    0b11110000,
    0b11110000,
    0b11110000,
    0b11110000,
    0b11110000,
    0b11110000,
    // [5] ⏪ black left-pointing double triangle
    0b10100000,
    0b11000000,
    0b11100000,
    0b11100000,
    0b11000000,
    0b10100000,
    // [6] ⏩ black right-pointing double triangle
    0b01010000,
    0b00110000,
    0b01110000,
    0b01110000,
    0b00110000,
    0b01010000,
    // [7] 🔊 speaker with three sound waves
    0b10110000,
    0b11110000,
    0b11110000,
    0b11110000,
    0b11110000,
    0b10110000,
    // [8] 🔇 speaker with cancellation stroke
    0b10010000,
    0b11010000,
    0b11010000,
    0b11010000,
    0b11010000,
    0b10010000,
    // [9] ★ black star
    0b01000000,
    0b11100000,
    0b01000000,
    0b10100000,
    0b00000000,
    0b00000000,
    // [10] ◀ black left-pointing triangle
    0b00100000,
    0b01000000,
    0b10000000,
    0b01000000,
    0b00100000,
    0b00000000,
    // [11] ▶ black right-pointing triangle
    0b10000000,
    0b01000000,
    0b00100000,
    0b01000000,
    0b10000000,
    0b00000000,
};

const CodeMapEntry kMap[] = {
    {0x23E9, 6},  // ⏩ black right-pointing double triangle
    {0x23EA, 5},  // ⏪ black left-pointing double triangle
    {0x23F8, 3},  // ⏸ double vertical bar
    {0x23F9, 4},  // ⏹ black square for stop
    {0x25B6, 11},  // ▶ black right-pointing triangle
    {0x25BA, 2},  // ► black right-pointing pointer
    {0x25C0, 10},  // ◀ black left-pointing triangle
    {0x2605, 9},  // ★ black star
    {0x266A, 0},  // ♪ eighth note
    {0x266B, 1},  // ♫ beamed eighth notes
    {0x1F507, 8},  // 🔇 speaker with cancellation stroke
    {0x1F50A, 7},  // 🔊 speaker with three sound waves
};

}  // namespace

const Font icons4x6 = {"icons", 4, 6, 0x00, 0, 0, 12, kRows, kMap, sizeof(kMap) / sizeof(kMap[0])};

}  // namespace fonts
}  // namespace marquee
