#ifndef ANLTK_ALGORIHTM_H
#define ANLTK_ALGORIHTM_H

#include "anltk/anltk_typedefs.h"
#include "utf8.h"

namespace anltk {
template <typename Func>
string_t anltk_erase_if(string_view_t input, Func&& f) {
  auto start = input.begin();
  auto end = input.end();

  string_t output;
  output.reserve(input.size());

  // The bytes that stay are copied in runs, without encoding them again.
  auto kept = start;
  while (start < end) {
    const auto current = start;
    if (f(utf8::next(start, end))) {
      output.append(kept, current);
      kept = start;
    }
  }
  output.append(kept, end);

  return output;
}

}  // namespace anltk
#endif