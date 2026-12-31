# ANLTK modernization

Design, 2026-12-31. ANLTK is a C++ library for Arabic text processing with Python bindings,
published on PyPI as `anltk`.

## Intent

The repo has not been touched since November 2025 and needs an update. The owner asked for one
build system (CMake only) and newer dependencies, and then accepted the other four items below.
Assumption: the work ends in a release that users can install.

## Goals

1. CMake is the only build system.
2. Dependencies are current.
3. The tests are trustworthy and all of them run in CI.
4. The text-processing bugs listed under "Behaviour changes" are fixed.
5. New wheels, Python 3.11 to 3.15, publishing from CI.
6. Dead files and the two command-line tools that need Taskflow are deleted.
7. A `devenv.nix` dev shell, because the owner works on NixOS.

## Non-goals

- New features, new API, or performance work.
- Changes to the grammar of `tafqit` or `tafqeet`.
- Free-threaded, musllinux, 32-bit, or Windows ARM64 wheels.
- nanobind, Conan, vcpkg, reformatting, or a rewrite of the `Jumla` classes.
- Known problems that stay as they are: `tafqit(-2**63)` returns wrong words,
  `is_valid_kalima` skips the last group of three harakat, `TafqitOptions()` is a shared default
  argument, and C++ `split_on` reads out of bounds on empty input.

## Must not happen

- Output that differs from 1.0.8 in a way that "Behaviour changes" does not list.
- A wheel that contains headers or libraries of the C++ dependencies.
- A publish step that runs before every wheel has passed its tests.

## Approaches

| Approach | Trade-off |
|---|---|
| A. In stages, one commit per stage (was recommended) | A failure points to one stage. New wheels come last. |
| **B. One big change (chosen by the owner)** | Less bookkeeping. A failure can come from the build, a dependency, or a fix, and review is harder. |
| C. Release the fixes and wheels on Meson first, then migrate | Users benefit sooner. The wheel builds are set up twice. |

The work is delivered as one pull request. To make failures traceable despite that, compare the
new behaviour with the released package at the end (see "Differential check").

## Current state

- **Meson** (used by CI and the Python package) builds. Its 10 ANLTK test suites pass, also
  under ASan and UBSan.
- **CMake** fails to configure on CMake 4 because utf8proc 2.7.0 is too old. With
  `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` it builds, but `ctest` at the top level finds no tests.
  It has no Python module, and `anltk/bin` and `anltk/fuzz_test` have no `CMakeLists.txt`.
- **Noise tests** fail in C++ (1 case) and Python (`test_noise`) on GCC 16. They expect exact
  random output. The other 11 Python tests pass. CI runs no Python tests.
- **PyPI 1.0.8** has x86_64 wheels only and no source package.
- **NixOS:** `import anltk` from the PyPI wheel fails with `libstdc++.so.6: cannot open shared
  object file`. It works when `libstdc++` is on `LD_LIBRARY_PATH`. Source builds work as they
  are. The repo has no Nix files.
- **CI** uses the retired `macos-13` runner.
- **Install** with Meson ships only `anltk.hpp`, which includes headers that are not installed.
  It also ships `anltk.pc`.

## Design

### Build

- `cmake_minimum_required(VERSION 3.21)` and C++17, as in Meson and the README
  (CMake currently says 20).
- Static library `anltk`, with alias `anltk::anltk`, position independent.
- Options: `ANLTK_BUILD_TESTS` (on when ANLTK is the top-level project), `ANLTK_BUILD_BIN` (off),
  `ANLTK_BUILD_FUZZ` (off), `ANLTK_BUILD_PYTHON` (off; the Python package build turns it on).
- Default build type `Release` when the user sets none.
- Keep the MSVC flags `/utf-8` and `UTF_CPP_CPLUSPLUS`.
- These three commands on a fresh clone build and run every C++ test:
  `cmake -B build`, `cmake --build build`, `ctest --test-dir build`.
- `corrupt` builds under `ANLTK_BUILD_BIN`.
- The fuzz programs build under `ANLTK_BUILD_FUZZ`. They read stdin and are not registered
  as tests.

### Dependencies

Fetch with CPM, which the project already uses. Pin each version.

