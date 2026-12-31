# ANLTK Modernization Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Move ANLTK to CMake only with current dependencies, fix five text-processing defects, and ship 1.1.0 wheels from CI.

**Architecture:** One CMake project builds the static library, tests, tools, and the pybind11 module; scikit-build-core drives it for Python. `devenv.nix` is the NixOS dev shell and also runs Linux CI. All work is on branch `modernize` and ends in one pull request.

**Tech Stack:** C++17, CMake >= 3.21, CPM, utfcpp, utf8proc, doctest, pybind11, scikit-build-core, cibuildwheel, devenv, GitHub Actions.

**Spec:** [2026-12-31-anltk-modernization-design.md](../specs/2026-12-31-anltk-modernization-design.md)

## Global Constraints

- Versions: CPM.cmake 0.43.2, utf8proc 2.12.0, utfcpp 5.0.2, doctest 2.5.3, pybind11 >=3.1.0, scikit-build-core >=1.2.1, cibuildwheel 4.4.0.
- `cmake_minimum_required(VERSION 3.21)`, C++17.
- Package version `1.1.0`, `requires-python = ">=3.11"`, classifiers 3.11 to 3.15.
- Behaviour may differ from 1.0.8 only as the spec's "Behaviour changes" lists, plus Review Focus 2.
- No wheel contains headers or libraries of the C++ dependencies.
- Publishing runs only on a published GitHub release, after every wheel passes its tests. Publish nothing yourself.
- Run all commands inside `devenv shell` (after Task 1).
- Commit after each task (the user asked). Never add a `Co-authored-by` trailer or other AI attribution. Do not push or open a pull request without asking.
- Do not use Gortex.

## Review Focus

1. Noise methods on text with no Arabic letters, or only spaces: returns the input, no out-of-bounds read (Task 8).
2. `replace_str` with an empty key: today it hangs; it must ignore the key (Task 9).
3. Truncated or invalid UTF-8 through the C++ API: throws `utf8::exception`, never hangs or crashes (Task 6).
4. A `find_package(anltk)` consumer that sets no C++ standard: compiles (Task 4).
5. ANLTK added with `add_subdirectory`: no ANLTK tests are built and `anltk::anltk` links (Task 4).

---

### Task 1: devenv shell

**Files:** Create `devenv.nix`, `devenv.yaml`, `.envrc`, `devenv.lock` (generated). Modify `.gitignore`.

**Produces:** `devenv shell -- <cmd>` with cmake, ninja, gcc, task, pkg-config, clang-format, clang-tidy, python 3.14.

- [ ] **Step 1: Write the files**

```nix
# devenv.nix
{ pkgs, ... }:

{
  packages = [
    pkgs.ninja
    pkgs.go-task
  ];

  languages.c.enable = true;
  languages.cplusplus.enable = true;

  languages.python = {
    enable = true;
    package = pkgs.python314;
  };
}
```

```yaml
# devenv.yaml
inputs:
  nixpkgs:
    url: github:cachix/devenv-nixpkgs/rolling
```

```bash
# .envrc
#!/usr/bin/env bash
eval "$(devenv direnvrc)"
use devenv
```

Add to `.gitignore`: `.devenv/`, `.direnv/`, `devenv.local.nix`.

- [ ] **Step 2: Verify that a prebuilt wheel imports**

```bash
devenv shell -- sh -c 'python3 --version && python3 -m venv /tmp/anltk-wheel && /tmp/anltk-wheel/bin/pip -q install anltk==1.0.8 && /tmp/anltk-wheel/bin/python -c "import anltk; print(\"ok\")"'
```
Expected: `Python 3.14.x` then `ok`. If the import fails on `libstdc++.so.6`, add `env.LD_LIBRARY_PATH = lib.makeLibraryPath [ pkgs.stdenv.cc.cc.lib ];` (add `lib` to the arguments) and run again.

- [ ] **Step 3: Commit** `build: add devenv shell`

---

### Task 2: CMake build, pinned dependencies, C++ tests

