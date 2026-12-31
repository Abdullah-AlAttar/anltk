#include <anltk/anltk.hpp>

#include "chars.h"
#include "utf8.h"

namespace anltk {

namespace {

// Appends the following characters to `token` for as long as they satisfy `predicate`.
template <typename Iter, typename Predicate>
void extend_token(string_t& token, Iter& it, Iter end, Predicate&& predicate) {
  while (it != end && predicate(utf8::peek_next(it, end))) {
    utf8::append(utf8::next(it, end), token);
  }
}

}  // namespace

vector_t<string_t> tokenize_words(string_view_t input) {
  const auto is_word_char = [](char_t c) {
    return is_arabic_alpha(c) || is_tashkeel(c) || c == TATWEEL;
  };

  vector_t<string_t> result;
  auto it = input.begin();
  const auto end = input.end();

  while (it != end) {
    const char_t first = utf8::next(it, end);
    if (detail::is_space(first)) {
      continue;
    }

    string_t token;
    utf8::append(first, token);
    if (is_word_char(first)) {
      extend_token(token, it, end, is_word_char);
    } else {
      extend_token(token, it, end, [](char_t c) {
        return !is_arabic_alpha(c) && !detail::is_space(c);
      });
    }
    result.push_back(std::move(token));
  }

  return result;
}

std::vector<std::pair<int, std::string>> tokenize_if(
    string_view_t input,
    const std::vector<std::function<bool(char_t)>>& funcs) {
  if (input.empty()) {
    return {};
  }

  if (funcs.empty()) {
    return {{-1, std::string(input.begin(), input.end())}};
  }

  const auto get_nth_match = [&funcs](char_t c) -> int {
    for (size_t i = 0; i < funcs.size(); ++i) {
      if (funcs[i](c)) {
        return static_cast<int>(i);
      }
    }
    return -1;
  };

  std::vector<std::pair<int, std::string>> result;
  auto it = input.begin();
  const auto end = input.end();

  while (it != end) {
    const char_t first = utf8::next(it, end);
    const int func_idx = get_nth_match(first);

    string_t token;
    utf8::append(first, token);
    if (func_idx == -1) {
      extend_token(token, it, end,
                   [&](char_t c) { return get_nth_match(c) == -1; });
    } else {
      extend_token(token, it, end,
                   [&](char_t c) { return funcs[func_idx](c); });
    }
    result.emplace_back(func_idx, std::move(token));
  }

  return result;
}

}  // namespace anltk
