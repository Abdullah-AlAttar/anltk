"""The choices of tafqit.

The fields are those of `anltk::TafqitOptions` in `anltk/include/anltk/anltk.hpp`, one to one. The
bindings in `pybind/fast.cpp` read them by these names, and `python/tests/test_tafqit.py` checks
that every field of the struct is here.
"""
from collections.abc import Sequence


class TafqitOptions:
    def __init__(self,
                 is_feminine: bool = False,
                 use_comma: bool = False,
                 split_hundred: bool = False,
                 use_miah: bool = False,
                 use_billion: bool = False,
                 has_followup_text: bool = False,
                 is_accusative: bool = False,
                 subjects: Sequence[str] | None = None,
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
        # A fresh list per object when the caller gives none: two options must not share nouns.
        self.subjects = [] if subjects is None else subjects
        self.use_legal_form = use_legal_form
        self.is_genitive = is_genitive
        self.is_ordinal = is_ordinal
        self.use_point = use_point
