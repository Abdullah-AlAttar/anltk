"""Times ANLTK against PyArabic, CAMeL Tools and plain Python on the same input.

    pip install anltk pyarabic
    python benchmarks/bench.py                        # generated text
    python benchmarks/bench.py --corpus my_text.txt   # your own UTF-8 text

CAMeL Tools is measured if it is installed. Only its text utilities are needed:
    pip install --no-deps camel-tools && pip install numpy pyrsistent cachetools six emoji regex

Each operation runs line by line, as a pipeline would call it. The time is the best of five runs.
The "same output" column says whether a library returns exactly what ANLTK returns.
"""
import argparse
import platform
import random
import re
import sys
import time
from importlib.metadata import PackageNotFoundError, version

import anltk

SENTENCES = [
    "فَرَاشَةٌ مُلَوَّنَةٌ تَطِيْرُ في البُسْتَانِ، حُلْوَةٌ مُهَنْدَمَةٌ تُدْهِشُ الإِنْسَانَ.",
    "إِنَّ العِلْمَ نُورٌ يُضِيءُ طَرِيقَ الإِنْسَانِ في حَيَاتِهِ كُلِّهَا.",
    "ذَهَبَ الطَّالِبُ إلى المَدْرَسَةِ مُبَكِّرًا، ثُمَّ قَرَأَ كِتَابًا جَدِيدًا!",
    "هل تعلم أن المكتبة تفتح أبوابها من الساعة 8 صباحا حتى 5 مساء؟",
    "قَالَ المُعَلِّمُ: اِقْرَؤُوا الدَّرْسَ الأَوَّلَ، وَاكْتُبُوا مُلَخَّصًا قَصِيرًا.",
    "تعتمد معالجة اللغة العربية على تنظيف النصوص وتقطيعها إلى كلمات.",
    "الخَيْلُ وَاللّيْلُ وَالبَيْداءُ تَعرِفُني وَالسّيفُ وَالرّمحُ والقرْطاسُ وَالقَلَمُ",
    "بســــم اللــه، وصلت الرســالة يوم الأحــد.",
]


def corpus(lines):
    rng = random.Random(0)
    words = " ".join(SENTENCES).split()
    return [" ".join(rng.choices(words, k=rng.randint(5, 25))) for _ in range(lines)]


def best_of(function, inputs, repeat=5):
    encoded = [item.encode() for item in inputs] if isinstance(inputs[0], str) else None
    best = float("inf")
    for _ in range(repeat):
        # New string objects for every run. Python caches the UTF-8 form of a string,
        # which would make a second run faster than real use.
        data = [item.decode() for item in encoded] if encoded else inputs
        start = time.perf_counter()
        for item in data:
            function(item)
        best = min(best, time.perf_counter() - start)
    return best


def operations(lines, numbers):
    """Yields (title, inputs, {library: function}). ANLTK comes first in each group."""
    diacritics = str.maketrans("", "", "".join(anltk.constants.HARAKAT))
    tatweel = anltk.constants.TATWEEL
    letters = "".join(c for c in anltk.constants.ALPHABET)
    buckwalter = str.maketrans({chr(c): anltk.transliterate(chr(c), anltk.AR2BW)
                                for c in range(0x0600, 0x0700)})
    word = f"[{letters}{''.join(anltk.constants.HARAKAT)}{tatweel}]"
    tokens = re.compile(rf"{word}+|(?:(?![{letters}])\S)+")

    ours = {
        "Remove diacritics": {"ANLTK": anltk.remove_tashkeel,
                              "Python built-ins": lambda s: s.translate(diacritics)},
        "Remove tatweel": {"ANLTK": anltk.remove_kasheeda,
                           "Python built-ins": lambda s: s.replace(tatweel, "")},
        "Arabic to Buckwalter": {"ANLTK": lambda s: anltk.transliterate(s, anltk.AR2BW),
                                 "Python built-ins": lambda s: s.translate(buckwalter)},
        "Split into words": {"ANLTK": anltk.tokenize_words,
                             "Python built-ins": tokens.findall},
        "Numbers to words": {"ANLTK": anltk.tafqit},
    }

    try:
        from pyarabic import araby, number, trans
        ours["Remove diacritics"]["PyArabic"] = araby.strip_tashkeel
        ours["Remove tatweel"]["PyArabic"] = araby.strip_tatweel
        ours["Arabic to Buckwalter"]["PyArabic"] = lambda s: trans.convert(s, "arabic", "tim")
        ours["Split into words"]["PyArabic"] = araby.tokenize
        ours["Numbers to words"]["PyArabic"] = number.number2text
    except ImportError:
        print("PyArabic is not installed; skipping it.", file=sys.stderr)

    try:
        from camel_tools.tokenizers.word import simple_word_tokenize
        from camel_tools.utils.charmap import CharMapper
        from camel_tools.utils.dediac import dediac_ar
        ours["Remove diacritics"]["CAMeL Tools"] = dediac_ar
        ours["Arabic to Buckwalter"]["CAMeL Tools"] = CharMapper.builtin_mapper("ar2bw")
        ours["Split into words"]["CAMeL Tools"] = simple_word_tokenize
    except ImportError:
        print("CAMeL Tools is not installed; skipping it.", file=sys.stderr)

    for title, libraries in ours.items():
        yield title, numbers if title == "Numbers to words" else lines, libraries


def cpu_name():
    try:
        with open("/proc/cpuinfo", encoding="utf-8") as info:
            return next(line.split(":", 1)[1].strip() for line in info if "model name" in line)
    except (OSError, StopIteration):
        return platform.processor() or platform.machine()


def versions():
    found = []
    for package in ["anltk", "pyarabic", "camel-tools"]:
        try:
            found.append(f"{package} {version(package)}")
        except PackageNotFoundError:
            pass
    return ", ".join(found)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--corpus", help="UTF-8 text file to use instead of the generated text")
    parser.add_argument("--lines", type=int, default=100_000, help="lines to generate")
    args = parser.parse_args()

    if args.corpus:
        with open(args.corpus, encoding="utf-8") as file:
            lines = file.read().splitlines()
    else:
        lines = corpus(args.lines)
    rng = random.Random(1)
    numbers = [rng.randrange(10 ** rng.randint(1, 9)) for _ in range(20_000)]

    print(f"{versions()}; Python {platform.python_version()}; {cpu_name()}")
    print(f"Text: {len(lines):,} lines, {sum(len(l.split()) for l in lines):,} words, "
          f"{sum(map(len, lines)):,} characters. Numbers: {len(numbers):,}.")

    for title, inputs, libraries in operations(lines, numbers):
        print(f"\n### {title}\n")
        print("| Library | Seconds | Time compared with ANLTK | Same output |")
        print("|---|---:|---:|---|")
        reference = libraries["ANLTK"]
        base = None
        for name, function in libraries.items():
            seconds = best_of(function, inputs)
            base = base or seconds
            differing = sum(function(item) != reference(item) for item in inputs)
            same = "reference" if name == "ANLTK" else (
                "yes" if differing == 0 else f"no, {differing / len(inputs):.0%} differ")
            print(f"| {name} | {seconds:.3f} | {seconds / base:.1f}x | {same} |")


if __name__ == "__main__":
    main()
