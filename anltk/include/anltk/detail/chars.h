#ifndef ANLTK_CHARS_H
#define ANLTK_CHARS_H

#include <cstddef>
#include <iterator>
#include <map>
#include <numeric>
#include <vector>

#include "anltk/anltk.hpp"

// Shared by the library and the Python bindings, and inline so that loops over them are fast.
// This is internal: it installs with the headers so the bindings can reach it, but it is not
// supported API and may change at any time.
namespace anltk::detail {

// The Unicode White_Space property. std::isspace only understands one byte.
constexpr bool is_space(char_t c) {
  return (c >= 0x0009 && c <= 0x000D) || c == 0x0020 || c == 0x0085 ||
         c == 0x00A0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200A) ||
         c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F ||
         c == 0x3000;
}

constexpr bool is_tashkeel(char_t c) { return c >= FATHATAN && c <= SUKUN; }

constexpr bool is_arabic_alpha(char_t c) {
  return c >= HAMZA && c <= YEH && c != TATWEEL;
}

constexpr bool is_small(char_t c) {
  return c == SMALL_ALEF || c == SMALL_WAW || c == SMALL_YEH;
}

constexpr bool is_indic_digit(char_t c) { return c >= SEFR && c <= TES3A; }

constexpr bool is_digit(char_t c) { return c >= U'0' && c <= U'9'; }

// Marks that belong to the letter before them, including the Quranic annotation marks.
constexpr bool is_arabic_mark(char_t c) {
  return (c >= 0x0610 && c <= 0x061A) || (c >= 0x064B && c <= 0x065F) ||
         c == 0x0670 || (c >= 0x06D6 && c <= 0x06DC) ||
         (c >= 0x06DF && c <= 0x06E4) || c == 0x06E7 || c == 0x06E8 ||
         (c >= 0x06EA && c <= 0x06ED);
}

// A transliteration map as an array, which is much faster to look up.
class CharTable {
 public:
  explicit CharTable(const std::map<char_t, char_t>& map)
      : table_(map.rbegin()->first + 1) {
    std::iota(table_.begin(), table_.end(), char_t{0});
    for (const auto& [from, to] : map) {
      table_[from] = to;
    }
  }

  char_t operator()(char_t c) const {
    return c < table_.size() ? table_[c] : c;
  }

 private:
  std::vector<char_t> table_;
};

// Returns nullptr for a value that is not in the enum.
inline const CharTable* char_table(CharMapping mapping) {
  // In the order of CharMapping.
  static const CharTable tables[] = {CharTable(arabic_to_buckwalter_),
                                     CharTable(buckwalter_to_arabic_),
                                     CharTable(arabic_to_safe_buckwalter_),
                                     CharTable(safe_buckwalter_to_arabic_)};
  const auto index = static_cast<std::size_t>(mapping);
  return index < std::size(tables) ? &tables[index] : nullptr;
}

}  // namespace anltk::detail

#endif
