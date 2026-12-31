# AGENTS.md

ANLTK is a C++20 library for Arabic text processing, with Python bindings. It is on PyPI as `anltk`.

## Layout

| Path | Contents |
|---|---|
| `anltk/include/anltk/` | Public C++ headers. `anltk.hpp` is the main API. |
| `anltk/src/` | Library sources. `chars.h` and `rules.h` are private. |
| `anltk/tests/` | C++ tests (doctest). `consumer/` and `subproject/` test use of the library. |
| `anltk/bin/`, `anltk/fuzz_test/` | The `corrupt` tool and the fuzz programs. Both are off by default. |
| `python/anltk_module/` | Python package and pybind11 bindings. |
| `python/tests/` | Python tests (pytest). |
| `cmake/` | CPM, and the templates for the installed package. |

## Commands

Run the commands inside `devenv shell`. CMake is the only build system.

```bash
task test           # configure, build, and run the C++ tests
task test:asan      # run the C++ tests with AddressSanitizer and UndefinedBehaviorSanitizer
task test:install   # check the installed CMake and pkg-config package (Linux)
task py:setup       # create .venv, then install the build tools and the package
task py:install     # rebuild the package after a change to C++ or to the bindings
task py:test        # run the Python tests
```

To run one C++ test, use one of these commands:

```bash
ctest --test-dir build -R "Swap adjacent"
build/anltk/tests/anltk_noise_test -tc="Swap adjacent"
```

## Speed

Speed is the reason this library exists. A Python function must not be slower than the Python built-in that does the same work.

- Text functions are in `python/anltk_module/anltk/pybind/fast.cpp`. They read the buffer of the `str` directly. Do not convert the text to UTF-8, and do not add a Python wrapper.
- After a change, run `python benchmarks/bench.py` with the built package, not the released one.
- Compare a new function with the fastest built-in way to do the same work, and give each run new `str` objects. Python caches the UTF-8 form of a `str`, which hides the cost of a conversion.

## Add or change a text function

A function that works on characters has its rule written once, in `anltk/src/rules.h`, or in `chars.h` for a simple character test. The C++ library and the bindings both use the rule. Do not repeat it in either.

| Kind | C++ library loop | Python loop (`fast.cpp`) |
|---|---|---|
| Remove characters | `anltk_erase_if` | `erase_chars` |
| Replace characters | `map_utf8` | `map_chars` |
| Split or group | `rules::split`, `rules::words`, `rules::runs` | the same |
| Drop by the previous character | `rules::fold` | `rules::fold`, or a faster loop with the same rule |

A feature that does real work, such as `tafqit`, is written once in the library. The bindings only convert its arguments and result.

Change these files:

1. `anltk/include/anltk/anltk.hpp`: declare the function.
2. `anltk/src/`: write the rule, and implement the function with it.
3. `python/anltk_module/anltk/pybind/fast.cpp`: bind it. Use `anltk_pybind.cpp` only for a class.
4. `python/anltk_module/anltk/anltk.py`: import it from `anltk_pybind`.
5. `python/anltk_module/anltk/anltk_pybind.pyi`: declare its types.
6. `python/anltk_module/anltk/__init__.py`: export it.
7. `anltk/tests/parity_cases.tsv`: add a case. The C++ and the Python tests both run it.

## C++

- Format C++ with `clang-format` (Google style, see `.clang-format`). The `devenv` shell installs a commit hook that runs it.
- If the hook changes a file, the commit stops. Stage the file again, then commit.
- Only the layout follows the Google guide. Keep the existing `snake_case` names, because the public API uses them.
- Do not give a code point to `std::isspace`. Use `anltk::detail::is_space` from `anltk/src/chars.h`.
- A `string_view` does not own its text. In the bindings, keep the owner alive until the call ends.

## Tests

- For a bug fix, add a test that fails before the fix.
- Add the case to the `anltk_*_test.cpp` file for that subject.
- If you add a test file, add its name to the list in `anltk/tests/CMakeLists.txt`.
- Noise tests check properties, not exact output. Random output differs between standard libraries.
- `tafqit` output is pinned in `python/tests/tafqit_golden.tsv`. After an intended change, regenerate it as `python/tests/tafqit_golden_cases.py` describes, and review the diff.
- Install the package before you run the Python tests. Without it, `import anltk` from the repository root silently imports the C++ `anltk/` folder.

## Build and dependencies

- The versions are in these files:
  - `anltk/CMakeLists.txt`: utfcpp and utf8proc.
  - `anltk/tests/CMakeLists.txt`: doctest.
  - `cmake/CPM.cmake`: CPM.
  - `pyproject.toml`: pybind11, scikit-build-core, and cibuildwheel settings.
  - `.github/workflows/wheels.yml`: cibuildwheel.
- Keep `EXCLUDE_FROM_ALL NO` on utfcpp and utf8proc. Without it, `cmake --install` skips their files.
- In `devenv.nix`, use the devenv `languages.*` modules. Add a package only when no module supplies it.

## Release

1. Change the version in `python/anltk_module/anltk/version.py`. CMake reads it from this file.
2. Use numbers only, for example `1.2.0`. CMake rejects `1.2.0rc1`.
3. Create a GitHub release with the tag `v<version>`.

The `Wheels` workflow then builds the wheels and publishes them to PyPI. It fails if the tag does not match the version. PyPI must trust this publisher: workflow `wheels.yml`, environment `pypi`.

## Git

- Do not commit, push, or open a pull request unless the user asks.
- Do not add `Co-authored-by` lines or other AI attribution.
