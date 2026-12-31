# tafqit rewrite

Design, 2026-12-31. `tafqit` writes a number in Arabic words. This rewrites it and adds
ordinals and decimals, for ANLTK 1.2.0.

## Intent

The owner wants to rewrite `tafqit` and improve it. The current code is a line-by-line port that
is wrong for negative numbers and for some noun phrases, and a second older function,
`tafqeet`, has wrong ordinals. Assumption: the result should be wording that is correct enough
for official written text.

## Goals

1. Correct Modern Standard Arabic for cardinals, ordinals, and decimals.
2. One engine. `tafqeet` is replaced.
3. Adding tashkeel or case endings later changes only the step that writes the words.
4. Python calls that work today keep working.

## Non-goals

Tashkeel or case-ending output now. Currency amounts. Words back to numbers. Dates. Other
languages. Following or porting any external library.

## Must not happen

- Correct output changes without being listed under "Changes to current output".
- A `float` loses precision silently.
- A request the grammar rules below do not cover returns made-up wording. It raises an error.

## Constraints

- C++20, no new dependencies, `clang-format` Google style, existing `snake_case` names.
- Starts after 1.1.0 is released.

## Approaches

| Approach | Trade-off |
|---|---|
| A. Plain grammar functions that build strings (was recommended) | Least code. Full tashkeel later touches every function. |
| **B. Words with grammar tags, then a writer (chosen by the owner)** | More code and abstraction now. Tashkeel and case endings later change only the writer. |
| Fix the current code in place | Ruled out: a rewrite was asked for, and its shared, changing word tables cause bugs. |

## Design

### Engine

Three parts:

