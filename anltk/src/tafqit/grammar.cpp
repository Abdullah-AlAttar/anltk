#include <string_view>

#include "words.h"

namespace anltk::detail {
namespace {

Gender gender_of(const TafqitOptions& opts) {
  return opts.is_feminine ? Gender::Feminine : Gender::Masculine;
}

Case case_of(const TafqitOptions& opts) {
  if (opts.is_accusative) return Case::Accusative;
  if (opts.is_genitive) return Case::Genitive;
  return Case::Nominative;
}

Word scale_word(int scale, Count count, Case grammatical_case, State state) {
  return {.kind = Kind::Scale,
          .value = scale,
          .grammatical_case = grammatical_case,
          .state = state,
          .count = count};
}

// Appends 1 to 99. `counted`: the word it counts follows directly.
void append_below_hundred(Words& words, int number, Gender gender,
                          Case grammatical_case, bool counted) {
  const auto word = [&](Kind kind, int value) {
    return Word{.kind = kind,
                .value = value,
                .gender = gender,
                .grammatical_case = grammatical_case};
  };

  if (number <= 10) {
    Word unit = word(Kind::Unit, number);
    if (counted && number >= 3) unit.state = State::Construct;
    words.push_back(unit);
  } else if (number <= 19) {
    words.push_back(word(Kind::Teen, number));
  } else {
    const bool has_unit = number % 10 != 0;
    if (has_unit) {
      Word unit = word(Kind::Unit, number % 10);
      unit.compound = true;
      words.push_back(unit);
    }
    Word ten = word(Kind::Ten, number / 10);
    ten.joined = has_unit;
    words.push_back(ten);
  }
}

// Appends one group of three digits and its scale word. `before_counted`: the caller's noun or
// follow-up text comes directly after this group.
void append_group(Words& words, int group, int scale, Gender gender,
                  Case grammatical_case, bool before_counted) {
  const int hundreds = group / 100;
  const int rest = group % 100;
  const bool one_or_two = rest == 1 || rest == 2;
  // One or two after hundreds names the scale word twice: مائة ألف وألف.
  const bool twice = scale != 0 && hundreds != 0 && one_or_two;

  if (hundreds != 0) {
    const bool counts_next =
        twice || (rest == 0 && (scale != 0 || before_counted));
    words.push_back(
        {.kind = Kind::Hundred,
         .value = hundreds,
         .grammatical_case = grammatical_case,
         .state = counts_next ? State::Construct : State::Absolute});
  }
  if (twice) {
    words.push_back(
        scale_word(scale, Count::Singular, Case::Genitive, State::Absolute));
  }

  if (scale != 0 && one_or_two) {
    Word word = scale_word(scale, rest == 1 ? Count::Singular : Count::Dual,
                           grammatical_case,
                           before_counted ? State::Construct : State::Absolute);
    word.joined = hundreds != 0;
    words.push_back(word);
    return;
  }

  if (rest != 0) {
    const std::size_t first = words.size();
    append_below_hundred(words, rest, scale == 0 ? gender : Gender::Masculine,
                         grammatical_case, scale != 0 || before_counted);
    words[first].joined = hundreds != 0;
  }
  if (scale == 0) return;

  if (rest == 0) {
    words.push_back(
        scale_word(scale, Count::Singular, Case::Genitive, State::Absolute));
  } else if (rest <= 10) {
    words.push_back(
        scale_word(scale, Count::Plural, Case::Genitive, State::Absolute));
  } else {
    // The noun after 11 to 99 is accusative in every case: أحد عشر ألفًا.
    words.push_back(
        scale_word(scale, Count::Singular, Case::Accusative,
                   before_counted ? State::Construct : State::Absolute));
  }
}

// Appends a number from 1 up.
void append_number(Words& words, std::uint64_t number, Gender gender,
                   Case grammatical_case, bool before_counted) {
  int groups[7] = {};  // 64 bits hold at most seven groups of three digits
  int lowest = -1;
  for (int scale = 0; number != 0; ++scale, number /= 1000) {
    groups[scale] = static_cast<int>(number % 1000);
    if (lowest < 0 && groups[scale] != 0) lowest = scale;
  }

  const std::size_t start = words.size();
  for (int scale = 6; scale >= 0; --scale) {
    if (groups[scale] == 0) continue;
    const std::size_t first = words.size();
    append_group(words, groups[scale], scale, gender, grammatical_case,
                 before_counted && scale == lowest);
    if (first != start) {
      words[first].joined = true;
      words[first].new_group = true;
    }
  }
}

void append_integer(Words& words, std::uint64_t number, Gender gender,
                    Case grammatical_case, bool before_counted) {
  if (number == 0) {
    words.push_back(
        {.kind = Kind::Unit, .value = 0, .grammatical_case = grammatical_case});
  } else {
    append_number(words, number, gender, grammatical_case, before_counted);
  }
}

Word noun(const std::string& text) {
  return {.kind = Kind::Noun, .text = text};
}

std::string oblique_dual(std::string dual) {
  constexpr std::string_view nominative = "ان";
  if (dual.ends_with(nominative)) {
    dual.replace(dual.size() - nominative.size(), nominative.size(), "ين");
  }
  return dual;
}

// Marks a round number as definite. In a construct pair (ثلاثة الآلاف) ال goes on the counted word,
// otherwise on the number words (الأحد عشر ألفًا).
void make_definite(Words& words, std::size_t start) {
  for (std::size_t i = start; i < words.size(); ++i) {
    Word& word = words[i];
    const bool counted_by_teen_or_ten =
        word.kind == Kind::Scale && !word.joined && i > start &&
        (words[i - 1].kind == Kind::Teen || words[i - 1].kind == Kind::Ten);
    const bool before_its_scale = i + 1 < words.size() &&
                                  words[i + 1].kind == Kind::Scale &&
                                  !words[i + 1].joined;
    const bool annexed = before_its_scale && (word.kind == Kind::Hundred ||
                                              word.state == State::Construct);
    if (!counted_by_teen_or_ten && !annexed) word.state = State::Definite;
  }
}

}  // namespace

void append_cardinal(Words& words, std::uint64_t magnitude,
                     const TafqitOptions& opts) {
  const Gender gender = gender_of(opts);
  const Case grammatical_case = case_of(opts);
  // The caller's noun forms: singular, dual, plural, accusative singular.
  if (magnitude == 0 || opts.subjects.size() != 4) {
    append_integer(words, magnitude, gender, grammatical_case,
                   opts.has_followup_text);
    return;
  }

  const std::string& singular = opts.subjects[0];
  const int last_two = static_cast<int>(magnitude % 100);

  if (last_two == 1 || last_two == 2) {
    // The noun takes the place of the number: كتاب واحد, كتابان اثنان, مائة كتاب وكتاب.
    if (magnitude > 2) {
      append_number(words, magnitude - last_two, gender, grammatical_case,
                    true);
      words.push_back(noun(singular));
    }
    const std::string one =
        grammatical_case == Case::Accusative ? opts.subjects[3] : singular;
    const std::string two = grammatical_case == Case::Nominative
                                ? opts.subjects[1]
                                : oblique_dual(opts.subjects[1]);
    Word last = noun(last_two == 1 ? one : two);
    last.joined = magnitude > 2;
    words.push_back(last);
    if (magnitude <= 2) {
      append_below_hundred(words, last_two, gender, grammatical_case, false);
    }
    return;
  }

  append_number(words, magnitude, gender, grammatical_case, true);
  words.push_back(noun(last_two == 0    ? singular
                       : last_two <= 10 ? opts.subjects[2]
                                        : opts.subjects[3]));
}

void append_ordinal(Words& words, std::uint64_t magnitude,
                    const TafqitOptions& opts) {
  const Case grammatical_case = case_of(opts);
  if (magnitude == 0) {
    words.push_back({.kind = Kind::Unit,
                     .value = 0,
                     .grammatical_case = grammatical_case,
                     .state = State::Definite});
    return;
  }

  // 121 is the twenty-first after the hundred.
  const int last_two = static_cast<int>(magnitude % 100);
  const std::uint64_t round = magnitude - last_two;
  if (last_two != 0) {
    const std::size_t start = words.size();
    append_below_hundred(words, last_two, gender_of(opts), grammatical_case,
                         false);
    for (std::size_t i = start; i < words.size(); ++i) {
      words[i].ordinal = true;
      words[i].state = State::Definite;
      // 1 is الأول, but 101 is الحادي بعد المائة.
      if (round != 0) words[i].compound = true;
    }
    if (round == 0) return;
    words.push_back({.kind = Kind::After});
  }

  const std::size_t start = words.size();
  append_number(words, round, Gender::Masculine,
                last_two != 0 ? Case::Genitive : grammatical_case, false);
  make_definite(words, start);
}

void append_decimal(Words& words, const Decimal& value,
                    const TafqitOptions& opts) {
  const Gender gender = gender_of(opts);
  const Case grammatical_case = case_of(opts);
  if (value.negative && (value.integer != 0 || value.numerator != 0)) {
    words.push_back({.kind = Kind::Negative});
  }
  if (value.numerator == 0) {
    append_integer(words, value.integer, gender, grammatical_case, false);
    return;
  }

  if (opts.use_point) {
    append_integer(words, value.integer, gender, grammatical_case, false);
    words.push_back({.kind = Kind::Point});
    // Leading zeros of the fraction are read one by one.
    int leading_zeros = value.digits;
    for (std::uint32_t rest = value.numerator; rest != 0; rest /= 10)
      --leading_zeros;
    for (int i = 0; i < leading_zeros; ++i) {
      words.push_back({.kind = Kind::Unit, .value = 0});
    }
    append_number(words, value.numerator, Gender::Masculine, grammatical_case,
                  false);
    return;
  }

  if (value.integer != 0) {
    append_number(words, value.integer, gender, grammatical_case, false);
  }
  const std::size_t numerator = words.size();
  append_number(words, value.numerator, Gender::Masculine, grammatical_case,
                false);
  words[numerator].joined = value.integer != 0;

  std::uint64_t denominator = 1;
  for (int i = 0; i < value.digits; ++i) denominator *= 10;
  words.push_back({.kind = Kind::From});
  append_number(words, denominator, Gender::Masculine, Case::Genitive, false);
}

}  // namespace anltk::detail
