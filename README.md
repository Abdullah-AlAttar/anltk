![CI](https://github.com/Abdullah-AlAttar/anltk/actions/workflows/ci.yml/badge.svg)
![Wheels](https://github.com/Abdullah-AlAttar/anltk/actions/workflows/wheels.yml/badge.svg)
[![PyPI version](https://badge.fury.io/py/anltk.svg)](https://badge.fury.io/py/anltk)
[![License](https://img.shields.io/badge/License-Boost_1.0-lightblue.svg)](https://www.boost.org/LICENSE_1_0.txt)
[![Downloads](https://static.pepy.tech/personalized-badge/anltk?period=total&units=international_system&left_color=blue&right_color=orange&left_text=Downloads)](https://pepy.tech/project/anltk)

# ANLTK: Arabic Natural Language Toolkit

**ANLTK processes Arabic text in C++, and speed is the reason it exists.** In the benchmarks below it is 1.6 to 62 times faster than PyArabic, CAMeL Tools and plain Python. It cleans and normalizes text, splits it into words, transliterates to and from Buckwalter, writes numbers in Arabic words, and adds noise to text for training data.

## Speed

Seconds to process the same input, one line or number per call. Lower is better.

| Operation | ANLTK | PyArabic | CAMeL Tools | Plain Python | ANLTK is faster than the next best by |
|---|---:|---:|---:|---:|---:|
| Remove diacritics | **0.021** | 0.316 | 0.530 | 0.544 (`str.translate`) | 15x |
| Remove tatweel | **0.014** | 0.022 | | 0.022 (`str.replace`) | 1.6x |
| Arabic to Buckwalter | **0.033** | 1.737 | 1.669 | 0.711 (`str.translate`) | 22x |
| Split into words | **0.116** | 1.690 | 7.234 | 0.436 (`re.findall`) | 3.7x |
| Numbers to words | **0.011** | 0.069 | | | 6.4x |

- **Input:** 100,000 lines (1.5 million words, 12 million characters) made by shuffling the words of a few sample sentences, and 20,000 random numbers below one billion.
- **Setup:** AMD Ryzen 9 3900X, Python 3.14, ANLTK 1.2.1, PyArabic 0.6.15, CAMeL Tools 1.6.0. Each time is the best of five runs, and each run gets new string objects.
- **Same output:** in every text row, all libraries returned identical results on this input.
- **Splitting words:** the libraries can differ on other text. ANLTK splits a word at the superscript alef `ٰ` and the alef wasla `ٱ`.
- **Numbers to words:** this row compares speed only, because the wording differs for 97% of the numbers. For 1934, ANLTK writes `ألف وتسعمائة وأربعة وثلاثون` and PyArabic writes `ألف و تسعمئة و أربع و ثلاثون`.

ANLTK is fast because its functions work directly on the memory of the Python string, without converting it to UTF-8 and back. A call that changes nothing returns the string it was given.

To get that speed, pass whole strings to ANLTK:

- `remove_if`, `replace_if`, `fold_if` and `tokenize_if` call your Python function for every character. On a line of about 110 characters, `remove_if` takes about 8 µs and `remove_tashkeel` about 0.2 µs.
- `split` and a `replace_str` with one key are not faster than `str.split` and `str.replace`.
- A check such as `is_tashkeel(c)` costs one Python call for each character. It is not faster than `c in some_string`.

To run the benchmarks on your machine, on the generated input or on your own UTF-8 text file:

```bash
pip install anltk pyarabic
python benchmarks/bench.py
python benchmarks/bench.py --corpus your_text.txt
```

The script also measures CAMeL Tools if it is installed. Only its text utilities are needed, so you can skip its large dependencies:

```bash
pip install --no-deps camel-tools
pip install numpy pyrsistent cachetools six emoji regex
```

## Install

```bash
pip install anltk
```

Prebuilt wheels cover Python 3.11 to 3.15 on Linux with glibc (x86_64, aarch64), macOS (arm64, x86_64) and Windows (x86_64). On other platforms, pip builds from source, which needs a C++20 compiler, CMake and network access.

## Quick start

```python
import anltk

text = "فَرَاشَةٌ مُلَوَّنَةٌ تَطِيْرُ في البُسْتَانِ، حُلْوَةٌ مُهَنْدَمَةٌ."

anltk.remove_tashkeel(text)
# 'فراشة ملونة تطير في البستان، حلوة مهندمة.'

anltk.tokenize_words(text)
# ['فَرَاشَةٌ', 'مُلَوَّنَةٌ', 'تَطِيْرُ', 'في', 'البُسْتَانِ', '،', 'حُلْوَةٌ', 'مُهَنْدَمَةٌ', '.']

anltk.transliterate("أبجد هوز", anltk.AR2BW)
# '>bjd hwz'

anltk.tafqit(15000120)
# 'خمسة عشر مليونًا ومائة وعشرون'

anltk.tafqit(121, anltk.TafqitOptions(is_ordinal=True))
# 'الحادي والعشرون بعد المائة'
```

## Features

| Area | Functions |
|---|---|
| Cleaning | `remove_tashkeel`, `remove_small`, `remove_kasheeda`, `remove_non_alpha` and variants, `remove_if`, `fold_white_spaces` |
| Normalizing | `normalize_hamzat`, `normalize_to_teh`, `normalize_to_heh`, `duplicate_shadda_letter` |
| Splitting | `tokenize_words`, `tokenize_if`, `split` |
| Transliteration | `transliterate`: Buckwalter and safe Buckwalter, both directions |
| Numbers in words | `tafqit`: cardinals, ordinals, decimals, counted nouns, grammatical case |
| Replacing | `replace`, `replace_str`, `replace_if`, `fold_if` |
| Character checks | `is_tashkeel`, `is_arabic_alpha`, `is_shamsi` and others |
| Noise for training data | `NoiseGenerator` |

[Features.md](Features.md) describes each function with examples.

## Use from C++

```cpp
#include <anltk/anltk.hpp>
#include <iostream>

int main() {
  std::cout << anltk::transliterate("أبجد هوز", anltk::CharMapping::AR2BW) << '\n';
  // >bjd hwz
  std::cout << anltk::remove_tashkeel("فَرَاشَةٌ مُلَوَّنَةٌ") << '\n';
  // فراشة ملونة
  std::cout << anltk::tafqit(15000120) << '\n';
  // خمسة عشر مليونًا ومائة وعشرون

  anltk::TafqitOptions opts;
  opts.is_ordinal = true;
  std::cout << anltk::tafqit(121, opts) << '\n';
  // الحادي والعشرون بعد المائة
}
```

Add ANLTK to a CMake project with [CPM](https://github.com/cpm-cmake/CPM.cmake):

```cmake
CPMAddPackage("gh:Abdullah-AlAttar/anltk@1.2.1")
target_link_libraries(your_app PRIVATE anltk::anltk)
```

Or install it and use `find_package`, with `CMAKE_PREFIX_PATH` set to the install folder:

```bash
cmake -B build -DCMAKE_INSTALL_PREFIX=/path/to/anltk
cmake --build build
cmake --install build
```

```cmake
find_package(anltk CONFIG REQUIRED)
target_link_libraries(your_app PRIVATE anltk::anltk)
```

The install also provides a `pkg-config` file, `anltk.pc`.

## Build from source

You need a C++20 compiler, CMake 3.21 or newer and, for the Python bindings, Python 3.11 or newer. CMake downloads [utfcpp](https://github.com/nemtrif/utfcpp) and [utf8proc](https://github.com/JuliaStrings/utf8proc), and [doctest](https://github.com/doctest/doctest) for the tests.

```bash
git clone https://github.com/Abdullah-AlAttar/anltk.git
cd anltk

cmake -B build
cmake --build build
ctest --test-dir build
```

On Windows, add `--config Release` to the build command and `-C Release` to `ctest`.

| CMake option | Default | Builds |
|---|---|---|
| `ANLTK_BUILD_TESTS` | `ON` when ANLTK is the top project | The C++ tests |
| `ANLTK_BUILD_BIN` | `OFF` | The `corrupt` tool |
| `ANLTK_BUILD_FUZZ` | `OFF` | The fuzz programs |

For the Python bindings:

```bash
python3 -m venv .venv
.venv/bin/pip install . pytest
.venv/bin/pytest python/tests
```

## Development

[devenv](https://devenv.sh/) provides the compiler, CMake, Ninja, [Task](https://taskfile.dev/) and Python. Run `devenv shell`, or `direnv allow` once to load the shell when you enter the folder.

```bash
task test           # configure, build and run the C++ tests
task test:asan      # run them with AddressSanitizer and UndefinedBehaviorSanitizer
task test:install   # check the installed package
task py:setup       # create .venv and install the package
task py:test        # run the Python tests
```

See [AGENTS.md](AGENTS.md) for the layout and conventions.

## License

[Boost Software License 1.0](LICENSE)
