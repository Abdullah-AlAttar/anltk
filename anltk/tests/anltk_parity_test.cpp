// The cases of parity_cases.tsv, which python/tests/test_parity.py runs against the bindings.
// The library and the bindings have their own loops, so both must give these results.
#include <doctest/doctest.h>

#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "anltk/anltk.hpp"

namespace {

std::vector<std::string> cut(const std::string& text, char separator) {
  std::vector<std::string> parts;
  std::size_t start = 0;
  for (std::size_t end = 0; (end = text.find(separator, start)) != text.npos;
       start = end + 1) {
    parts.push_back(text.substr(start, end - start));
  }
  parts.push_back(text.substr(start));
  return parts;
}

std::string unescape(std::string text) {
  for (const auto& [from, to] : {std::pair{"\\t", "\t"}, {"\\n", "\n"}}) {
    for (std::size_t at = 0; (at = text.find(from, at)) != text.npos;) {
      text.replace(at, 2, to);
    }
  }
  return text;
}

std::string join(const std::vector<std::string>& parts) {
  std::string result;
  for (std::size_t i = 0; i < parts.size(); ++i) {
    result += (i == 0 ? "" : "|") + parts[i];
  }
  return result;
}

std::function<bool(anltk::char_t)> predicate(const std::string& name) {
  static const std::map<std::string, bool (*)(anltk::char_t)> kPredicates = {
      {"is_tashkeel", anltk::is_tashkeel},
      {"is_arabic_alpha", anltk::is_arabic_alpha}};
  return kPredicates.at(name);
}

std::string run(const std::string& function, const std::string& text,
                const std::string& argument) {
  static const std::map<std::string, std::string (*)(anltk::string_view_t)>
      kText = {
          {"remove_tashkeel", anltk::remove_tashkeel},
          {"remove_small", anltk::remove_small},
          {"remove_kasheeda", anltk::remove_kasheeda},
          {"normalize_hamzat", anltk::normalize_hamzat},
          {"normalize_to_heh", anltk::normalize_to_heh},
          {"normalize_to_teh", anltk::normalize_to_teh},
          {"duplicate_shadda_letter", anltk::duplicate_shadda_letter},
          {"fold_white_spaces", anltk::fold_white_spaces},
      };
  static const std::map<std::string, std::string (*)(anltk::string_view_t,
                                                     anltk::string_view_t)>
      kStopList = {
          {"remove_non_alpha", anltk::remove_non_alpha},
          {"remove_non_alpha_and_tashkeel",
           anltk::remove_non_alpha_and_tashkeel},
          {"remove_non_alphanumeric", anltk::remove_non_alphanumeric},
          {"remove_non_alphanumeric_and_tashkeel",
           anltk::remove_non_alphanumeric_and_tashkeel},
      };
  if (kText.contains(function)) {
    return kText.at(function)(text);
  }
  if (kStopList.contains(function)) {
    return kStopList.at(function)(text, argument);
  }
  if (function == "transliterate") {
    return anltk::transliterate(text, argument == "AR2BW"
                                          ? anltk::CharMapping::AR2BW
                                          : anltk::CharMapping::BW2AR);
  }
  if (function == "split" || function == "split_keep") {
    return join(anltk::split(text, argument, function == "split_keep"));
  }
  if (function == "tokenize_words") {
    return join(anltk::tokenize_words(text));
  }
  if (function == "replace") {
    std::map<anltk::char_t, anltk::char_t> chars;
    for (const std::string& item : cut(argument, ',')) {
      const std::u32string pair = anltk::to_32string(item);
      chars[pair.at(0)] = pair.at(2);
    }
    return anltk::replace(text, chars);
  }
  if (function == "replace_str") {
    const std::vector<std::string> items = cut(argument, ',');
    std::map<anltk::string_view_t, anltk::string_view_t> strings;
    for (const anltk::string_view_t item : items) {
      const std::size_t equals = item.find('=');
      strings[item.substr(0, equals)] = item.substr(equals + 1);
    }
    return anltk::replace_str(text, strings);
  }
  if (function == "remove_if") {
    return anltk::remove_if(text, "", predicate(argument));
  }
  if (function == "replace_if") {
    return anltk::replace_if(text, predicate(argument), U'_');
  }
  if (function == "fold_if") {
    return anltk::fold_if(text, [](anltk::char_t previous, anltk::char_t c) {
      return previous == c;
    });
  }
  if (function == "tokenize_if") {
    std::vector<std::function<bool(anltk::char_t)>> functions;
    for (const std::string& name : cut(argument, ',')) {
      if (!name.empty()) {
        functions.push_back(predicate(name));
      }
    }
    std::vector<std::string> tokens;
    for (const auto& [index, token] : anltk::tokenize_if(text, functions)) {
      tokens.push_back(std::to_string(index) + ":" + token);
    }
    return join(tokens);
  }
  return "no such function: " + function;
}

}  // namespace

TEST_CASE("The library gives the results of the shared cases") {
  std::ifstream file(ANLTK_PARITY_CASES);
  REQUIRE(file);
  int cases = 0;
  for (std::string line; std::getline(file, line); ++cases) {
    if (line.ends_with('\r')) {
      line.pop_back();
    }
    const std::vector<std::string> fields = cut(line, '\t');
    REQUIRE(fields.size() == 4);
    CHECK_MESSAGE(run(fields[0], unescape(fields[1]), unescape(fields[2])) ==
                      unescape(fields[3]),
                  line);
  }
  CHECK(cases > 0);
}
