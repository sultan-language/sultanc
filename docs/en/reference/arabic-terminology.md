[العربية](../../ar/reference/arabic-terminology.md) | **English**

# Arabic Terminology

SultanC treats Arabic as a first-class source and compiler language. This page is the canonical
vocabulary: the Arabic spellings of keywords, types, compiler concepts and the public names of std,
with their English counterparts. It is for programmers who read or write Arabic SultanC and for
contributors who name new APIs.

The lexical registries under `tools/generate/registry/` are authoritative for exact keyword and
type spellings; this page does not introduce alternative spellings. Identifier identity folds the
alef forms آ, أ and إ to ا and ignores tatweel
(`tools/generate/registry/identifier_policy_registry.def`).

## Language

### Keywords

| English | Arabic | Meaning |
| --- | --- | --- |
| `def` | `عرف` | Function definition |
| `let` | `ليكن` | Value declaration |
| `return` | `أرجع` | Return from a function |
| `if` | `إذا` | Conditional branch; after a match arm's pattern, its guard |
| `else` | `وإلا` | Alternate branch |
| `while` | `طالما` | While loop ("as long as") |
| `for` | `لكل` | For loop |
| `break` | `اخرج` | Exit the current loop |
| `continue` | `استمر` | Continue the current loop |
| `type` | `نوع` | Type alias, and an opaque type (`type T = opaque;`) |
| `struct` | `بنية` | Record type declaration: `struct P { f: T, ... }` / `بنية ن { ح: ن، ... }` |
| `enum` | `تعداد` | Enum type declaration: `enum E { A of T, B }` / `تعداد ت { أ بنوع ن، ب }` |
| `match` | `طابق` | Pattern match |
| `with` | `مع` | Match-arm introducer |
| `mutable` | `متغير` | Mutable wrapper |
| `public` | `عام` | Public declaration |
| `extern` | `خارجي` | External function declaration |
| `import` | `استورد` | Module import |
| `module` | `وحدة_نمطية` | Module spellings in a folder's root file |
| `as` | `مثل` | Conversion/cast syntax; after a pattern, names the whole matched value |
| `unsafe` | `خطر` | Unsafe context ("danger") |
| `comptime` | `ترجمة` | Compile-time code ("translation", the compiler's work) |
| `undefined` | `مجهول` | An uninitialized value ("unknown") |

The traits' keywords are `trait` / `سمة`, `impl` / `نفذ` (`impl X for T` / `نفذ س لكل ن`) and
`dyn` / `ديناميكي` ([Traits](traits.md)). The contextual words `self` / `هذا` (a method's receiver),
`Self` / `الذات` (the implementing type) and `in` / `في` (`for x in v` / `لكل س في م`) mean these only
where they are written so; elsewhere they stay ordinary names
(`tools/generate/registry/token_registry.def`, `SULTANC__CONTEXTUAL_RESERVED__`). `move` / `انقل` (the imperative of
`نقل`, move) right before `fn` / `دالة` makes a closure take its captures by value
([Closures](../book/ch10-03-closures.md#move-closures)); anywhere else it is an ordinary name.

Patterns use the same words in both surfaces: `|` between alternatives, `إذا` (`if`) before a guard, `مثل` (`as`) before the name of the whole value, and `بقية` (`rest`) before the name or `_` that stands for the other elements of a vector pattern (`بقية الذيل`, `rest tail`). A range of values is written bare: `1..10` holds 1 up to 9 (the end excluded), `1..=9` holds 1 through 9, `'a'..='z'`, `100..` and `..0` / `..=0` leave one end open. A record pattern lists only the fields it looks at. A slice takes the same ranges: `م[1..3]` holds the elements 1 and 2, `م[1..=3]` the elements 1 through 3, `م[2..]` from 2 to the end, `م[..1]` / `م[..=1]` from the start, `م[..]` all of it; a slice is read-only, and `&متغير م[2..]` (`&mutable v[2..]`) is a writable view. `اقسم_قابلا_للتعديل` (`split_mutable`) splits a vector into two writable views: the verb `اقسم` (split) and `قابلا_للتعديل` (writable), the accusative of state for what it gives. See [The `match` statement](../book/ch06-02-match.md).

The program entry function is `main` in English and `الرئيسية` ("the main function") in Arabic: `عرف الرئيسية(): عدد { … }`.

### Builtin types

| English | Arabic |
| --- | --- |
| `any` | `أي` |
| `bool` | `منطقي` |
| `string` | `نص` |
| `char` | `حرف` |
| `int` | `عدد` |
| `uint` | `طبيعي` (a natural number: an integer ≥ 0, zero included) |
| `unit` | `فراغ` (no value) |
| `float` | `عائم` (reserved) |
| `i8`, `i16`, `i32`, `i64`, `i128` | `ص8`, `ص16`, `ص32`, `ص64`, `ص128` |
| `u8`, `u16`, `u32`, `u64`, `u128` | `ط8`, `ط16`, `ط32`, `ط64`, `ط128` |
| `f32`, `f64` | `ع32`, `ع64` |

`طبيعي` also reads as "normal" in floating-point text, so the decimal float conversion calls the
smallest normal value `أصغر_عادي_عائم` (`compiler/msir/decimal_float_bits.sn`); `أصغر_طبيعي` is
only the std minimum of two natural numbers.

### Builtin container types

These names are contextual: they name the type only in a type or constructor position.

| English | Arabic | Constructors |
| --- | --- | --- |
| `option` | `اختياري` | `some`/`Some` = `موجود`, `none`/`None` = `لا_شيء` |
| `result` | `نتيجة` | `ok`/`Ok` = `نجح`, `err`/`Err` = `فشل` |
| prelude | | `some`, `none`, `ok`, `err` (`موجود`, `لا_شيء`, `نجح`, `فشل`) are written bare; a declaration of the same name shadows them in expressions |
| `vector` | `متجه` | |

### Core trait names

The compiler owns the names of the core traits in the type namespace (the traits themselves come
with a later phase): no type, struct or enum may be declared with one of them
(`SULTANC-NAME-RESERVED-TYPE-NAME`). A value, a function, a field and a longer name may use them
(`عرض_المؤشر`, a parameter `جمع`).

| English | Arabic |
| --- | --- |
| `Display` | `عرض` |
| `Debug` | `تصحيح` |
| `Eq` | `تساوي` |
| `Ord` | `ترتيب` |
| `Add`, `Sub`, `Mul`, `Div` | `جمع`, `طرح`, `ضرب`, `قسمة` |
| `Iterator` | `مكرر` |
| `Copy` | `نسخ` |
| `Clone` | `استنساخ` |
| `Send` | `إرسال` |
| `Sync` | `تزامن` |
| `Sized` | `محدد_الحجم` |
| `Fn` | `قابل_للاستدعاء` |
| `FnMut` | `قابل_للاستدعاء_بتغيير` |
| `FnOnce` | `قابل_للاستدعاء_مرة` |

So the std modules once spelled with two of these words took other names: `std.debug` is
`المكتبة.تدقيق` (was `المكتبة.تصحيح`) and `std.sync` is `المكتبة.مزامنة` (was `المكتبة.تزامن`).
The format kinds `صيغة_تنسيق.عرض` and `صيغة_تنسيق.تصحيح` are constructors, not type names, and stay.

### Propagation and runtime failures

`إنهيار` is the canonical spelling of `panic`, with hamza under the alef; `انهيار` written without
hamza names the same identifier. It is a std function on top of the std process exit, as
`اخرج_من_البرنامج` / `exit` is, not a compiler primitive or a lexical token; the compiler knows it
never returns (see [Errors](errors.md)). The hidden names of the compiler's expansions
(`انتشار__N…`, `نقطة_دخول__…`) are ordinary identifiers with a reserved prefix that no source
declares.

| English | Arabic | Meaning |
| --- | --- | --- |
| `?` | `؟` (U+061F) | Propagation operator: the last postfix of a statement's right-hand side (token `استفهام`, `QUESTION_OPERATOR`) |
| `,` | `،` (U+060C) | The comma, in every list (token `فاصلة`, `COMMA_OPERATOR`); `sultanc fmt` writes `،` in Arabic sources and `,` in English ones |
| `panic` | `إنهيار` | Stop primitive: print a message and end the program (`std.process.panic`) |
| `SULTANC-RUNTIME-PROGRAM-ERROR` | `انتهى_البرنامج_بخطأ` | Runtime failure identity: `main` returned an error ("the program ended with an error" / «انتهى البرنامج بخطأ») |
| `SULTANC-RUNTIME-PROGRAM-STOPPED` | `توقف_البرنامج` | Runtime failure identity: the program stopped ("the program stopped" / «توقف البرنامج») |
| `runtime.assertion-failed` | `سبب_تشغيل_فشل_تأكيد` | Reason of a stop by a failed assertion ("An assertion failed" / «فشل تأكيد») |
| — | `اطبع_فشل_تشغيل` | The one runtime-failure printing path (`std.process.failure`) |
| — | `البرنامج_بالإنجليزية` | Whether the program speaks English: the primary language of `لغة_من_البيئة()` is not `ar` |
| — | `أبلغ_عن_خطأ_نقطة_الدخول` | Report the error `main` returned |
| — | `إطار_فشل_تشغيل` | iSpeak frame of a runtime failure (`std.process.failure_text`, written by the compiler) |

### Renamed spellings

Some spellings were renamed: the old word did not mean the concept, or the concept took a shorter
word. A renamed spelling is no longer accepted. A renamed keyword spelling is no keyword: it
lexes as an ordinary identifier, and each place it is written where the keyword was is an error,
`SULTANC-SYNTAX-RENAMED-SPELLING`, with a machine-applicable fix that writes the new spelling.
The renamed contextual names (the Option type and its constructor, result's error constructor,
the word of a range pattern) are rejected the same way where they are read as what they named; a
local named `اختيار` or `مدى` is an ordinary name. The former declaration forms are rejected with
`SULTANC-PARSE-FORMER-DECLARATION`, whose fix writes the new form.

| English | Old | New | Why |
| --- | --- | --- | --- |
| `while` | `بينما` | `طالما` | `طالما` means "as long as", which is what the loop tests. `بينما` is a time adverb ("during", "whereas"), a calque of English *while*. |
| `break` | `اخرج_من_حلقة` | `اخرج` | One word: "get out". |
| `continue` | `تابع_حلقة` | `استمر` | One word: "go on". |
| `comptime` | `وقت_الترجمة` | `ترجمة` | One word: the compiler's own work, "translation". |
| `unsafe` | `غير_آمن` | `خطر` | One word: "danger". |
| `undefined` | `غير_معرف` | `مجهول` | One word: "unknown". |
| `float` | `عدد_عائم` | `عائم` | One word, as the width types `ع32`, `ع64` take its initial. |
| `module` | `وحدة` | `وحدة_نمطية` | `وحدة` alone is the ordinary word "unit", free for names; `وحدة_نمطية` is "module". |
| `void` (English) | `void` | `unit` | The type with one value and no data is the unit type; Arabic `فراغ` is unchanged. |
| `type T = { ... };` | `نوع ن = { ... };` | `struct T { ... }` / `بنية ن { ... }` | A record is declared with its own keyword; `type` / `نوع` declares an alias only. |
| `type T = \| A \| B;` | `نوع ت = \| أ \| ب;` | `enum T { A, B }` / `تعداد ت { أ، ب }` | An enum is declared with its own keyword, its constructors between braces. |
| `range a..b` (a pattern) | `مدى أ..ب` | `a..=b` | A range pattern is written bare, and `a..b` now stops before b: the old pattern, which included b, is `a..=b`. |
| `err` constructor | `خطأ` (`نتيجة.خطأ`) | `فشل` (`نتيجة.فشل`) | `خطأ` is also `false`; `فشل` ("failure") names the error case alone. |
| entry function `main` | the project nickname "the castle" | `الرئيسية` | `الرئيسية` means "the main (function)", the standard term. The old name, "the castle", was a project nickname; it is no longer recognised at all, so a program whose only entry function still has it reports `SULTANC-ENTRYPOINT-NOT-FOUND`. |
| `let` | `دع` | `ليكن` | `ليكن` is how Arabic states "let": «ليكن س عددًا صحيحًا» ("let x be an integer") is the mathematics textbook phrasing, and a binding declares what a name is. `دع` is the imperative of «ودع», "leave, let go" («دعنا نحسب», «دع هذا»), so `دع العدد…` read as "leave the number…". |
| `option` | `اختيار` | `اختياري` | `اختياري` means "optional", the standard word for an optional field or value. `اختيار` is the noun "choice" (and, in the compiler, instruction *selection*). |
| `some` / `Some` | `بعض` (`اختيار.بعض`) | `موجود` (`اختياري.موجود`) | `موجود` says "a value is present". Arabic `بعض` is partitive ("some of", "part of"), while the constructor means "there is a value x". |
| `uint` | `غير_موقع` | `طبيعي` | `طبيعي` is a natural number. **It includes 0** («طبيعي: عدد صحيح ≥ 0، يشمل الصفر»), although many Arabic sources start the natural numbers at 1. `غير_موقع` was a calque: `موقَّع` means "signed" as in a signed document. |
| `u8`, `u16`, `u32`, `u64` | `غ8`, `غ16`, `غ32`, `غ64` | `ط8`, `ط16`, `ط32`, `ط64` | The fixed-width natural types take the initial of `طبيعي`, as `ص8` takes that of `صحيح`. |
| `std.debug` | `المكتبة.تصحيح` | `المكتبة.تدقيق` | `تصحيح` is the core trait Debug's name. |
| `std.sync` | `المكتبة.تزامن` | `المكتبة.مزامنة` | `تزامن` is the core trait Sync's name. |

The renamed keyword spellings are rows of `tools/generate/registry/token_registry.def`
(`SULTANC__KEYWORD_RENAMED__`), the renamed contextual type spellings rows of
`tools/generate/registry/type_registry.def` (`SULTANC__TYPE_CONTEXTUAL_RENAMED__`); the
constructor spellings are matched in `compiler/frontend/types/type_semantic_shape_queries.sn`,
and `compiler/frontend/former_syntax.sn` finds the former spellings and forms in a module's
tokens. Rewrite sources with the lexer-based tool, which changes only the renamed tokens (never
strings, comments or longer identifiers) and is idempotent:

```sh
python3 tools/rename/rename_tokens.py --wave 9 --collisions path/to/sources   # names that are new keywords
python3 tools/rename/rename_tokens.py --wave 9 --constructors path/to/sources # names spelled as renamed keywords
python3 tools/rename/rename_tokens.py --wave 9 path/to/sources                # the wave's renames, forms and ranges
python3 tools/rename/rename_tokens.py --wave 9 --check path/to/sources        # counts what is left
python3 tools/rename/rename_tokens.py --wave 1 path/to/sources   # بينما -> طالما
python3 tools/rename/rename_tokens.py --wave 7 path/to/sources   # the entry function -> الرئيسية
python3 tools/rename/rename_tokens.py --wave 8 path/to/sources   # دع -> ليكن
python3 tools/rename/rename_tokens.py --wave 2 path/to/sources   # اختيار -> اختياري, اختيار.بعض -> اختياري.موجود
python3 tools/rename/rename_tokens.py --wave 3 path/to/sources   # غير_موقع -> طبيعي, غN -> طN
python3 tools/rename/rename_tokens.py --wave 3 --segments path/to/sources   # أصغر_غير_موقع -> أصغر_طبيعي
```

Wave 9 renames the identifiers that the wave's new keywords took first (`--collisions`): a name
spelled `عائم`, `اخرج`, `استمر`, `ترجمة`, `خطر`, `مجهول`, `بنية`, `تعداد`, `سمة`, `نفذ`,
`ديناميكي`, `unit`, `struct`, `enum`, `trait`, `impl` or `dyn` takes another (std's exit function
`اخرج` is `اخرج_من_البرنامج`, its module `خروج`). It also rewrites each range whose `..` had an
end, which the old `..` included: `v[a..b]` becomes `v[a..=b]`, `v[..b]` becomes `v[..=b]`, and
`a..` and `..` stay.

Names built on the unsigned types follow them (`--segments`): the segment `غير_موقع` becomes `طبيعي` (`أصغر_طبيعي`, `طبيعي_إلى_نص`, `عدد_صحيح_طبيعي`), the feminine adjective `غير_موقعة` becomes `طبيعية` (`قيمة_حجة_رسالة.طبيعية`, `قيمة_طبيعية_عشرية_ويب`), `لغير_موقع` becomes `لطبيعي` (`سالب_لطبيعي`), and a width segment `غ8`…`غ64` becomes `ط8`…`ط64` (`ألحق_ط32_كوف`, `اقرأ_ط16_صغير`). Every other use of the word `غير` is unchanged. A public std name keeps its old name as an alias (`عام مرادف أصغر_غير_موقع = أصغر_طبيعي;`, `عام مرادف خطأ_تحليل_عدد.سالب_لغير_موقع = خطأ_تحليل_عدد.سالب_لطبيعي;`); the pass leaves that alias table alone.

## Compiler terms

| English | Arabic |
| --- | --- |
| declaration | `تصريح` |
| value | `قيمة` |
| semantic symbol | `رمز_دلالي` |
| module ID | `معرف_وحدة` |
| logical module path | `مسار_وحدة_منطقي` |
| filesystem path | `مسار_نظام_الملفات` |
| reference | `مرجع` |
| ownership | `ملكية` |
| borrow | `استعارة` |
| move | `نقل` |
| lifetime | `فترة_حياة` (plural `فترات_حياة`) |
| lifetime parameter | `معامل_فترة_حياة` |
| lifetime elision | `حذف` (`حذف فترة الحياة`) |
| lowering | `خفض` |
| basic block | `كتلة_أساسية` |
| runtime service | `خدمة_تشغيل` |
| compiler backend | `خلفية_المترجم` |
| compilation target | `هدف_الترجمة` |
| ABI | `واجهة_ثنائية` |
| register allocation | `تخصيص_السجلات` |
| virtual register | `سجل_افتراضي` |
| physical register | `سجل_فعلي` |
| compiler driver | `منسق_المترجم` |
| module loading | `تحميل_وحدة` |
| tuple `let` (destructuring) | `ليكن` المفككة (`تفكيك`) |
| macro | `مجمل` (keyword: `macro` / `مجمل`, contextual) |
| expansion (what a macro writes) | `تفصيل` |
| rule (pattern `->` expansion) | `قاعدة` |
| capture (`$name: kind`) | `التقاط` |
| fragment kind | `صنف الجزء` |
| hygiene | `صحة` |
| quote (`quote { ... }`) | `اقتبس`; the quoted value `مقتبس` |
| generator (`@@generator`) | `مولد` |
| generator kinds: derive, attribute, function | `اشتقاق`, `وسم`, `نداء` |
| syntax API (`std.meta.syntax`) | `انعكاس.نحو` |
| token, tokens | `رمز`, `رموز` |
| ident (a name with its place) | `معرف` |
| item (a declaration) | `تصريح` |
| field, constructor (enum case) | `حقل`, `منشئ` |
| diagnostic | `تشخيص` |
| ToTokens | `إلى_رموز` |
| include_text!, include_bytes! | `ضمن_نصا!`, `ضمن_بايتات!` |
| conditional compilation | `ترجمة شرطية` |
| configuration (`cfg`, `@@cfg`, `cfg!`) | `تكوين` (`@@تكوين`, `تكوين!`) |
| conditional attribute (`@@cfg_attr`) | `وسم_مشروط` |
| configuration predicate; `all`, `any`, `not` | `مسند تكوين`; `كل`, `أي`, `ليس` |
| configuration option, expected option | `خيار تكوين`, `خيار متوقع` |
| `target_os`, `target_arch`, `target_family` | `نظام_تشغيل_الهدف`, `معمارية_الهدف`, `عائلة_الهدف` |
| `target_env`, `target_abi`, `target_endian` | `بيئة_الهدف`, `واجهة_الهدف_الثنائية`, `ترتيب_بايتات_الهدف` |
| `target_pointer_width`, `target_vendor`, `target_has_atomic` | `عرض_مؤشر_الهدف`, `مورد_الهدف`, `للهدف_ذري` |
| `unix`, `windows`, `test`, `debug_assertions`, `feature` | `يونكس`, `ويندوز`, `اختبار`, `تأكيدات_التصحيح`, `ميزة` |
| `target_feature`, `panic` | `ميزة_الهدف`, `إنهيار` |
| `target_thread_local` | `محلي_خيط_الهدف` |
| `cfg_select!` | `اختر_تكوينا!` |

Compiler terminology names the exact concept rather than translating an ambiguous English word
mechanically. Terms such as *target*, *object*, *load* and *store* carry enough context to
distinguish compilation targets, object files, module loading and memory operations.

## Verbs used in std names

Names follow a verb dictionary: `أنشئ` creates, `اقرأ` reads, `اضبط` sets, `أزل` removes an item
(a prefix, a variable), `امسح` clears, `احذف` deletes files, `هل_…` asks a question, `حلل` parses,
`حول_…_إلى_…` converts, `ابدأ` starts, `خذ` takes a value out of its owner and leaves the owner empty,
`تفقد` polls without waiting, `اقفل` and `افتح_قفل` lock and unlock, `حاول_…` is the non-waiting
attempt, `نفذ` runs something, `انتظر` / `أيقظ` / `نبه` wait, wake and notify, `أرسل` / `استقبل`
send and receive, `أسقط` drops an end, `استنسخ` clones and `نسق` formats.

## Errors and locales (std.error)

`std.error` ([Errors](errors.md)) names are Arabic, with English aliases (`مرادف`). The boolean
`خطأ` / `false` and the result variants `نتيجة.نجح` / `نتيجة.خطأ` keep their names.

### Error values

| English | Arabic | Meaning |
| --- | --- | --- |
| `Error` | `فشل` | The common error value (`std.error.failure`) |
| `error` (package) | `أخطاء` | `std.error` / `المكتبة.أخطاء` |
| domain | `النطاق` | Owner part of an error's identity |
| kind | `النوع` | Machine part of an error's identity |
| cause | `السبب` | The error an error wraps |
| note | `ملاحظة` | Extra line added to an error |
| `error_new` | `فشل_من` | Ad-hoc error |
| `error_with_kind` | `فشل_بهوية` | Error with an identity |
| `error_caused_by` | `فشل_بسبب` | Ad-hoc error wrapping a cause |
| `error_with_kind_caused_by` | `فشل_بهوية_وسبب` | Error with an identity wrapping a cause |
| `error_copy` | `انسخ_فشل` | Deep copy |
| `error_message` | `رسالة_فشل` | The message |
| `error_domain` | `نطاق_فشل` | The domain |
| `error_kind` | `نوع_فشل` | The kind |
| `error_has_cause` | `له_سبب` | Whether there is a cause |
| `error_cause` | `سبب_فشل` | The direct cause |
| `error_notes` | `ملاحظات_فشل` | The notes |
| `error_is` | `هل_من_نوع` | Identity search through the cause chain |
| `error_add_note` | `أضف_ملاحظة` | Append a note |
| `error_describe` | `صف_فشل` | Developer rendering |
| `error_print` | `اطبع_فشل` | Developer rendering on standard error |
| `error_from_os_error_class` | `فشل_من_فئة_خطأ_نظام` | From std.fs's error class |
| `error_from_fs_error` | `فشل_من_خطأ_ملف` | From a std.fs status |
| `error_from_io_error` | `فشل_من_خطأ_دخل_خرج` | From a std.io status |
| `error_from_process_error` | `فشل_من_خطأ_عملية` | From a std.process status |
| `error_from_integer_parse_error` | `فشل_من_خطأ_تحليل_عدد` | From a std.text.number parse error |
| `error_from_json_error` | `فشل_من_خطأ_جسون` | From a std.json error |
| `error_from_ip_parse_error` | `فشل_من_خطأ_تحليل_آيبي` | From a std.net IP parse error |
| `error_from_socket_address_parse_error` | `فشل_من_خطأ_تحليل_عنوان_مقبس` | From a std.net socket-address parse error |
| `with_context` | `مع_سياق` | On an error, wrap it as the cause of a new one (`std.error.context`) |
| `to_error` | `إلى_فشل` | Convert a typed error with a converter function value |
| `with_note` | `مع_ملاحظة` | On an error, add a note |

`ملاحظة: ` and `بسبب: ` are the fixed connector words of `صف_فشل`, which renders in Arabic only.

### Languages and locales

| English | Arabic | Meaning |
| --- | --- | --- |
| language version | `نسخة لغة` | The message of an error in another language, under a BCP 47 tag |
| language tag | `وسم لغة` | A BCP 47 tag such as `ar-SA` |
| locale | `لغة` | A language priority list passed as a value (`std.text.language`) |
| `Locale` | `لغة` | The locale type |
| `error_add_language_version` | `أضف_نسخة_لغة` | Add the message in a language |
| `error_text_in` | `نص_فشل_بلغة` | An error's message for a locale (RFC 4647 lookup) |
| `error_describe_in` | `صف_فشل_بلغة` | Developer rendering for a locale |
| `error_print_in` | `اطبع_فشل_بلغة` | Developer rendering for a locale on standard error |
| `note: ` / `caused by: ` | `ملاحظة: ` / `بسبب: ` | Connector words of `صف_فشل_بلغة`: Arabic for an Arabic locale or none, English otherwise |
| `locale_from_tag` | `لغة_من_وسم` | A locale of one tag |
| `locale_from_accept_language` | `لغة_من_قبول_اللغة` | A locale from an HTTP Accept-Language header |
| `locale_from_environment` | `لغة_من_البيئة` | The program's locale (`std.text.system_language`) |
| `locale_tags` | `وسوم_لغة` | A locale's tags |
| `locale_tag` | `وسم_لغة` | A locale's most preferred tag |
| `locale_language` | `اللغة_الأساسية` | The primary language of that tag |
| `locale_copy` | `انسخ_لغة` | Copy a locale |
| `is_language_tag` | `وسم_لغة_صالح` | Whether a text is a well-formed BCP 47 tag |
| `normalize_language_tag` | `طبع_وسم_لغة` | A tag in canonical case |
| `language_tag_base` | `اللغة_الأساسية_لوسم` | A tag's primary language subtag |
| `truncate_language_tag` | `اختصر_وسم_لغة` | One RFC 4647 lookup fallback step |

### Text direction (std.text.bidi)

| English | Arabic | Meaning |
| --- | --- | --- |
| `text_direction` | `اتجاه_نص` | A text direction (`std.text.bidi`) |
| `text_direction.neutral` | `اتجاه_نص.محايد` | Neutral |
| `text_direction.left_to_right` | `اتجاه_نص.من_اليسار_إلى_اليمين` | Left to right |
| `text_direction.right_to_left` | `اتجاه_نص.من_اليمين_إلى_اليسار` | Right to left |
| `text_direction_of` | `اتجاه_النص` | Direction of a text's first strong character |
| `bidi_isolate` | `اعزل_اتجاه` | Wrap a text in U+2068 … U+2069 |
| `bidi_isolate_in` | `اعزل_اتجاه_في` | Isolate a text when its direction differs from the context's |

## std vocabulary by area

The tables below list the public names of std with their English aliases. A blank module cell
continues the module above it.

### Files and paths (std.fs)

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.fs.links | `symlink` | `أنشئ_وصلة_رمزية` | create a symbolic link |
| | `read_link` | `اقرأ_وصلة_رمزية` | read a link's target |
| | `hard_link` | `أنشئ_وصلة_صلبة` | create a hard link |
| std.fs.permissions | `permissions` | `اقرأ_أذونات` | permission bits of a path |
| | `set_permissions` | `اضبط_أذونات` | chmod |
| | `is_readonly` | `هل_للقراءة_فقط` | whether a mode denies writing |
| std.fs.attributes | `truncate_file` | `اقتطع_الملف` | set a file's length |
| | `file_handle_set_len` | `اقتطع_مقبض_ملف` | set the length through a handle |
| | `set_file_times` | `اضبط_أوقات_الملف` | set access and modification times |
| | `os_error_class_of` | `فئة_خطأ_حد_نظام` | classify a std.os boundary error |
| std.fs.canonical | `absolute` | `حول_إلى_مسار_مطلق` | make a path absolute (lexically) |
| | `canonicalize` | `مسار_قانوني` | resolve links, `.` and `..` |
| | `host_path_flavor` | `صيغة_مسار_المضيف` | the host's path flavor |
| std.fs.temporary | `temp_file` | `ملف_مؤقت` | a created temporary file (path and handle) |
| | `create_temp_dir / create_temp_dir_in` | `أنشئ_دليلا_مؤقتا / أنشئ_دليلا_مؤقتا_في` | new temporary directory |
| | `create_temp_file / create_temp_file_in` | `أنشئ_ملفا_مؤقتا / أنشئ_ملفا_مؤقتا_في` | new temporary file |
| | `close_temp_file` | `أغلق_ملفا_مؤقتا` | close it, keep the path |

| std.fs.lock | `file_lock / file_lock_shared` | `اقفل_الملف / اقفل_الملف_مشتركا` | lock a whole file, exclusive / shared |
| | `file_try_lock / file_try_lock_shared` | `حاول_قفل_الملف / حاول_قفل_الملف_مشتركا` | `try_lock` / `try_lock_shared` |
| | `file_unlock` | `افتح_قفل_الملف` | `unlock` |
| | `try_lock_error (would_block, os)` | `خطأ_محاولة_قفل (ستحظر، نظام)` | why a non-waiting lock failed |

### Environment (std.env)

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.env.variables | `environment_entry` | `مدخل_بيئة` | one NAME=VALUE pair |
| | `environment_variables` | `متغيرات_البيئة` | all variables |
| | `home_directory` | `الدليل_الرئيسي` | the user's home directory |
| | `set_current_directory` | `غير_دليل_العمل` | change the working directory |
| std.env.variables | `set_environment_variable` | `اضبط_متغير_بيئة` | set a variable of this process |
| | `remove_environment_variable` | `أزل_متغير_بيئة` | remove a variable of this process |
| std.env.system | — | `متغير_بيئة_النظام`, `دليل_العمل_للنظام`, `الدليل_المؤقت_للنظام` | the environment as the system holds it (what the compiler reads) |
| std.env.table | — | `جدول البيئة` | the environment table std owns |

### Processes (std.process)

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.process.command | `command` | `أمر` | a command to run |
| | `stdio (inherit, null, piped)` | `مصدر_تيار (وراثة، فارغ، التقاط)` | what a child stream is connected to |
| | `command_output` | `ناتج_أمر` | status and captured output |
| | `command_error (spawn, io, wait)` | `خطأ_أمر (تشغيل، دخل_خرج، انتظار)` | where running a command failed |
| | `new_command` | `أنشئ_أمرا` | new command |
| | `command_arg / command_args` | `أضف_وسيطة_للأمر / أضف_وسائط_للأمر` | add arguments |
| | `command_env / command_env_remove / command_env_clear` | `اضبط_بيئة_للأمر / أزل_بيئة_من_الأمر / امسح_بيئة_الأمر` | the child's environment |
| | `command_current_dir` | `اضبط_دليل_الأمر` | the child's working directory |
| | `command_stdin / command_stdout / command_stderr` | `اضبط_دخل_الأمر / اضبط_خرج_الأمر / اضبط_خطأ_الأمر` | stream choices |
| | `command_input` | `اضبط_بيانات_دخل_الأمر` | input bytes |
| | `command_status / command_output_of` | `شغل_الأمر / اجمع_خرج_الأمر` | run (status) / run and collect output |
| | `exit_success` | `هل_نجح_الأمر` | exit status 0 |

#### Streaming children

A child's standard error is `أخطاء` ("errors"), so it never reads as the boolean `خطأ`.

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.process.command | `command_spawn` | `ابدأ_الأمر` | start the command as a running child |
| | `command_child` | `طفل_أمر` | a running child |
| | `child_stdin / child_stdout / child_stderr` | `دخل_طفل / خرج_طفل / خرج_طفل` | a stream taken from the child |
| | `child_take_stdin / child_take_stdout / child_take_stderr` | `خذ_دخل_الطفل / خذ_خرج_الطفل / خذ_أخطاء_الطفل` | take a stream out of the child |
| | `child_stdin_write / child_stdout_read` | `اكتب_دخل_طفل / اقرأ_خرج_طفل` | the std.io writer and reader shapes |
| | `child_stdin_close / child_stdout_close` | `أغلق_دخل_طفل / أغلق_خرج_طفل` | close a taken stream |
| | `child_write_stdin / child_close_stdin` | `اكتب_إلى_الطفل / أغلق_دخل_الطفل` | write all to, or close, the child's input |
| | `child_close_streams` | `أغلق_تيارات_الطفل` | close every pipe the child still holds (no destructors) |
| | `child_read_stdout / child_read_stderr` | `اقرأ_خرج_الطفل / اقرأ_أخطاء_الطفل` | read what the child wrote |
| | `child_wait / child_try_wait / child_kill` | `انتظر_الطفل / تفقد_الطفل / اقتل_الطفل` | wait, poll without waiting, kill |
| | `child_wait_with_output` | `انتظر_خرج_الطفل` | wait and collect the remaining output |
| | `child_id` | `معرف_عملية_الطفل` | the process ID |

### Input and output (std.io)

`مخزن` is a buffer, `مصدر` a source a reader reads, and `مصب` a sink a writer pours into.

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.io.print | `standard_stream (stdout, stderr)` / `stdout` / `stderr` | `وجهة_تيار_قياسي (خرج، خطأ)` / `الخرج_القياسي` / `الخطأ_القياسي` | standard output and error as writers |
| std.io.read_line | `standard_input` / `stdin` / `stdin_read` | `دخل_قياسي` / `الدخل_القياسي` / `اقرأ_من_الدخل_القياسي` | standard input as a reader |
| std.io.buffered_reader | `BufRead` | `قراءة_مخزنة` | a reader with a buffer of its own |
| | `fill_buf / buffer / consume` | `املأ_المخزن / المخزن_المتاح / استهلك` | fill, show and use the buffer |
| | `read_until / skip_until / read_line / has_data_left` | `اقرأ_حتى_فاصل / تخط_حتى_فاصل / اقرأ_سطرا / هل_بقي_مدخل` | delimited reads |
| | `lines / split / bytes` | `سطور / قسم / بايتات` | the iterators `line_iterator`, `split_iterator`, `byte_iterator` (`مكرر_أسطر`، `مكرر_أجزاء`، `مكرر_بايتات`) |
| | `buffered_reader` | `قارئ_مخزن` | a buffer in front of any reader |
| std.io.buffered_writer | `buffered_writer / line_writer` | `كاتب_مخزن / كاتب_أسطر` | a buffer in front of any writer; one that passes lines on |
| | `buffered_write_all / flush / buffered_writer_into_parts` | `اكتب_الكل_مخزنا / أفرغ_الكاتب_المخزن / أجزاء_الكاتب_المخزن` | write, flush, take apart |
| std.io.cursor | `cursor_read / cursor_write / cursor_seek` | `اقرأ_من_مؤشر / اكتب_في_مؤشر / حرك_مؤشر` | streams over bytes in memory |
| std.io.adapters | `empty / repeat / sink` | `أنشئ_مصدرا_فارغا / كرر_بايتا / أنشئ_مصبا` | the empty source, the repeating source, the sink |
| std.io.codecs | `StreamCodec` | `مرمز_تدفقي` | a codec that takes its input in pieces |
| | `codec_reader / codec_writer` | `قارئ_مرمز / كاتب_مرمز` | a reader that decodes, a writer that encodes |
| std.encoding | `utf8_decoder / base64_encoder / base64_decoder / hex_decoder` | `مفكك_يوتيف8 / مرمز_قاعدة64 / مفكك_قاعدة64 / مفكك_سداسي` | incremental codecs |
| std.compression | `deflate_encoder / deflate_decoder / gzip_encoder / gzip_decoder` | `مرمز_ديفليت / مفكك_ديفليت / مرمز_جي_زيب / مفكك_جي_زيب` | compression in pieces |
| std.io.writer | `copy` | `انسخ_المحتوى` | copy a whole reader into a writer |

### Networking (std.net)

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.net.options | `reuse_address / reuse_port / tcp_nodelay / keepalive / …` | `خيار_إعادة_استخدام_العنوان / خيار_إعادة_استخدام_المنفذ / خيار_بلا_تأخير_تي_سي_بي / خيار_إبقاء_حي / …` | one `socket_option` (`خيار_مقبس`) each: `خيار_` and the case's name |
| std.net.socket_names | `udp_datagram` | `حزمة_يو_دي_بي` | a received datagram and its sender |
| | `udp_send_to / udp_recv_from` | `أرسل_إلى_يو_دي_بي / استقبل_من_يو_دي_بي` | datagrams to/from an address |
| | `udp_local_addr / udp_peer_addr` | `العنوان_المحلي_يو_دي_بي / عنوان_نظير_يو_دي_بي` | socket names |
| | `tcp_local_addr / tcp_peer_addr / tcp_listener_local_addr` | `العنوان_المحلي_تي_سي_بي / عنوان_نظير_تي_سي_بي / العنوان_المحلي_لمستمع_تي_سي_بي` | socket names |
| std.net.tcp | `tcp_connect_timeout` | `اتصل_تي_سي_بي_بمهلة` | connect within a duration |
| std.net | `…_set_nonblocking / …_raw_descriptor / …_take_error` | `اضبط_…_غير_حاصر / واصف_… / اسحب_خطأ_…` | non-blocking mode, the OS descriptor, the pending error (`سحب` takes it and clears it) |

`استطلاع` (polling) is the act of asking which sources are ready; `مستطلع` is the one that asks.

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.net.poll | `socket_poll` | `مستطلع_مقابس` | a registry of sockets and their readiness |
| | `event_token / event_token_new` | `رمز_حدث / أنشئ_رمز_حدث` | the caller's name for a source |
| | `EventSource` | `مصدر_استطلاع` | anything with a descriptor |
| | `socket_poll_register / socket_poll_reregister / socket_poll_deregister` | `سجل_مصدرا / أعد_تسجيل_مصدر / ألغ_تسجيل_مصدر` | watch a source, change it, stop |
| | `socket_poll_wait` | `استطلع_المقابس` | wait for events |
| | `socket_event / socket_events` | `حدث_مقبس / أحداث_مقابس` | one ready source / the events of a wait |
| std.os.poll | `poll_interest (read, write, both)` | `اهتمام_مستطلع (قراءة، كتابة، كلاهما)` | the directions a source is watched for |

`يونكس` names the socket family, as `تي_سي_بي` names TCP.

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.net.unix | `unix_socket_addr (unnamed, pathname, abstract_name)` | `عنوان_يونكس (بلا_اسم، مسار، مجرد)` | a Unix socket address: unnamed, a path or an abstract name |
| | `unix_listener / unix_stream / unix_datagram` | `مستمع_يونكس / تدفق_يونكس / مقبس_رسائل_يونكس` | `UnixListener` / `UnixStream` / `UnixDatagram` |
| | `unix_listener_bind / unix_accept / unix_connect` | `اربط_مستمع_يونكس / اقبل_يونكس / اتصل_يونكس` | (also `…_بعنوان` / `…_addr`) |
| | `unix_read / unix_write / unix_shutdown` | `اقرأ_يونكس / اكتب_يونكس / أوقف_يونكس` | stream I/O |
| | `unix_local_addr / unix_peer_addr / unix_listener_local_addr` | `العنوان_المحلي_يونكس / عنوان_نظير_يونكس / العنوان_المحلي_لمستمع_يونكس` | socket names |
| | `unix_datagram_bind / unix_datagram_unbound / unix_datagram_connect` | `اربط_رسائل_يونكس / رسائل_يونكس_بلا_ربط / اتصل_رسائل_يونكس` | datagram sockets |
| | `unix_send_to / unix_recv_from / unix_send / unix_recv` | `أرسل_إلى_يونكس / استقبل_من_يونكس / أرسل_رسائل_يونكس / استقبل_رسائل_يونكس` | datagrams |
| | `unix_datagram_packet` | `حزمة_يونكس` | a received datagram and its sender |
| | `unix_abstract_supported` | `هل_العنوان_المجرد_مدعوم` | whether abstract names exist here |

### Time (std.time)

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.time.duration_text | `format_duration / parse_duration` | `نسق_المدة / حلل_المدة` | duration text such as `1h2m3.5s` |
| | `duration_error (invalid_format, unknown_unit, overflow)` | `خطأ_مدة (صيغة_غير_صالحة، وحدة_مجهولة، تجاوز)` | parse errors |
| | `duration_abs / duration_divide` | `مطلق_المدة / اقسم_المدة` | checked abs and division |
| std.time.duration_float | `duration_seconds_f64 / duration_from_seconds_f64` (and f32) | `ثواني_المدة_ع64 / مدة_من_ثواني_ع64` (and ع32) | float seconds |

### Numbers and math

`ملتف` ("wrapped around") names modular arithmetic, `متحقق` ("checked") an operation that answers `اختياري.لا_شيء` on overflow and `مشبع` ("saturated") one that clamps at the type's bounds, as `std.math.integer` names its checked and saturating functions (`جمع_طبيعي_متحقق`, `جمع_طبيعي_مشبع`). The type comes between the operation and the kind: `جمع_ط32_ملتف`. A shift is feminine (`إزاحة`), so its adjective is `ملتفة`.

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.math.trigonometry | `sin_f64 / cos_f64 / tan_f64` | `جيب64 / جيب_تمام64 / ظل64` | sine, cosine, tangent (also …32) |
| std.math.big_integer | `big_int`, `big_zero`, `big_from_int`, `big_from_uint`, `big_to_int`, `big_to_uint`, `big_from_bytes`, `big_to_bytes` | `عدد_كبير`, `كبير_صفر`, `كبير_من_عدد`, `كبير_من_طبيعي`, `كبير_إلى_عدد`, `كبير_إلى_طبيعي`, `كبير_من_بايتات`, `بايتات_الكبير` | an arbitrary-precision signed integer ("big number"); construction and conversion |
| | `big_from_T`, `big_to_T` (T = `i8`…`i128`, `u8`…`u128`) | `كبير_من_T`, `كبير_إلى_T` (T = `ص8`…`ص128`, `ط8`…`ط128`) | from a fixed-width integer; back to it, none when it does not fit |
| | `parse_big`, `parse_big_radix`, `big_to_text`, `big_to_text_radix` | `حلل_كبيرا`, `حلل_كبيرا_بأساس`, `كبير_إلى_نص`, `كبير_إلى_نص_بأساس` | text in base 10 or any base 2 to 36 |
| | `big_add`, `big_sub`, `big_mul`, `big_div`, `big_rem`, `big_div_rem`, `big_rem_euclid`, `big_neg`, `big_abs`, `big_pow`, `big_gcd`, `big_sqrt` | `اجمع_كبيرين`, `اطرح_كبيرين`, `اضرب_كبيرين`, `اقسم_كبيرين`, `باقي_الكبيرين`, `اقسم_كبيرين_مع_باق`, `باقي_إقليدي_للكبير`, `سالب_الكبير`, `مطلق_الكبير`, `قوة_الكبير`, `القاسم_المشترك_الأكبر_للكبيرين`, `جذر_الكبير` | arithmetic; truncated division, Euclidean remainder, power, gcd, integer square root |
| | `big_shl`, `big_shr`, `big_and`, `big_or`, `big_xor`, `big_not` | `ازح_الكبير_يسارا`, `ازح_الكبير_يمينا`, `و_بتي_للكبيرين`, `أو_بتي_للكبيرين`, `أو_حصري_للكبيرين`, `تمم_الكبير` | shifts and bitwise operations on the two's complement |
| | `big_cmp`, `big_is_zero`, `big_is_negative`, `big_signum`, `big_bits` | `قارن_كبيرين`, `هل_الكبير_صفر`, `هل_الكبير_سالب`, `إشارة_الكبير`, `بتات_الكبير` | comparison, sign and bit length |
| language | `x as f64`, `y as i32` | `س مثل ع64`, `ص مثل ص32` | float/integer conversion (see [Type system](type-system.md), "Numeric casts") |
| std.math.float | `f64_to_bits / f64_from_bits` | `بتات_ع64 / ع64_من_بتات` | IEEE 754 bit patterns (also `…ع32`) |
| std.math.wrapping | `wrapping_add_T / wrapping_sub_T / wrapping_mul_T` | `جمع_T_ملتف / طرح_T_ملتف / ضرب_T_ملتف` | modulo 2^N |
| | `wrapping_shl_T / wrapping_shr_T` | `إزاحة_يسرى_T_ملتفة / إزاحة_يمنى_T_ملتفة` | shift by the amount modulo the width |
| | `checked_add_T / checked_sub_T / checked_mul_T` | `جمع_T_متحقق / طرح_T_متحقق / ضرب_T_متحقق` | none on overflow |
| | `saturating_add_T / saturating_sub_T / saturating_mul_T` | `جمع_T_مشبع / طرح_T_مشبع / ضرب_T_مشبع` | clamped |
| compiler intrinsics | — | `بدائي_جمع_ملتف`, `بدائي_طرح_ملتف`, `بدائي_ضرب_ملتف`, `بدائي_إزاحة_يسرى_ملتفة`, `بدائي_إزاحة_يمنى_ملتفة` | reached through private aliases, as `بدائي_بتات_ع64` |
| std.math.float | `copysign_f64 / round_ties_even_f64 / mul_add_f64` (and f32) | `نسخ_إشارة64 / تقريب_زوجي64 / ضرب_جمع_مدمج64` (and …32) | IEEE copysign, roundToIntegralTiesToEven, fused multiply-add (see [Type system](type-system.md), "Float operations") |
| compiler intrinsics | — | `بدائي_جذر_تربيعي_عائم`, `بدائي_قيمة_مطلقة_عائمة`, `بدائي_أرضية_عائمة`, `بدائي_سقف_عائم`, `بدائي_بتر_عائم`, `بدائي_تقريب_زوجي_عائم`, `بدائي_أدنى_عائم`, `بدائي_أقصى_عائم`, `بدائي_نسخ_إشارة_عائمة`, `بدائي_ضرب_جمع_مدمج_عائم` | the float primitives behind std.math.float; `أدنى`/`أقصى` are IEEE minimum/maximum |
| std.intrinsics | `count_leading_zeros_T / count_trailing_zeros_T / count_ones_T` | `عد_الأصفار_البادئة_T / عد_الأصفار_التابعة_T / عد_الآحاد_T` | bit counts, a u32 ([Intrinsics](intrinsics.md)) |
| | `byte_swap_T / rotate_left_T / rotate_right_T` | `قلب_البايتات_T / تدوير_لليسار_T / تدوير_لليمين_T` | byte swap; rotation by a u32 amount modulo the width |
| | `spin_hint / fence_acquire / fence_release / fence_sequential` | `تلميح_الانتظار / سور_الاكتساب / سور_الإطلاق / سور_تسلسلي` | the spin-wait hint and memory fences |
| | `cycle_counter / cycle_counter_error.unavailable` | `عداد_الدورات / خطأ_عداد_الدورات.غير_متاح` | the hardware tick counter, or none on the target |
| compiler intrinsics | — | `بدائي_أصفار_بادئة`, `بدائي_أصفار_تابعة`, `بدائي_عدد_الآحاد`, `بدائي_قلب_البايتات`, `بدائي_تدوير_يسار`, `بدائي_تدوير_يمين`, `بدائي_تلميح_انتظار`, `بدائي_عداد_الدورات` | the primitives behind std.intrinsics |

`T` is the type's own spelling (`ص8`…`ص64`, `ط8`…`ط64`, `عدد`, `طبيعي`) in Arabic and `i8`…`u64`, `int`, `uint` in English.

### Collections (std.collections and vector primitives)

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.collections.vector | `reverse_vector / rotate_left` | `اعكس_المتجه / دور_المتجه_يسارا` | reorder in place |
| | `index_of_by / contains_by` | `ابحث_في_المتجه / هل_يحتوي_المتجه` | search with an equality |
| | `position_min_by / position_max_by` | `موضع_الأصغر_في_المتجه / موضع_الأكبر_في_المتجه` | extremes with an ordering |
| language | `pop(v)` | `أزل_الأخير(م)` | remove the last element and return it as `اختياري` (see [Ownership](ownership.md), "Pop and truncate") |
| | `truncate(v, n)` | `اقتطع(م, ن)` | drop the elements past `n` (`ن: طبيعي`); the verb of `اقتطع_الملف` |
| std.collections.vector | `retain / dedup_by` | `احتفظ_في_المتجه / أزل_المتكرر_المتتالي` | keep the elements a predicate accepts / drop consecutive duplicates |
| | `remove_at / swap_remove / insert_at` | `أزل_عند / أزل_بالتبديل / أدرج_عند` | remove at an index (shifting) / remove by swapping in the last / insert at an index |
| | `clear_vector` | `امسح_المتجه` | remove every element (keeps the buffer) |
| language | `capacity(v)` | `سعة(م)` | elements the buffer holds before an append reallocates |
| | `reserve_exact(v, n)` | `احجز_سعة(م, ن)` | room for `ن` more elements, exactly (`ن: طبيعي`) |
| std.collections.vector | `with_capacity / reserve / shrink_to_fit` | `متجه_بسعة / احجز_في_المتجه / قلص_المتجه` | a new vector with room for n / reserve room (amortized) / release unused room |

### Text and floats (std.text)

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.text.transform | `split_whitespace / splitn / replacen` | `قسم_بالفراغات / قسم_النص_بحد / استبدل_في_النص_بحد` | splitting and replacing |
| | `strip_prefix / strip_suffix` | `أزل_البادئة / أزل_اللاحقة` | remove a prefix/suffix |
| | `to_ascii_lowercase / to_ascii_uppercase` | `حول_النص_إلى_صغير_أسكي / حول_النص_إلى_كبير_أسكي` | ASCII case |
| std.text.search | `count_matches / char_count / eq_ignore_ascii_case` | `عد_تكرارات_النص / عدد_محارف_النص / نصان_متساويان_بلا_حالة_أسكي` | counting and comparing |
| std.text.float | `f64_to_string / f32_to_string` | `ع64_إلى_نص / ع32_إلى_نص` | shortest round-trip text |
| | `parse_f64 / parse_f32`, `float_parse_error (empty, invalid_format)` | `حلل_ع64 / حلل_ع32`, `خطأ_تحليل_عائم (فارغ، صيغة_غير_صالحة)` | exact parsing |

### Formatting (std.fmt)

The verb is `نسق` ("arrange, format"): `نسق` formats, `نسق_في` formats into a formatter, `اكتب_منسقا` writes formatted text to a writer and `اطبع_…_منسقا` prints it; the formatter is `منسق` (the one who formats) and its spec `مواصفة`. `احش` (pad) fills to a width, as the fill character is `الحشو`. The package is `المكتبة.تنسيق` (`std.fmt`). See [Formatting](formatting.md).

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.fmt.fmt | `format` / `format_into` | `نسق` / `نسق_في` | format to new text / into an existing text or formatter |
| | `write_fmt` / `write_fmt_with` | `اكتب_منسقا` / `اكتب_منسقا_بمنسق` | `write!` to a std.io writer (with a reused formatter) |
| | `print_fmt` / `println_fmt` / `eprint_fmt` / `eprintln_fmt` | `اطبع_منسقا` / `اطبع_سطرا_منسقا` / `اطبع_خطأ_منسقا` / `اطبع_سطر_خطأ_منسقا` | `print!` / `println!` / `eprint!` / `eprintln!` |
| | `fmt_arg` (`int`, `uint`, `i8`…`u64`, `f32`, `f64`, `bool`, `char`, `text`, `bytes`, `ints`, `texts`, `list`, `custom`, `named`) | `قيمة_تنسيق` (`عدد`، `طبيعي`، `ص8`…`ط64`، `ع32`، `ع64`، `منطقي`، `حرف`، `نص`، `بايتات`، `أعداد`، `نصوص`، `قائمة`، `مخصص`، `مسمى`) | one argument; `مخصص` holds a closure (Display/Debug of a user type) |
| | `fmt_error` (`unclosed_brace`, `unmatched_close_brace`, `invalid_spec`, `unknown_type`, `named_argument`, `missing_argument`, `unused_argument`, `mismatched_type`, `invalid_count`, `write_failed`, `custom_failed`, `unknown_name`, `duplicate_name`, `positional_after_named`) | `خطأ_تنسيق` (`قوس_غير_مغلق`، `قوس_إغلاق_منفرد`، `مواصفة_غير_صالحة`، `نوع_غير_معروف`، `وسيط_مسمى`، `وسيط_مفقود`، `وسيط_غير_مستخدم`، `نوع_غير_مناسب`، `عدد_غير_صالح`، `فشل_الكتابة`، `فشل_مخصص`، `اسم_غير_معروف`، `اسم_مكرر`، `موضعي_بعد_مسمى`) | a format or formatting error |
| | `formatter` / `fmt_spec` | `منسق` / `مواصفة_تنسيق` | the formatter and its format spec |
| | `fmt_alignment` (`unknown`, `left`, `center`, `right`) | `محاذاة_تنسيق` (`بلا`، `يسار`، `وسط`، `يمين`) | `fmt::Alignment` |
| | `fmt_kind` (`display`, `debug`, `lower_hex`, `upper_hex`, `octal`, `binary`, `lower_exp`, `upper_exp`, `debug_lower_hex`, `debug_upper_hex`) | `صيغة_تنسيق` (`عرض`، `تصحيح`، `ست_عشري`، `ست_عشري_كبير`، `ثماني`، `ثنائي`، `أسي`، `أسي_كبير`، `تصحيح_ست_عشري`، `تصحيح_ست_عشري_كبير`) | the placeholder's type: `{}` `{:?}` `{:x}` `{:X}` `{:o}` `{:b}` `{:e}` `{:E}` `{:x?}` `{:X?}` |
| | `new_formatter` / `formatter_with_capacity` | `أنشئ_منسقا` / `أنشئ_منسقا_بسعة` | a formatter |
| | `formatter_text` / `take_formatter_text` / `formatter_length` / `formatter_clear` | `نص_المنسق` / `خذ_نص_المنسق` / `طول_المنسق` / `امسح_المنسق` | copy, move out, length, empty keeping the buffer |
| | `write_str` / `write_char` / `pad` | `اكتب_نصا_في_المنسق` / `اكتب_حرفا_في_المنسق` / `احش_نصا` | `Formatter::write_str`, `write_char`, `pad` |
| | `formatter_width` / `formatter_precision` / `formatter_fill` / `formatter_align` | `عرض_المنسق` / `دقة_المنسق` / `حشو_المنسق` / `محاذاة_المنسق` | the placeholder's width, precision, fill, alignment |
| | `formatter_alternate` / `formatter_sign_plus` / `formatter_sign_aware_zero_pad` / `formatter_kind` / `formatter_debug` | `المنسق_بديل` / `المنسق_بإشارة` / `المنسق_بأصفار` / `صيغة_المنسق` / `المنسق_للتصحيح` | `#`, `+`, `0`, the type, whether it is Debug |
| std.io.log | `log_fmt` | `سجل_منسقا` | a formatted log entry |
| std.error.from_fmt | `error_from_fmt_error` | `فشل_من_خطأ_تنسيق` | `خطأ_تنسيق` as `فشل` |
| std.text.float | `float_digits` / `f64_shortest_digits` / `f64_exact_digits` (and f32) | `أرقام_عائم` / `أرقام_ع64_الأقصر` / `أرقام_ع64_الدقيقة` (and ع32) | a float's decimal digits for formatters |
| | `f64_fixed_digits` / `f64_significant_digits` (and f32) | `أرقام_ع64_بخانات_كسرية` / `أرقام_ع64_بخانات_معنوية` (and ع32) | digits rounded half to even to N places after the point / N significant digits |

### Compression, checksums and hashes

Format names are transliterated as std already writes `جي_زيب` (gzip) and `تي_إل_إس` (TLS): `زد_ستد` (zstd), `إكس_زد` (xz), `إل_زد_إم_إيه` (LZMA), `إتش_باك` (HPACK); HTTP/2 is `ويب2` beside HTTP/1's `ويب1`. Compression uses the verbs of `std.compression.gzip`: `اضغط` (compress) and `فك_ضغط` (decompress).

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.compression.zstd | `zstd_compress` / `zstd_compress_with_options` | `اضغط_زد_ستد` / `اضغط_زد_ستد_بخيارات` | one zstd frame (RFC 8878), with or without the checksum |
| | `zstd_decompress` / `zstd_decompress_limited` / `zstd_decompress_with_dictionary` / `zstd_decompress_with_options` | `فك_ضغط_زد_ستد` / `…_بحد` / `…_بقاموس` / `…_بخيارات` | decode every frame; output limit, dictionary, window limit |
| std.compression.xz | `xz_compress`, `xz_decompress`, `xz_decompress_limited` | `اضغط_إكس_زد`, `فك_ضغط_إكس_زد`, `فك_ضغط_إكس_زد_بحد` | the .xz container |
| std.compression.lzma | `lzma_compress`, `lzma_decompress`, `lzma2_compress`, `lzma2_decompress` | `اضغط_إل_زد_إم_إيه`, `فك_ضغط_إل_زد_إم_إيه`, `اضغط_إل_زد_إم_إيه2`, `فك_ضغط_إل_زد_إم_إيه2` | .lzma files and raw LZMA2 |
| std.hash.xxh64 | `xxh64`, `xxh64_with_seed`, `xxh64_range` | `هاش_إكس_إكس_إتش64`, `…_ببذرة`, `…_لمدى` | XXH64 |
| std.checksum.checksum | `crc32_update`, `crc64`, `crc64_update` | `حدث_سي_ار_سي32`, `احسب_سي_ار_سي64`, `حدث_سي_ار_سي64` | incremental CRC-32; CRC-64/XZ |

### TLS and HTTP

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.tls.config | `tls_client_config_set_protocols`, `tls_server_config_set_protocols` | `اضبط_بروتوكولات_عميل_تي_إل_إس`, `اضبط_بروتوكولات_خادم_تي_إل_إس` | ALPN lists (RFC 7301) |
| std.tls.stream | `tls_negotiated_protocol` | `بروتوكول_تدفق_تي_إل_إس` | the agreed ALPN protocol |
| std.http.transport | `http_transport` (`tcp`, `tls`) | `ناقل_ويب` (`تي_سي_بي`, `تي_إل_إس`) | the byte transport under HTTP/1 and HTTP/2 |
| std.http.server | `run_https_server`, `serve_http_connection`, `serve_https_connection` | `شغل_خادم_ويب_آمن`, `خدم_اتصال_ويب`, `خدم_اتصال_ويب_آمن` | HTTPS with ALPN; one connection |
| std.http.server | `http_server_config_set_header_timeout_ms`, `http_server_config_set_body_timeout_ms`, `http_server_config_set_keep_alive_timeout_ms`, `http_server_config_set_max_connections` | `اضبط_مهلة_رأس_خادم_ويب`, `اضبط_مهلة_جسم_خادم_ويب`, `اضبط_مهلة_خمول_خادم_ويب`, `اضبط_أقصى_اتصالات_خادم_ويب` | slow-client limits ([Concurrency](concurrency.md#slow-clients-and-the-http-servers)) |
| std.http.transport | `http_transport.tcp_async_timed`, `http_timed_tcp_stream` | `ناقل_ويب.تي_سي_بي_غير_متزامن_بمهلة`, `تدفق_بمهلة_ويب` | async TCP whose every wait is bounded |
| std.async.net | `tcp_read_async_timeout`, `tcp_write_async_timeout`, `tcp_write_all_async_timeout` | `اقرأ_غير_متزامن_بمهلة`, `اكتب_غير_متزامن_بمهلة`, `اكتب_الكل_غير_متزامن_بمهلة` | async TCP with a bounded wait |
| std.async.runtime | `wake_task` | `أيقظ_مهمة_منتظرة` | wake a waiting task (a spurious wake-up) |
| std.tls.stream | `tls_stream_raw_descriptor` | `واصف_تدفق_تي_إل_إس` | the socket under a TLS stream |
| std.http.http2.hpack | `hpack_encode_headers`, `hpack_decode_block` | `رمز_رؤوس_إتش_باك`, `فك_كتلة_إتش_باك` | header blocks |
| std.http.http2.connection | `http2_connection`, `http2_read_and_process_frame`, `http2_flush_data`, `http2_send_headers` | `اتصال_ويب2`, `اقرأ_وعالج_إطار_ويب2`, `ادفع_بيانات_ويب2`, `أرسل_رؤوس_ويب2` | the shared connection layer |
| std.http.http2.client | `http2_connect`, `http2_send_requests`, `http2_close_client` | `اتصل_عميل_ويب2`, `أرسل_طلبات_ويب2`, `أغلق_عميل_ويب2` | the client; concurrent streams |
| std.http.http2.server | `serve_http2_connection` | `خدم_اتصال_ويب2` | the server side of one connection |

### Threads and synchronization (std.sync, std.os.wait_address)

The type names are nouns: `مشترك` ("shared": arc), `قفل` ("lock": mutex), `قفل_قراءة_كتابة` (rwlock), `شرط_انتظار` ("wait condition": condvar), `مرة` ("once"), `خلية_مرة` ("once cell": once_lock), `خلية_كسولة` ("lazy cell": lazy_lock), `قناة` ("channel"), `مرسل` / `مستلم` ("sender" / "receiver"; `مستقبل` already names the futex in the system-call tables). The verbs are the dictionary's: `أنشئ`, `استنسخ` (clone), `اقرأ` (read through), `نفذ` (run something), `حاول` (try), `انتظر` / `أيقظ` / `نبه` (wait / wake / notify), `أرسل` / `استقبل`, `أسقط` (drop an end), `اضبط` (set).

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.sync.arc | `arc`, `arc_new`, `arc_clone`, `arc_get` | `مشترك`, `أنشئ_مشترك`, `استنسخ_مشترك`, `اقرأ_مشترك` | the shared handle; create, clone a handle, read the value |
| | `arc_strong_count`, `arc_ptr_eq`, `arc_as_ptr` | `عدد_مراجع_مشترك`, `هل_المشترك_نفسه`, `مؤشر_مشترك` | `Arc::strong_count`, `Arc::ptr_eq`, `Arc::as_ptr` |
| std.sync.mutex | `mutex`, `mutex_new`, `with_lock`, `try_lock`, `mutex_is_locked` | `قفل`, `أنشئ_قفل`, `نفذ_مع_القفل`, `حاول_القفل`, `هل_القفل_مأخوذ` | a mutex; the lock is held for one closure |
| | `mutex_get_mut` | `قيمة_القفل_المتغيرة` | the value through a mutable borrow of the mutex, without locking |
| std.sync.rwlock | `rwlock`, `rwlock_new`, `with_read`, `with_write` | `قفل_قراءة_كتابة`, `أنشئ_قفل_قراءة_كتابة`, `نفذ_مع_قراءة`, `نفذ_مع_كتابة` | a reader-writer lock; run a closure with shared / exclusive access |
| | `try_read`, `try_write`, `rwlock_get_mut` | `حاول_القراءة`, `حاول_الكتابة`, `قيمة_قفل_القراءة_الكتابة_المتغيرة` | read or write only if the lock is free now; the value through a mutable borrow of the lock |
| std.sync.condvar | `condvar`, `condvar_new`, `condvar_wait`, `condvar_wait_timeout`, `condvar_wait_while` | `شرط_انتظار`, `أنشئ_شرط_انتظار`, `انتظر_الشرط`, `انتظر_الشرط_بمهلة`, `انتظر_طالما` | a condition variable; wait, wait with a timeout, wait while a predicate holds |
| | `condvar_notify_one`, `condvar_notify_all` | `نبه_واحدا`, `نبه_الكل` | `notify_one`, `notify_all` |
| | `condvar_wait_timeout_while` | `انتظر_طالما_بمهلة` | wait while a predicate holds, for at most a duration in all |
| std.sync.once | `once`, `once_new`, `call_once`, `once_is_completed` | `مرة`, `أنشئ_مرة`, `نفذ_مرة`, `هل_اكتملت_المرة` | run an initializer exactly once |
| | `once_lock`, `once_lock_new`, `once_lock_get`, `once_lock_get_or_init`, `once_lock_set` | `خلية_مرة`, `أنشئ_خلية_مرة`, `اقرأ_خلية_مرة`, `اقرأ_أو_هيئ_خلية_مرة`, `اضبط_خلية_مرة` | a cell written at most once |
| | `once_lock_get_mut`, `once_lock_take`, `once_lock_into_inner` | `قيمة_خلية_مرة_المتغيرة`, `خذ_من_خلية_مرة`, `فك_خلية_مرة` | through a mutable borrow: lend the value, take it out; consume the cell |
| | `lazy_lock`, `lazy_lock_new`, `lazy_lock_force`, `lazy_lock_get` | `خلية_كسولة`, `أنشئ_خلية_كسولة`, `اقرأ_خلية_كسولة`, `اقرأ_خلية_كسولة_إن_صنعت` | a value made on first use ("lazy cell"); read it, making it if needed; read it only if made |
| std.sync.channel | `channel`, `sync_channel`, `channel_ends` | `قناة`, `قناة_متزامنة`, `طرفا_قناة` (`المرسل`, `المستلم`) | an unbounded and a bounded channel, and the pair of ends they return |
| | `sender`, `receiver`, `sender_clone`, `sender_for`, `channel_receiver`, `sync_channel_receiver` | `مرسل`, `مستلم`, `استنسخ_مرسل`, `مرسل_لمستلم`, `مستلم_قناة`, `مستلم_قناة_متزامنة` | the ends; a receiver alone and a sender made for it |
| | `send`, `try_send`, `recv`, `try_recv`, `recv_timeout` | `أرسل`, `حاول_الإرسال`, `استقبل`, `حاول_الاستقبال`, `استقبل_بمهلة` | send, send without waiting, receive, receive without waiting, receive with a timeout |
| | `drop_sender`, `drop_receiver` | `أسقط_مرسل`, `أسقط_مستلم` | drop one end, disconnecting the channel from that side |
| | `try_recv_error (empty, disconnected)`, `recv_timeout_error (timeout, disconnected)`, `recv_error (disconnected)`, `try_send_error (full, disconnected)` | `خطأ_محاولة_استقبال (فارغة، منقطعة)`, `خطأ_استقبال_بمهلة (انتهت_المهلة، منقطعة)`, `خطأ_استقبال (منقطعة)`, `خطأ_محاولة_إرسال (ممتلئة، منقطعة)` | why a receive or send did not deliver a value |
| std.sync.atomic | `memory_ordering.relaxed / release / acquire / acq_rel / seq_cst` | `ترتيب_ذاكرة.مسترخ / إطلاق / اكتساب / اكتساب_وإطلاق / تسلسلي` | the memory orderings of atomic operations |
| std.os.wait_address | `wait_on_address`, `wake_by_address_single`, `wake_by_address_all`, `wait_on_address_supported` | `انتظر_عند_العنوان`, `أيقظ_واحدا_عند_العنوان`, `أيقظ_الكل_عند_العنوان`, `هل_الانتظار_عند_العنوان_مدعوم` | futex wait / wake (Windows `WaitOnAddress` names) |
| | `wait_on_cell`, `wake_one_on_cell` | `انتظر_عند_الخلية`, `أيقظ_واحدا_عند_الخلية` | the same on a bare 32-bit cell |
| diagnostics | thread capture | `التقاط_خيط_مؤشر_خام`, `التقاط_خيط_مرجع`, `التقاط_خيط_مشترك_غير_ذري` | `SULTANC-THREAD-CAPTURE-RAW-POINTER`, `…-REFERENCE`, `…-NON-ATOMIC-SHARED` |

### Error converters

| Module | English | Arabic | Meaning |
| --- | --- | --- | --- |
| std.error | `error_from_command_error / error_from_duration_error` | `فشل_من_خطأ_أمر / فشل_من_خطأ_مدة` | converters |

## See also

- [Errors](errors.md): `std.error` in detail.
- [Formatting](formatting.md): `std.fmt` in detail.
- [Concurrency](concurrency.md): the sync and thread vocabulary in use.
- [Type system](type-system.md): numeric casts and float operations.
