[العربية](../../ar/reference/arabic-text.md) | **English**

# Arabic Text

`std.text.arabic` (`المكتبة.نصوص.عربية`) processes Arabic text: it removes tashkeel and tatweel, gives the form
search compares, converts digits between Arabic-Indic and ASCII, and splits text into words. `std.chars.arabic`
(`المكتبة.حروف.عربي`) holds the facts of one scalar those functions use. Both follow the library's three layers:
the per-scalar facts allocate nothing and live in `core` (`library/core/chars/arabic.sn`), and the functions that
build text live in `alloc` (`library/alloc/text/arabic.sn`); `std` re-exports both at the same paths.

## Per-scalar facts: `std.chars.arabic`

Each function takes a scalar (`u32`, as UTF-8 decoding gives it).

| English | Arabic | Meaning |
|---|---|---|
| `is_arabic_letter` | `حرف_عربي` | a letter of the Arabic script (U+0621-U+063A, U+0641-U+064A, U+0671-U+06D3, U+06D5, U+06EE-U+06EF, U+06FA-U+06FC, U+06FF, U+0750-U+077F, U+08A0-U+08C9); tatweel and marks are not letters |
| `is_tashkeel` | `تشكيل_عربي` | a combining mark: harakat, tanween, shadda, sukun (U+064B-U+065F), the superscript alef (U+0670), the honorific and Quranic marks, the Extended-A marks |
| `is_tatweel` | `تطويل_عربي` | tatweel (kashida, U+0640) |
| `is_arabic_indic_digit` | `رقم_هندي` | ٠-٩ (U+0660-U+0669) or ۰-۹ (U+06F0-U+06F9) |
| `arabic_indic_digit_value` | `قيمة_رقم_هندي` | the digit's value 0-9, or -1 |
| `arabic_indic_digit_for` | `رقم_هندي_لقيمة` | the digit U+0660 + v for a value v from 0 to 9 |
| `is_arabic_punctuation` | `ترقيم_عربي` | ، ؛ ؞ ؟, the Arabic percent, decimal and thousands signs, the star (U+066A-U+066D), ۔ |
| `is_arabic_script` | `محرف_عربي` | a scalar of an Arabic block, presentation forms included |
| `arabic_search_form` | `شكل_بحث_عربي` | the letter search treats this one as (below); any other scalar is itself |

The search form of a letter: أ إ آ ٱ are ا; ى and the Persian ی are ي; ئ is ي; ؤ is و; ة is ه; the keheh ک is ك.
These are the spellings writers interchange, so a search for one should find the other.

## Text: `std.text.arabic`

| English | Arabic | Result |
|---|---|---|
| `remove_tashkeel(&s)` | `أزل_التشكيل` | the text without its marks: «مُحَمَّدٌ» → «محمد» |
| `remove_tatweel(&s)` | `أزل_التطويل` | the text without tatweel: «كتـــاب» → «كتاب» |
| `normalize_for_search(&s)` | `طبع_للبحث` | no marks, no tatweel, letters in their search form, Arabic-Indic digits in ASCII: «إِسْلامٌ» → «اسلام», «٢٠٢٤» → «2024» |
| `search_equal(&a, &b)` | `متساويان_للبحث` | whether the two texts have the same search form: «مدرسة» and «مدرسه» do |
| `search_contains(&s, &part)` | `يحتوي_للبحث` | whether the search form of `part` occurs in that of `s` |
| `to_arabic_indic_digits(&s)` | `إلى_أرقام_هندية` | ASCII digits written ٠-٩: «2024» → «٢٠٢٤» |
| `to_ascii_digits(&s)` | `إلى_أرقام_لاتينية` | both Arabic-Indic ranges written in ASCII: «٢٠٢٤ و۲۰۲۴» → «2024 و2024» |
| `arabic_words(&s)` | `كلمات_النص` | the words in order, as written |
| `count_arabic_letters(&s)` | `عدد_الحروف_العربية` | how many Arabic letters the text holds |

Every function reads UTF-8 and returns new text. A byte that is not valid UTF-8 is kept as it is, and a scalar outside
the Arabic script is unchanged unless the function's row says otherwise (the digit conversions also read ASCII
digits). The search form is for matching, not for display: show the text as it was written and compare the search
forms.

A word is a maximal run of scalars that are not separators. The separators are Unicode white space, Arabic
punctuation, and every ASCII character other than a letter, a digit or `_`. Tashkeel and tatweel stay inside the
word they are written in, so `arabic_words` returns the words as written; apply `normalize_for_search` to compare
them. The tokenizer is root-agnostic: it finds no roots and strips no affixes, so «والكتاب» is one word and «كتاب»
another.

```sultan
import std.text.arabic;
import std.io.println;

def main(): int {
    let query: string = "مدرسه";
    let line: string = "ذهبَ أحمدُ إلى المدرسةِ";
    if (search_contains(&line, &query)) { println("found"); };
    let words: vector string = arabic_words(&line);
    for word in &words {
        let form: string = normalize_for_search(word);
        println(&form);
    }
    return 0;
}
```

## Tests

`tests/{ar,en}/stdlib/text/arabic.sn` checks every function and fact above, in a native and an interpreted run.

## See also

- [Standard library coverage](std-coverage.md)
- [Arabic terminology](arabic-terminology.md)
