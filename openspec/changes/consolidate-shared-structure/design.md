# Design

## Context

See `proposal.md` — Why. Constraints that shape the approach:

- `anltk/src/chars.h` and `anltk/src/rules.h` are compiled into both the static library and the
  pybind11 extension. The extension reaches them only because
  `python/anltk_module/CMakeLists.txt` adds `${PROJECT_SOURCE_DIR}/anltk/src` to its include path.
- The character data exists in four places today: `char_maps.h` (`constexpr char_t` constants),
  `anltk.hpp` (77 `is_<NAME>` declarations with **no definitions anywhere** — calling one is a link
  error), `anltk_pybind.cpp` (77 `constants_m.attr` lines) and
  `anltk/constants/constants.py` (77 names in one `from ... import`).
- `TafqitOptions` exists as the C++ struct, a hand-written Python class whose 12 parameters mirror
  the struct, and an 11-entry `kFlags` attribute-name table in `fast.cpp` that `subjects` is
  special-cased beside. The Python class defaults `subjects` to a shared mutable `[]`.
- `anltk.NoiseGenerator` is a Python wrapper class that exists because the pybind binding passed
  `py::arg("n")` with no default while `anltk.hpp` declares `n = 1`.
- Project rules (`AGENTS.md`): text functions read the `str` buffer in `fast.cpp`; a rule is written
  once in `rules.h`; a Python function must not be slower than the built-in doing the same work;
  a bug fix gets a test that fails before the fix.

## Goals / Non-Goals

**Goals:**

- One editable place per fact: a character, a `tafqit` option, a public Python name.
- The shared internal layer has a path that says what it is, and `anltk::detail` means one thing.
- The Python extension keeps the same public surface, signatures, defaults and exception types,
  and does not become slower.

**Non-Goals:**

- Splitting `anltk/anltk.hpp` into per-capability headers, or touching `Harf`/`Kalima`/`Jumla`.
- Removing the never-defined `BUILDING_PYBIND11` guard in `unicode_normalization.cpp`.
- Generating the fast-path entry points from a table (the "traits table" option).
- Any behaviour change other than `is_qamari('ه')`.

## Decisions

### D1. The character constants are written out, and a test holds the two lists together

`anltk/include/anltk/char_maps.h` keeps its `constexpr char_t HAMZA = U'\u0621';` lines, one per
character, with the glyph in a comment. `anltk_pybind.cpp` keeps its
`constants_m.attr("HAMZA") = anltk::HAMZA;` lines. Both are written out by hand.

`python/tests/test_constants.py` reads the `constexpr char_t` lines of `char_maps.h` and checks that
every one of them is an attribute of `anltk.constants` with the same code point, and that the module
holds nothing else. That test is the guard against drift: a character added to one file and not the
other fails the Python test suite.

*Why not an X-macro `.inc` table.* That was the first attempt: one `X(NAME, code)` list expanded
into the constants, the Python attributes and a set of `is_<NAME>` predicates. It removed the
duplicate lines, but it hid the declarations from `grep` and from a reader, and turned "what is
`HAMZA`?" into a question about a macro. Plain declarations with a test that compares them cost one
small duplicate and no cleverness.

*Why the 77 `is_<NAME>` declarations are deleted.* `anltk.hpp` declared `is_HAMZA(char_t c)` and 76
more and defined none of them, so calling one was a link error. They go rather than being generated:
a predicate that asks `c == HAMZA` adds a line per character over the constant it tests.

### D2. `anltk.constants` is the extension submodule

`python/anltk_module/anltk/constants/` (a package whose inner module lists all 77 names) becomes
`python/anltk_module/anltk/constants.py` holding `from .anltk_pybind.constants import *`.
`anltk.constants.X` and `from anltk.constants import X` keep working; the list is gone, and the
values are the ones `anltk_pybind.cpp` copies from the header, which D1 compares.

### D3. Internal headers move into the installed tree

```
anltk/src/chars.h  ->  anltk/include/anltk/detail/chars.h
anltk/src/rules.h  ->  anltk/include/anltk/detail/rules.h
```

Includes become `#include "anltk/detail/chars.h"`; the `anltk/src` include directory is removed
from `python/anltk_module/CMakeLists.txt`. `install(DIRECTORY ../include/anltk ...)` already copies
subdirectories, so the installed package gains `include/anltk/detail/`. The headers get a comment
saying they are shared internals, not supported API.

*Why not an `anltk_internal` interface target.* It would keep the bare `"chars.h"` include, which
reads like a local header, and adds a target name to learn without telling a reader what the file
is. The path already says `detail`.

### D4. `anltk::detail` is reserved for the shared layer

`anltk_string_utils.h` keeps `trim`, `ltrim`, `rtrim` and their ASCII byte test, but the test
moves from `anltk::detail` to `anltk::string_utils_detail`. Pointing those templates at
`detail::is_space` was considered and rejected: it would change what `trim` removes (`U+00A0`,
`U+2000`–`U+200A` and friends) for an utility that tests bytes.

### D5. `TafqitOptions` is a plain Python class, read by name

