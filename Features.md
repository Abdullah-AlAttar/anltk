# ANLTK features

The Python API, by area. Every example shows the value the call returns.

```python
import anltk
```

- [Cleaning](#cleaning)
- [Normalizing](#normalizing)
- [Splitting](#splitting)
- [Transliteration](#transliteration)
- [Numbers in words](#numbers-in-words)
- [Replacing](#replacing)
- [Character checks](#character-checks)
- [Noise for training data](#noise-for-training-data)
- [Constants](#constants)

## Cleaning

| Function | Removes |
|---|---|
| `remove_tashkeel(text)` | The diacritics `ً ٌ ٍ َ ُ ِ ّ ْ` |
| `remove_small(text)` | The small letters `ٰ` (superscript alef), `ۥ` and `ۦ` |
| `remove_kasheeda(text)` | The tatweel `ـ` |
| `remove_non_alpha(text, stop_list=' ')` | Everything except Arabic letters |
| `remove_non_alpha_and_tashkeel(text, stop_list=' ')` | Everything except Arabic letters and diacritics |
| `remove_non_alphanumeric(text, stop_list=' ')` | Everything except Arabic letters and digits |
| `remove_non_alphanumeric_and_tashkeel(text, stop_list=' ')` | Everything except Arabic letters, digits and diacritics |

`stop_list` holds the characters to keep. Digits are both `0-9` and `٠-٩`.

```python
anltk.remove_tashkeel('فَرَاشَةٌ مُلَوَّنَةٌ')
# 'فراشة ملونة'

anltk.remove_small('رَحْمٰنِ')
# 'رَحْمنِ'

anltk.remove_kasheeda('بســــم الـــله')
# 'بسم الله'

anltk.remove_non_alpha('فرَاdشَةٌ مُلَوَّنَ3ةٌ!', stop_list='! ')
# 'فراشة ملونة!'

anltk.remove_non_alphanumeric('فرَاdشَةٌ مُلَوَّ3نَةٌ!', stop_list='! ')
# 'فراشة ملو3نة!'

anltk.remove_non_alphanumeric_and_tashkeel('فرَاdشَةٌ مُلَوَّ3نَةٌ!', stop_list='! ')
# 'فرَاشَةٌ مُلَوَّ3نَةٌ!'
```

`remove_if(text, stop_list, func)` removes the characters for which `func` returns `True`, except those in `stop_list`.

```python
anltk.remove_if('باب الحارة', ' ', lambda c: c == 'ب')
# 'ا الحارة'
```

`fold_white_spaces(text)` turns each run of whitespace into one space. Whitespace is the Unicode `White_Space` property, so the no-break space counts and zero-width characters do not.

```python
anltk.fold_white_spaces('بسم   الله\t\nالرحمن')
# 'بسم الله الرحمن'
```

## Normalizing

| Function | Changes |
|---|---|
| `normalize_hamzat(text)` | `أ`, `إ` and `آ` to `ا` |
| `normalize_to_teh(text)` | `ه` at the end of a word to `ة` |
| `normalize_to_heh(text)` | Every `ة` to `ه` |
| `duplicate_shadda_letter(text)` | A shadda to a second copy of the letter before it |

```python
anltk.normalize_hamzat('أإآؤئء')
# 'اااؤئء'

anltk.normalize_to_teh('المدرسه جميله')
# 'المدرسة جميلة'

anltk.normalize_to_heh('المدرسة جميلة')
# 'المدرسه جميله'

anltk.duplicate_shadda_letter('الشّمس')
# 'الششمس'
```

## Splitting

`tokenize_words(text)` returns words and runs of other characters, without whitespace. A word is a run of Arabic letters, diacritics and tatweel.

```python
anltk.tokenize_words('في السّاعة الثانية, ذهبنا إلى البيت!! وعدنا معاً.')
# ['في', 'السّاعة', 'الثانية', ',', 'ذهبنا', 'إلى', 'البيت', '!!', 'وعدنا', 'معاً', '.']
```

The superscript alef `ٰ` and the alef wasla `ٱ` are not counted as letters, so they split a word. This affects Quranic text.

```python
anltk.tokenize_words('رَحْمٰنِ')
# ['رَحْم', 'ٰ', 'نِ']
```

`tokenize_if(text, funcs)` splits the text into runs that match the same function. It returns `(index, token)` pairs, where `index` is the position of the first matching function, or `-1` if none matches.

```python
anltk.tokenize_if('عام 2024 جديد', [str.isdigit, anltk.is_arabic_alpha])
# [(1, 'عام'), (-1, ' '), (0, '2024'), (-1, ' '), (1, 'جديد')]
```

`split(text, delimeters=' ', keep_delimeters=False)` splits at any of the delimiter characters and drops empty parts. The parameter names are spelled as shown.

```python
anltk.split('يا الله, يا رحمن.', delimeters=',.')
# ['يا الله', ' يا رحمن']

anltk.split('يا الله, يا رحمن.', delimeters=',.', keep_delimeters=True)
# ['يا الله,', ' يا رحمن.']
```

## Transliteration

`transliterate(text, mapping)` converts character by character. Characters without a mapping stay as they are.

| Mapping | From | To |
|---|---|---|
| `anltk.AR2BW` | Arabic | Buckwalter |
| `anltk.BW2AR` | Buckwalter | Arabic |
| `anltk.AR2SBW` | Arabic | Safe Buckwalter |
| `anltk.SBW2AR` | Safe Buckwalter | Arabic |

```python
anltk.transliterate('أبجد هوز', anltk.AR2BW)
# '>bjd hwz'

anltk.transliterate('>bjd hwz', anltk.BW2AR)
# 'أبجد هوز'

anltk.transliterate('أبجد هوز', anltk.AR2SBW)
# 'Objd hwz'

anltk.transliterate('Objd hwz', anltk.SBW2AR)
# 'أبجد هوز'
```

## Numbers in words

`tafqit(num, opts)` writes a number in Arabic words (تفقيط).

```python
anltk.tafqit(1934)
# 'ألف وتسعمائة وأربعة وثلاثون'

anltk.tafqit(1934, anltk.TafqitOptions(is_feminine=True))
# 'ألف وتسعمائة وأربع وثلاثون'

anltk.tafqit(-5)
# 'سالب خمسة'
```

`num` is an `int` in the signed 64-bit range, or a decimal number as a `str` or `decimal.Decimal`.

### Options

All options are `False` or empty by default.

| `TafqitOptions` field | Effect |
|---|---|
| `is_feminine` | The counted thing is feminine |
| `is_accusative` | Accusative case (نصب), with the tanween alif |
| `is_genitive` | Genitive case (جر). Without either, the case is nominative |
| `is_ordinal` | Ordinal numbers |
| `use_point` | Read a decimal with `فاصلة` instead of as a fraction |
| `subjects` | The counted noun, see below |
| `has_followup_text` | You append text after the result, so the last word takes the construct form |
| `use_comma` | A comma between the groups of three digits |
| `use_miah` | `مئة` instead of `مائة` |
| `split_hundred` | `ثلاث مائة` instead of `ثلاثمائة` |
| `use_billion` | `بليون` instead of `مليار` |
| `use_legal_form` | No effect. The legal wording is the default |

```python
anltk.tafqit(21, anltk.TafqitOptions(is_accusative=True))
# 'واحدًا وعشرين'

anltk.tafqit(21, anltk.TafqitOptions(is_genitive=True))
# 'واحد وعشرين'

anltk.tafqit(2000, anltk.TafqitOptions(has_followup_text=True))
# 'ألفا'

anltk.tafqit(2300, anltk.TafqitOptions(use_comma=True, use_miah=True, split_hundred=True))
# 'ألفان، وثلاث مئة'
```

### Counted nouns

`subjects` takes four forms of the noun: singular, dual, plural and accusative singular. A list of any other length is ignored.

```python
book = anltk.TafqitOptions(subjects=['كتاب', 'كتابان', 'كتب', 'كتابًا'])

anltk.tafqit(3, book)
# 'ثلاثة كتب'

anltk.tafqit(2000, book)
# 'ألفا كتاب'

anltk.tafqit(101, book)
# 'مائة كتاب وكتاب'
```

### Ordinals

```python
anltk.tafqit(121, anltk.TafqitOptions(is_ordinal=True))
# 'الحادي والعشرون بعد المائة'
```

### Decimals

A decimal string is an optional `-`, digits, and optionally `.` or `٫` followed by 1 to 9 digits. ASCII and Arabic-Indic digits both work.

```python
anltk.tafqit('3.14')
# 'ثلاثة وأربعة عشر من مائة'

anltk.tafqit('3.14', anltk.TafqitOptions(use_point=True))
# 'ثلاثة فاصلة أربعة عشر'
```

### Errors

| Input | Error |
|---|---|
| A `float`, such as `3.14` | `TypeError` |
| An `int` outside the signed 64-bit range | `ValueError` |
| Text that is not a decimal number, such as `'1,5'` | `ValueError` |
| A negative ordinal, or an ordinal or decimal with `subjects` | `ValueError` |
| Both `is_accusative` and `is_genitive` | `ValueError` |

## Replacing

| Function | Replaces |
|---|---|
| `replace(text, chars_map)` | Single characters, using a `dict` |
| `replace_str(text, chars_map)` | Substrings, using a `dict` |
| `replace_if(text, func, replacement)` | Characters for which `func` returns `True` |
| `fold_if(text, func)` | Nothing. It removes a character when `func(previous, character)` returns `True` |

```python
anltk.replace('بسم الله', {'ل': 'ر'})
# 'بسم ارره'

anltk.replace_str('بسم الله', {'ال': 'الْ'})
# 'بسم الْله'

anltk.replace_if('abc بسم', lambda c: c.isascii() and c.isalpha(), '*')
# '*** بسم'

anltk.fold_if('ياااا رب', lambda previous, c: previous == c == 'ا')
# 'يا رب'
```

`replace_str` applies the pairs one after another, in code point order of the keys. A later pair can change what an earlier one wrote.

```python
anltk.replace_str('ab', {'a': 'b', 'b': 'c'})
# 'cc'
```

For simple replacements, Python's own `str.translate` and `str.replace` also work well.

## Character checks

Each function takes one character and returns a `bool`. A string of any other length raises `ValueError`.

| Function | `True` for |
|---|---|
| `is_arabic_alpha(c)` | An Arabic letter from `ء` to `ي`, except tatweel |
| `is_tashkeel(c)` | A diacritic from `ً` to `ْ` |
| `is_small(c)` | `ٰ`, `ۥ` or `ۦ` |
| `is_indic_digit(c)` | A digit from `٠` to `٩` |
| `is_shamsi(c)` | A letter in `anltk.constants.SHAMSI` (sun letters) |
| `is_qamari(c)` | A letter in `anltk.constants.QAMARI` (moon letters) |

```python
anltk.is_arabic_alpha('أ')
# True

anltk.is_tashkeel('ي')
# False

anltk.is_shamsi('ش')
# True
```

`is_valid_kalima(word)` checks a whole word instead of one character: Arabic letters and diacritics only, with no tatweel, no space, no doubled shadda, no three diacritics in a row, and teh marbuta and alef maqsura only at the end.

```python
anltk.is_valid_kalima('مُحَمَّد')
# True

anltk.is_valid_kalima('كتاب جديد')
# False
```

## Noise for training data

`NoiseGenerator` damages text in controlled ways, for example to train a spelling corrector. The character methods change only Arabic letters. Each method takes the text and `n`, the number of changes (default 1).

| Method | Change |
|---|---|
| `swap_adjacent_chars(text, n)` | Swaps two neighboring letters |
| `insert_random_chars(text, n)` | Inserts a random letter after a letter |
| `remove_random_chars(text, n)` | Removes a letter |
| `replace_random_chars(text, n)` | Replaces a letter with a random one |
| `join_random_words(text, n)` | Removes a space between words |
| `swap_random_words(text, n)` | Swaps two words |

```python
noise = anltk.NoiseGenerator()
noise.set_seed(3)
noisy = noise.remove_random_chars('صوت صفير البلبل', 2)
len(noisy)
# 13
```

Without `set_seed`, every generator gives different output. The same seed gives the same output on the same platform. It can differ between Linux, macOS and Windows.

## Constants

`anltk.constants` holds one constant per character, for example `ALEF_HAMZA_ABOVE`, `TEH_MARBOOTA`, `TATWEEL`, `FATHA`, `FATHATAN` and `SHADDA`. Run `dir(anltk.constants)` for the full list.

It also holds these lists:

| Name | Contents |
|---|---|
| `ALPHABET` | The 36 Arabic letters, including the hamza forms |
| `HARAKAT` | The 8 diacritics |
| `ARQAM` | The digits `٠` to `٩` |
| `SHAMSI` | Sun letters |
| `QAMARI` | Moon letters |

```python
anltk.constants.ARQAM
# ['٠', '١', '٢', '٣', '٤', '٥', '٦', '٧', '٨', '٩']
```
