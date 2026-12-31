#ifndef ANLTK_TAFQIT_WORDS_H
#define ANLTK_TAFQIT_WORDS_H

// tafqit works in two steps. The grammar (grammar.cpp) turns a number into words that carry their
// grammar but no spelling. The lexicon (lexicon.cpp) spells each word.

#include <cstdint>
#include <string>
#include <vector>

#include "anltk/anltk.hpp"

namespace anltk::detail {

enum class Gender { Masculine, Feminine };
enum class Case { Nominative, Accusative, Genitive };
// Construct: directly before the word it counts, so a dual drops its ن. Definite: takes ال.
enum class State { Absolute, Construct, Definite };
enum class Count { Singular, Dual, Plural };

enum class Kind {
  Unit,      // value 0 to 10
  Teen,      // value 11 to 19
  Ten,       // value 2 to 9, for 20 to 90
  Hundred,   // value 1 to 9
  Scale,     // value 1 (thousand) to 6 (quintillion)
  Noun,      // the caller's noun, in text
  Negative,  // سالب
  Point,     // فاصلة
  From,      // من
  After,     // بعد
};

struct Word {
  Kind kind;
  int value = 0;
  Gender gender = Gender::Masculine;
  Case grammatical_case = Case::Nominative;
  State state = State::Absolute;
  Count count = Count::Singular;
  bool compound = false;  // a one that is part of a larger number, as in 21
  bool ordinal = false;
  bool joined = false;     // preceded by و
  bool new_group = false;  // use_comma puts a comma before it
  std::string text = {};
};

using Words = std::vector<Word>;

struct Decimal {
  bool negative = false;
  std::uint64_t integer = 0;
  std::uint32_t numerator = 0;
  int digits = 0;  // length of the fraction as written, 0 to 9
};

void append_cardinal(Words& words, std::uint64_t magnitude,
                     const TafqitOptions& opts);
void append_ordinal(Words& words, std::uint64_t magnitude,
                    const TafqitOptions& opts);
void append_decimal(Words& words, const Decimal& value,
                    const TafqitOptions& opts);

std::string spell(const Word& word, const TafqitOptions& opts);

}  // namespace anltk::detail

#endif