1. **Grammar** turns a number and options into a list of words. Each word names what it is
   (unit, ten, hundred, scale, the caller's noun, a fixed word such as `سالب` or `من`) and its
   grammar: gender, case, form (indefinite, before a noun, definite), and whether `و` joins it.
   It holds no spelling.
2. **Lexicon** maps a word plus its grammar to a spelling.
3. **Writer** joins the spellings. Spelling options (`use_miah`, `split_hundred`,
   `use_billion`, `use_comma`) act only here and in the lexicon.

Work on an unsigned magnitude plus a sign. Do not slice the number as text.

### API

```cpp
struct TafqitOptions { /* today's fields, plus: */ bool is_genitive = false;
                       bool is_ordinal = false; bool use_point = false; };
std::string tafqit(long long number, TafqitOptions opts = {});
std::string tafqit(std::string_view decimal, TafqitOptions opts = {});
```

`tafqeet` is removed; `tafqit` with `is_ordinal` covers it (owner's decision, no wrapper).
Python: `tafqit(num, opts)` accepts `int`, `str`, or `Decimal`. `TafqitOptions` gains
`is_genitive`, `is_ordinal`, and `use_point`. A `float` raises `TypeError`. Invalid input or an
unsupported combination raises `ValueError` (`std::invalid_argument` in C++).

`use_legal_form` stays so that callers do not break, but it no longer has any effect: its
wording is now the default.

### Case

| Case | Option | Dual and sound plural | Tanween alif | 21 | 1000 |
|---|---|---|---|---|---|
| Nominative | none | ان، ون | no | واحد وعشرون | ألف |
| Accusative | `is_accusative` | ين | yes | واحدًا وعشرين | ألفًا |
| Genitive | `is_genitive` | ين | no | واحد وعشرين | ألف |

Both options together are an error. The alif is added where Arabic spelling requires it, never
to a word in construct or ending in ة. No other diacritics are added.

### The counted noun

The caller passes the same four forms as today, in the nominative, plus the accusative singular:
singular, dual, plural, accusative singular. The case option picks and derives:

| Position | Nominative | Accusative | Genitive |
|---|---|---|---|
| 1 | كتاب واحد | كتابًا واحدًا | كتاب واحد |
| 2 | كتابان اثنان | كتابين اثنين | كتابين اثنين |
| 3 to 10, after `مائة` or a scale word | plural or singular, unchanged by case | | |
| 11 to 99 | the accusative singular, always | | |

The accusative and genitive dual is the given dual with a final ان replaced by ين.

### Cardinals

Current output stays, except for the changes below.

#### Changes to current output

One rule covers changes 2 to 4: a word directly before the word it counts (the noun, a scale
word, or `مائة`) takes the construct form. A dual drops its ن, a scale word drops its tanween,
and `ثمان` becomes `ثماني`.

| # | Case | Today | New |
|---|---|---|---|
| 1 | Negative numbers, full 64-bit range | `-5` → `سالب ` | `سالب خمسة` |
| 2 | Dual before the noun | `مائتان كتاب`, `ألفان كتاب`, `مليونان كتاب` | `مائتا كتاب`, `ألفا كتاب`, `مليونا كتاب` |
| 2 | Same, accusative and genitive | `مائتين كتاب`, `ألفين كتاب` | `مائتي كتاب`, `ألفي كتاب` |
| 3 | Scale word before the noun | `أحد عشر ألفًا كتاب`, `أحد عشر مليونًا كتاب` | `أحد عشر ألف كتاب`, `أحد عشر مليون كتاب` |
| 4 | Eight before a feminine noun, follow-up text, or a split `مائة` | `ثمان بنات`, `ثمان مائة` | `ثماني بنات`, `ثماني مائة` |
| 5 | Feminine eighteen, always | `ثمان عشرة` | `ثماني عشرة` |
| 6 | `is_accusative` adds the alif; `is_genitive` gives today's accusative output | `واحد وعشرين`, `ألف` | `واحدًا وعشرين`, `ألفًا` |
| 7 | A scale group of 100 or more ending in 01 or 02 names its scale word twice | `مائة وألف`, `مائة وألفان` | `مائة ألف وألف`, `مائة ألف وألفان` |
| 8 | The same for the noun, when the whole number ends so | `مائة وكتاب واحد`, `ألف وكتابان اثنان` | `مائة كتاب وكتاب`, `ألف كتاب وكتابان` |
| 9 | `has_followup_text`: a 200 that is not next to the text keeps its ن | `مائتا وواحد` | `مائتان وواحد` |

Only the word next to the counted word changes: 2200 gives `ألفان ومائتا كتاب`.

### Ordinals

`is_ordinal = true`. Always with `ال`. `is_feminine` sets the gender.

| Number | Masculine | Feminine |
|---|---|---|
| 0 | الصفر | الصفر |
| 1 | الأول | الأولى |
| 3 | الثالث | الثالثة |
| 11 | الحادي عشر | الحادية عشرة |
| 20 | العشرون | العشرون |
| 21 | الحادي والعشرون | الحادية والعشرون |
| 100, 200, 300 | المائة، المائتان، الثلاثمائة | same |
| 101 | الحادي بعد المائة | الحادية بعد المائة |
| 121 | الحادي والعشرون بعد المائة | الحادية والعشرون بعد المائة |
| 201 | الحادي بعد المائتين | الحادية بعد المائتين |
| 1000, 2000, 3000 | الألف، الألفان، ثلاثة الآلاف | same |
| 1005 | الخامس بعد الألف | الخامسة بعد الألف |
| 11000 | الأحد عشر ألفًا | same |
| 100000, 200000 | مائة الألف، مائتا الألف | same |

Rules:

- Below 100, use the ordinal words.
- A multiple of 100 is the cardinal made definite. In a construct pair `ال` goes on the last
  word (`ثلاثة الآلاف`). Otherwise it goes on the number words (`الأحد عشر ألفًا`).
- Any other number is *ordinal of the last two digits* + `بعد` + *the rest*, with the rest in
  the genitive.
- The case option applies. Spelling options and `use_legal_form` apply to the cardinal part.
  `has_followup_text` has no effect. The same holds for decimals.

A negative ordinal, an ordinal of a decimal, and an ordinal with a noun are errors.

### Decimals

Input text: optional `-`, digits, then optionally `.` or `٫` and 1 to 9 digits. ASCII and
Arabic-Indic digits are accepted. Anything else is an error.

| Input | Fraction form (default) | `use_point` |
|---|---|---|
| 3.14 | ثلاثة وأربعة عشر من مائة | ثلاثة فاصلة أربعة عشر |
| 2.5 | اثنان وخمسة من عشرة | اثنان فاصلة خمسة |
| 0.05 | خمسة من مائة | صفر فاصلة صفر خمسة |
| 3.50 | ثلاثة وخمسون من مائة | ثلاثة فاصلة خمسون |
| 3.00 | ثلاثة | ثلاثة |
| -0.5 | سالب خمسة من عشرة | سالب صفر فاصلة خمسة |

- The fraction is read as written, so trailing zeros count (3.50).
- Denominators: `عشرة`, `مائة`, `ألف`, `عشرة آلاف`, `مائة ألف`, `مليون`, `عشرة ملايين`,
  `مائة مليون`, `مليار`.
- `is_feminine` applies to the whole-number part only. The fraction stays masculine.
- A decimal with a noun is an error.

## Tests

- **Before any change**, save current output to a committed file: 0 to 1100 and the numbers
  around every power of ten up to 10^18, each with no options, each single option, and with a
  masculine and a feminine noun. A test compares against this file. The rewrite may edit only
  lines explained by the changes table. Genitive lines are compared with today's
  `is_accusative` output.
- A one-time comparison with 1.1.0 over at least one million random numbers.
- Every example in this document is a test.

## Left to the builder

Type and file names, how the lexicon is stored, and test layout.

## Done when

All tests pass on the three CI platforms, the comparison shows only the listed changes,
`tafqeet` is gone, and README and `Features.md` describe ordinals and decimals.

## Please check the Arabic

These are choices where more than one form is in use:

1. 101st: `الحادي بعد المائة`. Alternatives: `الأول بعد المائة`, `المائة والأول`.
2. 121st: `الحادي والعشرون بعد المائة`. Alternative: `المائة والحادي والعشرون`.
3. 3000th: `ثلاثة الآلاف`. Alternative, common today: `الثلاثة آلاف`.
4. 3.50: `خمسون من مائة`. Alternative: `خمسة من عشرة`.