| Dependency | Now (CMake / Meson) | Target |
|---|---|---|
| CPM.cmake | 0.35.6 | 0.43.2 |
| utf8proc | 2.7.0 / 2.10.0 | 2.12.0 |
| utfcpp | 3.2.1 / 4.0.8 | 5.0.2 |
| doctest | 2.4.7 / 2.4.6 | 2.5.3 |
| pybind11 | from pip, >=3.0.0 | >=3.1.0 |
| scikit-build-core | not used | >=1.2.1 |
| cibuildwheel | not pinned | 4.4.0 |

Remove CPMLicenses, Taskflow, and argparse. Nothing uses them after this change.
If utfcpp 5 needs more than small source changes, ask the owner before pinning an older version.

### Install

`cmake --install` installs the static library, **all** public headers, a CMake package
(`find_package(anltk)` then link `anltk::anltk`), and `anltk.pc`. The dependencies that a user
of the static library needs are installed with it and resolved by the package files.
A small consumer project in CI proves that this works.

### Python package

- Build backend: scikit-build-core.
- The version stays in `python/anltk_module/anltk/version.py` and becomes `1.1.0`.
  CMake reads it from there.
- `requires-python = ">=3.11"`, with classifiers for 3.11 to 3.15.
- Every name that `import anltk` exports today is still exported.
- The wheel contains `__init__.py`, `anltk.py`, `version.py`, `constants/`, and the compiled
  module. It contains no tests and no binding source (1.0.8 ships the tests).
- Publish a source package as well. Building it needs network access to fetch the C++
  dependencies.

### Behaviour changes

These are the only allowed differences from 1.0.8.

1. **Whitespace.** Today a code point is cut to one byte before `isspace`, so unrelated
   characters count as spaces. Use one `is_space(char32_t)` that follows the Unicode
   `White_Space` property, in `tokenize_words`, `fold_white_spaces`, and `join_random_words`.
   - No longer spaces: Arabic comma U+060C, U+0609 to U+060D, U+0620, ZWSP, ZWNJ, ZWJ.
   - Now spaces: no-break space and the other Unicode spaces.
   - `fold_white_spaces("نعم، لا")` keeps the comma.
   - `split_on` and the trim helpers work on single bytes or generic characters. Only make
     their `isspace` calls safe for non-ASCII values.
   - `remove_non_alphanumeric_and_tashkeel` uses `anltk::is_digit` instead of `std::isdigit`.
     No visible change.
2. **Lost characters.** `tokenize_words` puts every non-space character in exactly one token.
   `tokenize_if` puts every character in exactly one token. This includes a last or only one.
   - `tokenize_words("و")` returns `["و"]` (today `[]`).
   - `tokenize_words("بسم الله .")` ends with `"."`.
   - `tokenize_if("ب", [is_arabic_alpha])` returns `[(0, "ب")]` (today `[]`).
   - `tokenize_words` returns no whitespace token: `"سلام\n"` gives `["سلام"]`
     (today `["سلام", "\n"]`).
3. **`normalize_to_teh`** changes ه to ة only at the end of a word. Look past all Arabic
   combining marks (tashkeel, small marks, maddah, Quranic annotation marks) and tatweel after
   the ه. Convert only if what follows is the end of the text or is not an Arabic letter.
   - `"هِيَ"` stays unchanged (today `"ةِيَ"`).
   - `"الشفاه"` still becomes `"الشفاة"`.
4. **`insert_random_chars`** uses the generator that `set_seed` controls. When `n` is larger
   than the number of Arabic letters, it inserts once after each letter and does not read out
   of bounds.
5. **Python `replace_str`** returns correct results. Today the binding stores `string_view`s of
   strings that die on each loop step, so it reads freed memory:
   `replace_str("abc abc", {"a": "X"})` returned `"pbc pbc"`. It must return `"Xbc Xbc"`.
   Only a Python test can catch this.

### Tests

- Every fix gets a test that fails before the fix.
- Noise tests check properties (what changed and how many times) and that the same seed gives
  the same output within one build. Identical output across platforms is not promised, because
  `std::shuffle` differs between standard libraries.
- Python tests move to `python/tests/` and run with pytest.
- One CI job runs the C++ tests under ASan and UBSan.

