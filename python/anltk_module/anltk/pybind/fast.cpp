// The text functions of the Python package. They read the buffer of the str directly: converting
// it to UTF-8 and back costs more than the work, and made them slower than str.replace.
#include "fast.h"

#include <pybind11/pybind11.h>

#include <algorithm>
#include <array>
#include <exception>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "anltk/anltk.hpp"
#include "chars.h"

namespace {

using anltk::char_t;
namespace detail = anltk::detail;

// Owns one reference.
struct Ref {
  PyObject* ptr = nullptr;

  Ref() = default;
  explicit Ref(PyObject* object) : ptr(object) {}
  Ref(Ref&& other) noexcept : ptr(std::exchange(other.ptr, nullptr)) {}
  Ref& operator=(Ref&& other) noexcept {
    std::swap(ptr, other.ptr);
    return *this;
  }
  ~Ref() { Py_XDECREF(ptr); }

  explicit operator bool() const { return ptr != nullptr; }
  PyObject* release() { return std::exchange(ptr, nullptr); }
};

// Matches the arguments of a call to `names`, as a Python signature does. The slot of an
// optional argument that was not given stays null.
template <std::size_t N>
bool parse_args(const char* function, const char* const (&names)[N],
                std::size_t required, PyObject* const* args, Py_ssize_t nargs,
                PyObject* kwnames, PyObject* (&values)[N]) {
  if (nargs > static_cast<Py_ssize_t>(N)) {
    PyErr_Format(PyExc_TypeError,
                 "%s() takes at most %zu arguments (%zd given)", function, N,
                 nargs);
    return false;
  }
  std::copy_n(args, nargs, values);

  const Py_ssize_t keywords =
      kwnames == nullptr ? 0 : PyTuple_GET_SIZE(kwnames);
  for (Py_ssize_t i = 0; i < keywords; ++i) {
    PyObject* name = PyTuple_GET_ITEM(kwnames, i);
    std::size_t slot = 0;
    while (slot < N &&
           PyUnicode_CompareWithASCIIString(name, names[slot]) != 0) {
      ++slot;
    }
    if (slot == N || values[slot] != nullptr) {
      PyErr_Format(PyExc_TypeError,
                   slot == N ? "%s() got an unexpected keyword argument %R"
                             : "%s() got multiple values for argument %R",
                   function, name);
      return false;
    }
    values[slot] = args[nargs + i];
  }

  for (std::size_t i = 0; i < required; ++i) {
    if (values[i] == nullptr) {
      PyErr_Format(PyExc_TypeError, "%s() missing required argument '%s'",
                   function, names[i]);
      return false;
    }
  }
  return true;
}

// The argument as a str. bytes and bytearray are read as UTF-8.
Ref as_str(PyObject* object) {
  if (PyUnicode_Check(object)) {
    // A str of a subclass is copied to a plain str.
    return Ref(PyUnicode_FromObject(object));
  }
  if (PyBytes_Check(object)) {
    return Ref(PyUnicode_DecodeUTF8(PyBytes_AS_STRING(object),
                                    PyBytes_GET_SIZE(object), nullptr));
  }
  if (PyByteArray_Check(object)) {
    return Ref(PyUnicode_DecodeUTF8(PyByteArray_AS_STRING(object),
                                    PyByteArray_GET_SIZE(object), nullptr));
  }
  PyErr_Format(PyExc_TypeError, "expected str, not %.100s",
               Py_TYPE(object)->tp_name);
  return Ref();
}

bool read_chars(PyObject* object, std::u32string& chars) {
  const Ref str = as_str(object);
  if (!str) {
    return false;
  }
  chars.resize(PyUnicode_GET_LENGTH(str.ptr));
  for (std::size_t i = 0; i < chars.size(); ++i) {
    chars[i] = PyUnicode_READ_CHAR(str.ptr, i);
  }
  return true;
}

bool read_char(PyObject* object, char_t& c) {
  const Ref str = as_str(object);
  if (!str) {
    return false;
  }
  const Py_ssize_t size = PyUnicode_GET_LENGTH(str.ptr);
  if (size != 1) {
    PyErr_SetString(
        PyExc_ValueError,
        size == 0 ? "Cannot convert empty string to a character"
                  : "Expected a character, but multi-character string found");
    return false;
  }
  c = PyUnicode_READ_CHAR(str.ptr, 0);
  return true;
}

// Calls f with the characters of `str`, which are Py_UCS1, Py_UCS2 or Py_UCS4.
template <typename F>
PyObject* with_chars(PyObject* str, F&& f) {
  const void* data = PyUnicode_DATA(str);
  const Py_ssize_t size = PyUnicode_GET_LENGTH(str);
  switch (PyUnicode_KIND(str)) {
    case PyUnicode_1BYTE_KIND:
      return f(static_cast<const Py_UCS1*>(data), size);
    case PyUnicode_2BYTE_KIND:
      return f(static_cast<const Py_UCS2*>(data), size);
    default:
      return f(static_cast<const Py_UCS4*>(data), size);
  }
}

// The first index that matches, or size. It tests a block at a time, which the compiler
// can vectorize.
template <typename Match>
Py_ssize_t find_first(Py_ssize_t size, Match match) {
  constexpr Py_ssize_t kBlock = 32;
  Py_ssize_t i = 0;
  for (; i + kBlock <= size; i += kBlock) {
    unsigned found = 0;
    for (Py_ssize_t j = 0; j < kBlock; ++j) {
      found |= match(i + j);
    }
    if (found) {
      break;
    }
  }
  while (i < size && !match(i)) {
    ++i;
  }
  return i;
}

// Space for a result. A short one stays on the stack.
template <typename CharT>
class Buffer {
 public:
  explicit Buffer(Py_ssize_t size)
      : heap_(size > kStack ? new CharT[size] : nullptr) {}

