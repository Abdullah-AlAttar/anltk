"""The character constants and the letter lists of `anltk_pybind.constants`.

The values are the `constexpr char_t` constants of `anltk/include/anltk/char_maps.h`, which
`anltk_pybind.cpp` copies one by one; `python/tests/test_constants.py` checks that every constant
of the header is here with the same code point.
"""
from .anltk_pybind.constants import *  # noqa: F403
