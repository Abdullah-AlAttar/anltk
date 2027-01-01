# Spec Delta

## Purpose

The Arabic character set the library exposes: the character constants, the qamari and shamsi sets, and the Python `constants` namespace, kept correct in the two languages they are written in.

## ADDED Requirements

### Requirement: The Python constants match the C++ ones

The attributes of `anltk.constants` SHALL have the same names and code points as the `constexpr char_t` constants of `anltk/include/anltk/char_maps.h`, which are written out one per line. A test SHALL compare the two lists, so that one cannot change without the other.

#### Scenario: A constant missing from Python fails the tests
- **WHEN** a character is added to `char_maps.h` and not to the constants of the extension module
- **THEN** the Python test suite fails and names the constant

#### Scenario: The two lists are the same list
- **WHEN** the Python test suite runs
- **THEN** every `constexpr char_t` of `char_maps.h` has an attribute of `anltk.constants` with the same code point, and `anltk.constants` holds no constant that the header does not declare

#### Scenario: The letter lists keep their size
- **WHEN** `HARAKAT`, `ARQAM`, `ALPHABET`, `QAMARI` and `SHAMSI` are read from `anltk.constants`
- **THEN** they have 8, 10, 36, 14 and 14 entries

### Requirement: The moon-letter set contains HEH

`is_qamari` SHALL accept the fourteen moon letters, including `HEH`, and `is_shamsi` SHALL accept the fourteen sun letters. Each set SHALL hold distinct characters and the two sets SHALL NOT overlap.

#### Scenario: HEH is a moon letter
- **WHEN** `is_qamari('ه')` is called
- **THEN** it returns true

#### Scenario: The sun letters are unchanged
- **WHEN** `is_shamsi('ش')` and `is_qamari('و')` are called
- **THEN** both return true

#### Scenario: The moon-letter list has no repeats
- **WHEN** a list of letters in `char_maps.h` holds a character twice
- **THEN** the library does not compile, and the message names the list

### Requirement: Both languages answer the letter tests alike

The C++ predicates and the Python ones SHALL agree for every character: a character SHALL be accepted by exactly one of `is_qamari` and `is_shamsi`, or by neither.

#### Scenario: The two sets are disjoint in both languages
- **WHEN** every letter of `QAMARI` is tested with `anltk.is_qamari` and `anltk.is_shamsi`
- **THEN** the first accepts it and the second does not, and the same holds with the roles swapped for every letter of `SHAMSI`