  CharT* data() { return heap_ ? heap_.get() : stack_.data(); }

 private:
  static constexpr Py_ssize_t kStack = 512;
  std::array<CharT, kStack> stack_;
  std::unique_ptr<CharT[]> heap_;
};

// The kind of a str is the size of its characters. CPython narrows the result if it can.
template <typename CharT>
PyObject* new_str(const CharT* data, Py_ssize_t size) {
  return PyUnicode_FromKindAndData(sizeof(CharT), data, size);
}

// `str` without the characters that `erase` accepts, or `str` itself if there are none.
template <typename CharT, typename Erase>
PyObject* erase_chars(PyObject* str, const CharT* data, Py_ssize_t size,
                      Erase erase) {
  Py_ssize_t i = find_first(size, [&](Py_ssize_t j) { return erase(data[j]); });
  if (i == size) {
    return Py_NewRef(str);
  }
  Buffer<CharT> buffer(size);
  CharT* out = buffer.data();
  std::copy_n(data, i, out);
  Py_ssize_t length = i;
  for (; i < size; ++i) {
    out[length] = data[i];
    length += !erase(data[i]);
  }
  return new_str(out, length);
}

// `str` with the character at each index i replaced by at(i), or `str` itself if none changes.
// Out must be wide enough for every value of at(i).
template <typename Out, typename CharT, typename At>
PyObject* map_chars(PyObject* str, const CharT* data, Py_ssize_t size, At at) {
  Py_ssize_t i = find_first(size, [&](Py_ssize_t j) {
    return at(j) != static_cast<char_t>(data[j]);
  });
  if (i == size) {
    return Py_NewRef(str);
  }
  Buffer<Out> buffer(size);
  Out* out = buffer.data();
  std::copy_n(data, i, out);
  for (; i < size; ++i) {
    out[i] = static_cast<Out>(at(i));
  }
  return new_str(out, size);
}

// Where each part of a split starts and ends.
using Slices = std::vector<std::pair<Py_ssize_t, Py_ssize_t>>;

// The parts are collected first, so that the list is made with its final size.
PyObject* list_of_slices(PyObject* str, const Slices& slices) {
  Ref result(PyList_New(slices.size()));
  if (!result) {
    return nullptr;
  }
  for (std::size_t i = 0; i < slices.size(); ++i) {
    PyObject* part =
        PyUnicode_Substring(str, slices[i].first, slices[i].second);
    if (part == nullptr) {
      return nullptr;
    }
    PyList_SET_ITEM(result.ptr, i, part);
  }
  return result.release();
}

// Parses (text) and calls f(str, characters, size).
template <typename F>
PyObject* text_function(const char* name, PyObject* const* args,
                        Py_ssize_t nargs, PyObject* kwnames, F&& f) {
  PyObject* values[1] = {};
  if (!parse_args(name, {"text"}, 1, args, nargs, kwnames, values)) {
    return nullptr;
  }
  const Ref text = as_str(values[0]);
  if (!text) {
    return nullptr;
  }
  return with_chars(text.ptr, [&](const auto* data, Py_ssize_t size) {
    return f(text.ptr, data, size);
  });
}

template <typename Erase>
PyObject* remove_function(const char* name, PyObject* const* args,
                          Py_ssize_t nargs, PyObject* kwnames, Erase erase) {
  return text_function(name, args, nargs, kwnames,
                       [&](PyObject* str, const auto* data, Py_ssize_t size) {
                         return erase_chars(str, data, size, erase);
                       });
}

// Removes what `keep` rejects, except the characters in stop_list.
template <typename Keep>
PyObject* remove_except(const char* name, PyObject* const* args,
                        Py_ssize_t nargs, PyObject* kwnames, Keep keep) {
  PyObject* values[2] = {};
  if (!parse_args(name, {"text", "stop_list"}, 1, args, nargs, kwnames,
                  values)) {
    return nullptr;
  }
  const Ref text = as_str(values[0]);
  std::u32string stop_list = U" ";
  if (!text || (values[1] != nullptr && !read_chars(values[1], stop_list))) {
    return nullptr;
  }
  return with_chars(text.ptr, [&](const auto* data, Py_ssize_t size) {
    // Almost always one character. Comparing with it is much faster than searching the list,
    // and no character is equal to the value used for an empty list.
    if (stop_list.size() <= 1) {
      const char_t stop = stop_list.empty() ? 0x110000 : stop_list.front();
      return erase_chars(text.ptr, data, size,
                         [&](char_t c) { return !keep(c) && c != stop; });
    }
    return erase_chars(text.ptr, data, size, [&](char_t c) {
      return !keep(c) && stop_list.find(c) == std::u32string::npos;
    });
  });
}

// Replaces each character c by map(c), which must not be wider than c.
template <typename Map>
PyObject* normalize_function(const char* name, PyObject* const* args,
                             Py_ssize_t nargs, PyObject* kwnames, Map map) {
  return text_function(name, args, nargs, kwnames,
                       [&](PyObject* str, const auto* data, Py_ssize_t size) {
                         using CharT = std::remove_cvref_t<decltype(*data)>;
                         return map_chars<CharT>(
                             str, data, size,
                             [&](Py_ssize_t i) { return map(data[i]); });
                       });
}

template <typename Test>
PyObject* char_function(const char* name, PyObject* const* args,
                        Py_ssize_t nargs, PyObject* kwnames, Test test) {
  PyObject* values[1] = {};
  char_t c = 0;
  if (!parse_args(name, {"c"}, 1, args, nargs, kwnames, values) ||
      !read_char(values[0], c)) {
    return nullptr;
  }
  return PyBool_FromLong(test(c));
}

PyObject* remove_tashkeel(PyObject* const* args, Py_ssize_t nargs,
                          PyObject* kwnames) {
  return remove_function("remove_tashkeel", args, nargs, kwnames,
                         [](char_t c) { return detail::is_tashkeel(c); });
}

PyObject* remove_small(PyObject* const* args, Py_ssize_t nargs,
                       PyObject* kwnames) {
  return remove_function("remove_small", args, nargs, kwnames,
                         [](char_t c) { return detail::is_small(c); });
}

PyObject* remove_kasheeda(PyObject* const* args, Py_ssize_t nargs,
                          PyObject* kwnames) {
  return remove_function("remove_kasheeda", args, nargs, kwnames,
                         [](char_t c) { return c == anltk::TATWEEL; });
}

PyObject* remove_non_alpha(PyObject* const* args, Py_ssize_t nargs,
                           PyObject* kwnames) {
  return remove_except("remove_non_alpha", args, nargs, kwnames,
                       [](char_t c) { return detail::is_arabic_alpha(c); });
}

PyObject* remove_non_alpha_and_tashkeel(PyObject* const* args, Py_ssize_t nargs,
                                        PyObject* kwnames) {
  return remove_except(
      "remove_non_alpha_and_tashkeel", args, nargs, kwnames, [](char_t c) {
        return detail::is_arabic_alpha(c) || detail::is_tashkeel(c);
      });
}

PyObject* remove_non_alphanumeric(PyObject* const* args, Py_ssize_t nargs,
                                  PyObject* kwnames) {
  return remove_except(
      "remove_non_alphanumeric", args, nargs, kwnames, [](char_t c) {
        return detail::is_arabic_alpha(c) || detail::is_indic_digit(c) ||
               detail::is_digit(c);
      });
}

PyObject* remove_non_alphanumeric_and_tashkeel(PyObject* const* args,
                                               Py_ssize_t nargs,
                                               PyObject* kwnames) {
  return remove_except("remove_non_alphanumeric_and_tashkeel", args, nargs,
                       kwnames, [](char_t c) {
                         return detail::is_arabic_alpha(c) ||
                                detail::is_indic_digit(c) ||
                                detail::is_tashkeel(c) || detail::is_digit(c);
                       });
}

PyObject* normalize_hamzat(PyObject* const* args, Py_ssize_t nargs,
                           PyObject* kwnames) {
  return normalize_function(
      "normalize_hamzat", args, nargs, kwnames, [](char_t c) {
        return c == anltk::ALEF_MADDA || c == anltk::ALEF_HAMZA_ABOVE ||
                       c == anltk::ALEF_HAMZA_BELOW
                   ? anltk::ALEF_NO_HAMZA
                   : c;
      });
}

PyObject* normalize_to_heh(PyObject* const* args, Py_ssize_t nargs,
                           PyObject* kwnames) {
  return normalize_function(
      "normalize_to_heh", args, nargs, kwnames,
      [](char_t c) { return c == anltk::TEH_MARBOOTA ? anltk::HEH : c; });
}

PyObject* normalize_to_teh(PyObject* const* args, Py_ssize_t nargs,
                           PyObject* kwnames) {
  return text_function(
      "normalize_to_teh", args, nargs, kwnames,
      [](PyObject* str, const auto* data, Py_ssize_t size) {
        using CharT = std::remove_cvref_t<decltype(*data)>;
        return map_chars<CharT>(str, data, size, [&](Py_ssize_t i) -> char_t {
          const char_t c = data[i];
          if (c != anltk::HEH) {
            return c;
          }
          // Marks and tatweel do not end a word.
          Py_ssize_t next = i + 1;
          while (next < size && (detail::is_arabic_mark(data[next]) ||
                                 detail::is_small(data[next]) ||
                                 data[next] == anltk::TATWEEL)) {
            ++next;
          }
          return next < size && detail::is_arabic_alpha(data[next])
                     ? c
                     : anltk::TEH_MARBOOTA;
        });
      });
}

PyObject* duplicate_shadda_letter(PyObject* const* args, Py_ssize_t nargs,
                                  PyObject* kwnames) {
  return text_function("duplicate_shadda_letter", args, nargs, kwnames,
                       [](PyObject* str, const auto* data, Py_ssize_t size) {
                         using CharT = std::remove_cvref_t<decltype(*data)>;
                         // A shadda at the start gives U+0000, as in the C++ library.
                         return map_chars<CharT>(
                             str, data, size, [&](Py_ssize_t i) -> char_t {
                               if (data[i] != anltk::SHADDA) {
                                 return data[i];
                               }
                               return i > 0 ? data[i - 1] : 0;
                             });
                       });
}

PyObject* fold_white_spaces(PyObject* const* args, Py_ssize_t nargs,
                            PyObject* kwnames) {
  return text_function(
      "fold_white_spaces", args, nargs, kwnames,
      [](PyObject* str, const auto* data, Py_ssize_t size) -> PyObject* {
        using CharT = std::remove_cvref_t<decltype(*data)>;
        const auto follows_space = [&](Py_ssize_t i) {
          return i > 0 && detail::is_space(data[i - 1]);
        };
        Py_ssize_t i = find_first(size, [&](Py_ssize_t j) {
          return detail::is_space(data[j]) &&
                 (data[j] != ' ' || follows_space(j));
        });
        if (i == size) {
          return Py_NewRef(str);
        }
        Buffer<CharT> buffer(size);
        CharT* out = buffer.data();
        std::copy_n(data, i, out);
        Py_ssize_t length = i;
        for (; i < size; ++i) {
          const bool space = detail::is_space(data[i]);
          out[length] = space ? CharT{' '} : data[i];
          length += !(space && follows_space(i));
        }
        return new_str(out, length);
      });
}

PyObject* transliterate(PyObject* const* args, Py_ssize_t nargs,
                        PyObject* kwnames) {
  PyObject* values[2] = {};
  if (!parse_args("transliterate", {"text", "mapping"}, 2, args, nargs, kwnames,
                  values)) {
    return nullptr;
  }
  const Ref text = as_str(values[0]);
  if (!text) {
    return nullptr;
  }
  const pybind11::handle mapping(values[1]);
  if (!pybind11::isinstance<anltk::CharMapping>(mapping)) {
    PyErr_SetString(PyExc_TypeError, "mapping must be a CharMapping");
    return nullptr;
  }
  const detail::CharTable& table =
      *detail::char_table(mapping.cast<anltk::CharMapping>());
  return with_chars(text.ptr, [&](const auto* data, Py_ssize_t size) {
    // The maps only give characters below U+10000.
    using Out = std::conditional_t<sizeof(*data) == 4, Py_UCS4, Py_UCS2>;
    return map_chars<Out>(text.ptr, data, size,
                          [&](Py_ssize_t i) { return table(data[i]); });
  });
}

PyObject* tokenize_words(PyObject* const* args, Py_ssize_t nargs,
                         PyObject* kwnames) {
  return text_function(
      "tokenize_words", args, nargs, kwnames,
      [](PyObject* str, const auto* data, Py_ssize_t size) -> PyObject* {
        const auto is_word_char = [](char_t c) {
          return detail::is_arabic_alpha(c) || detail::is_tashkeel(c) ||
                 c == anltk::TATWEEL;
        };
        const auto is_other_char = [](char_t c) {
          return !detail::is_arabic_alpha(c) && !detail::is_space(c);
        };
        Slices slices;
        slices.reserve(32);
        for (Py_ssize_t start = 0; start < size;) {
          if (detail::is_space(data[start])) {
            ++start;
            continue;
          }
          Py_ssize_t end = start + 1;
          if (is_word_char(data[start])) {
            while (end < size && is_word_char(data[end])) {
              ++end;
            }
          } else {
            while (end < size && is_other_char(data[end])) {
              ++end;
            }
          }
          slices.emplace_back(start, end);
          start = end;
        }
        return list_of_slices(str, slices);
      });
}

PyObject* split(PyObject* const* args, Py_ssize_t nargs, PyObject* kwnames) {
  PyObject* values[3] = {};
  if (!parse_args("split", {"text", "delimeters", "keep_delimeters"}, 1, args,
                  nargs, kwnames, values)) {
    return nullptr;
  }
  const Ref text = as_str(values[0]);
  std::u32string delimiters = U" ";
  if (!text || (values[1] != nullptr && !read_chars(values[1], delimiters))) {
    return nullptr;
  }
  const int keep = values[2] == nullptr ? 0 : PyObject_IsTrue(values[2]);
  if (keep < 0) {
    return nullptr;
  }
  return with_chars(
      text.ptr, [&](const auto* data, Py_ssize_t size) -> PyObject* {
        const auto split_at = [&](auto is_delimiter) {
          Slices slices;
          slices.reserve(32);
          Py_ssize_t start = 0;
          for (Py_ssize_t i = 0; i < size; ++i) {
            if (!is_delimiter(data[i])) {
              continue;
            }
            const Py_ssize_t end = i + keep;
            if (end > start) {
              slices.emplace_back(start, end);
            }
            start = i + 1;
          }
          if (size > start) {
            slices.emplace_back(start, size);
          }
          return list_of_slices(text.ptr, slices);
        };
        // Comparing with one character is much faster than searching the list.
        if (delimiters.size() == 1) {
          const char_t delimiter = delimiters.front();
          return split_at([&](char_t c) { return c == delimiter; });
        }
        return split_at([&](char_t c) {
          return delimiters.find(c) != std::u32string::npos;
        });
      });
}

// `str` with every character that is a `from` of `pairs` replaced by its `to`. Out must hold
// every `to`. Each pair takes one pass over the text, which the compiler vectorizes, so this is
// much faster than a lookup for each character.
template <typename Out, typename CharT>
PyObject* replace_chars(PyObject* str, const CharT* data, Py_ssize_t size,
                        const std::vector<std::pair<char_t, char_t>>& pairs) {
  Buffer<Out> buffer(size);
  Out* out = buffer.data();
  std::copy_n(data, size, out);
  unsigned changed = 0;
  for (const auto& [from, to] : pairs) {
    if (from > std::numeric_limits<CharT>::max()) {
      continue;
    }
    const auto wanted = static_cast<CharT>(from);
    const auto replacement = static_cast<Out>(to);
    for (Py_ssize_t i = 0; i < size; ++i) {
      // `data`, not `out`: a replaced character is not replaced again.
      const bool found = data[i] == wanted;
      out[i] = found ? replacement : out[i];
      changed |= found;
    }
  }
  return changed ? new_str(out, size) : Py_NewRef(str);
}

PyObject* replace(PyObject* const* args, Py_ssize_t nargs, PyObject* kwnames) {
  PyObject* values[2] = {};
  if (!parse_args("replace", {"text", "chars_map"}, 2, args, nargs, kwnames,
                  values)) {
    return nullptr;
  }
  const Ref text = as_str(values[0]);
  if (!text) {
    return nullptr;
  }
  if (!PyDict_Check(values[1])) {
    PyErr_SetString(PyExc_TypeError, "chars_map must be a dict");
    return nullptr;
  }
  std::vector<std::pair<char_t, char_t>> pairs;
  pairs.reserve(PyDict_Size(values[1]));
  char_t widest = 0;
  PyObject* key = nullptr;
  PyObject* value = nullptr;
  for (Py_ssize_t pos = 0; PyDict_Next(values[1], &pos, &key, &value);) {
    char_t from = 0;
    char_t to = 0;
    if (!read_char(key, from) || !read_char(value, to)) {
      return nullptr;
    }
    pairs.emplace_back(from, to);
    widest = std::max(widest, to);
  }
  return with_chars(text.ptr, [&](const auto* data, Py_ssize_t size) {
    if (sizeof(*data) == 4 || widest > 0xFFFF) {
      return replace_chars<Py_UCS4>(text.ptr, data, size, pairs);
    }
    return replace_chars<Py_UCS2>(text.ptr, data, size, pairs);
  });
}

PyObject* replace_str(PyObject* const* args, Py_ssize_t nargs,
                      PyObject* kwnames) {
  PyObject* values[2] = {};
  if (!parse_args("replace_str", {"text", "chars_map"}, 2, args, nargs, kwnames,
                  values)) {
    return nullptr;
  }
  Ref result = as_str(values[0]);
  if (!result) {
    return nullptr;
  }
  if (!PyDict_Check(values[1])) {
    PyErr_SetString(PyExc_TypeError, "chars_map must be a dict");
    return nullptr;
  }
  std::vector<std::pair<Ref, Ref>> pairs;
  PyObject* key = nullptr;
  PyObject* value = nullptr;
  for (Py_ssize_t pos = 0; PyDict_Next(values[1], &pos, &key, &value);) {
    Ref from = as_str(key);
    Ref to = from ? as_str(value) : Ref();
    if (!to) {
      return nullptr;
    }
    pairs.emplace_back(std::move(from), std::move(to));
  }
  // The keys are replaced one after the other, in code point order.
  std::sort(pairs.begin(), pairs.end(), [](const auto& a, const auto& b) {
    return PyUnicode_Compare(a.first.ptr, b.first.ptr) < 0;
  });
  for (const auto& [from, to] : pairs) {
    if (PyUnicode_GET_LENGTH(from.ptr) == 0) {
      continue;
    }
    result = Ref(PyUnicode_Replace(result.ptr, from.ptr, to.ptr, -1));
    if (!result) {
      return nullptr;
    }
  }
  return result.release();
}

// The str of one character. Those of the Arabic block are made once and kept, which saves
// an allocation for every character of Arabic text.
Ref char_str(Py_UCS4 c) {
  static PyObject* arabic[256] = {};
  if (c - 0x0600 >= std::size(arabic)) {
    return Ref(PyUnicode_FromOrdinal(c));
  }
  PyObject*& cached = arabic[c - 0x0600];
  if (cached == nullptr) {
    cached = PyUnicode_FromOrdinal(c);
  }
  return Ref(Py_XNewRef(cached));
}

// Calls func with characters as str arguments. Returns its truth, or -1 with a Python error.
template <std::size_t N>
int call_with(PyObject* func, const Py_UCS4 (&chars)[N]) {
  Ref strings[N];
  PyObject* args[N];
  for (std::size_t i = 0; i < N; ++i) {
    strings[i] = char_str(chars[i]);
    if (!strings[i]) {
      return -1;
    }
    args[i] = strings[i].ptr;
  }
  const Ref result(PyObject_Vectorcall(func, args, N, nullptr));
  return result ? PyObject_IsTrue(result.ptr) : -1;
}

PyObject* remove_if(PyObject* const* args, Py_ssize_t nargs,
                    PyObject* kwnames) {
  PyObject* values[3] = {};
  if (!parse_args("remove_if", {"text", "stop_list", "func"}, 3, args, nargs,
                  kwnames, values)) {
    return nullptr;
  }
  const Ref text = as_str(values[0]);
  std::u32string stop_list;
  if (!text || !read_chars(values[1], stop_list)) {
    return nullptr;
  }
  std::vector<Py_UCS4> out;
  for (Py_ssize_t i = 0; i < PyUnicode_GET_LENGTH(text.ptr); ++i) {
    const Py_UCS4 c = PyUnicode_READ_CHAR(text.ptr, i);
    const int remove = stop_list.find(c) == std::u32string::npos
                           ? call_with(values[2], {c})
                           : 0;
    if (remove < 0) {
      return nullptr;
    }
    if (!remove) {
      out.push_back(c);
    }
  }
  return new_str(out.data(), out.size());
}

PyObject* replace_if(PyObject* const* args, Py_ssize_t nargs,
                     PyObject* kwnames) {
  PyObject* values[3] = {};
  if (!parse_args("replace_if", {"text", "func", "replacement"}, 3, args, nargs,
                  kwnames, values)) {
    return nullptr;
  }
  const Ref text = as_str(values[0]);
  char_t replacement = 0;
  if (!text || !read_char(values[2], replacement)) {
    return nullptr;
  }
  std::vector<Py_UCS4> out;
  for (Py_ssize_t i = 0; i < PyUnicode_GET_LENGTH(text.ptr); ++i) {
    const Py_UCS4 c = PyUnicode_READ_CHAR(text.ptr, i);
    const int replace_it = call_with(values[1], {c});
    if (replace_it < 0) {
      return nullptr;
    }
    out.push_back(replace_it ? replacement : c);
  }
  return new_str(out.data(), out.size());
}

PyObject* fold_if(PyObject* const* args, Py_ssize_t nargs, PyObject* kwnames) {
  PyObject* values[2] = {};
  if (!parse_args("fold_if", {"text", "func"}, 2, args, nargs, kwnames,
                  values)) {
    return nullptr;
  }
  const Ref text = as_str(values[0]);
  if (!text) {
    return nullptr;
  }
  std::vector<Py_UCS4> out;
  for (Py_ssize_t i = 0; i < PyUnicode_GET_LENGTH(text.ptr); ++i) {
    const Py_UCS4 c = PyUnicode_READ_CHAR(text.ptr, i);
    const int skip = out.empty() ? 0 : call_with(values[1], {out.back(), c});
    if (skip < 0) {
      return nullptr;
    }
    if (!skip) {
      out.push_back(c);
    }
  }
  return new_str(out.data(), out.size());
}

PyObject* tokenize_if(PyObject* const* args, Py_ssize_t nargs,
                      PyObject* kwnames) {
  PyObject* values[2] = {};
  if (!parse_args("tokenize_if", {"text", "funcs"}, 2, args, nargs, kwnames,
                  values)) {
    return nullptr;
  }
  const Ref text = as_str(values[0]);
  if (!text) {
    return nullptr;
  }
  // A copy, which a function cannot change while the text is split.
  const Ref funcs(PySequence_Tuple(values[1]));
  Ref result(PyList_New(0));
  if (!funcs || !result) {
    return nullptr;
  }
  const Py_ssize_t size = PyUnicode_GET_LENGTH(text.ptr);
  const Py_ssize_t count = PyTuple_GET_SIZE(funcs.ptr);
  constexpr Py_ssize_t kNone = -1;
  constexpr Py_ssize_t kError = -2;

  // The index of the first function that accepts c.
  const auto match = [&](Py_UCS4 c) {
    for (Py_ssize_t i = 0; i < count; ++i) {
      const int accepted = call_with(PyTuple_GET_ITEM(funcs.ptr, i), {c});
      if (accepted != 0) {
        return accepted < 0 ? kError : i;
      }
    }
    return kNone;
  };

  for (Py_ssize_t start = 0; start < size;) {
    // Without functions, the whole text is one token that nothing matches.
    const Py_ssize_t index = match(PyUnicode_READ_CHAR(text.ptr, start));
    if (index == kError) {
      return nullptr;
    }
    Py_ssize_t end = count == 0 ? size : start + 1;
    for (; end < size; ++end) {
      const Py_UCS4 c = PyUnicode_READ_CHAR(text.ptr, end);
      // A token of a function takes what that function accepts, even if an earlier one does.
      int more = 0;
      if (index == kNone) {
        const Py_ssize_t next = match(c);
        more = next == kError ? -1 : next == kNone;
      } else {
        more = call_with(PyTuple_GET_ITEM(funcs.ptr, index), {c});
      }
      if (more < 0) {
        return nullptr;
      }
      if (!more) {
        break;
      }
    }
    const Ref token(PyUnicode_Substring(text.ptr, start, end));
    const Ref pair(token ? Py_BuildValue("(nO)", index, token.ptr) : nullptr);
    if (!pair || PyList_Append(result.ptr, pair.ptr) < 0) {
      return nullptr;
    }
    start = end;
  }
  return result.release();
}

PyObject* is_tashkeel(PyObject* const* args, Py_ssize_t nargs,
                      PyObject* kwnames) {
  return char_function("is_tashkeel", args, nargs, kwnames, anltk::is_tashkeel);
}

PyObject* is_arabic_alpha(PyObject* const* args, Py_ssize_t nargs,
                          PyObject* kwnames) {
  return char_function("is_arabic_alpha", args, nargs, kwnames,
                       anltk::is_arabic_alpha);
}

PyObject* is_small(PyObject* const* args, Py_ssize_t nargs, PyObject* kwnames) {
  return char_function("is_small", args, nargs, kwnames, anltk::is_small);
}

PyObject* is_indic_digit(PyObject* const* args, Py_ssize_t nargs,
                         PyObject* kwnames) {
  return char_function("is_indic_digit", args, nargs, kwnames,
                       anltk::is_indic_digit);
}

PyObject* is_shamsi(PyObject* const* args, Py_ssize_t nargs,
                    PyObject* kwnames) {
  return char_function("is_shamsi", args, nargs, kwnames, anltk::is_shamsi);
}

PyObject* is_qamari(PyObject* const* args, Py_ssize_t nargs,
                    PyObject* kwnames) {
  return char_function("is_qamari", args, nargs, kwnames, anltk::is_qamari);
}

constexpr std::pair<const char*, bool anltk::TafqitOptions::*> kFlags[] = {
    {"is_feminine", &anltk::TafqitOptions::is_feminine},
    {"use_comma", &anltk::TafqitOptions::use_comma},
    {"split_hundred", &anltk::TafqitOptions::split_hundred},
    {"use_miah", &anltk::TafqitOptions::use_miah},
    {"use_billion", &anltk::TafqitOptions::use_billion},
    {"has_followup_text", &anltk::TafqitOptions::has_followup_text},
    {"is_accusative", &anltk::TafqitOptions::is_accusative},
    {"use_legal_form", &anltk::TafqitOptions::use_legal_form},
    {"is_genitive", &anltk::TafqitOptions::is_genitive},
    {"is_ordinal", &anltk::TafqitOptions::is_ordinal},
    {"use_point", &anltk::TafqitOptions::use_point},
};

// Set when the module is loaded. Importing on first use, inside a static initializer, could
// deadlock: the import may release the GIL while another thread waits for the initializer.
PyObject* flag_names[std::size(kFlags)] = {};
PyObject* subjects_name = nullptr;
PyObject* decimal_type = nullptr;

bool load_tafqit_objects() {
  for (std::size_t i = 0; i < std::size(kFlags); ++i) {
    flag_names[i] = PyUnicode_InternFromString(kFlags[i].first);
    if (flag_names[i] == nullptr) {
      return false;
    }
  }
  subjects_name = PyUnicode_InternFromString("subjects");
  const Ref decimal(PyImport_ImportModule("decimal"));
  if (subjects_name == nullptr || !decimal) {
    return false;
  }
  decimal_type = PyObject_GetAttrString(decimal.ptr, "Decimal");
  return decimal_type != nullptr;
}

// The attribute `name` of the options as a flag. The same values are accepted as for a C++ bool.
bool read_flag(PyObject* options, PyObject* name, bool& flag) {
  const Ref value(PyObject_GetAttr(options, name));
  if (!value) {
    return false;
  }
  const PyNumberMethods* number = Py_TYPE(value.ptr)->tp_as_number;
  if (value.ptr != Py_None &&
      (number == nullptr || number->nb_bool == nullptr)) {
    PyErr_Format(PyExc_TypeError, "%U must be a bool, not %.100s", name,
                 Py_TYPE(value.ptr)->tp_name);
    return false;
  }
  const int truth = PyObject_IsTrue(value.ptr);
  flag = truth > 0;
  return truth >= 0;
}

bool append_utf8(PyObject* object, std::vector<std::string>& strings) {
  const Ref str = as_str(object);
  if (!str) {
    return false;
  }
  Py_ssize_t size = 0;
  const char* utf8 = PyUnicode_AsUTF8AndSize(str.ptr, &size);
  if (utf8 == nullptr) {
    return false;
  }
  strings.emplace_back(utf8, size);
  return true;
}

// Reads an anltk.TafqitOptions, which is a plain Python class.
bool read_options(PyObject* object, anltk::TafqitOptions& options) {
  for (std::size_t i = 0; i < std::size(kFlags); ++i) {
    if (!read_flag(object, flag_names[i], options.*kFlags[i].second)) {
      return false;
    }
  }

  const Ref subjects(PyObject_GetAttr(object, subjects_name));
  if (!subjects) {
    return false;
  }
  // A str is a sequence too, but it is not a list of nouns.
  if (PyUnicode_Check(subjects.ptr)) {
    PyErr_SetString(PyExc_TypeError, "subjects must be a list of str");
    return false;
  }
  const Ref items(
      PySequence_Fast(subjects.ptr, "subjects must be a list of str"));
  if (!items) {
    return false;
  }
  for (Py_ssize_t i = 0; i < PySequence_Fast_GET_SIZE(items.ptr); ++i) {
    if (!append_utf8(PySequence_Fast_GET_ITEM(items.ptr, i),
                     options.subjects)) {
      return false;
    }
  }
  return true;
}

PyObject* from_utf8(const std::string& text) {
  return PyUnicode_DecodeUTF8(text.data(), text.size(), nullptr);
}

PyObject* tafqit(PyObject* const* args, Py_ssize_t nargs, PyObject* kwnames) {
  PyObject* values[2] = {};
  if (!parse_args("tafqit", {"num", "opts"}, 1, args, nargs, kwnames, values)) {
    return nullptr;
  }
  PyObject* num = values[0];
  anltk::TafqitOptions options;
  if (values[1] != nullptr && values[1] != Py_None &&
      !read_options(values[1], options)) {
    return nullptr;
  }

  if (PyFloat_Check(num)) {
    PyErr_SetString(
        PyExc_TypeError,
        "tafqit does not take a float; pass a str or a decimal.Decimal");
    return nullptr;
  }
  if (PyIndex_Check(num)) {
    const Ref integer(PyNumber_Index(num));
    if (!integer) {
      return nullptr;
    }
    int overflow = 0;
    const long long value =
        PyLong_AsLongLongAndOverflow(integer.ptr, &overflow);
    if (overflow != 0) {
      PyErr_SetString(PyExc_ValueError, "tafqit: number out of range");
      return nullptr;
    }
    return from_utf8(anltk::tafqit(value, std::move(options)));
  }

  // Everything else goes to the C++ library as text.
  Ref text;
  const int is_decimal = PyObject_IsInstance(num, decimal_type);
  if (is_decimal < 0) {
    return nullptr;
  }
  if (is_decimal) {
    const Ref format(PyUnicode_FromString("f"));
    text = Ref(format ? PyObject_Format(num, format.ptr) : nullptr);
  } else {
    text = as_str(num);
  }
  if (!text) {
    return nullptr;
  }
  Py_ssize_t size = 0;
  const char* utf8 = PyUnicode_AsUTF8AndSize(text.ptr, &size);
  if (utf8 == nullptr) {
    return nullptr;
  }
  return from_utf8(
      anltk::tafqit(anltk::string_view_t(utf8, static_cast<std::size_t>(size)),
                    std::move(options)));
}

// C++ exceptions must not reach the interpreter.
template <PyObject* (*Function)(PyObject* const*, Py_ssize_t, PyObject*)>
PyObject* guard(PyObject*, PyObject* const* args, Py_ssize_t nargs,
                PyObject* kwnames) noexcept {
  try {
    return Function(args, nargs, kwnames);
  } catch (const std::bad_alloc&) {
    return PyErr_NoMemory();
  } catch (const std::invalid_argument& error) {
    PyErr_SetString(PyExc_ValueError, error.what());
    return nullptr;
  } catch (const std::exception& error) {
    PyErr_SetString(PyExc_RuntimeError, error.what());
    return nullptr;
  }
}

constexpr const char* kTafqitDoc =
    R"(tafqit(num, opts=None)
--

Writes a number in Arabic words.

Args:
    num: an int, or a decimal number as a str or decimal.Decimal, such as "-3.14".
        A str takes ASCII or Arabic-Indic digits and at most 9 digits after the point.
    opts: a TafqitOptions, see below.

Raises:
    TypeError: num is a float, which cannot hold most decimal numbers exactly.
    ValueError: num is out of range or not a number, or the options contradict it.

Options:
    is_feminine: the counted thing is feminine (أرقام بصيغة المؤنث).
    use_miah: مئة instead of مائة.
    use_comma: a comma between the groups of three digits.
    split_hundred: ثلاث مائة instead of ثلاثمائة (فصل الرقم عن المئة).
    use_billion: بليون instead of مليار.
    has_followup_text: you append text, so the last word is in construct.
    is_accusative: accusative case (نصب), with the tanween alif.
    is_genitive: genitive case (جر). The default is nominative (رفع).
    subjects: the counted noun in 4 forms. It is added as the number grammar requires.
        [0] singular (كتاب/تفاحة/دينار), [1] dual (كتابان/تفاحتان/ديناران),
        [2] plural (كتب/تفاحات/دنانير), [3] singular with tanween (كتابًا/تفاحةً/دينارًا).
    is_ordinal: ordinal numbers (الثالث).
    use_point: read decimals with فاصلة instead of as a fraction.
    use_legal_form: no effect. The legal wording is the default.
)";

