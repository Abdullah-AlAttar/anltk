from decimal import Decimal

import anltk
import pytest
import tafqit_golden_cases as golden

BOOK = golden.NOUNS["book"]
GIRL = golden.NOUNS["girl"]
F = {"is_feminine": True}
A = {"is_accusative": True}
G = {"is_genitive": True}


def tafqit(number, **kwargs):
    return anltk.tafqit(number, anltk.TafqitOptions(**kwargs))


@pytest.mark.parametrize("number, words", [
    (-1, "سالب واحد"), (-5, "سالب خمسة"), (-12, "سالب اثنا عشر"), (-1000, "سالب ألف"),
    (-1234, "سالب ألف ومائتان وأربعة وثلاثون"),
    (-2**63, "سالب تسعة كوينتليونات ومائتان وثلاثة وعشرون كوادرليونًا وثلاثمائة "
             "واثنان وسبعون ترليونًا وستة وثلاثون مليارًا وثمانمائة وأربعة وخمسون "
             "مليونًا وسبعمائة وخمسة وسبعون ألفًا وثمانمائة وثمانية"),
])
def test_negative(number, words):
    assert tafqit(number) == words


@pytest.mark.parametrize("number, kwargs, words", [
    # A word directly before the word it counts takes the construct form.
    (200, {"subjects": BOOK}, "مائتا كتاب"), (2000, {"subjects": BOOK}, "ألفا كتاب"),
    (2000000, {"subjects": BOOK}, "مليونا كتاب"),
    (2200, {"subjects": BOOK}, "ألفان ومائتا كتاب"),
    (200, {"subjects": BOOK, **A}, "مائتي كتاب"),
    (11000, {"subjects": BOOK}, "أحد عشر ألف كتاب"),
    (11000000, {"subjects": BOOK}, "أحد عشر مليون كتاب"),
    (8, {"subjects": GIRL, **F}, "ثماني بنات"),
    (108, {"subjects": GIRL, **F}, "مائة وثماني بنات"),
    (8, {"has_followup_text": True, **F}, "ثماني"), (8, F, "ثمان"),
    (800, {"split_hundred": True}, "ثماني مائة"), (18, F, "ثماني عشرة"),
    # Only the word next to the follow-up text loses its ن.
    (201, {"has_followup_text": True}, "مائتان وواحد"),
    (205000, {"has_followup_text": True}, "مائتان وخمسة آلاف"),
    # The counted word is named twice after hundreds and one or two.
    (101000, {}, "مائة ألف وألف"), (102000, {}, "مائة ألف وألفان"),
    (201000, {"use_legal_form": True}, "مائتا ألف وألف"),
    (101, {"subjects": BOOK}, "مائة كتاب وكتاب"),
    (102, {"subjects": BOOK}, "مائة كتاب وكتابان"),
    (1001, {"subjects": BOOK}, "ألف كتاب وكتاب"),
    (2001, {"subjects": BOOK}, "ألفا كتاب وكتاب"),
    (101, {}, "مائة وواحد"), (1, {"subjects": BOOK}, "كتاب واحد"),
])
def test_counted_words(number, kwargs, words):
    assert tafqit(number, **kwargs) == words


@pytest.mark.parametrize("number, kwargs, words", [
    (1000, A, "ألفًا"), (1000, G, "ألف"), (21, A, "واحدًا وعشرين"), (21, G, "واحد وعشرين"),
    (1, A, "واحدًا"), (0, A, "صفرًا"), (3, A, "ثلاثة"), (11000, A, "أحد عشر ألفًا"),
    (28, {**F, **A}, "ثمانيًا وعشرين"),
    (1, {"subjects": BOOK, **A}, "كتابًا واحدًا"),
    (2, {"subjects": BOOK, **A}, "كتابين اثنين"), (2, {"subjects": BOOK, **G}, "كتابين اثنين"),
    (100, {"subjects": BOOK, **A}, "مائة كتاب"),
    (101, {"subjects": BOOK, **A}, "مائة كتاب وكتابًا"),
    (102, {"subjects": BOOK, **G}, "مائة كتاب وكتابين"),
])
def test_case(number, kwargs, words):
    assert tafqit(number, **kwargs) == words


@pytest.mark.parametrize("number, masculine, feminine", [
    (0, "الصفر", "الصفر"), (1, "الأول", "الأولى"), (3, "الثالث", "الثالثة"),
    (10, "العاشر", "العاشرة"), (11, "الحادي عشر", "الحادية عشرة"),
    (12, "الثاني عشر", "الثانية عشرة"), (20, "العشرون", "العشرون"),
    (21, "الحادي والعشرون", "الحادية والعشرون"), (100, "المائة", "المائة"),
    (101, "الحادي بعد المائة", "الحادية بعد المائة"),
    (121, "الحادي والعشرون بعد المائة", "الحادية والعشرون بعد المائة"),
    (200, "المائتان", "المائتان"),
    (201, "الحادي بعد المائتين", "الحادية بعد المائتين"),
    (300, "الثلاثمائة", "الثلاثمائة"), (1000, "الألف", "الألف"),
    (1005, "الخامس بعد الألف", "الخامسة بعد الألف"),
    (1100, "الألف والمائة", "الألف والمائة"), (2000, "الألفان", "الألفان"),
    (3000, "ثلاثة الآلاف", "ثلاثة الآلاف"),
    (11000, "الأحد عشر ألفًا", "الأحد عشر ألفًا"),
    (25000, "الخمسة والعشرون ألفًا", "الخمسة والعشرون ألفًا"),
    (100000, "مائة الألف", "مائة الألف"), (200000, "مائتا الألف", "مائتا الألف"),
    (105000, "المائة وخمسة الآلاف", "المائة وخمسة الآلاف"),
    (10**18 + 1, "الحادي بعد الكوينتليون", "الحادية بعد الكوينتليون"),
])
def test_ordinal(number, masculine, feminine):
    assert tafqit(number, is_ordinal=True) == masculine
    assert tafqit(number, is_ordinal=True, is_feminine=True) == feminine


