# Tasks

## 1. Character tables

- [x] 1.1 Keep the `constexpr char_t` constants written out in `anltk/include/anltk/char_maps.h` and add `python/tests/test_constants.py`, which reads them from the header and compares them with `anltk.constants`. Verify the test passes and reads 77 constants plus the five letter lists.
- [x] 1.2 Delete the 77 `is_<NAME>` declarations, and the `FUNC_DECL`/`LIFT_DECL` macros that made them, from `anltk/include/anltk/anltk.hpp`: none of them had a definition anywhere. Verify `task test` is green and no reference remains.
- [x] 1.3 Correct `qamari_` so the repeated `HAH` is `HEH`, add a `constexpr all_distinct` helper with a `static_assert` per letter list beside the arrays, and add the case `is_qamari(U'ه')` to `anltk/tests/anltk_utils_test.cpp`. Verify the new case fails before the fix, a duplicate in the list stops the build, and `task test` is green after it.
- [x] 1.4 Replace the `python/anltk_module/anltk/constants/` package with `constants.py` holding one star-import from the extension submodule. Verify `anltk.constants.HEH == 'ه'` after `task py:install` and `task py:test` is green.
- [x] 1.5 Assert in `test_constants.py` that the moon and sun lists are disjoint under both `anltk.is_qamari` and `anltk.is_shamsi`, and that `anltk.constants` holds exactly the constants of the header plus the five lists. Verify `task py:test`.
- [x] 1.6 Record in `AGENTS.md` that a character is added to `char_maps.h` and `anltk_pybind.cpp`, with the test keeping the two equal; verify both paths exist.

## 2. Internal header layer

- [x] 2.1 Move `anltk/src/chars.h` and `anltk/src/rules.h` to `anltk/include/anltk/detail/`, update every include to `"anltk/detail/..."`, and drop the `anltk/src` include directory from `python/anltk_module/CMakeLists.txt`. Verify `task test` and `task py:install` build from a clean configure.
- [x] 2.2 Move the whitespace helper in `anltk/include/anltk/anltk_string_utils.h` out of `anltk::detail` into its own namespace, leaving `trim`/`ltrim`/`rtrim` behaviour unchanged. Verify `task test` (including `anltk_string_utils_test` and the tokenizer cases that trim) is green and `anltk::detail::is_ascii_space` no longer exists.
- [x] 2.3 Give the helpers in `anltk/src/noise.cpp` and `anltk/src/preprocessing.cpp` internal linkage (dropping the leading underscores) and delete the undeclared `split(string_view_t, char_t, bool)` overload. Verify `task test` and `task test:asan` are green, and `nm -C build/anltk/src/libanltk.a | grep ' T anltk::'` lists only names declared in a library header (`anltk/include/` or `anltk/src/`).
- [x] 2.4 Update the `AGENTS.md` reference to `anltk/src/chars.h` to the new path and state that `anltk::detail` is the shared internal layer; verify the documented path exists.

## 3. `TafqitOptions` read by name

- [x] 3.1 Move the Python `TafqitOptions` class into `python/anltk_module/anltk/tafqit_options.py`: one field per `anltk::TafqitOptions` field, in the same order, with `subjects` defaulting to a fresh `[]` per object. Verify `task py:test` is green.
- [x] 3.2 Rewrite the reader in `fast.cpp` to name each field: intern the twelve names once in `load_tafqit_objects`, read each with `read_flag(object, name, options.field)`, read `subjects` in `read_subjects`; drop `kFlags[]`, `read_options` and `append_utf8`. Verify `task py:test` (golden included) and that `anltk.tafqit(3, object())` raises `AttributeError` as it did.
- [x] 3.3 Keep `TafqitOptions` out of `anltk_pybind.cpp` — no pybind class, no `read_tafqit_options` there — and have the stub import the class from `.tafqit_options`. Verify `task py:install` and `task py:test`.
- [x] 3.4 Extend `python/tests/test_tafqit.py`: every field reads back what was set, the field set is the struct's, positional order works, two objects do not share `subjects`, `use_legal_form` changes nothing, a duck-typed object is accepted and another object raises `AttributeError`. Verify `task py:test` is green.
- [x] 3.5 Measure the options path against a build of `HEAD` in a scratch worktree: `TafqitOptions(is_feminine=True)` (0.52 µs against 0.48), `tafqit(n)` (0.0016 s both), `tafqit(n, opts)` reused (0.0035 against 0.0036 s) and per call (0.0063 against 0.0064 s). Verify each is within noise of `HEAD`.