#define ANLTK_METHOD_DOC(name, doc)                                          \
  {#name,                                                                    \
   reinterpret_cast<PyCFunction>(reinterpret_cast<void (*)()>(guard<name>)), \
   METH_FASTCALL | METH_KEYWORDS, doc}

#define ANLTK_METHOD(name, signature, doc) \
  ANLTK_METHOD_DOC(name, PyDoc_STR(#name signature "\n--\n\n" doc))

PyMethodDef methods[] = {
    ANLTK_METHOD_DOC(tafqit, kTafqitDoc),
    ANLTK_METHOD(remove_tashkeel, "(text)", "Removes the tashkeel."),
    ANLTK_METHOD(remove_small, "(text)",
                 "Removes the small alef, waw and yeh."),
    ANLTK_METHOD(remove_kasheeda, "(text)", "Removes the tatweel."),
    ANLTK_METHOD(remove_non_alpha, "(text, stop_list=' ')",
                 "Keeps the Arabic letters and the characters in stop_list."),
    ANLTK_METHOD(remove_non_alpha_and_tashkeel, "(text, stop_list=' ')",
                 "Keeps the Arabic letters, the tashkeel and the characters in "
                 "stop_list."),
    ANLTK_METHOD(remove_non_alphanumeric, "(text, stop_list=' ')",
                 "Keeps the Arabic letters, the digits and the characters in "
                 "stop_list."),
    ANLTK_METHOD(remove_non_alphanumeric_and_tashkeel, "(text, stop_list=' ')",
                 "Keeps the Arabic letters, the digits, the tashkeel and the "
                 "characters in stop_list."),
    ANLTK_METHOD(normalize_hamzat, "(text)",
                 "Replaces the alef forms with hamza or madda by a bare alef."),
    ANLTK_METHOD(normalize_to_heh, "(text)", "Replaces teh marbuta by heh."),
    ANLTK_METHOD(normalize_to_teh, "(text)",
                 "Replaces heh at the end of a word by teh marbuta."),
    ANLTK_METHOD(duplicate_shadda_letter, "(text)",
                 "Replaces each shadda by the letter before it."),
    ANLTK_METHOD(fold_white_spaces, "(text)",
                 "Turns each run of white space into one space."),
    ANLTK_METHOD(transliterate, "(text, mapping)",
                 "Converts between Arabic and Buckwalter.\n\n"
                 "mapping is one of:\n"
                 "    AR2BW: Arabic to Buckwalter\n"
                 "    AR2SBW: Arabic to safe Buckwalter\n"
                 "    BW2AR: Buckwalter to Arabic\n"
                 "    SBW2AR: safe Buckwalter to Arabic\n\n"
                 "Example:\n"
                 "    >>> anltk.transliterate('أبجد', anltk.AR2BW)\n"
                 "    '>bjd'"),
    ANLTK_METHOD(tokenize_words, "(text)",
                 "Splits into Arabic words and runs of other characters."),
    ANLTK_METHOD(split, "(text, delimeters=' ', keep_delimeters=False)",
                 "Splits at any character of delimeters, without empty parts."),
    ANLTK_METHOD(replace, "(text, chars_map)",
                 "Replaces single characters, as chars_map says."),
    ANLTK_METHOD(replace_str, "(text, chars_map)",
                 "Replaces strings, one key after the other."),
    ANLTK_METHOD(remove_if, "(text, stop_list, func)",
                 "Removes c if func(c) is true and c is not in stop_list."),
    ANLTK_METHOD(replace_if, "(text, func, replacement)",
                 "Replaces c by replacement if func(c) is true."),
    ANLTK_METHOD(fold_if, "(text, func)",
                 "Removes c if func(previous, c) is true."),
    ANLTK_METHOD(
        tokenize_if, "(text, funcs)",
        "Splits into runs that the same function accepts. Returns (index, "
        "token) pairs,\nwith -1 if no function accepts the token."),
    ANLTK_METHOD(is_tashkeel, "(c)", "Is c a tashkeel mark?"),
    ANLTK_METHOD(is_arabic_alpha, "(c)", "Is c an Arabic letter?"),
    ANLTK_METHOD(is_small, "(c)", "Is c a small alef, waw or yeh?"),
    ANLTK_METHOD(is_indic_digit, "(c)", "Is c an Arabic-Indic digit?"),
    ANLTK_METHOD(is_shamsi, "(c)", "Is c a sun letter?"),
    ANLTK_METHOD(is_qamari, "(c)", "Is c a moon letter?"),
    {nullptr, nullptr, 0, nullptr}};

#undef ANLTK_METHOD
#undef ANLTK_METHOD_DOC

}  // namespace

bool add_fast_functions(PyObject* module) {
  return load_tafqit_objects() && PyModule_AddFunctions(module, methods) == 0;
}