def test_ordinal_options():
    assert tafqit(20, is_ordinal=True, **A) == "العشرين"
    assert tafqit(200, is_ordinal=True, **A) == "المائتين"
    assert tafqit(1005, is_ordinal=True, use_comma=True) == "الخامس بعد الألف"


@pytest.mark.parametrize("text, fraction, point", [
    ("3.14", "ثلاثة وأربعة عشر من مائة", "ثلاثة فاصلة أربعة عشر"),
    ("2.5", "اثنان وخمسة من عشرة", "اثنان فاصلة خمسة"),
    ("0.05", "خمسة من مائة", "صفر فاصلة صفر خمسة"),
    ("3.50", "ثلاثة وخمسون من مائة", "ثلاثة فاصلة خمسون"),
    ("3.00", "ثلاثة", "ثلاثة"),
    ("-0.5", "سالب خمسة من عشرة", "سالب صفر فاصلة خمسة"),
    ("٣٫١٤", "ثلاثة وأربعة عشر من مائة", "ثلاثة فاصلة أربعة عشر"),
    ("1.000000001", "واحد وواحد من مليار", "واحد فاصلة صفر صفر صفر صفر صفر صفر صفر صفر واحد"),
    ("-0", "صفر", "صفر"), ("-0.00", "صفر", "صفر"),
])
def test_decimal(text, fraction, point):
    assert tafqit(text) == fraction
    assert tafqit(text, use_point=True) == point


def test_decimal_options():
    assert tafqit(Decimal("3.14")) == tafqit("3.14")
    assert tafqit("12") == tafqit(12)
    assert tafqit("-9223372036854775808") == tafqit(-2**63)
    assert tafqit("2.5", **F) == "اثنتان وخمسة من عشرة"
    assert tafqit("2.5", use_comma=True) == "اثنان وخمسة من عشرة"


@pytest.mark.parametrize("number, kwargs", [
    ("", {}), ("abc", {}), ("1.", {}), (".5", {}), ("1e3", {}), ("1,5", {}), ("+1", {}),
    (" 1", {}), ("-", {}), ("1.0000000001", {}), ("9223372036854775808", {}), (2**63, {}),
    (Decimal("NaN"), {}), ("1.5", {"subjects": BOOK}), ("1.5", {"is_ordinal": True}),
    (-1, {"is_ordinal": True}), (1, {"is_ordinal": True, "subjects": BOOK}),
    (1, {**A, **G}),
])
def test_invalid(number, kwargs):
    with pytest.raises(ValueError):
        tafqit(number, **kwargs)


def test_float_is_refused():
    with pytest.raises(TypeError):
        anltk.tafqit(3.14)


def test_options_are_independent_values():
    first, second = anltk.TafqitOptions(), anltk.TafqitOptions()
    first.subjects.append("كتاب")
    assert second.subjects == []
    assert anltk.TafqitOptions(subjects=BOOK).subjects == BOOK


def test_use_legal_form_changes_nothing():
    assert tafqit(1234, use_legal_form=True) == tafqit(1234)


def test_another_type_is_not_options():
    with pytest.raises(AttributeError):
        anltk.tafqit(3, object())


def test_an_object_with_the_fields_is_options():
    class Odd:
        is_feminine = True
        use_comma = False
        split_hundred = False
        use_miah = False
        use_billion = False
        has_followup_text = False
        is_accusative = False
        subjects = []
        use_legal_form = False
        is_genitive = False
        is_ordinal = False
        use_point = False

    assert anltk.tafqit(3, Odd()) == anltk.tafqit(3, anltk.TafqitOptions(is_feminine=True))


# The fields of anltk::TafqitOptions in anltk/include/anltk/anltk.hpp, in their order.
OPTIONS = {"is_feminine": True, "use_comma": True, "split_hundred": True,
           "use_miah": True, "use_billion": True, "has_followup_text": True,
           "is_accusative": True, "subjects": BOOK, "use_legal_form": True,
           "is_genitive": True, "is_ordinal": True, "use_point": True}


@pytest.mark.parametrize("name, value", OPTIONS.items())
def test_every_option_is_set_and_read_back(name, value):
    assert getattr(anltk.TafqitOptions(**{name: value}), name) == value


def test_the_options_are_the_fields_of_the_cpp_struct():
    options = anltk.TafqitOptions()
    assert {name for name in dir(options) if not name.startswith("_")} == set(OPTIONS)


def test_the_options_can_be_given_in_field_order():
    assert anltk.TafqitOptions(True).is_feminine is True
    assert anltk.TafqitOptions(False, True, False, False, False, False, False,
                               BOOK).subjects == BOOK
