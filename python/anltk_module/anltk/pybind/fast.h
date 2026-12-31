#ifndef ANLTK_PYBIND_FAST_H
#define ANLTK_PYBIND_FAST_H

#include <Python.h>

// Adds the functions of fast.cpp to `module`. Returns false with a Python error set.
bool add_fast_functions(PyObject* module);

#endif
