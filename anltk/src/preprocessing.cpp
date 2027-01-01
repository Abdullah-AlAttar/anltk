#include <algorithm>
#include <vector>

#include "anltk/anltk.hpp"
#include "anltk/anltk_algorithm.h"
#include "anltk/anltk_string_utils.h"
#include "anltk/detail/rules.h"

namespace anltk {

namespace {

// Removes what `keep` rejects, except the characters in stop_list.
template <typename Keep>
string_t remove_except(string_view_t input, string_view_t stop_list,
                       Keep keep) {
  const std::u32string stop_list_ = to_32string(stop_list);

  return anltk_erase_if(input, [&](char_t c) {
    return !keep(c) && stop_list_.find(c) == std::u32string::npos;
  });
}

// Writes map(c, rest) for each character c, where rest is where the text after c starts.
template <typename Map>
string_t map_utf8(string_view_t input, Map map) {
  string_t result;
  result.reserve(input.size());
  auto it = input.begin();
  const auto end = input.end();
  while (it != end) {
    const char_t c = utf8::next(it, end);
    utf8::append(map(c, it), result);
  }
  return result;
}

}  // namespace

string_t remove_tashkeel(string_view_t input) {
  return anltk_erase_if(input, [](char_t c) { return detail::is_tashkeel(c); });
}

string_t remove_small(string_view_t input) {
  return anltk_erase_if(input, [](char_t c) { return detail::is_small(c); });
}

string_t remove_non_alpha(string_view_t input, string_view_t stop_list) {
  return remove_except(input, stop_list, rules::keep_alpha);
}

std::string remove_non_alpha_and_tashkeel(string_view_t input,
                                          string_view_t stop_list) {
  return remove_except(input, stop_list, rules::keep_alpha_and_tashkeel);
}

string_t remove_non_alphanumeric(string_view_t input, string_view_t stop_list) {
  return remove_except(input, stop_list, rules::keep_alphanumeric);
}

string_t remove_non_alphanumeric_and_tashkeel(string_view_t input,
                                              string_view_t stop_list) {
  return remove_except(input, stop_list, rules::keep_alphanumeric_and_tashkeel);
}

string_t remove_kasheeda(string_view_t input) {
  return anltk_erase_if(input, [](char_t c) { return c == TATWEEL; });
}

string_t remove_if(string_view_t input, string_view_t stop_list,
                   const std::function<bool(char_t)>& func) {
  std::u32string stop_list_ = to_32string(stop_list);

  return anltk_erase_if(input, [&](char_t c) {
    return stop_list_.find(c) == std::u32string::npos && func(c);
  });
}

string_t normalize_hamzat(string_view_t input) {
  return map_utf8(input,
                  [](char_t c, auto) { return rules::normalize_hamzat(c); });
}

std::string normalize_to_teh(string_view_t input) {
  return map_utf8(input, [&](char_t c, auto rest) {
    return rules::normalize_to_teh(c, rest, input.end(), rules::next_utf8);
  });
}

std::string normalize_to_heh(string_view_t input) {
  return map_utf8(input,
                  [](char_t c, auto) { return rules::normalize_to_heh(c); });
}

string_t duplicate_shadda_letter(string_view_t input) {
  char_t previous{};
  return map_utf8(input, [&](char_t c, auto) {
    const char_t written = rules::duplicate_shadda(previous, c);
    previous = c;
    return written;
  });
}

string_t fold_if(string_view_t input,
                 const std::function<bool(char_t, char_t)>& func) {
  string_t result;
  rules::fold(
      input.begin(), input.end(), rules::next_utf8,
      [&](char_t previous, char_t c) { return func(previous, c); },
      [&](char_t c) { utf8::append(c, result); });
  return result;
}

string_t fold_white_spaces(string_view_t input) {
  string_t result;
  rules::fold(
      input.begin(), input.end(), rules::next_utf8, rules::is_repeated_space,
      [&](char_t c) { utf8::append(rules::to_plain_space(c), result); });
  return result;
}

string_t replace(string_view_t input, std::map<char_t, char_t> chars_map) {
  return map_utf8(input, [&](char_t c, auto) {
    const auto node = chars_map.find(c);
    return node != chars_map.end() ? node->second : c;
  });
}

template <typename StringT>
void replace_inplace(StringT& subject, StringT search, StringT replace) {
  // An empty string is found at every position, which would loop forever.
  if (search.empty()) {
    return;
  }
  size_t pos = 0;
  while ((pos = subject.find(search, pos)) != StringT::npos) {
    subject.replace(pos, search.length(), replace);
    pos += replace.length();
  }
}

string_t replace_str(string_view_t input,
                     std::map<string_view_t, string_view_t> replacement_map) {
  std::u32string result = to_32string(input);

  for (const auto& item : replacement_map) {
    replace_inplace(result, to_32string(item.first), to_32string(item.second));
  }

  return utf8::utf32to8(result);
}

std::string replace_if(string_view_t input,
                       const std::function<bool(char_t)>& func,
                       char_t replacement) {
  return map_utf8(input,
                  [&](char_t c, auto) { return func(c) ? replacement : c; });
}

namespace {

std::vector<char_t> to_vec(string_view_t input) {
  std::vector<char_t> result;
  auto start = input.begin();
  auto end = input.end();
  while (start < end) {
    result.push_back(utf8::next(start, end));
  }

  return result;
}

template <typename IsDelimiter>
vector_t<string_t> split_utf8(string_view_t input, IsDelimiter is_delimiter,
                              bool keep_delimeters) {
  vector_t<string_t> result;
  rules::split(input.begin(), input.end(), rules::next_utf8, is_delimiter,
               keep_delimeters, [&](auto start, auto stop) {
                 result.emplace_back(start, stop);
               });
  return result;
}

}  // namespace

vector_t<string_t> split(string_view_t input, string_view_t delimeters,
                         bool keep_delimeters) {
  const std::vector<char_t> delims = to_vec(delimeters);

  return split_utf8(
      input,
      [&](char_t c) {
        return std::find(delims.begin(), delims.end(), c) != delims.end();
      },
      keep_delimeters);
}

namespace {

void split_on_impl(string_view_t input, const std::vector<char_t>& delims,
                   int max_word_per_line, size_t idx,
                   vector_t<std::string>& output) {
  if (idx == delims.size()) {
    int counter = 0;
    size_t prev = 0;
    for (size_t i = 0; i < input.size(); ++i) {
      if (string_utils_detail::is_ascii_space(input[i])) {
        counter++;
      }
      if (counter == max_word_per_line) {
        output.emplace_back(input.substr(
            string_utils_detail::is_ascii_space(input[prev]) ? prev + 1 : prev,
            i - prev));
        counter = 0;
        prev = i;
      }
    }
    if (prev != input.size() - 1) {
      output.emplace_back(input.substr(
          string_utils_detail::is_ascii_space(input[prev]) ? prev + 1 : prev,
          input.size() - prev));
    }
    return;
  }

  std::vector<std::string> lines =
      split_utf8(input, [&](char_t c) { return c == delims[idx]; }, true);
  for (auto&& line : lines) {
    if (line.empty() ||
        std::all_of(line.begin(), line.end(),
                    string_utils_detail::is_ascii_space<char>)) {
      continue;
    }
    auto start = string_utils_detail::is_ascii_space(line.front())
                     ? line.begin() + 1
                     : line.begin();
    auto end = string_utils_detail::is_ascii_space(line.back()) ? line.end() - 1
                                                                : line.end();

    if (std::count(start, end, ' ') > max_word_per_line) {
      split_on_impl(line, delims, max_word_per_line, idx + 1, output);
    } else {
      output.emplace_back(string_utils_detail::is_ascii_space(line.front())
                              ? line.substr(1)
                              : line);
    }
  }
}

}  // namespace

vector_t<std::string> split_on(string_view_t input, string_view_t delimeters,
                               int max_word_per_line) {
  std::vector<char_t> delims = to_vec(delimeters);
  vector_t<std::string> output;
  split_on_impl(input, delims, max_word_per_line, 0, output);
  return output;
}

}  // namespace anltk