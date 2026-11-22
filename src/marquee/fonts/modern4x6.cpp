// Modern 4x6: a 4x6 font that uses the full cell height, ASCII 32-126 plus media icons and accented lowercase.
//
// From radio-retrofit-asc-tuner (somebox, MIT), esphome/components/retrotext_display/font_4x6.h at c44f17d,
// itself based on filmote/Font4x6 (BSD-3-Clause, see LICENSES/Font4x6-BSD-3-Clause.txt), rotated to rows and
// hand-tweaked. The same glyphs as PixelTheater/retrotext 56046f3 except '|', plus glyphs 96-122.
// Glyphs 96-122 (codes 128-154 in the ESPHome font) are reached through kMap only.
//
// Format: one byte per row, bit 7 = leftmost pixel. Edit the 1s and 0s directly.

#include "marquee/font.h"

namespace marquee {
namespace fonts {

namespace {

const uint8_t kRows[] = {
    // [0] space
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [1] '!'
    0b01000000,
    0b01000000,
    0b01000000,
    0b01000000,
    0b00000000,
    0b01000000,
    // [2] '"'
    0b00000000,
    0b01010000,
    0b01010000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [3] '#'
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [4] '$'
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [5] '%'
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [6] '&'
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [7] "'"
    0b00000000,
    0b01000000,
    0b01000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [8] '('
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [9] ')'
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [10] '*'
    0b00000000,
    0b01000000,
    0b11100000,
    0b01000000,
    0b00000000,
    0b00000000,
    // [11] '+'
    0b00000000,
    0b00000000,
    0b01000000,
    0b11100000,
    0b01000000,
    0b00000000,
    // [12] ','
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b01000000,
    0b10000000,
    // [13] '-'
    0b00000000,
    0b00000000,
    0b00000000,
    0b11100000,
    0b00000000,
    0b00000000,
    // [14] '.'
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b01000000,
    // [15] '/'
    0b00010000,
    0b00010000,
    0b00100000,
    0b01000000,
    0b10000000,
    0b10000000,
    // [16] '0'
    0b01100000,
    0b10010000,
    0b10110000,
    0b11010000,
    0b10010000,
    0b01100000,
    // [17] '1'
    0b01000000,
    0b11000000,
    0b01000000,
    0b01000000,
    0b01000000,
    0b11100000,
    // [18] '2'
    0b01100000,
    0b10010000,
    0b00010000,
    0b01100000,
    0b10000000,
    0b11110000,
    // [19] '3'
    0b01100000,
    0b10010000,
    0b00100000,
    0b00010000,
    0b10010000,
    0b01100000,
    // [20] '4'
    0b00100000,
    0b01100000,
    0b10100000,
    0b11110000,
    0b00100000,
    0b00100000,
    // [21] '5'
    0b11110000,
    0b10000000,
    0b11100000,
    0b00010000,
    0b10010000,
    0b01100000,
    // [22] '6'
    0b01100000,
    0b10000000,
    0b11100000,
    0b10010000,
    0b10010000,
    0b01100000,
    // [23] '7'
    0b11110000,
    0b00010000,
    0b00100000,
    0b01000000,
    0b01000000,
    0b01000000,
    // [24] '8'
    0b01100000,
    0b10010000,
    0b01100000,
    0b10010000,
    0b10010000,
    0b01100000,
    // [25] '9'
    0b01100000,
    0b10010000,
    0b10010000,
    0b01110000,
    0b00010000,
    0b01100000,
    // [26] ':'
    0b00000000,
    0b00000000,
    0b01000000,
    0b00000000,
    0b01000000,
    0b00000000,
    // [27] ';'
    0b00000000,
    0b00000000,
    0b01000000,
    0b00000000,
    0b01000000,
    0b10000000,
    // [28] '<'
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [29] '='
    0b00000000,
    0b00000000,
    0b11100000,
    0b00000000,
    0b11100000,
    0b00000000,
    // [30] '>'
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [31] '?'
    0b01100000,
    0b10010000,
    0b00010000,
    0b00100000,
    0b00000000,
    0b00100000,
    // [32] '@'
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [33] 'A'
    0b01100000,
    0b10010000,
    0b10010000,
    0b11110000,
    0b10010000,
    0b10010000,
    // [34] 'B'
    0b11100000,
    0b10010000,
    0b11100000,
    0b10010000,
    0b10010000,
    0b11100000,
    // [35] 'C'
    0b01100000,
    0b10010000,
    0b10000000,
    0b10000000,
    0b10010000,
    0b01100000,
    // [36] 'D'
    0b11100000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b11100000,
    // [37] 'E'
    0b11110000,
    0b10000000,
    0b11100000,
    0b10000000,
    0b10000000,
    0b11110000,
    // [38] 'F'
    0b11110000,
    0b10000000,
    0b11100000,
    0b10000000,
    0b10000000,
    0b10000000,
    // [39] 'G'
    0b01100000,
    0b10010000,
    0b10000000,
    0b10110000,
    0b10010000,
    0b01110000,
    // [40] 'H'
    0b10010000,
    0b10010000,
    0b11110000,
    0b10010000,
    0b10010000,
    0b10010000,
    // [41] 'I'
    0b11100000,
    0b01000000,
    0b01000000,
    0b01000000,
    0b01000000,
    0b11100000,
    // [42] 'J'
    0b01110000,
    0b00010000,
    0b00010000,
    0b00010000,
    0b10010000,
    0b01100000,
    // [43] 'K'
    0b10010000,
    0b10100000,
    0b11000000,
    0b10100000,
    0b10010000,
    0b10010000,
    // [44] 'L'
    0b10000000,
    0b10000000,
    0b10000000,
    0b10000000,
    0b10000000,
    0b11110000,
    // [45] 'M'
    0b10010000,
    0b11110000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b10010000,
    // [46] 'N'
    0b10010000,
    0b11010000,
    0b10110000,
    0b10010000,
    0b10010000,
    0b10010000,
    // [47] 'O'
    0b01100000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b01100000,
    // [48] 'P'
    0b11100000,
    0b10010000,
    0b10010000,
    0b11100000,
    0b10000000,
    0b10000000,
    // [49] 'Q'
    0b01100000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b10100000,
    0b01010000,
    // [50] 'R'
    0b11100000,
    0b10010000,
    0b10010000,
    0b11100000,
    0b10010000,
    0b10010000,
    // [51] 'S'
    0b01110000,
    0b10000000,
    0b01100000,
    0b00010000,
    0b00010000,
    0b11100000,
    // [52] 'T'
    0b11110000,
    0b01000000,
    0b01000000,
    0b01000000,
    0b01000000,
    0b01000000,
    // [53] 'U'
    0b10010000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b01100000,
    // [54] 'V'
    0b10010000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b01010000,
    0b00100000,
    // [55] 'W'
    0b10010000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b11110000,
    0b10010000,
    // [56] 'X'
    0b10010000,
    0b10010000,
    0b01100000,
    0b10010000,
    0b10010000,
    0b10010000,
    // [57] 'Y'
    0b10010000,
    0b10010000,
    0b01010000,
    0b00100000,
    0b00100000,
    0b00100000,
    // [58] 'Z'
    0b11110000,
    0b00100000,
    0b01000000,
    0b01000000,
    0b10000000,
    0b11110000,
    // [59] '['
    0b11100000,
    0b10000000,
    0b10000000,
    0b10000000,
    0b10000000,
    0b11100000,
    // [60] '\\'
    0b10000000,
    0b10000000,
    0b01000000,
    0b00100000,
    0b00010000,
    0b00010000,
    // [61] ']'
    0b11100000,
    0b00100000,
    0b00100000,
    0b00100000,
    0b00100000,
    0b11100000,
    // [62] '^'
    0b01000000,
    0b10100000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [63] '_'
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b11110000,
    // [64] '`'
    0b00000000,
    0b01000000,
    0b00100000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [65] 'a'
    0b00000000,
    0b01100000,
    0b00010000,
    0b01110000,
    0b10010000,
    0b01110000,
    // [66] 'b'
    0b10000000,
    0b10000000,
    0b11100000,
    0b10010000,
    0b10010000,
    0b11100000,
    // [67] 'c'
    0b00000000,
    0b01100000,
    0b10010000,
    0b10000000,
    0b10010000,
    0b01100000,
    // [68] 'd'
    0b00010000,
    0b01110000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b01110000,
    // [69] 'e'
    0b00000000,
    0b01100000,
    0b10010000,
    0b11110000,
    0b10000000,
    0b01110000,
    // [70] 'f'
    0b00100000,
    0b01000000,
    0b11100000,
    0b01000000,
    0b01000000,
    0b01000000,
    // [71] 'g'
    0b00000000,
    0b01110000,
    0b10010000,
    0b01110000,
    0b00010000,
    0b11100000,
    // [72] 'h'
    0b10000000,
    0b11100000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b10010000,
    // [73] 'i'
    0b00100000,
    0b00000000,
    0b01100000,
    0b00100000,
    0b00100000,
    0b01110000,
    // [74] 'j'
    0b00000000,
    0b00110000,
    0b00010000,
    0b00010000,
    0b00010000,
    0b11100000,
    // [75] 'k'
    0b10000000,
    0b10010000,
    0b10100000,
    0b11000000,
    0b10100000,
    0b10010000,
    // [76] 'l'
    0b01100000,
    0b00100000,
    0b00100000,
    0b00100000,
    0b00100000,
    0b01110000,
    // [77] 'm'
    0b00000000,
    0b10010000,
    0b11110000,
    0b10010000,
    0b10010000,
    0b10010000,
    // [78] 'n'
    0b00000000,
    0b10100000,
    0b11010000,
    0b10010000,
    0b10010000,
    0b10010000,
    // [79] 'o'
    0b00000000,
    0b01100000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b01100000,
    // [80] 'p'
    0b00000000,
    0b11100000,
    0b10010000,
    0b10010000,
    0b11100000,
    0b10000000,
    // [81] 'q'
    0b00000000,
    0b01110000,
    0b10010000,
    0b10010000,
    0b01110000,
    0b00010000,
    // [82] 'r'
    0b00000000,
    0b10100000,
    0b11010000,
    0b10000000,
    0b10000000,
    0b10000000,
    // [83] 's'
    0b00000000,
    0b01110000,
    0b10000000,
    0b01100000,
    0b00010000,
    0b11100000,
    // [84] 't'
    0b01000000,
    0b11100000,
    0b01000000,
    0b01000000,
    0b01000000,
    0b00110000,
    // [85] 'u'
    0b00000000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b01100000,
    // [86] 'v'
    0b00000000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b01010000,
    0b00100000,
    // [87] 'w'
    0b00000000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b11110000,
    0b10010000,
    // [88] 'x'
    0b00000000,
    0b10010000,
    0b10010000,
    0b01100000,
    0b10010000,
    0b10010000,
    // [89] 'y'
    0b00000000,
    0b10010000,
    0b10010000,
    0b01110000,
    0b00010000,
    0b11100000,
    // [90] 'z'
    0b00000000,
    0b11110000,
    0b00100000,
    0b01000000,
    0b10000000,
    0b11110000,
    // [91] '{'
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [92] '|'
    0b01000000,
    0b01000000,
    0b01000000,
    0b01000000,
    0b01000000,
    0b01000000,
    // [93] '}'
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [94] '~'
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [95] U+007F
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    0b00000000,
    // [96] ▶ black right-pointing triangle
    0b01000000,
    0b01100000,
    0b01110000,
    0b01110000,
    0b01100000,
    0b01000000,
    // [97] ⏹ black square for stop
    0b00000000,
    0b11110000,
    0b11110000,
    0b11110000,
    0b11110000,
    0b00000000,
    // [98] ⏸ double vertical bar
    0b00000000,
    0b11011000,
    0b11011000,
    0b11011000,
    0b11011000,
    0b00000000,
    // [99] ⏭ black right-pointing double triangle with vertical bar
    0b10100000,
    0b11100000,
    0b11110000,
    0b11110000,
    0b11100000,
    0b10100000,
    // [100] ⏮ black left-pointing double triangle with vertical bar
    0b01010000,
    0b01110000,
    0b11110000,
    0b11110000,
    0b01110000,
    0b01010000,
    // [101] 🔀 twisted rightwards arrows
    0b10010000,
    0b01100000,
    0b00110000,
    0b01100000,
    0b10010000,
    0b00000000,
    // [102] 🔁 clockwise rightwards and leftwards open circle arrows
    0b01100000,
    0b10010000,
    0b00010000,
    0b10000000,
    0b10010000,
    0b01100000,
    // [103] ♥ black heart suit
    0b00000000,
    0b01010000,
    0b11110000,
    0b11110000,
    0b01100000,
    0b00000000,
    // [104] ♪ eighth note
    0b00100000,
    0b00100000,
    0b00100000,
    0b01110000,
    0b11100000,
    0b01100000,
    // [105] 📻 radio
    0b01000000,
    0b10100000,
    0b01000000,
    0b11110000,
    0b10010000,
    0b11110000,
    // [106] ⏺ black circle for record
    0b00000000,
    0b01100000,
    0b11110000,
    0b11110000,
    0b01100000,
    0b00000000,
    // [107] ↻ clockwise open circle arrow
    0b01100000,
    0b10000000,
    0b11100000,
    0b00010000,
    0b01100000,
    0b00000000,
    // [108] à latin small letter a with grave
    0b01000000,
    0b01100000,
    0b00010000,
    0b01110000,
    0b10010000,
    0b01110000,
    // [109] è latin small letter e with grave
    0b01000000,
    0b01100000,
    0b10010000,
    0b11110000,
    0b10000000,
    0b01110000,
    // [110] ì latin small letter i with grave
    0b01000000,
    0b00000000,
    0b01100000,
    0b00100000,
    0b00100000,
    0b01110000,
    // [111] ò latin small letter o with grave
    0b01000000,
    0b01100000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b01100000,
    // [112] ù latin small letter u with grave
    0b01000000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b10010000,
    0b01100000,
    // [113] ñ latin small letter n with tilde
    0b01010000,
    0b10100000,
    0b11010000,
    0b10010000,
    0b10010000,
    0b10010000,
    // [114] ç latin small letter c with cedilla
    0b00000000,
    0b01100000,
    0b10010000,
    0b10000000,
    0b10010000,
    0b01100000,
    // [115] ý latin small letter y with acute
    0b01000000,
    0b01010000,
    0b10010000,
    0b10010000,
    0b01110000,
    0b00010000,
    // [116] ø latin small letter o with stroke
    0b11100000,
    0b00000000,
    0b01100000,
    0b10110000,
    0b11010000,
    0b10010000,
    // [117] æ latin small letter ae
    0b01100000,
    0b00000000,
    0b01110000,
    0b10010000,
    0b11110000,
    0b10000000,
    // [118] œ latin small ligature oe
    0b01110000,
    0b00000000,
    0b01110000,
    0b10110000,
    0b11110000,
    0b10100000,
    // [119] ß latin small letter sharp s
    0b01110000,
    0b01100000,
    0b10010000,
    0b10100000,
    0b10010000,
    0b10010000,
    // [120] ¿ inverted question mark
    0b10100000,
    0b00100000,
    0b00000000,
    0b00100000,
    0b01000000,
    0b10010000,
    // [121] ¡ inverted exclamation mark
    0b01100000,
    0b01000000,
    0b00000000,
    0b01000000,
    0b01000000,
    0b01000000,
    // [122] ° degree sign
    0b01000000,
    0b01100000,
    0b10010000,
    0b01100000,
    0b00000000,
    0b00000000,
};

const CodeMapEntry kMap[] = {
    {0x00A1, 121},  // ¡ inverted exclamation mark
    {0x00B0, 122},  // ° degree sign
    {0x00BF, 120},  // ¿ inverted question mark
    {0x00DF, 119},  // ß latin small letter sharp s
    {0x00E0, 108},  // à latin small letter a with grave
    {0x00E1, 108},  // á latin small letter a with acute
    {0x00E2, 108},  // â latin small letter a with circumflex
    {0x00E3, 108},  // ã latin small letter a with tilde
    {0x00E4, 108},  // ä latin small letter a with diaeresis
    {0x00E5, 108},  // å latin small letter a with ring above
    {0x00E6, 117},  // æ latin small letter ae
    {0x00E7, 114},  // ç latin small letter c with cedilla
    {0x00E8, 109},  // è latin small letter e with grave
    {0x00E9, 109},  // é latin small letter e with acute
    {0x00EA, 109},  // ê latin small letter e with circumflex
    {0x00EB, 109},  // ë latin small letter e with diaeresis
    {0x00EC, 110},  // ì latin small letter i with grave
    {0x00ED, 110},  // í latin small letter i with acute
    {0x00EE, 110},  // î latin small letter i with circumflex
    {0x00EF, 110},  // ï latin small letter i with diaeresis
    {0x00F1, 113},  // ñ latin small letter n with tilde
    {0x00F2, 111},  // ò latin small letter o with grave
    {0x00F3, 111},  // ó latin small letter o with acute
    {0x00F4, 111},  // ô latin small letter o with circumflex
    {0x00F5, 111},  // õ latin small letter o with tilde
    {0x00F6, 111},  // ö latin small letter o with diaeresis
    {0x00F8, 116},  // ø latin small letter o with stroke
    {0x00F9, 112},  // ù latin small letter u with grave
    {0x00FA, 112},  // ú latin small letter u with acute
    {0x00FB, 112},  // û latin small letter u with circumflex
    {0x00FC, 112},  // ü latin small letter u with diaeresis
    {0x00FD, 115},  // ý latin small letter y with acute
    {0x00FF, 115},  // ÿ latin small letter y with diaeresis
    {0x0101, 108},  // ā latin small letter a with macron
    {0x0103, 108},  // ă latin small letter a with breve
    {0x0105, 108},  // ą latin small letter a with ogonek
    {0x0107, 114},  // ć latin small letter c with acute
    {0x0109, 114},  // ĉ latin small letter c with circumflex
    {0x010B, 114},  // ċ latin small letter c with dot above
    {0x010D, 114},  // č latin small letter c with caron
    {0x0113, 109},  // ē latin small letter e with macron
    {0x0115, 109},  // ĕ latin small letter e with breve
    {0x0117, 109},  // ė latin small letter e with dot above
    {0x0119, 109},  // ę latin small letter e with ogonek
    {0x011B, 109},  // ě latin small letter e with caron
    {0x0129, 110},  // ĩ latin small letter i with tilde
    {0x012B, 110},  // ī latin small letter i with macron
    {0x012D, 110},  // ĭ latin small letter i with breve
    {0x012F, 110},  // į latin small letter i with ogonek
    {0x0131, 110},  // ı latin small letter dotless i
    {0x0144, 113},  // ń latin small letter n with acute
    {0x0148, 113},  // ň latin small letter n with caron
    {0x014D, 111},  // ō latin small letter o with macron
    {0x014F, 111},  // ŏ latin small letter o with breve
    {0x0151, 111},  // ő latin small letter o with double acute
    {0x0153, 118},  // œ latin small ligature oe
    {0x0169, 112},  // ũ latin small letter u with tilde
    {0x016B, 112},  // ū latin small letter u with macron
    {0x016D, 112},  // ŭ latin small letter u with breve
    {0x016F, 112},  // ů latin small letter u with ring above
    {0x0171, 112},  // ű latin small letter u with double acute
    {0x0173, 112},  // ų latin small letter u with ogonek
    {0x0177, 115},  // ŷ latin small letter y with circumflex
    {0x21BB, 107},  // ↻ clockwise open circle arrow
    {0x23ED, 99},  // ⏭ black right-pointing double triangle with vertical bar
    {0x23EE, 100},  // ⏮ black left-pointing double triangle with vertical bar
    {0x23F8, 98},  // ⏸ double vertical bar
    {0x23F9, 97},  // ⏹ black square for stop
    {0x23FA, 106},  // ⏺ black circle for record
    {0x25B6, 96},  // ▶ black right-pointing triangle
    {0x25BA, 96},  // ► black right-pointing pointer
    {0x25CF, 106},  // ● black circle
    {0x2665, 103},  // ♥ black heart suit
    {0x266A, 104},  // ♪ eighth note
    {0x1F4FB, 105},  // 📻 radio
    {0x1F500, 101},  // 🔀 twisted rightwards arrows
    {0x1F501, 102},  // 🔁 clockwise rightwards and leftwards open circle arrows
};

}  // namespace

const Font modern4x6 = {"modern", 4, 6, 0x20, 95, 0, 123, kRows, kMap, sizeof(kMap) / sizeof(kMap[0])};

}  // namespace fonts
}  // namespace marquee
