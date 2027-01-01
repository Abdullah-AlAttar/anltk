"""The Python constants are the C++ ones.

`anltk.constants` is filled from `anltk_pybind.cpp`, which copies the `constexpr char_t` values of
`anltk/include/anltk/char_maps.h`. Both are written out by hand, so this test reads the header and
checks that every constant is here with the same code point, and that nothing else is.
"""
import re
from pathlib import Path

import pytest

import anltk

HEADER = (Path(__file__).parents[2] / "anltk" / "include" / "anltk" / "char_maps.h")
DECLARATION = re.compile(r"constexpr char_t (\w+)\s*=\s*U'\\u([0-9A-Fa-f]{4})'")
CONSTANTS = {name: int(code, 16) for name, code in DECLARATION.findall(HEADER.read_text(encoding="utf-8"))}
LISTS = {"HARAKAT": 8, "ARQAM": 10, "ALPHABET": 36, "QAMARI": 14, "SHAMSI": 14}


@pytest.mark.parametrize("name, code", sorted(CONSTANTS.items()))
def test_every_constant_of_the_header_is_the_python_one(name, code):
    assert getattr(anltk.constants, name) == chr(code)


def test_the_module_exposes_the_header_and_the_lists_and_nothing_else():
    names = {name for name in dir(anltk.constants) if not name.startswith("_")}
    assert names == set(CONSTANTS) | set(LISTS)


def test_the_letter_lists_keep_their_length():
    for name, length in LISTS.items():
        assert len(getattr(anltk.constants, name)) == length


def test_the_moon_letters_hold_heh_and_no_repeats():
    qamari = anltk.constants.QAMARI
    assert anltk.constants.HEH in qamari
    assert len(set(qamari)) == len(qamari)
    assert not set(qamari) & set(anltk.constants.SHAMSI)


def test_the_two_languages_agree_on_the_two_letter_sets():
    for letter in anltk.constants.QAMARI:
        assert anltk.is_qamari(letter)
        assert not anltk.is_shamsi(letter)
    for letter in anltk.constants.SHAMSI:
        assert anltk.is_shamsi(letter)
        assert not anltk.is_qamari(letter)