**Differential check.** Run the released `anltk==1.0.8` and the final build over the same varied
corpus (vocalized and plain Arabic, punctuation, Latin text, digits, Unicode spaces, single
characters, empty input) and save the output of every exported text function. Explain each
difference by one of the five changes above. This is a one-time check, not a committed test.

### CI and release

- `ci.yml` replaces `c-cpp.yml`. It runs on pull requests and pushes to `master`.
  - **Linux, inside devenv:** C++ build and tests, the sanitizer job, the install consumer
    project, and Python install and pytest. Set up with `cachix/install-nix-action`,
    `cachix/cachix-action` (cache `devenv`), and `nix profile add nixpkgs#devenv`. Run commands as
    `devenv shell -- task ...`, so CI and local use the same taskfile commands.
  - **Windows and macOS, on standard runners:** C++ build and tests, Python install and pytest,
    and the install consumer project.
  - Wheels are never built in the Nix shell: they would link to `/nix/store` and not install
    elsewhere.
- `wheels.yml`: CPython 3.11 to 3.15 for Linux x86_64 and aarch64 (manylinux), macOS arm64 and
  x86_64, and Windows x86_64. pytest runs inside each built wheel. No runner that is retired.
- Publishing: on a published GitHub release, after all wheel and source jobs pass, upload with
  PyPI Trusted Publishing. No API token. Fail if the release tag does not match `v<version>`.
- Use the current major versions of the GitHub actions.
- **The owner does by hand:** register the trusted publisher on PyPI (project `anltk`, owner
  `Abdullah-AlAttar`, repository `anltk`, workflow `wheels.yml`, environment `pypi`), and create
  the `v1.1.0` release. The work itself publishes nothing.

### Dev shell

- Add `devenv.nix`, `devenv.yaml` (input `github:cachix/devenv-nixpkgs/rolling`), the generated
  `devenv.lock`, and `.envrc` for direnv. Ignore `.devenv/`, `.direnv/`, and `devenv.local.nix`.
- The shell uses devenv's language modules: `languages.c` and `languages.cplusplus` (GCC, CMake,
  `pkg-config`, `clang-format`, `clang-tidy`, language server, debugger) and `languages.python`
  with Python 3.14. Only tools with no module (Ninja, go-task) are listed in `packages`.
- `languages.python` adds `libstdc++` to the library path of its Python, so prebuilt wheels
  import.
- The taskfile stays the one place for commands, including the creation of `.venv`. It works
  inside and outside the shell. devenv does not manage a second venv.
- CPM fetches the C++ dependencies inside the shell too, so Nix and CI use the same versions.
- Linux CI runs inside the shell (see "CI and release"). Windows and macOS CI and the wheel
  builds do not use Nix. This also proves that the project builds without it.

### Cleanup

Delete:

- All `meson.build` files, `meson_options.txt`, `subprojects/`.
- `setup.py.old`, `MANIFEST.in.old`, `requirements.txt`, `docker/`.
- `anltk/third_party/` (MemMap is unused; argparse served only a deleted tool).
- `anltk/bin/balance_lines.cpp`, `anltk/bin/process_files.cpp`.
- The scratch programs `anltk/tests/dummy.cpp`, `anltk/tests/utfcpptest.cpp`, and
  `python/anltk_module/anltk/tests/dummy.py`.
- `anltk/README.md` (Meson commands only) and `python/README.md` (empty).

Update `README.md`, `taskfile.yml` (keep the task names, run CMake), `.gitignore`, and
`anltk/.gitignore`.

## Left to the builder

CMake file layout, how to implement `is_space` and the tokenizer fix, test names, CI job layout,
and runner labels.

## Done when

- The three CMake commands above pass on a fresh clone with CMake 4.
- `pip install .` and pytest pass.
- Inside `devenv shell` on NixOS, the CMake commands and the taskfile's Python setup pass, and
  `anltk==1.0.8` installed from PyPI into a fresh venv imports.
- CI and wheel workflows are green on the pull request, with publishing skipped.
- The wheel contents match the list above.
- The differential check shows only the five behaviour changes.
- Apart from this design, nothing refers to Meson.
