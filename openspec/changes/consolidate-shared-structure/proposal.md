# Proposal

## Why

Adding one Arabic character, one option to `tafqit`, or one text function means editing the same
list in three or four places by hand, and the copies have already drifted: `qamari_` holds `HAH`
twice and no `HEH`, so `is_qamari('ه')` is false today. The shared internal layer (`chars.h`,
`rules.h`) has no name — the Python extension reaches it through a hand-written include path, and
`anltk::detail` means two different things depending on which header you read. Every new text
function touches seven files and every new constant touches three, which is the cost this change
removes before more features are added.

## What Changes

- The Arabic character constants stay written out one per line in `char_maps.h`. A new
  `python/tests/test_constants.py` compares them with the `anltk.constants` attributes, so the two
  lists cannot drift apart. The `is_<NAME>` declarations in `anltk.hpp`, declared and defined
  nowhere, are deleted. `qamari_` is corrected on the way: `HEH` instead of a second `HAH`.
- The shared internal layer gets a location and a boundary: `anltk/src/chars.h` and `anltk/src/rules.h`
  move under `anltk/include/anltk/detail/`, the include path hard-coded into
  `python/anltk_module/CMakeLists.txt` goes away, and `anltk::detail` means only that layer.
- The public `anltk_string_utils.h` keeps `trim`, `ltrim` and `rtrim` but its byte-level ASCII space
  test leaves `anltk::detail`, because `anltk::detail::is_space` is the Unicode one the project
  rules point at. **BREAKING** for anything calling `anltk::detail::is_ascii_space`.
- `TafqitOptions` stays a plain Python class, alone in `tafqit_options.py`, and `fast.cpp` reads its
  fields by interned name instead of through the `kFlags[]` table. `subjects` gets a fresh list per
  object, so two options no longer share one. No breaking change to the class.
- `NoiseGenerator` is exported from the extension directly, with the `n = 1` default that the
  pybind binding dropped and the Python wrapper class existed to restore. **BREAKING** for the
  wrapper's identity, not its call signatures.
- The Python package re-exports its names from one list: the `anltk/anltk.py` layer is removed and
  `anltk/__init__.py` imports from the extension. **BREAKING** for `from anltk.anltk import ...`.
- `pybind/fast.cpp` keeps the entry points and the module table; the CPython infrastructure it
  builds on (`Ref`, `parse_args`, `with_chars`, `Buffer`, `erase_chars`, `map_chars`,
  `text_function`, `guard`) moves to its own header and source. No change to what the functions do.
- Symbols that are defined but declared nowhere become internal: the helpers in `noise.cpp` and
  `preprocessing.cpp` move into anonymous namespaces and the undeclared
  `split(string_view_t, char_t, bool)` overload is removed (nothing calls it).

## Capabilities

### New Capabilities

- `character-tables`: the Arabic character set the library exposes — the constants, the qamari and
  shamsi sets, and the Python `constants` namespace — kept in step between the two languages.
- `library-internals`: how the C++ library and the Python bindings share code — the internal header
  layer, what `anltk::detail` means, and which symbols the library is allowed to export.
- `python-bindings`: the surface of the `anltk` Python package — the public name list, the options
  object, the exported classes, and the fast-path functions.

### Modified Capabilities

None. `openspec/specs/` is empty; these three are the first specs in the project.

## Impact

- C++: `anltk/include/anltk/char_maps.h`, `anltk/include/anltk/anltk.hpp`, the moved
  `anltk/include/anltk/detail/{chars,rules}.h`, `anltk/include/anltk/anltk_string_utils.h`,
  `anltk/src/{preprocessing,noise,utils,tokenization,transliteratation}.cpp`.
- Python: `python/anltk_module/anltk/pybind/{fast.cpp,anltk_pybind.cpp}`, the new
  `pybind/fast_util.h` and `pybind/fast_util.cpp`, the new `anltk/tafqit_options.py` and
  `anltk/constants.py`, `anltk/__init__.py`, `anltk/anltk_pybind.pyi`,
  `python/anltk_module/CMakeLists.txt`, and the removed `anltk/anltk.py` and
  `anltk/constants/`.
- Tests: `anltk/tests/anltk_utils_test.cpp` gains the `is_qamari('ه')` case, the new
  `python/tests/test_constants.py` compares the Python constants with `char_maps.h`, and
  `python/tests/test_tafqit.py` covers the option fields.
- Installed headers: two new files under `include/anltk/detail/`. No public declaration is removed
  except `anltk::detail::is_ascii_space`, the undeclared `split` overload, and the 77 `is_<NAME>`
  declarations that never had a definition.
- No new dependencies; `task test`, `task test:asan` and `task py:test` are the gates.
