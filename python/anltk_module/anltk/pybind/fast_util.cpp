#include "fast_util.h"

namespace anltk::pybind {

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

bool read_char(PyObject* object, anltk::char_t& c) {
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

}  // namespace anltk::pybind