**Files:**
- Replace: `cmake/CPM.cmake` with `https://github.com/cpm-cmake/CPM.cmake/releases/download/v0.43.2/get_cpm.cmake` (download it, do not retype)
- Modify: `CMakeLists.txt`, `anltk/CMakeLists.txt`, `anltk/src/CMakeLists.txt`, `anltk/tests/CMakeLists.txt`, `taskfile.yml`
- Create: `anltk/bin/CMakeLists.txt`, `anltk/fuzz_test/CMakeLists.txt`
- Rewrite: `anltk/tests/anltk_noise_test.cpp`
- Delete: `anltk/bin/balance_lines.cpp`, `anltk/bin/process_files.cpp`, `anltk/tests/dummy.cpp`, `anltk/tests/utfcpptest.cpp`

**Produces:** targets `anltk` and `anltk::anltk`; options `ANLTK_BUILD_TESTS` (default `${PROJECT_IS_TOP_LEVEL}`), `ANLTK_BUILD_BIN`, `ANLTK_BUILD_FUZZ`, `ANLTK_BUILD_PYTHON` (default OFF); tasks `configure`, `build`, `test`, `test:asan`.

- [ ] **Step 1: Replace the noise test with property tests**

Keep helpers in an anonymous namespace: `kText = "صوت صفير البلبل"` (15 code points, 13 Arabic letters), `u32()`, `sorted()`, `words()`, `without_spaces()`, `is_subsequence()`. All generators call `set_seed(7)`.

| TEST_CASE | Assertions |
|---|---|
| `Same seed, same output` | two generators agree for swap_adjacent, remove, replace, join, swap_words (insert is added in Task 8) |
| `Swap adjacent` | `sorted(out) == sorted(in)`; exactly 2 positions differ and they are adjacent |
| `Insert` | `insert(kText, 2)` has 17 code points; `kText` is a subsequence of it |
| `Remove` | `remove(kText, 3)` has 12 code points and is a subsequence of `kText` |
| `Replace` | `replace(kText, 3)` has 15 code points; at most 3 differ; spaces do not move |
| `Join words` | `join(kText, 1)` has 14, `join(kText, 5)` has 13; `without_spaces` equals that of `kText`; `join("له", 3) == "له"` |
| `Swap words` | `swap(kText, 1)`: `sorted(words(out)) == sorted(words(kText))` and `out != kText`; `swap("له") == "له"` |
| `Too short` | `swap_adjacent("ل") == "ل"`, `swap_adjacent("") == ""` |

- [ ] **Step 2: Write the CMake files**

