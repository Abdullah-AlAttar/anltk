#include <anltk/anltk.hpp>

#include "anltk/detail/rules.h"

namespace anltk {

vector_t<string_t> tokenize_words(string_view_t input) {
  vector_t<string_t> result;
  rules::words(
      input.begin(), input.end(), rules::next_utf8,
      [&](auto start, auto stop) { result.emplace_back(start, stop); });
  return result;
}

std::vector<std::pair<int, std::string>> tokenize_if(
    string_view_t input,
    const std::vector<std::function<bool(char_t)>>& funcs) {
  std::vector<std::pair<int, std::string>> result;
  rules::runs(
      input.begin(), input.end(), rules::next_utf8, funcs.size(),
      [&](std::size_t i, char_t c) { return funcs[i](c); },
      [&](int index, auto start, auto stop) {
        result.emplace_back(index, std::string(start, stop));
      });
  return result;
}

}  // namespace anltk