`anltk/tafqit_options.py` holds the class: one field per `anltk::TafqitOptions` field, in the same
order and with the same defaults, and `subjects` defaults to a fresh `[]` per object. `fast.cpp`'s
`read_tafqit_options` reads the twelve attributes by name, so `tafqit` accepts any object with those
fields, as it did before. `kFlags[]` and `append_utf8` are gone; the field names are interned once
in `load_tafqit_objects` and passed to `read_flag` per field, so the compiler still checks that each
member exists.

*Why not a pybind11 class.* It is the obvious way to bind the C++ struct, and it was built and
measured: `py::class_<anltk::TafqitOptions>` with a twelve-argument `py::init` and `def_readwrite`
per field. Building `TafqitOptions(is_feminine=True)` cost 2.27 µs against 0.48 µs for the plain
class — pybind's dispatcher and twelve argument casters, five times the cost of the object, on a
value a caller builds once per call. Reading the options through `py::cast` was slightly faster than
reading attributes, but not enough to pay for the constructor. The plain class is also the smaller
thing: no binding, no cast, and the reader is the code that was already there, written out per
field instead of through a table.

*What the C++ reader must not do.* Look a field up with `PyObject_GetAttrString`: twelve fresh `str`
per call cost 1.2 µs measured, more than the attribute reads and more than `tafqit` itself. The
names are interned once at module load, which is what `HEAD` did too.

*What this changes for a caller.* Nothing in the signature: `TafqitOptions(is_feminine=True)`,
`TafqitOptions(True)` and a duck-typed object all behave as they did, and a wrong object raises
`AttributeError` as before. Two `TafqitOptions()` no longer share one `subjects` list, which was a
bug: the old default was a single `[]` made at class definition time.

*Not now:* generating the field list, or binding `tafqit` itself with pybind11. `tafqit` accepts
`int`, `str` and `Decimal` and raises `TypeError` for `float`; the current entry point encodes that.

### D6. `fast.cpp` keeps what varies per function, `fast_util` keeps what does not

New `python/anltk_module/anltk/pybind/fast_util.h` (+ `.cpp` for the non-template parts) holding
`Ref`, `parse_args`, `as_str`, `read_chars`, `read_char`, `with_chars`, `Buffer`, `new_str`,
`erase_chars`, `map_chars`, `list_of_slices`, `text_function`, `PythonError` and `guard`, in a named
namespace instead of an anonymous one, since two translation units now share them. `fast.cpp` keeps
the per-kind templates (`remove_function`, `remove_except`, `normalize_function`, `char_function`),
the entry points, the doc strings, `methods[]` and `add_fast_functions`.

Templates stay in the header: `erase_chars` and `map_chars` are instantiated per rule lambda and
must stay inline beside their caller, which is what keeps those functions faster than
`str.replace`. `fast_util.cpp` is added to `python/anltk_module/CMakeLists.txt`.

*Why not a traits table for the entry points.* The rules are lambdas instantiated per loop; a table
of functions would still need one instantiation per function, so only the six-line wrapper per
entry disappears — bought with less inlining certainty and a harder-to-read table, in a change that
must not regress the benchmark.

### D7. Linkage and the unreachable `split` overload

`_has_adjacent_ar_chars` and `_get_indices_if` (`noise.cpp`), `to_vec` and `split_on_impl`
(`preprocessing.cpp`) move into anonymous namespaces; the leading underscores go with them.
`split(string_view_t, char_t, bool)` (`preprocessing.cpp:186`) is deleted: no header declares it and
the declared `string_view_t` overload cannot be called with a character, so no caller can reach it.

### D8. The `qamari_` fix gets a compile-time and a run-time guard

`qamari_` lists `HEH` in place of the repeated `HAH`. A `static_assert` beside the arrays rejects a
duplicate entry, and `anltk/tests/anltk_utils_test.cpp` gains the failing-first case for
`is_qamari(U'ه')`. The Python predicate agrees because it forwards to the C++ one.

## Risks / Trade-offs

- [Two hand-written lists of characters can drift] → `python/tests/test_constants.py` reads
  `char_maps.h` and fails on a missing, extra or different constant; `AGENTS.md` names both files.
- [A hand-written list of option fields can drift from the struct] → the reader names a member per
  field, so a removed member fails to compile; `python/tests/test_tafqit.py` asserts the Python
  field set and sets each field once.
- [Moving `erase_chars`/`map_chars` into a header could change inlining] → they stay templates in
  the header; `python benchmarks/bench.py` runs against the built package and against a build of
  `HEAD` in a scratch worktree.
- [Out-of-line helpers (`as_str`, `read_chars`) become cross-translation-unit calls] → they are the
  error paths and the `str` extraction that every function pays once; the same benchmark decides.
- [Interned option names are module-level state] → they are created in `load_tafqit_objects`, so a
  failed import leaves them null and the module fails to load rather than reading by a null name.
- [Internal headers are installed and can be included by consumers] → the `detail/` path and a
  header comment state they are unsupported; the library already ships `char_maps.h`.
- [A stale installed header set confuses a local build] → `build-install/` holds copies of the old
  headers; the tasks that check the install run `task test:install` fresh.
