from typing import List
from . import anltk_pybind

from .anltk_pybind import AR2BW, BW2AR, AR2SBW, SBW2AR
# Used as they are: a Python wrapper would cost more than most of these calls.
from .anltk_pybind import (
    duplicate_shadda_letter,
    fold_if,
    fold_white_spaces,
    is_arabic_alpha,
    is_indic_digit,
    is_qamari,
    is_shamsi,
    is_small,
    is_tashkeel,
    normalize_hamzat,
    normalize_to_heh,
    normalize_to_teh,
    remove_if,
    remove_kasheeda,
    remove_non_alpha,
    remove_non_alpha_and_tashkeel,
    remove_non_alphanumeric,
    remove_non_alphanumeric_and_tashkeel,
    remove_small,
    remove_tashkeel,
    replace,
    replace_if,
    replace_str,
    split,
    tafqit,
    tokenize_if,
    tokenize_words,
    transliterate,
)


class TafqitOptions:

    def __init__(self,
                 is_feminine: bool = False,
                 use_comma: bool = False,
                 split_hundred: bool = False,
                 use_miah: bool = False,
                 use_billion: bool = False,
                 has_followup_text: bool = False,
                 is_accusative: bool = False,
                 subjects: List[str] = [],
                 use_legal_form: bool = False,
                 is_genitive: bool = False,
                 is_ordinal: bool = False,
                 use_point: bool = False) -> None:

        self.is_feminine = is_feminine
        self.use_comma = use_comma
        self.split_hundred = split_hundred
        self.use_miah = use_miah
        self.use_billion = use_billion
        self.has_followup_text = has_followup_text
        self.is_accusative = is_accusative
        self.subjects = subjects
        self.use_legal_form = use_legal_form
        self.is_genitive = is_genitive
        self.is_ordinal = is_ordinal
        self.use_point = use_point


def is_valid_kalima(c: str) -> bool:
    return anltk_pybind.is_valid_kalima(c)


class NoiseGenerator:

    def __init__(self) -> None:
        self.ng = anltk_pybind.NoiseGenerator() # Default random seed

    def set_seed(self, seed: int):
        self.ng.set_seed(seed)

    def swap_adjacent_chars(self, text: str, n: int = 1) -> str:
        return self.ng.swap_adjacent_chars(text, n)

    def insert_random_chars(self, text: str, n: int = 1) -> str:
        return self.ng.insert_random_chars(text, n)
    
    def remove_random_chars(self, text:str, n : int = 1) -> str:
        return self.ng.remove_random_chars(text, n)

    def replace_random_chars(self, text:str, n : int = 1) -> str:
        return self.ng.replace_random_chars(text, n)

    def join_random_words(self, text:str, n : int = 1) -> str:
        return self.ng.join_random_words(text, n)
    
    def swap_random_words(self, text:str, n : int = 1) -> str:
        return self.ng.swap_random_words(text, n) 