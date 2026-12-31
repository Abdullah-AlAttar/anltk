#ifndef ANLTK_CHARS_H
#define ANLTK_CHARS_H

#include "anltk/anltk_typedefs.h"

namespace anltk::detail {

// The Unicode White_Space property. std::isspace only understands one byte.
constexpr bool is_space(char_t c) {
  return (c >= 0x0009 && c <= 0x000D) || c == 0x0020 || c == 0x0085 ||
         c == 0x00A0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200A) ||
         c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F ||
         c == 0x3000;
}

}  // namespace anltk::detail

#endif