## 4. One public name list

- [x] 4.1 Add the missing `n = 1` defaults to the `NoiseGenerator` bindings in `anltk_pybind.cpp` and export the extension class in place of the Python wrapper class; verify `anltk.NoiseGenerator().swap_adjacent_chars('abc')` returns a result without a count and `task py:test` is green.
- [x] 4.2 Point `python/anltk_module/anltk/__init__.py` at the extension module, add `is_valid_kalima` to the exported names, delete `anltk/anltk.py`, and adjust `anltk_pybind.pyi` to match. Verify `python -c "import anltk; anltk.remove_tashkeel"` works, `import anltk.anltk` raises `ModuleNotFoundError`, and `task py:test` is green.
- [x] 4.3 Rewrite the "Change these files" list in `AGENTS.md` for a new text function: no `anltk.py` step, and the name list in `__init__.py` named as the one place a function is made public. Verify each file the list names exists.

## 5. `fast.cpp` split

- [x] 5.1 Record a baseline: `task py:install` then `python benchmarks/bench.py`, saving the numbers outside the repository for comparison.
- [x] 5.2 Move `Ref`, `parse_args`, `as_str`, `read_chars`, `read_char`, `with_chars`, `Buffer`, `new_str`, `erase_chars`, `map_chars`, `list_of_slices`, `text_function`, `PythonError` and `guard` into `python/anltk_module/anltk/pybind/fast_util.h` (and `.cpp` for the non-template parts), add the source to `python/anltk_module/CMakeLists.txt`, and leave `fast.cpp` with the entry points, docs and `methods[]`. Verify `task py:install` and `task py:test` are green with no test edited.
- [x] 5.3 Re-run `python benchmarks/bench.py` against the built package and compare with the 5.1 baseline; verify no text function got slower and that each is still no slower than the built-in it is compared with.
- [x] 5.4 Compare against `HEAD` rather than an earlier run of the working tree: build `HEAD` in a `git worktree` with its own venv and run `benchmarks/bench.py` in both, interleaved, three rounds. Verify the two overlap on every row, and that a scratch `tafqit`/options measurement agrees; remove the worktree and venv afterwards.

## 6. Integration checks

- [x] 6.1 Run `task test`, `task test:asan` and `task test:install`; verify all green, including the installed package picking up `include/anltk/detail/`.
- [x] 6.2 Run `task py:setup`, `task py:install` and `task py:test` from a clean `.venv`; verify all green.
- [x] 6.3 Confirm the documented Python error types survive the move: `remove_tashkeel(1)` raises `TypeError`, `is_tashkeel('ab')` raises `ValueError`, `tafqit(1.5)` raises `TypeError`, and `split('a b', delimeters=' ', keep_delimeters=True)` returns what the positional call returns.
- [x] 6.4 Run `openspec validate consolidate-shared-structure --strict`; verify the change validates.

## Workflow follow-up

- Review the diff for stray build artefacts under `build-install/` and `.devenv/`, which hold copies of the old headers.
- Archive the change once the review is done.
- Note the breaking items (the `split` overload, `anltk::detail::is_ascii_space`, `anltk.anltk`, the `TafqitOptions` and `NoiseGenerator` types) in the release that carries this, and bump `python/anltk_module/anltk/version.py` as the release process describes.
