#include <string_view>

#include "words.h"

namespace anltk::detail {
namespace {

// Indexed by 0 to 10.
constexpr std::string_view kMasculine[] = {"صفر",    "واحد", "اثنان", "ثلاثة",
                                           "أربعة",  "خمسة", "ستة",   "سبعة",
                                           "ثمانية", "تسعة", "عشرة"};
constexpr std::string_view kFeminine[] = {"صفر",  "واحدة", "اثنتان", "ثلاث",
                                          "أربع", "خمس",   "ست",     "سبع",
                                          "ثمان", "تسع",   "عشر"};
constexpr std::string_view kMasculineOrdinal[] = {
    "",     "أول",  "ثاني", "ثالث", "رابع", "خامس",
    "سادس", "سابع", "ثامن", "تاسع", "عاشر"};
constexpr std::string_view kFeminineOrdinal[] = {
    "",      "أولى",  "ثانية", "ثالثة", "رابعة", "خامسة",
    "سادسة", "سابعة", "ثامنة", "تاسعة", "عاشرة"};
// Indexed by 2 to 9; the case ending completes the word.
constexpr std::string_view kTenStems[] = {"",    "",   "عشر", "ثلاث", "أربع",
                                          "خمس", "ست", "سبع", "ثمان", "تسع"};
// Indexed by scale, 1 to 6.
constexpr std::string_view kScales[] = {
    "", "ألف", "مليون", "مليار", "ترليون", "كوادرليون", "كوينتليون"};
constexpr std::string_view kScalePlurals[] = {
    "", "آلاف", "ملايين", "مليارات", "ترليونات", "كوادرليونات", "كوينتليونات"};

// The accusative and the genitive share the ين endings.
bool oblique(const Word& word) {
  return word.grammatical_case != Case::Nominative;
}

bool takes_alif(const Word& word) {
  return word.grammatical_case == Case::Accusative &&
         word.state == State::Absolute;
}

std::string with_alif(std::string_view text, const Word& word) {
  std::string result(text);
  if (takes_alif(word)) result += "ًا";
  return result;
}

std::string ordinal_unit(int value, bool feminine, bool compound) {
  if (value == 1 && compound) return feminine ? "حادية" : "حادي";
  return std::string(feminine ? kFeminineOrdinal[value]
                              : kMasculineOrdinal[value]);
}

std::string unit(const Word& word) {
  const bool feminine = word.gender == Gender::Feminine;
  if (word.ordinal) return ordinal_unit(word.value, feminine, word.compound);
  if (word.value == 0) return with_alif("صفر", word);
  if (word.value == 2 && oblique(word)) return feminine ? "اثنتين" : "اثنين";
  if (!feminine) {
    // Only one can take the alif: 3 to 10 end in ة.
    return word.value == 1 ? with_alif(kMasculine[1], word)
                           : std::string(kMasculine[word.value]);
  }
  if (word.value == 1) return word.compound ? "إحدى" : "واحدة";
  if (word.value == 2) return "اثنتان";
  if (word.value == 8) {
    if (word.state == State::Construct) return "ثماني";
    return takes_alif(word) ? "ثمانيًا" : "ثمان";
  }
  return with_alif(kFeminine[word.value], word);
}

std::string teen(const Word& word) {
  const bool feminine = word.gender == Gender::Feminine;
  const int ones = word.value - 10;
  const std::string_view ten = feminine ? " عشرة" : " عشر";
  std::string first;
  if (word.ordinal) {
    first = ordinal_unit(ones, feminine, true);
  } else if (ones == 1) {
    first = feminine ? "إحدى" : "أحد";
  } else if (ones == 2) {
    first = feminine ? (oblique(word) ? "اثنتي" : "اثنتا")
                     : (oblique(word) ? "اثني" : "اثنا");
  } else if (ones == 8 && feminine) {
    first = "ثماني";
  } else {
    first = feminine ? kFeminine[ones] : kMasculine[ones];
  }
  return first.append(ten);
}

std::string hundred(const Word& word, const TafqitOptions& opts) {
  const std::string_view miah = opts.use_miah ? "مئة" : "مائة";
  if (word.value == 1) return std::string(miah);
  if (word.value == 2) {
    const std::string stem = opts.use_miah ? "مئت" : "مائت";
    if (word.state == State::Construct)
      return stem + (oblique(word) ? "ي" : "ا");
    return stem + (oblique(word) ? "ين" : "ان");
  }
  std::string result(
      word.value == 8 && opts.split_hundred ? "ثماني" : kFeminine[word.value]);
  if (opts.split_hundred) result += ' ';
  return result.append(miah);
}

std::string scale(const Word& word, const TafqitOptions& opts) {
  const bool billion = opts.use_billion && word.value == 3;
  if (word.count == Count::Plural) {
    return std::string(billion ? "بلايين" : kScalePlurals[word.value]);
  }
  const std::string name(billion ? "بليون" : kScales[word.value]);
  if (word.count == Count::Dual) {
    if (word.state == State::Construct)
      return name + (oblique(word) ? "ي" : "ا");
    return name + (oblique(word) ? "ين" : "ان");
  }
  return with_alif(name, word);
}

}  // namespace

std::string spell(const Word& word, const TafqitOptions& opts) {
  std::string text;
  switch (word.kind) {
    case Kind::Unit:
      text = unit(word);
      break;
    case Kind::Teen:
      text = teen(word);
      break;
    case Kind::Ten:
      text = std::string(kTenStems[word.value]) + (oblique(word) ? "ين" : "ون");
      break;
    case Kind::Hundred:
      text = hundred(word, opts);
      break;
    case Kind::Scale:
      text = scale(word, opts);
      break;
    case Kind::Noun:
      return word.text;
    case Kind::Negative:
      return "سالب";
    case Kind::Point:
      return "فاصلة";
    case Kind::From:
      return "من";
    case Kind::After:
      return "بعد";
  }
  return word.state == State::Definite ? "ال" + text : text;
}

}  // namespace anltk::detail
