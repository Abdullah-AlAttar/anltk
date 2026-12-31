#include <utf8.h>

#include <limits>
#include <optional>
#include <stdexcept>

#include "anltk/anltk.hpp"
#include "tafqit/words.h"

namespace anltk {
namespace {

// Enough words for most numbers, so that the list does not grow again and again.
constexpr std::size_t kUsualWords = 16;
void check_case(const TafqitOptions& opts) {
  if (opts.is_accusative && opts.is_genitive) {
    throw std::invalid_argument(
        "tafqit: choose accusative or genitive, not both");
  }
}

std::string write(const detail::Words& words, const TafqitOptions& opts) {
  std::string result;
  result.reserve(words.size() * 16);
  for (const detail::Word& word : words) {
    if (!result.empty()) {
      if (word.new_group && opts.use_comma) result += "،";
      result += ' ';
    }
    if (word.joined) result += "و";
    result += detail::spell(word, opts);
  }
  return result;
}

// An optional '-', digits, then optionally '.' or '٫' and 1 to 9 digits. Arabic-Indic digits count.
std::optional<detail::Decimal> parse_decimal(string_view_t text) {
  if (!utf8::is_valid(text.begin(), text.end())) return std::nullopt;
  const std::u32string input = utf8::utf8to32(text);
  const auto digit = [](char32_t c) -> int {
    if (c >= U'0' && c <= U'9') return static_cast<int>(c - U'0');
    if (c >= SEFR && c <= TES3A) return static_cast<int>(c - SEFR);
    return -1;
  };

  detail::Decimal value;
  std::size_t i = 0;
  if (i < input.size() && input[i] == U'-') {
    value.negative = true;
    ++i;
  }

  // A long long holds one more negative value than positive ones.
  const std::uint64_t limit =
      std::uint64_t{std::numeric_limits<long long>::max()} +
      (value.negative ? 1 : 0);
  const std::size_t first_digit = i;
  for (; i < input.size() && digit(input[i]) >= 0; ++i) {
    const auto next = static_cast<std::uint64_t>(digit(input[i]));
    if (value.integer > (limit - next) / 10) return std::nullopt;
    value.integer = value.integer * 10 + next;
  }
  if (i == first_digit) return std::nullopt;

  if (i < input.size() && (input[i] == U'.' || input[i] == U'\u066B')) {
    for (++i; i < input.size() && digit(input[i]) >= 0; ++i) {
      if (++value.digits > 9) return std::nullopt;
      value.numerator = value.numerator * 10 + digit(input[i]);
    }
    if (value.digits == 0) return std::nullopt;
  }
  if (i != input.size()) return std::nullopt;
  return value;
}

}  // namespace

std::string tafqit(long long number, TafqitOptions opts) {
  check_case(opts);
  const std::uint64_t magnitude = number < 0
                                      ? 0 - static_cast<std::uint64_t>(number)
                                      : static_cast<std::uint64_t>(number);
  detail::Words words;
  words.reserve(kUsualWords);
  if (opts.is_ordinal) {
    if (number < 0 || !opts.subjects.empty()) {
      throw std::invalid_argument(
          "tafqit: an ordinal cannot be negative or have a noun");
    }
    detail::append_ordinal(words, magnitude, opts);
  } else {
    if (number < 0) words.push_back({.kind = detail::Kind::Negative});
    detail::append_cardinal(words, magnitude, opts);
  }
  return write(words, opts);
}

std::string tafqit(string_view_t decimal, TafqitOptions opts) {
  const auto value = parse_decimal(decimal);
  if (!value)
    throw std::invalid_argument("tafqit: not a decimal number in range");
  if (value->digits == 0) {
    const std::uint64_t magnitude =
        value->negative ? 0 - value->integer : value->integer;
    return tafqit(static_cast<long long>(magnitude), std::move(opts));
  }

  check_case(opts);
  if (opts.is_ordinal || !opts.subjects.empty()) {
    throw std::invalid_argument(
        "tafqit: a decimal cannot be an ordinal or have a noun");
  }
  detail::Words words;
  detail::append_decimal(words, *value, opts);
  return write(words, opts);
}

}  // namespace anltk