- Top level: read the version from `python/anltk_module/anltk/version.py` with `file(STRINGS ... REGEX "__version__")`; `project(anltk VERSION ${ANLTK_VERSION} LANGUAGES C CXX)`; default `CMAKE_BUILD_TYPE` to `Release` only when top-level and single-config; call `enable_testing()` **here** (today's missing call is why `ctest` finds nothing). Remove CPMLicenses.
- Dependencies: use the long `CPMAddPackage(NAME ... GITHUB_REPOSITORY ... VERSION ...)` form. For utfcpp and utf8proc add `EXCLUDE_FROM_ALL NO`: the short `gh:` form excludes them, and their install rules (needed in Task 4) are then skipped. Build utf8proc static (`set(BUILD_SHARED_LIBS OFF)` in that scope). doctest gets `OPTIONS "DOCTEST_NO_INSTALL ON"`, only when tests are on.
- Library: `STATIC`, `target_compile_features(PUBLIC cxx_std_17)`, `PUBLIC utf8cpp::utf8cpp`, `PRIVATE utf8proc::utf8proc`, `BUILD_INTERFACE`/`INSTALL_INTERFACE` include dirs, `POSITION_INDEPENDENT_CODE ON`, `CXX_VISIBILITY_PRESET hidden`. Under `if(MSVC)` (not `WIN32`): PUBLIC `/utf-8` and `UTF_CPP_CPLUSPLUS=201703L`.
- Tests: the 11 `anltk_*_test.cpp` files, each with `doctest_main.cpp`, registered with `doctest_discover_tests`.
- `bin`: executable `corrupt`. `fuzz_test`: `remove_diac_fuzz`, `split_fuzz`, no `add_test`.
- Taskfile: `configure` = `cmake -B build -G Ninja`; `build` = `cmake --build build`; `test` = configure, build, `ctest --test-dir build --output-on-failure`; `test:asan` = the same in `build-asan` with `-DCMAKE_BUILD_TYPE=RelWithDebInfo` and `CFLAGS`, `CXXFLAGS`, `LDFLAGS` = `-fsanitize=address,undefined -fno-sanitize-recover=all`.

- [ ] **Step 3: Verify on a clean tree**

```bash
rm -rf build && cmake -B build && cmake --build build && ctest --test-dir build --output-on-failure
task test:asan
cmake -B build-tools -DANLTK_BUILD_BIN=ON -DANLTK_BUILD_FUZZ=ON -DANLTK_BUILD_TESTS=OFF && cmake --build build-tools
```
Expected: `100% tests passed` twice; `corrupt` and both fuzz programs link. The sources are already known to compile against the new dependency versions with GCC.

- [ ] **Step 4: Commit** `build: move C++ build to CMake with current dependencies`

---

### Task 3: Python package on scikit-build-core

**Files:**
- Modify: `pyproject.toml`, `CMakeLists.txt`, `python/anltk_module/anltk/version.py` (`"1.1.0"`), `taskfile.yml`, `.gitignore`, `anltk/.gitignore`
- Create: `python/anltk_module/CMakeLists.txt`, `python/tests/test_anltk.py`
- Delete: every `meson.build`, `meson_options.txt`, `subprojects/`, `anltk/third_party/`, `setup.py.old`, `MANIFEST.in.old`, `requirements.txt`, `docker/`, `anltk/README.md`, `python/README.md`, `python/anltk_module/anltk/tests/`

**Consumes:** `anltk::anltk`, `ANLTK_BUILD_PYTHON`. **Produces:** `pip install .`; tasks `py:setup`, `py:test`.

- [ ] **Step 1: Move the Python tests**

Move `python/anltk_module/anltk/tests/utils_tests.py` to `python/tests/test_anltk.py`, drop the commented block and `# %%` markers, and replace `test_noise` with:

```python
TEXT = "صوت صفير البلبل"
METHODS = ["swap_adjacent_chars", "remove_random_chars", "replace_random_chars",
           "join_random_words", "swap_random_words"]


def noise(method, *args, seed=3):
    gen = anltk.NoiseGenerator()
    gen.set_seed(seed)
    return getattr(gen, method)(TEXT, *args)


@pytest.mark.parametrize("method", METHODS)
def test_noise_same_seed_same_output(method):
    assert noise(method) == noise(method)


def test_noise_changes_what_it_says():
    assert len(noise("insert_random_chars", 2)) == len(TEXT) + 2
    assert len(noise("remove_random_chars", 3)) == len(TEXT) - 3
    assert len(noise("join_random_words", 1)) == len(TEXT) - 1
    assert sorted(noise("swap_random_words", 1).split()) == sorted(TEXT.split())
    assert sorted(noise("swap_adjacent_chars")) == sorted(TEXT)
```

- [ ] **Step 2: Switch the build backend**

```toml
[build-system]
requires = ["scikit-build-core>=1.2.1", "pybind11>=3.1.0"]
build-backend = "scikit_build_core.build"

[[tool.dynamic-metadata]]
provider = "scikit_build_core.metadata.regex"
field = "version"
input = "python/anltk_module/anltk/version.py"

[tool.scikit-build]
minimum-version = "build-system.requires"
wheel.packages = ["python/anltk_module/anltk"]
wheel.exclude = ["anltk/pybind/**"]
install.components = ["python"]
cmake.define = { ANLTK_BUILD_PYTHON = "ON", ANLTK_BUILD_TESTS = "OFF" }
```
Remove `[tool.meson-python*]`; update `requires-python` and classifiers.

`python/anltk_module/CMakeLists.txt`: `set(PYBIND11_FINDPYTHON ON)`, `find_package(pybind11 CONFIG REQUIRED)`, `pybind11_add_module(anltk_pybind anltk/pybind/anltk_pybind.cpp)`, link `anltk::anltk`, `install(TARGETS anltk_pybind LIBRARY DESTINATION anltk COMPONENT python)`.

- [ ] **Step 3: Update the taskfile**

`py:deps` installs `pip scikit-build-core pybind11 build pytest`. `py:test` runs `.venv/bin/pytest python/tests -q` (not `python -m pytest`, which puts the repo's C++ `anltk/` directory on `sys.path`). `py:wheel:clean` and `clean` drop the Meson paths and add `build-*`.

- [ ] **Step 4: Delete the Meson files and dead files; drop the `subprojects` rules from both `.gitignore` files**

- [ ] **Step 5: Verify**

```bash
rm -rf .venv && task py:setup && task py:test
rm -rf dist && .venv/bin/python -m build      # sdist, then wheel from the sdist
python3 -m zipfile -l dist/*.whl
.venv/bin/pip install --force-reinstall dist/*.whl && .venv/bin/python -c 'import anltk; print(anltk.__version__, sorted(n for n in dir(anltk) if not n.startswith("_")))'
```
Expected: tests pass; the wheel holds only `anltk/{__init__,anltk,version}.py`, `anltk/constants/{__init__,constants}.py`, `anltk/anltk_pybind.*.so`, and `anltk-1.1.0.dist-info/`; the name list contains every name imported in `__init__.py` plus `constants`.

- [ ] **Step 6: Commit** `build: build the Python package with scikit-build-core`

---

### Task 4: Install and CMake package

**Files:**
- Create: `cmake/anltkConfig.cmake.in`, `cmake/anltk.pc.in`, `anltk/tests/consumer/{CMakeLists.txt,main.cpp}`, `anltk/tests/subproject/CMakeLists.txt`
- Modify: `anltk/src/CMakeLists.txt`, `taskfile.yml`

**Produces:** `find_package(anltk 1.1 CONFIG)` giving `anltk::anltk`; task `test:install`.

- [ ] **Step 1: Write the consumer and subproject tests**

```cpp
// consumer/main.cpp: anltk_algorithm.h needs utfcpp headers, normalize_unicode needs utf8proc
#include <anltk/anltk.hpp>
#include <anltk/anltk_algorithm.h>

int main()
{
	const auto out = anltk::normalize_unicode(anltk::remove_tashkeel("بَسْمِ"), anltk::NormalizeMode::NFC);
	return out == "بسم" ? 0 : 1;
}
```

`consumer/CMakeLists.txt`: `project(anltk_consumer LANGUAGES CXX)`, `find_package(anltk 1.1 REQUIRED CONFIG)`, executable `consumer`, `enable_testing()`, `add_test(NAME consumer COMMAND consumer)`. Set **no** `CMAKE_CXX_STANDARD`.

`subproject/CMakeLists.txt`: `add_subdirectory(../../.. anltk)`, then `if(TARGET anltk_noise_test) message(FATAL_ERROR "ANLTK tests must be off in a subproject") endif()`, and the same executable and test from `../consumer/main.cpp`.

- [ ] **Step 2: Add task `test:install` and see it fail**

```bash
rm -rf build-install
cmake -S . -B build-install -G Ninja -DANLTK_BUILD_TESTS=OFF -DCMAKE_INSTALL_PREFIX="$PWD/build-install/stage"
cmake --build build-install && cmake --install build-install
cmake -S anltk/tests/consumer -B build-install/consumer -DCMAKE_PREFIX_PATH="$PWD/build-install/stage"
cmake --build build-install/consumer && ctest --test-dir build-install/consumer --output-on-failure
PKG_CONFIG_PATH="$PWD/build-install/stage/lib/pkgconfig" sh -c 'g++ -std=c++17 anltk/tests/consumer/main.cpp $(pkg-config --cflags --libs anltk) -o build-install/pc-consumer' && build-install/pc-consumer
cmake -S anltk/tests/subproject -B build-install/subproject && cmake --build build-install/subproject && ctest --test-dir build-install/subproject --output-on-failure
```
Expected now: FAIL at the consumer configure, `anltkConfig.cmake` not found. The prefix is set at configure time because utf8proc's `.pc` file records it then.

- [ ] **Step 3: Add the install rules**

Install target `anltk` in export `anltkTargets` (namespace `anltk::`, `${CMAKE_INSTALL_LIBDIR}/cmake/anltk`), the whole `include/anltk` directory, a config file that calls `find_dependency(utf8cpp)` and `find_dependency(utf8proc)`, a `SameMajorVersion` version file, and `anltk.pc` with `prefix=${pcfiledir}/../..`, `Requires: libutf8proc`, `Libs: -L${libdir} -lanltk`, `Cflags: -I${includedir} -I${includedir}/utf8cpp`.

- [ ] **Step 4: Run** `task test:install`. Expected: all three consumers exit 0.
- [ ] **Step 5: Commit** `build: install a usable CMake and pkg-config package`

---

### Task 5: Unicode whitespace

**Files:**
- Create: `anltk/src/chars.h` (private, not installed)
- Modify: `anltk/src/{tokenization,preprocessing,noise}.cpp`, `anltk/include/anltk/anltk_string_utils.h`
- Test: `anltk/tests/anltk_preprocessor_test.cpp`

**Produces:** `bool anltk::detail::is_space(anltk::char_t c)`, true exactly for U+0009–000D, 0020, 0085, 00A0, 1680, 2000–200A, 2028, 2029, 202F, 205F, 3000.

- [ ] **Step 1: Write the failing test**

```cpp
TEST_CASE("Only Unicode White_Space counts as a space")
{
	using V = std::vector<std::string>;
	for (const std::string s : { "نعم، لا", "a\u200Bb", "a\u200Cb", "a\u200Db" })
		CHECK(anltk::fold_white_spaces(s) == s);
	CHECK(anltk::fold_white_spaces("a\u00A0\u3000b\t\n c") == "a b c");
	CHECK(anltk::tokenize_words("نعم ، لا") == V{ "نعم", "،", "لا" });
	CHECK(anltk::tokenize_words("a\u00A0b") == V{ "a", "b" });

	anltk::NoiseGenerator gen;
	CHECK(gen.join_random_words("صوت\u00A0صفير", 1) == "صوتصفير");
	CHECK(gen.join_random_words("نعم، لا", 5) == "نعم،لا");
}
```

- [ ] **Step 2: Run** `task test`. Expected: this case FAILS.
- [ ] **Step 3: Implement** `is_space` and use it in `tokenize_words`, `fold_white_spaces`, `join_random_words`. In `split_on_impl` and the trim helpers only make `std::isspace` safe: call it only for values whose unsigned form is < 128. In `remove_non_alphanumeric_and_tashkeel`, use `anltk::is_digit` instead of `std::isdigit`.
- [ ] **Step 4: Run** `task test`. Expected: PASS.
- [ ] **Step 5: Commit** `fix: use Unicode White_Space for spaces`

---

### Task 6: Tokenizers keep every character

**Files:** Modify `anltk/src/tokenization.cpp`, `anltk/include/anltk/anltk_algorithm.h`. Test `anltk/tests/anltk_tokenizer_test.cpp`.

**Consumes:** `detail::is_space`. Public signatures do not change.

- [ ] **Step 1: Write the tests**

```cpp
TEST_CASE("No character is lost or returned as whitespace")
{
	using V = std::vector<std::string>;
	CHECK(anltk::tokenize_words("و") == V{ "و" });
	CHECK(anltk::tokenize_words("بسم الله .") == V{ "بسم", "الله", "." });
	CHECK(anltk::tokenize_words("سلام\n") == V{ "سلام" });
	CHECK(anltk::tokenize_words(" \n\t") == V{});

	using P = std::vector<std::pair<int, std::string>>;
	const auto alpha = [](char32_t c) { return anltk::is_arabic_alpha(c); };
	CHECK(anltk::tokenize_if("ب", { alpha }) == P{ { 0, "ب" } });
	CHECK(anltk::tokenize_if("بسم .", { alpha }) == P{ { 0, "بسم" }, { -1, " ." } });
}

TEST_CASE("Invalid UTF-8 throws")
{
	CHECK_THROWS_AS((void)anltk::tokenize_words("\xD8"), utf8::exception);
	CHECK_THROWS_AS((void)anltk::tokenize_if("a\xD8", { [](char32_t) { return true; } }), utf8::exception);
}
```

- [ ] **Step 2: Run** `task test`. Expected: the first case FAILS; the second already passes and guards the rewrite.
- [ ] **Step 3: Rewrite both functions** with `utf8::peek_next` look-ahead and delete the then unused `parse_sequence`. Keep today's grouping:
  - `tokenize_words`: skip spaces. A token starting with an Arabic letter, tashkeel, or tatweel continues over those three. Any other token continues while the next character is neither an Arabic letter nor a space.
  - `tokenize_if`: a token starting with a character matched by function *i* (first match) continues while function *i* matches; an unmatched token continues while no function matches. Empty input and empty `funcs` behave as today.
- [ ] **Step 4: Run** `task test`. Expected: PASS, including the existing tokenizer cases unchanged.
- [ ] **Step 5: Commit** `fix: keep every character when tokenizing`

---

### Task 7: `normalize_to_teh` looks past marks

**Files:** Modify `anltk/src/preprocessing.cpp`. Test `anltk/tests/anltk_preprocessor_test.cpp`.

- [ ] **Step 1: Write the failing test**

```cpp
TEST_CASE("Teh normalization looks past marks")
{
	CHECK(anltk::normalize_to_teh("هِيَ") == "هِيَ");
	CHECK(anltk::normalize_to_teh("هـي") == "هـي");
	CHECK(anltk::normalize_to_teh("هٰذا") == "هٰذا");
	CHECK(anltk::normalize_to_teh("الشفاه") == "الشفاة");
	CHECK(anltk::normalize_to_teh("مشرقهً تهيم") == "مشرقةً تهيم");
}
```

- [ ] **Step 2: Run** `task test`. Expected: FAIL.
- [ ] **Step 3: Implement.** After a ه, advance a copy of the iterator past `is_tashkeel`, `is_small`, and `TATWEEL`. Convert only at the end of the text or when the next character is not `is_arabic_alpha`.
- [ ] **Step 4: Run** `task test`. Expected: PASS.
- [ ] **Step 5: Commit** `fix: only convert a word-final heh to teh marbuta`

---

### Task 8: `insert_random_chars` follows the seed and stays in bounds

**Files:** Modify `anltk/src/noise.cpp`. Test `anltk/tests/anltk_noise_test.cpp`, `python/tests/test_anltk.py`.

- [ ] **Step 1: Write the failing tests**

```cpp
TEST_CASE("Insertion follows the seed and stays in bounds")
{
	anltk::NoiseGenerator a, b;
	a.set_seed(7);
	b.set_seed(7);
	CHECK(a.insert_random_chars(kText, 4) == b.insert_random_chars(kText, 4));
	CHECK(u32(a.insert_random_chars("اب", 50)).size() == 4);
}

TEST_CASE("Text without Arabic letters is returned unchanged")
{
	anltk::NoiseGenerator g;
	for (const std::string s : { "", "   ", "abc 123" })
	{
		CHECK(g.insert_random_chars(s, 3) == s);
		CHECK(g.swap_adjacent_chars(s, 3) == s);
		CHECK(g.remove_random_chars(s, 3) == s);
		CHECK(g.replace_random_chars(s, 3) == s);
	}
	CHECK(g.join_random_words("abc", 3) == "abc");
	CHECK(g.swap_random_words("abc", 3) == "abc");
}
```
Add `"insert_random_chars"` to `METHODS` in the Python test.

- [ ] **Step 2: Run** `task test:asan`. Expected: FAIL (different outputs, heap-buffer-overflow).
- [ ] **Step 3: Implement.** Bound the insertion count by `std::min(n, indices.size())` and replace `std::rand()` with `gen()`.
- [ ] **Step 4: Run** `task test`, `task test:asan`, `task py:install py:test`. Expected: PASS.
- [ ] **Step 5: Commit** `fix: seed and bound insert_random_chars`

---

### Task 9: `replace_str`

**Files:** Modify `python/anltk_module/anltk/pybind/anltk_pybind.cpp`, `anltk/src/preprocessing.cpp`. Test `python/tests/test_anltk.py`, `anltk/tests/anltk_preprocessor_test.cpp`.

- [ ] **Step 1: Write the failing tests**

```python
def test_replace_str():
    assert anltk.replace_str("abc abc", {"a": "X"}) == "Xbc Xbc"
    assert anltk.replace_str("abc abc", {"a": "X", "b": "Y"}) == "XYc XYc"
    assert anltk.replace_str("abc", {"": "x"}) == "abc"
```
In the C++ `Replace` case add: `CHECK(anltk::replace_str("abc", { { "", "x" } }) == "abc");`

- [ ] **Step 2: Run** `timeout 60 task py:test` and `cmake --build build && ctest --test-dir build --timeout 10`. Expected: wrong output or a hang in Python; the C++ case times out.
- [ ] **Step 3: Implement.** In the binding, keep a `std::map<std::string, std::string>` alive for the whole call and build the `string_view` map from its elements. In `replace_inplace`, return at once when `search` is empty.
- [ ] **Step 4: Run** `task test`, `task py:install py:test`. Expected: PASS.
- [ ] **Step 5: Commit** `fix: replace_str reads freed memory and hangs on an empty key`

---

### Task 10: CI workflow

**Files:** Create `.github/workflows/ci.yml`. Delete `.github/workflows/c-cpp.yml`.

**Consumes:** tasks `test`, `test:asan`, `test:install`, `py:setup`, `py:test`.

- [ ] **Step 1: Write `ci.yml`** (name `CI`; on push and pull request to `master`)

```yaml
jobs:
  linux:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v7
      - uses: cachix/install-nix-action@v32
      - uses: cachix/cachix-action@v18
        with:
          name: devenv
      - name: Install devenv
        run: nix profile add nixpkgs#devenv
      - run: devenv shell -- task test
      - run: devenv shell -- task test:asan
      - run: devenv shell -- task test:install
      - run: devenv shell -- task py:setup
      - run: devenv shell -- task py:test

  native:
    strategy:
      fail-fast: false
      matrix:
        os: [windows-latest, macos-latest]
    runs-on: ${{ matrix.os }}
    steps:
      - uses: actions/checkout@v7
      - uses: actions/setup-python@v7
        with:
          python-version: "3.x"
      - run: cmake -B build
      - run: cmake --build build --config Release --parallel
      - run: ctest --test-dir build -C Release --output-on-failure
      - run: cmake --install build --config Release --prefix stage
      - run: cmake -S anltk/tests/consumer -B build-consumer -DCMAKE_PREFIX_PATH="${{ github.workspace }}/stage"
      - run: cmake --build build-consumer --config Release
      - run: ctest --test-dir build-consumer -C Release --output-on-failure
      - run: python -m pip install . pytest
      - run: pytest python/tests
```

- [ ] **Step 2: Verify** `nix run nixpkgs#actionlint -- .github/workflows/ci.yml`. Expected: no output.
- [ ] **Step 3: Commit** `ci: test with devenv on Linux and natively on Windows and macOS`

---

### Task 11: Wheels and publishing

**Files:** Modify `pyproject.toml`, `.github/workflows/wheels.yml`.

- [ ] **Step 1: Configure cibuildwheel in `pyproject.toml`**

```toml
[tool.cibuildwheel]
build = ["cp311-*", "cp312-*", "cp313-*", "cp314-*", "cp315-*"]
skip = ["*-musllinux_*"]
archs = "auto64"
test-requires = ["pytest"]
test-command = "pytest {project}/python/tests"
```

- [ ] **Step 2: Rewrite `wheels.yml`**

Same triggers as today. No `CIBW_*` variables. Actions: checkout@v7, setup-python@v7, upload-artifact@v7, download-artifact@v8.

- `sdist` (ubuntu-latest): `pipx run build --sdist`, `pipx run twine check dist/*`, upload artifact `sdist`.
- `wheels`, `fail-fast: false`, matrix `[ubuntu-latest, ubuntu-26.04-arm, macos-latest, macos-26-intel, windows-latest]`: `python -m pip install cibuildwheel==4.4.0`, `python -m cibuildwheel --output-dir wheelhouse`, check with a `python` step that no wheel member ends in `.h`, `.hpp`, `.a`, or `.lib`, upload `wheels-${{ matrix.os }}`.
- `publish`: `if: github.event_name == 'release'`, `needs: [sdist, wheels]`, `environment: pypi`, `permissions: { id-token: write }`. Steps in this order: checkout; fail unless `$GITHUB_REF_NAME` equals `v` + the version in `version.py`; download all artifacts into `dist` with `merge-multiple: true`; `pypa/gh-action-pypi-publish@release/v1`. No token.

- [ ] **Step 3: Verify** (no container runtime is needed)

```bash
nix run nixpkgs#actionlint -- .github/workflows/wheels.yml
python3 -m venv /tmp/cibw && /tmp/cibw/bin/pip -q install cibuildwheel==4.4.0 && /tmp/cibw/bin/cibuildwheel --print-build-identifiers --platform linux
```
Expected: no actionlint output; exactly `cp311` to `cp315` `-manylinux_x86_64`.

- [ ] **Step 4: Commit** `ci: build 3.11-3.15 wheels and publish with trusted publishing`

---

### Task 12: README, behaviour check, pull request

**Files:** Modify `README.md`.

- [ ] **Step 1: Update `README.md`:** replace the Building section (devenv shell, the three CMake commands, taskfile tasks, `find_package(anltk)` use), list the dependency versions, C++17, Python 3.11 to 3.15.

- [ ] **Step 2: Compare with 1.0.8.** Create `/tmp/anltk-diff/dump.py`. It prints one JSON line `[function, arguments, result or exception type name]` for:
  - Inputs: `""`, `" "`, `"و"`, `"بسم الله"`, `"بسم الله ."`, `"بِسْمِ اللَّهِ الرَّحْمٰنِ"`, `"نعم ، لا"`, `"نعم، لا"`, `"هِيَ الشفاه"`, `"سلام\n"`, `"a\u00a0b\u3000c"`, `"a\u200cb"`, `"ال3 بسم الله!! ي الرح3من"`, `"Abc 123 ١٢٣"`, `"آأإةىئؤ ـــ"`.
  - Every text function in `__init__.py` on every input, with default options; all four `transliterate` mappings; the `is_*` predicates on every distinct character; `tafqit` on `0, 1, 2, 11, 100, 2020, -110500, 15000120, 10**12` with default and feminine options.
  - Callbacks: `is_arabic_alpha` for `tokenize_if`, `remove_if`, `replace_if`; equality for `fold_if`. Maps: `{"ا": "أ", "ل": "ر"}`.
  - `NoiseGenerator` is excluded.

```bash
python3 -m venv /tmp/anltk-diff/old && /tmp/anltk-diff/old/bin/pip -q install anltk==1.0.8
python3 -m venv /tmp/anltk-diff/new && /tmp/anltk-diff/new/bin/pip -q install .
for v in old new; do /tmp/anltk-diff/$v/bin/python /tmp/anltk-diff/dump.py > /tmp/anltk-diff/$v.jsonl; done
diff /tmp/anltk-diff/old.jsonl /tmp/anltk-diff/new.jsonl
```
Expected: differences only in `tokenize_words`, `tokenize_if`, `fold_white_spaces`, `normalize_to_teh`, `replace_str`, each explained by a spec behaviour change. Anything else: stop and fix it.

- [ ] **Step 3: Final local check**

```bash
rm -rf build* && cmake -B build && cmake --build build && ctest --test-dir build
task test:asan test:install py:setup py:test
git grep -il meson -- . ':!docs/superpowers'
```
Expected: all pass; `git grep` prints nothing.

- [ ] **Step 4: Commit** `docs: update README for CMake and devenv`, then push `modernize` and open a pull request against `master`. State the behaviour changes and the two owner steps (register the PyPI trusted publisher for repository `Abdullah-AlAttar/anltk`, workflow `wheels.yml`, environment `pypi`; publish release `v1.1.0`).
- [ ] **Step 5: Watch** `gh pr checks --watch`. Expected: all jobs pass and `publish` is skipped. The last CI runs in this repo failed with no jobs ("workflow file issue"); if that recurs, read the message with `gh run view <id>` and report it.
