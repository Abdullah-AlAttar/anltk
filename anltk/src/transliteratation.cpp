#include <iostream>

#include "anltk/anltk.hpp"
#include "anltk/detail/chars.h"
#include "utf8.h"
namespace anltk {
string_t transliterate(string_view_t input, CharMapping mapping) {
  const detail::CharTable* table = detail::char_table(mapping);
  if (table == nullptr) {
    // This should never happen if CharMapping enum is used correctly
    // If reached, there's a programming error or memory corruption
    std::cerr
        << "transliterate: Invalid CharMapping enum value (possible memory corruption)\n";
    return {};
  }

  string_t result;
  result.reserve(input.size());
  auto start = input.begin();
  auto end = input.end();
  while (start < end) {
    utf8::append((*table)(utf8::next(start, end)), result);
  }
  return result;
}

}  // namespace anltk
