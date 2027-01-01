# Spec Delta

## Purpose

The public surface of the `anltk` Python package: the list of names it re-exports, the `tafqit` options object, the classes it exports, and the fast-path text functions.

## ADDED Requirements

### Requirement: One runtime list decides the public names

The `anltk` package root SHALL be the only place that lists which names the package re-exports at runtime. Every public name SHALL be reachable from the package root without an intermediate re-export module.

#### Scenario: A new function is exported by one edit
- **WHEN** a function is added to the extension module
- **THEN** making it public is a single edit to the package root, and no other module in the package lists it

#### Scenario: No intermediate module exists
- **WHEN** `anltk` is imported
- **THEN** every documented name resolves from the package root, and `anltk.anltk` is not a module

### Requirement: The options object is the options struct in Python

`anltk.TafqitOptions` SHALL be a plain Python class in `tafqit_options.py` whose fields have the names and the order of the `anltk::TafqitOptions` fields in `anltk.hpp`, and the bindings SHALL read it by those names. A test SHALL compare the field list with the one the C++ struct has.

#### Scenario: Options are set by field name
- **WHEN** `TafqitOptions(is_feminine=True, subjects=['كتاب', 'كتابان', 'كتب', 'كتابًا'])` is constructed
- **THEN** each field reads back the value given and `tafqit` accepts the object

#### Scenario: Options are set in field order
- **WHEN** `TafqitOptions(True)` is constructed
- **THEN** `is_feminine` is true

#### Scenario: Every field of the struct is here
- **WHEN** the Python test suite runs
- **THEN** the fields of `TafqitOptions` are exactly the fields of the C++ struct, and each one reads back what was set

#### Scenario: Each instance owns its subjects
- **WHEN** two `TafqitOptions()` objects are created and a subject is appended to one of them
- **THEN** the other still has an empty `subjects` list

#### Scenario: An option with no effect is still accepted
- **WHEN** `use_legal_form` is set to true
- **THEN** construction succeeds and `tafqit` returns the same words as without it

#### Scenario: Another object with those fields is accepted
- **WHEN** `tafqit(n, other)` is called with an object that has the option fields
- **THEN** the call uses them, and an object without them raises `AttributeError`

### Requirement: Exported classes carry their defaults

`anltk.NoiseGenerator` SHALL be the extension class itself, and a method whose count has a default in the C++ library SHALL have the same default in Python.

#### Scenario: The count defaults to one
- **WHEN** `anltk.NoiseGenerator().swap_adjacent_chars(text)` is called without a count
- **THEN** the call behaves as with `n=1`

#### Scenario: A seed makes the output reproducible
- **WHEN** `set_seed` is called before each of two calls with the same input and count
- **THEN** both calls return the same text

### Requirement: Text functions keep their signatures and their speed

Each text function SHALL keep its documented Python name, its positional and keyword arguments with their defaults, SHALL raise the same Python exception type for the same bad input, and SHALL NOT be slower than the Python built-in that does the same work.

#### Scenario: Keyword arguments are accepted
- **WHEN** `split(text, delimeters=' ', keep_delimeters=True)` is called
- **THEN** it is accepted and returns what the positional call returns

#### Scenario: Errors keep their types
- **WHEN** a text function is given a non-text value, a multi-character string where it wants one character, or a `float` to `tafqit`
- **THEN** it raises `TypeError`, `ValueError` and `TypeError` respectively

#### Scenario: The benchmark does not regress
- **WHEN** `python benchmarks/bench.py` runs against the built package
- **THEN** no text function is slower than the built-in it is compared with

#### Scenario: An options object stays cheap
- **WHEN** `TafqitOptions(is_feminine=True)` is built and passed to `tafqit`, and the pair is timed against a plain Python object of the same fields
- **THEN** building the options costs one Python object and reading them costs no allocation per field
