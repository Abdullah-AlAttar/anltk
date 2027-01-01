#ifndef ANLTK_RULES_H
#define ANLTK_RULES_H

// What the text functions do, written once for the C++ library and the Python bindings. The
// library reads UTF-8 and the bindings read the buffer of a str, so a loop here takes a `next`
// argument, which reads the character at `it` and moves `it` past it.
//
// Internal, like chars.h beside it: installed for the bindings, not supported API.
//
// The rules are lambdas, so that each loop that takes one is compiled for it and can inline it.

#include <cstddef>

#include "anltk/detail/chars.h"
#include "utf8.h"

namespace anltk::rules {

inline constexpr auto next_utf8 = [](auto& it, auto end) -> char_t {
  return utf8::next(it, end);
};

inline constexpr auto next_unit = [](auto& it, auto /*end*/) -> char_t {
  return *it++;
};

// What remove_non_alpha and its variants keep, besides the characters of stop_list.
inline constexpr auto keep_alpha = [](char_t c) {
  return detail::is_arabic_alpha(c);
};
inline constexpr auto keep_alpha_and_tashkeel = [](char_t c) {
  return detail::is_arabic_alpha(c) || detail::is_tashkeel(c);
};
inline constexpr auto keep_alphanumeric = [](char_t c) {
  return detail::is_arabic_alpha(c) || detail::is_indic_digit(c) ||
         detail::is_digit(c);
};
inline constexpr auto keep_alphanumeric_and_tashkeel = [](char_t c) {
  return keep_alphanumeric(c) || detail::is_tashkeel(c);
};

inline constexpr auto normalize_hamzat = [](char_t c) {
  return c == ALEF_MADDA || c == ALEF_HAMZA_ABOVE || c == ALEF_HAMZA_BELOW
             ? ALEF_NO_HAMZA
             : c;
};

inline constexpr auto normalize_to_heh = [](char_t c) {
  return c == TEH_MARBOOTA ? HEH : c;
};

// Teh marbuta for a heh at the end of a word, else c. `it` is just after c.
template <typename It, typename Next>
char_t normalize_to_teh(char_t c, It it, It end, Next next) {
  if (c != HEH) {
    return c;
  }
  while (it != end) {
    const char_t following = next(it, end);
    // Marks and tatweel do not end a word.
    if (!detail::is_arabic_mark(following) && !detail::is_small(following) &&
        following != TATWEEL) {
      return detail::is_arabic_alpha(following) ? c : TEH_MARBOOTA;
    }
  }
  return TEH_MARBOOTA;
}

// duplicate_shadda_letter: a shadda becomes the character before it, which is U+0000 at the
// start of the text.
inline constexpr auto duplicate_shadda = [](char_t previous, char_t c) {
  return c == SHADDA ? previous : c;
};

// fold_white_spaces removes white space that follows white space, and writes the rest as ' '.
// Most characters are not white space, so c is tested first.
inline constexpr auto is_repeated_space = [](char_t previous, char_t c) {
  return detail::is_space(c) && detail::is_space(previous);
};
inline constexpr auto to_plain_space = [](char_t c) -> char_t {
  return detail::is_space(c) ? U' ' : c;
};

// Calls emit(c) for each character, except those for which drop(previous, c) is true.
// previous is the last character that was emitted.
template <typename It, typename Next, typename Drop, typename Emit>
void fold(It it, It end, Next next, Drop drop, Emit emit) {
  if (it == end) {
    return;
  }
  char_t previous = next(it, end);
  emit(previous);
  while (it != end) {
    const char_t c = next(it, end);
    if (!drop(previous, c)) {
      emit(c);
      previous = c;
    }
  }
}

// split: calls emit(start, stop) for each part between delimiters, leaving out empty parts.
// With keep, each delimiter ends the part before it.
template <typename It, typename Next, typename IsDelimiter, typename Emit>
void split(It it, It end, Next next, IsDelimiter is_delimiter, bool keep,
           Emit emit) {
  It start = it;
  while (it != end) {
    const It current = it;
    if (!is_delimiter(next(it, end))) {
      continue;
    }
    const It stop = keep ? it : current;
    if (stop != start) {
      emit(start, stop);
    }
    start = it;
  }
  if (start != end) {
    emit(start, end);
  }
}

// tokenize_words: calls emit(start, stop) for each run of Arabic letters, tashkeel and tatweel,
// and for each run of other characters that are not white space.
template <typename It, typename Next, typename Emit>
void words(It it, It end, Next next, Emit emit) {
  const auto is_word_char = [](char_t c) {
    return detail::is_arabic_alpha(c) || detail::is_tashkeel(c) || c == TATWEEL;
  };
  const auto is_other_char = [](char_t c) {
    return !detail::is_arabic_alpha(c) && !detail::is_space(c);
  };
  // Moves `it` past the characters that belong to the run.
  const auto extend = [&](auto belongs) {
    while (it != end) {
      It after = it;
      if (!belongs(next(after, end))) {
        break;
      }
      it = after;
    }
  };

  while (it != end) {
    const It start = it;
    const char_t first = next(it, end);
    if (detail::is_space(first)) {
      continue;
    }
    // Two calls, so that each run has its own loop.
    if (is_word_char(first)) {
      extend(is_word_char);
    } else {
      extend(is_other_char);
    }
    emit(start, it);
  }
}

// tokenize_if: calls emit(index, start, stop) for each run that function `index` of `count`
// accepts, or that no function accepts (index -1). accepts(i, c) asks function i.
template <typename It, typename Next, typename Accepts, typename Emit>
void runs(It it, It end, Next next, std::size_t count, Accepts accepts,
          Emit emit) {
  const auto first_match = [&](char_t c) {
    for (std::size_t i = 0; i < count; ++i) {
      if (accepts(i, c)) {
        return static_cast<int>(i);
      }
    }
    return -1;
  };

  while (it != end) {
    const It start = it;
    const int index = first_match(next(it, end));
    while (it != end) {
      It after = it;
      const char_t c = next(after, end);
      // A run takes what its function accepts, even if an earlier function accepts it too.
      if (index < 0 ? first_match(c) >= 0 : !accepts(index, c)) {
        break;
      }
      it = after;
    }
    emit(index, start, it);
  }
}

}  // namespace anltk::rules

#endif
