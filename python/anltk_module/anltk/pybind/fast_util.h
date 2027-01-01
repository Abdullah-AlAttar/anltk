#ifndef ANLTK_PYBIND_FAST_UTIL_H
#define ANLTK_PYBIND_FAST_UTIL_H

#include <Python.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "anltk/anltk_typedefs.h"

// The CPython pieces that every text function of fast.cpp is built on. They live in a named
// namespace because fast.cpp and fast_util.cpp share them. The loops stay templates, so that a
// rule given as a lambda is compiled into the loop that uses it.
namespace anltk::pybind {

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
Ref as_str(PyObject* object);

bool read_chars(PyObject* object, std::u32string& chars);

bool read_char(PyObject* object, anltk::char_t& c);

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
    return at(j) != static_cast<anltk::char_t>(data[j]);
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
PyObject* list_of_slices(PyObject* str, const Slices& slices);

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

// Thrown when a call into Python fails, to leave the loop. The Python error is already set.
struct PythonError {};

// C++ exceptions must not reach the interpreter.
template <PyObject* (*Function)(PyObject* const*, Py_ssize_t, PyObject*)>
PyObject* guard(PyObject*, PyObject* const* args, Py_ssize_t nargs,
                PyObject* kwnames) noexcept {
  try {
    return Function(args, nargs, kwnames);
  } catch (const PythonError&) {
    return nullptr;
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

}  // namespace anltk::pybind

#endif
