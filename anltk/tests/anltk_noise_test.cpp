#include <utf8.h>

#include <algorithm>
#include <sstream>
#include <vector>

#include "anltk/anltk.hpp"
#include "doctest_include.h"

// Exact noise output differs between standard libraries, so these tests check properties.
namespace {

const std::string kText = "صوت صفير البلبل";

struct Seeded : anltk::NoiseGenerator {
  Seeded() { set_seed(7); }
};

std::u32string u32(const std::string& s) { return utf8::utf8to32(s); }

std::u32string sorted(std::u32string s) {
  std::sort(s.begin(), s.end());
  return s;
}

std::vector<std::string> sorted_words(const std::string& s) {
  std::istringstream stream(s);
  std::vector<std::string> words;
  for (std::string word; stream >> word;) {
    words.push_back(word);
  }
  std::sort(words.begin(), words.end());
  return words;
}

std::u32string without_spaces(std::u32string s) {
  s.erase(std::remove(s.begin(), s.end(), U' '), s.end());
  return s;
}

bool is_subsequence(const std::u32string& part, const std::u32string& whole) {
  auto it = part.begin();
  for (char32_t c : whole) {
    if (it != part.end() && *it == c) {
      ++it;
    }
  }
  return it == part.end();
}

}  // namespace

TEST_CASE("Same seed, same output") {
  Seeded a, b;
  CHECK(a.swap_adjacent_chars(kText, 3) == b.swap_adjacent_chars(kText, 3));
  CHECK(a.remove_random_chars(kText, 3) == b.remove_random_chars(kText, 3));
  CHECK(a.replace_random_chars(kText, 3) == b.replace_random_chars(kText, 3));
  CHECK(a.join_random_words(kText, 1) == b.join_random_words(kText, 1));
  CHECK(a.swap_random_words(kText, 1) == b.swap_random_words(kText, 1));
}

TEST_CASE("Swap adjacent") {
  Seeded gen;
  const auto in = u32(kText);
  const auto out = u32(gen.swap_adjacent_chars(kText));
  REQUIRE(out.size() == in.size());
  CHECK(sorted(out) == sorted(in));

  std::vector<size_t> changed;
  for (size_t i = 0; i < in.size(); ++i) {
    if (in[i] != out[i]) {
      changed.push_back(i);
    }
  }
  REQUIRE(changed.size() == 2);
  CHECK(changed[1] == changed[0] + 1);
}

TEST_CASE("Insert") {
  Seeded gen;
  const auto out = u32(gen.insert_random_chars(kText, 2));
  CHECK(out.size() == 17);
  CHECK(is_subsequence(u32(kText), out));
}

TEST_CASE("Remove") {
  Seeded gen;
  const auto out = u32(gen.remove_random_chars(kText, 3));
  CHECK(out.size() == 12);
  CHECK(is_subsequence(out, u32(kText)));
}

TEST_CASE("Replace") {
  Seeded gen;
  const auto in = u32(kText);
  const auto out = u32(gen.replace_random_chars(kText, 3));
  REQUIRE(out.size() == in.size());

  size_t changed = 0;
  for (size_t i = 0; i < in.size(); ++i) {
    changed += in[i] != out[i];
    CHECK((in[i] == U' ') == (out[i] == U' '));
  }
  CHECK(changed <= 3);
}

TEST_CASE("Join words") {
  Seeded gen;
  const auto one = u32(gen.join_random_words(kText, 1));
  const auto all = u32(gen.join_random_words(kText, 5));
  CHECK(one.size() == 14);
  CHECK(all.size() == 13);
  CHECK(without_spaces(one) == without_spaces(u32(kText)));
  CHECK(without_spaces(all) == without_spaces(u32(kText)));
  CHECK(gen.join_random_words("له", 3) == "له");
}

TEST_CASE("Swap words") {
  Seeded gen;
  const auto out = gen.swap_random_words(kText, 1);
  CHECK(sorted_words(out) == sorted_words(kText));
  CHECK(out != kText);
  CHECK(gen.swap_random_words("له") == "له");
}

TEST_CASE("Too short") {
  Seeded gen;
  CHECK(gen.swap_adjacent_chars("ل") == "ل");
  CHECK(gen.swap_adjacent_chars("") == "");
}

TEST_CASE("Insertion follows the seed and stays in bounds") {
  Seeded a, b;
  CHECK(a.insert_random_chars(kText, 4) == b.insert_random_chars(kText, 4));
  CHECK(u32(a.insert_random_chars("اب", 50)).size() == 4);
}

TEST_CASE("Text without Arabic letters is returned unchanged") {
  Seeded g;
  for (const std::string s : {"", "   ", "abc 123"}) {
    CHECK(g.insert_random_chars(s, 3) == s);
    CHECK(g.swap_adjacent_chars(s, 3) == s);
    CHECK(g.remove_random_chars(s, 3) == s);
    CHECK(g.replace_random_chars(s, 3) == s);
  }
  CHECK(g.join_random_words("abc", 3) == "abc");
  CHECK(g.swap_random_words("abc", 3) == "abc");
}
