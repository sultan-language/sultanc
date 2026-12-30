[العربية](../../ar/book/appendix-01-keywords.md) | **English**

# A. Keywords in Arabic and English

The keywords are reserved: they cannot name a variable, a function or a type. Each has an English and an
Arabic spelling, and both mean exactly the same; a program may use either, and may mix them. This list
is the compiler's own (`tools/generate/registry/token_registry.def`).

| English | Arabic | Meaning |
| --- | --- | --- |
| `comptime` | `ترجمة` | evaluates an expression or block while compiling |
| `fn` | `دالة` | a function type, or an anonymous function |
| `of` | `بنوع` | the value an enum case carries |
| `from` | `من` | selective import: `from folder import names` |
| `extern` | `خارجي` | a function or value defined outside SultanC |
| `import` | `استورد` | imports a module |
| `module` | `وحدة_نمطية` | declares a module's spellings in a root file |
| `use` | `استخدم` | reserved |
| `as` | `مثل` | converts a number type; names an import |
| `undefined` | `مجهول` | reserved |
| `def` | `عرف` | defines a function |
| `alias` | `مرادف` | declares another name for a declaration, or another spelling of a parameter ([Functions and calls](../reference/functions-and-calls.md)) |
| `let` | `ليكن` | declares a variable or a constant |
| `return` | `أرجع` | ends a function, giving back a value |
| `else` | `وإلا` | the branch of `if` taken otherwise |
| `if` | `إذا` | runs a block when a condition is true |
| `any` | `أي` | built-in type: any type |
| `bool` | `منطقي` | built-in type: true or false |
| `string` | `نص` | built-in type: UTF-8 text |
| `char` | `حرف` | built-in type: one Unicode character |
| `int` | `عدد` | built-in type: 64-bit signed integer |
| `uint` | `طبيعي` | built-in type: 64-bit unsigned integer |
| `float` | `عائم` | reserved: names no type; the floating-point types are `f32` and `f64` |
| `unit` | `فراغ` | built-in type: no value |
| `asm` | `تجميع` | `asm!(...)`: machine instructions, in a function or outside functions ([inline assembly](../reference/inline-assembly.md)); without `!` it is rejected |
| `unsafe` | `خطر` | a block where raw memory operations are allowed |
| `while` | `طالما` | repeats a block while a condition is true |
| `for` | `لكل` | a counting loop |
| `break` | `اخرج` | leaves a loop |
| `continue` | `استمر` | starts the next round of a loop |
| `type` | `نوع` | declares a type alias, or an opaque type |
| `struct` | `بنية` | declares a record type: `struct Point { x: int, y: int }` |
| `enum` | `تعداد` | declares an enum type: `enum Shape { Circle of int, Empty }` |
| `trait` | `سمة` | declares a trait: `trait Shape { def area(self: &Self): int; }` |
| `impl` | `نفذ` | implements a trait for a type (`impl Shape for Circle`), or declares a type's own methods (`impl Circle`) |
| `dyn` | `ديناميكي` | a value whose type implements a trait and is known when the program runs: `&dyn Shape` |
| `match` | `طابق` | chooses a branch by pattern |
| `with` | `مع` | follows the value in `match value with` |
| `mutable` | `متغير` | allows a variable, parameter or reference to change |
| `public` | `عام` | makes a declaration visible outside its module |
| `slice` | `شريحة` | a borrowed view of part of a sequence |
| `box` | `صندوق` | a value stored on the heap |
| `true` | `صواب` | the boolean true |
| `false` | `خطأ` | the boolean false |

## Number types

| English | Arabic | Meaning |
| --- | --- | --- |
| `i8` | `ص8` | signed integer, 8 bits |
| `i16` | `ص16` | signed integer, 16 bits |
| `i32` | `ص32` | signed integer, 32 bits |
| `i64` | `ص64` | signed integer, 64 bits |
| `i128` | `ص128` | signed integer, 128 bits |
| `u8` | `ط8` | unsigned integer, 8 bits |
| `u16` | `ط16` | unsigned integer, 16 bits |
| `u32` | `ط32` | unsigned integer, 32 bits |
| `u64` | `ط64` | unsigned integer, 64 bits |
| `u128` | `ط128` | unsigned integer, 128 bits |
| `f32` | `ع32` | floating-point number, 32 bits |
| `f64` | `ع64` | floating-point number, 64 bits |

## Words with a meaning in context

These are not reserved, but have a meaning where they appear:

| English | Arabic | Meaning |
| --- | --- | --- |
| `option` | `اختياري` | a value or nothing |
| `result` | `نتيجة` | a value or an error |
| `vector` | `متجه` | a growable sequence |
| `main` | `الرئيسية` | the function where a program starts |
| `rest` | `بقية` | the other elements in a vector pattern (`[first, rest tail]`) |
| `@@test` | `@@اختبار` | marks a test function |
| `@@derive` | `@@اشتق` | implements the traits it lists from a struct's or an enum's members ([Traits](../reference/traits.md#derived-implementations)) |
| `@@must_use` | `@@يجب_استعماله` | a call whose result is dropped is a warning ([Built-in attributes](../reference/comptime.md#built-in-attributes)) |
| `@@deprecated` | `@@مهمل` | every use of the declaration is a warning ([Built-in attributes](../reference/comptime.md#built-in-attributes)) |
| `@@inline`, `@@cold` | `@@تضمين`, `@@بارد` | asks the optimizer to inline a function's calls (`always`, `never`: `دائما`, `أبدا`), or marks it rarely called ([Built-in attributes](../reference/comptime.md#built-in-attributes)) |
| `opaque` | `معتم` | a type known only by name, used through pointers |
| `self`, `Self` | `هذا`, `الذات` | a method's receiver and the implementing type, in traits and impls ([Traits](../reference/traits.md)) |
| `in` | `في` | reserved for `for x in v`, an ordinary name today |
| `where` | `حيث` | starts the bounds after a signature or an impl or trait header (`where T: Shape`), an ordinary name anywhere else ([Traits](../reference/traits.md#bounds-and-where-clauses)) |
| `Sized` | `محدد_الحجم` | the bound every type parameter has; `T: ?Sized` removes it ([Traits](../reference/traits.md#sized-and-sized)) |
| `Copy`, `Clone` | `نسخ`, `استنساخ` | a type a read copies, and a type `clone` makes an independent value of ([Traits](../reference/traits.md#copy-and-clone)) |

The standard library's names have both spellings too: `println` and `اطبع_سطر` are one function, and
`std.io` and `المكتبة.دخ` one module. [Arabic terminology](../reference/arabic-terminology.md) in the
reference lists the canonical vocabulary.
