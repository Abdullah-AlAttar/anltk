"""Runs the cases of anltk/tests/parity_cases.tsv, which anltk_parity_test.cpp runs against the C++
library. The library and the bindings have their own loops, so both must give these results."""
from pathlib import Path

import pytest

import anltk

CASES = Path(__file__).parents[2] / "anltk" / "tests" / "parity_cases.tsv"
PREDICATES = {"is_tashkeel": anltk.is_tashkeel, "is_arabic_alpha": anltk.is_arabic_alpha}


def pairs(argument):
    return dict(item.split("=") for item in argument.split(","))


# Functions that take only the text are not listed.
CALLS = {
    "remove_non_alpha": anltk.remove_non_alpha,
    "remove_non_alpha_and_tashkeel": anltk.remove_non_alpha_and_tashkeel,
    "remove_non_alphanumeric": anltk.remove_non_alphanumeric,
    "remove_non_alphanumeric_and_tashkeel": anltk.remove_non_alphanumeric_and_tashkeel,
    "transliterate": lambda text, name: anltk.transliterate(text, getattr(anltk, name)),
    "split": lambda text, delimiters: "|".join(anltk.split(text, delimiters)),
    "split_keep": lambda text, delimiters: "|".join(anltk.split(text, delimiters, True)),
    "tokenize_words": lambda text, _: "|".join(anltk.tokenize_words(text)),
    "replace": lambda text, argument: anltk.replace(text, pairs(argument)),
    "replace_str": lambda text, argument: anltk.replace_str(text, pairs(argument)),
    "remove_if": lambda text, name: anltk.remove_if(text, "", PREDICATES[name]),
    "replace_if": lambda text, name: anltk.replace_if(text, PREDICATES[name], "_"),
    "fold_if": lambda text, _: anltk.fold_if(text, lambda previous, c: previous == c),
    "tokenize_if": lambda text, names: "|".join(
        f"{index}:{token}"
        for index, token in anltk.tokenize_if(text, [PREDICATES[n] for n in names.split(",") if n])),
}


def cases():
    for line in CASES.read_text(encoding="utf-8").split("\n"):
        if line:
            fields = [field.replace("\\t", "\t").replace("\\n", "\n") for field in line.split("\t")]
            yield pytest.param(*fields, id=fields[0])


@pytest.mark.parametrize("function, text, argument, expected", list(cases()))
def test_bindings_give_the_results_of_the_shared_cases(function, text, argument, expected):
    if function in CALLS:
        assert CALLS[function](text, argument) == expected
    else:
        assert getattr(anltk, function)(text) == expected
