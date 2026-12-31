![CI](https://github.com/Abdullah-AlAttar/anltk/actions/workflows/ci.yml/badge.svg)
![Wheels](https://github.com/Abdullah-AlAttar/anltk/actions/workflows/wheels.yml/badge.svg)
[![PyPI version](https://badge.fury.io/py/anltk.svg)](https://badge.fury.io/py/anltk)
[![License](https://img.shields.io/badge/License-Boost_1.0-lightblue.svg)](https://www.boost.org/LICENSE_1_0.txt)
[![Downloads](https://static.pepy.tech/personalized-badge/anltk?period=total&units=international_system&left_color=blue&right_color=orange&left_text=Downloads)](https://pepy.tech/project/anltk)

# Arabic Natural Language Toolkit (ANLTK)

ANLTK is a set of Arabic natural language processing tools. developed with focus on simplicity and performance.

## ANLTK is a C++ library, with python bindings

## Installation

for python :

```
pip install anltk
```

## Building

Prebuilt wheels for Python 3.11 to 3.15 are published on [PyPI](https://pypi.org/project/anltk/) for Linux (x86_64, aarch64), macOS (arm64, x86_64) and Windows (x86_64). Building from source needs network access, because CMake downloads the dependencies.

### Requirements

* A C++17 compiler
* CMake 3.21 or newer
* Python 3.11 or newer, for the Python bindings
* [Task](https://taskfile.dev/) and [Ninja](https://ninja-build.org/) (optional, for the shortcuts below)

[CPM](https://github.com/cpm-cmake/CPM.cmake) downloads [utfcpp](https://github.com/nemtrif/utfcpp) 5.0.2, [utf8proc](https://github.com/JuliaStrings/utf8proc) 2.12.0 and, for the tests, [doctest](https://github.com/doctest/doctest) 2.5.3.

### Development shell (Nix)

[devenv](https://devenv.sh/) provides all the requirements:

```bash
devenv shell
```

With [direnv](https://direnv.net/), `direnv allow` loads the shell when you enter the folder.

### C++ library

```bash
git clone https://github.com/Abdullah-AlAttar/anltk.git
cd anltk/

cmake -B build
cmake --build build
ctest --test-dir build
```

On Windows, add `--config Release` to the build command and `-C Release` to `ctest`.

The same with Task:

```bash
task test           # configure, build and test
task test:asan      # test under AddressSanitizer and UndefinedBehaviorSanitizer
task test:install   # check the installed package
```

CMake options: `ANLTK_BUILD_TESTS`, `ANLTK_BUILD_BIN` (the `corrupt` tool) and `ANLTK_BUILD_FUZZ`.

### Using the library

Install it to a folder of your choice:

```bash
cmake -B build -DCMAKE_INSTALL_PREFIX=/path/to/anltk
cmake --build build
cmake --install build
```

Then, in your CMake project, with `CMAKE_PREFIX_PATH` set to that folder:

```cmake
find_package(anltk CONFIG REQUIRED)
target_link_libraries(your_app PRIVATE anltk::anltk)
```

You can also add the source tree with `add_subdirectory` and link `anltk::anltk`. A `pkg-config` file, `anltk.pc`, is installed too.

### Python bindings

```bash
task py:setup             # create .venv, install the build tools and the package
task py:test              # run the tests
task py:wheel             # build a wheel into dist/
task clean                # remove build output
```

Without Task:

```bash
python3 -m venv .venv
.venv/bin/pip install . pytest
.venv/bin/pytest python/tests
```

## Usage Examples

### C++ API

```c++
#include "anltk/anltk.hpp"
#include <iostream>
#include <string>

int main()
{

    std::string ar_text = "أبجد هوز حطي كلمن سعفص قرشت ثخذ ضظغ";

    std::cout << anltk::transliterate(ar_text, anltk::CharMapping::AR2BW) << '\n';
    // >bjd hwz HTy klmn sEfS qr$t vx* DZg

    std::string text = "فَرَاشَةٌ مُلَوَّنَةٌ تَطِيْرُ في البُسْتَانِ، حُلْوَةٌ مُهَنْدَمَةٌ تُدْهِشُ الإِنْسَانَ.";

    std::cout << anltk::remove_tashkeel(text) << '\n';
    // فراشة ملونة تطير في البستان، حلوة مهندمة تدهش الإنسان.

    // Third paramters is a stop_list, charactres in this list won't be removed
    std::cout << anltk::remove_non_alpha(text, " ") << '\n';
    // فراشة ملونة تطير في البستان حلوة مهندمة تدهش الإنسان

    anltk::TafqitOptions opts;
    std::cout<< anltk::tafqit(15000120, opts) <<'\n';
    // خمسة عشر مليونًا ومائة وعشرون
}

```

### Python API

```python
import anltk


ar = "أبجد هوز حطي كلمن سعفص قرشت ثخذ ضظغ"
bw = anltk.transliterate(ar, anltk.AR2BW)
print(bw)
# >bjd hwz HTy klmn sEfS qr$t vx* DZg

print(anltk.remove_tashkeel("فَرَاشَةٌ مُلَوَّنَةٌ تَطِيْرُ في البُسْتَانِ، حُلْوَةٌ مُهَنْدَمَةٌ تُدْهِشُ الإِنْسَانَ."))

# فراشة ملونة تطير في البستان، حلوة مهندمة تدهش الإنسان.

print(anltk.tafqit(15000120))
# خمسة عشر مليونًا ومائة وعشرون
```

**For list of features see [Features.md](Features.md)**

## Benchmarks

Processing a file containing 500000 Line, 6787731 Word, 112704541 Character. the task is to remove diacritics / transliterate to buckwalter

### **Buckwatler transliteration**

| Method           | Time          |   |   |
|------------------|---------------|---|---|
| anltk python-api | 1.379 seconds |   |   |
| python [camel_tools](https://github.com/CAMeL-Lab/camel_tools)  | 11.46 seconds |   |   |

### **Remove Diacritics**

| Method           | Time          |   |   |
|------------------|---------------|---|---|
| anltk python-api | 0.989 seconds |   |   |
| python [camel_tools](https://github.com/CAMeL-Lab/camel_tools)   | 4.892 seconds |   |   |
