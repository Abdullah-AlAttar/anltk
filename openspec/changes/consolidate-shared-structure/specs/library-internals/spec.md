# Spec Delta

## Purpose

How the C++ library and the Python bindings share code: the internal header layer, the meaning of the `anltk::detail` namespace, and which symbols the library may export.

## ADDED Requirements

### Requirement: Shared internal headers have a named location

Headers that the C++ library and the Python bindings both include SHALL live under `include/anltk/detail/` in the installed tree. A consumer of those headers SHALL reach them through the package include path, not by adding the library's source directory to its own include path.

#### Scenario: The bindings need no private include path
- **WHEN** the Python extension target is configured
- **THEN** it compiles against the shared internal headers without an include directory that points into `anltk/src`

#### Scenario: The internal headers install beside the public ones
- **WHEN** the library is installed
- **THEN** `include/anltk/detail/` is present beside the public headers

### Requirement: anltk::detail names only the shared internal layer

The `anltk::detail` namespace SHALL hold only the facilities shared between the library and its bindings. A public header SHALL NOT add members to it; a public header that needs a helper SHALL give it a namespace of its own.

#### Scenario: The string utilities keep their behaviour and lose their detail member
- **WHEN** `anltk::trim`, `anltk::ltrim` and `anltk::rtrim` are called on a string
- **THEN** they trim ASCII white space as before, and their space test is not reachable as `anltk::detail::is_ascii_space`

#### Scenario: One whitespace predicate is the library's
- **WHEN** a contributor looks for the whitespace predicate to use on a code point
- **THEN** there is exactly one in `anltk::detail`, and it is the Unicode `White_Space` one

### Requirement: The library exports only declared symbols

A function or object defined in the library's sources SHALL either be declared in a header of the library — a public one under `anltk/include/`, or an internal one under `anltk/src/` — or have internal linkage.

#### Scenario: Helper functions are not exported
- **WHEN** the static library's symbols are listed
- **THEN** every `anltk::` symbol with external linkage is declared in a library header, and the helpers of the noise and preprocessing sources are internal

#### Scenario: The undeclared split overload is gone
- **WHEN** the `split` overloads are enumerated
- **THEN** only those declared in `anltk/anltk.hpp` are defined
