#ifndef ANLTK_STRING_UTILS_H
#define ANLTK_STRING_UTILS_H

#include <algorithm>
#include <cctype>
#include <string>
#include <type_traits>

namespace anltk {

namespace detail {
// std::isspace is only defined for one byte, so never pass it anything outside ASCII.
template <typename T>
inline bool is_ascii_space(T ch) {
  return static_cast<std::make_unsigned_t<T>>(ch) < 128 &&
         std::isspace(static_cast<int>(ch));
}
}  // namespace detail

template <typename T>
inline void rtrim(std::basic_string<T>& s) {
  s.erase(std::find_if(s.rbegin(), s.rend(),
                       [](T ch) { return !detail::is_ascii_space(ch); })
              .base(),
          s.end());
}

template <typename T>
inline void ltrim(std::basic_string<T>& s) {
  s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](T ch) {
            return !detail::is_ascii_space(ch);
          }));
}
template <typename T>
inline void trim(std::basic_string<T>& s) {
  ltrim(s);
  rtrim(s);
}

}  // namespace anltk

#endif