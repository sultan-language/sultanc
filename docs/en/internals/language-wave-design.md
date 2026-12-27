[العربية](../../ar/internals/language-wave-design.md) | **English**

# Language Wave Design

This page is the implementation design of the next wave of SultanC language features, delivered as one
wave: traits (with type parameters, defaults, associated types and supertraits), implementations
(including blanket implementations), methods and dot calls, generic bounds and `where` clauses,
coherence with overlap checking and the orphan rule, explicit `Copy` and `Clone`, derived
implementations, dynamic dispatch, ranges as values, iterators and `for … in`, operator traits with mixed
operand types, named and default arguments, `Send` and `Sync` in place of the thread-capture check, and
five smaller features (128-bit integers, SIMD types, intrinsics, scoped threads and format strings with
named and captured arguments). Nothing on this page is implemented yet. For each feature it gives the
English and Arabic syntax, the typing rules, why it is at least as safe as the language is today, the
diagnostics it adds, the files that change, what MSIR and each backend see, and the tests. It ends with
the order of implementation, the bootstrap constraint and the risks. It is written for the people who
implement the wave and for the owner who approved it.

The examples use the declaration syntax, the keyword spellings and the range syntax of the syntax wave
that lands first (phase 0 below): `struct P { f: T }` / `بنية ن { ح: ن }`, `enum E { A of T, B }` /
`تعداد ت { أ بنوع ن، ب }`, `unit`, `break` / `اخرج`, `continue` / `استمر`, `unsafe` / `خطر`, `err` /
`فشل`, and the ranges `a..b` (half-open: `a` up to and not including `b`) and `a..=b` (inclusive), with
the open forms `a..`, `..b`, `..=b` and `..`. The syntax wave rewrites every existing range in the
repository so that its meaning is unchanged (a closed `a..b` becomes `a..=b`).

## Contents

- [Overview](#overview)
- [Conventions](#conventions)
- [The rewrite mechanism](#the-rewrite-mechanism)
- [1. Traits](#1-traits)
- [2. Implementations](#2-implementations)
- [3. Methods and dot calls](#3-methods-and-dot-calls)
- [4. Generic bounds and `where` clauses](#4-generic-bounds-and-where-clauses)
- [5. Coherence: overlap and the orphan rule](#5-coherence-overlap-and-the-orphan-rule)
- [6. `Copy` and `Clone`](#6-copy-and-clone)
- [7. Derived implementations](#7-derived-implementations)
- [8. Dynamic dispatch](#8-dynamic-dispatch)
- [9. Ranges, iterators and `for … in`](#9-ranges-iterators-and-for--in)
- [10. Operator traits](#10-operator-traits)
- [11. Named and default arguments](#11-named-and-default-arguments)
- [12. `Send`, `Sync` and thread safety](#12-send-sync-and-thread-safety)
- [13. Smaller features](#13-smaller-features)
- [Implementation order](#implementation-order)
- [The bootstrap constraint](#the-bootstrap-constraint)
- [Risks](#risks)
- [Names to confirm](#names-to-confirm)

## Overview

| Feature | Mechanism | What MSIR sees |
|---|---|---|
| Traits | a declaration kind owned by the name system; default bodies are generic templates over `Self` | only the instances that are called |
| `impl` | methods are parsed as ordinary functions owned by an impl; a member table per type; an impl table per trait | ordinary functions |
| Dot calls | the Type pass resolves the method and the receiver adjustment; the frontend rewrites `x.f(a)` to `f(&x, a)` | ordinary calls |
| Bounds, `where` | an obligation solver over the impl table, run at calls and at definitions | monomorphized calls to impl functions |
| Coherence | a program-wide pass: the orphan rule per impl, overlap per pair of impls of one trait | nothing |
| `Copy`, `Clone` | marker and method traits; a read copies only a `Copy` type, every other read moves | the same copies and moves, decided by `Copy` |
| `@@derive` | a source expansion | ordinary functions |
| `dyn` | a two-word reference (data, table); one table per (trait reference, type) | a table of trait tables, one operation and one call target |
| Ranges, `for … in` | std range types; `IntoIterator`; lowering emits the loop, with direct forms for built-in collections | blocks, branches, calls and tag tests |
| Operators | built-in operand types keep today's path; user types are rewritten to trait calls | ordinary calls, or the machine operation for built-ins |
| Named and default arguments | the Type pass maps arguments to parameters; the frontend rewrites the call | ordinary calls |
| `Send`, `Sync` | auto traits derived from structure; function and `dyn` types carry them explicitly | nothing |
| Smaller features | registry rows, MSIR integer widths and lane operations, std functions | where noted |

Three principles hold throughout:

1. **One owner per fact.** The impl table, the member table, the trait table and the auto-trait facts are
   owned by the name and type systems and queried by every later layer.
2. **Later phases see what they already handle.** Methods, operators on user types, named arguments and
   captured format arguments become ordinary calls before pattern analysis, MSIR lowering and the ownership
   analysis run, so the safety rules that hold for calls hold for them unchanged.
3. **Built-ins pay nothing.** Integer, float, text and vector operations, field access, indexing and
   slicing of vectors and text, and the loops over built-in collections take today's code paths. A trait
   lookup happens only where a user type or a bounded type parameter is involved.

## Conventions

### Words

| Concept | English | Arabic | Lexing |
|---|---|---|---|
| trait | `trait` | `سمة` | keyword |
| impl | `impl … for …` | `نفذ … لكل …` | `impl` / `نفذ` keyword; `for` / `لكل` is the existing keyword |
| dynamic dispatch | `dyn` | `ديناميكي` | keyword |
| SIMD type | `simd` | `حزمة` | keyword |
| 128-bit integers | `i128`, `u128` | `ص128`, `ط128` | keywords, as `i64` / `ص64` are |
| receiver | `self` | `هذا` | contextual: the first parameter of a method |
| implementing type | `Self` | `الذات` | contextual: inside a trait or an impl |
| for-in | `for x in v` | `لكل س في م` | `in` / `في` contextual after the pattern |
| where clause | `where` | `حيث` | contextual: after a signature or an impl header, before its body |
| unsafe trait and impl | `unsafe trait`, `unsafe impl` | `خطر سمة`, `خطر نفذ` | the existing `unsafe` / `خطر` |
| auto trait | `auto trait` | `تلقائية سمة` | contextual, before `trait`; accepted in core only |
| inline assembly | `asm` | `تجميع` | a reserved keyword; `asm!(...)` came later (13.3) |

The keywords are new rows of `tools/generate/registry/token_registry.def` (`SULTANC__TOKEN__` and
`SULTANC__KEYWORD__`), added by the syntax wave together with `struct` / `بنية` and `enum` / `تعداد`.
Existing identifiers that clash are renamed in that wave: the build driver's `نفذ`
(`tools/build/support.sn`), the linker's `ديناميكي` constructor (`compiler/sultanc_link/src/symbols/symbol_model.sn`) and the
example type `حزمة` (`examples/ar/meta/type_metadata.sn`). The tokens are parser-dormant until their
phase, as `use` is today (`Future_Reserved`). `self`, `Self`, `in` and `where` stay contextual: `في` is a
local in the `tls` package's `src/pkcs12.sn`, and the parser recognizes contextual words by their canonical
identifier bytes, as it recognizes `range` / `مدى` in patterns today.

### New std traits and types

| English | Arabic | Kind | Module |
|---|---|---|---|
| `Copy`, `Clone` (`clone`) | `نسخ`, `استنساخ` (`استنسخ`) | marker, trait | `core/marker.sn`, `core/clone.sn` |
| `Send`, `Sync` | `إرسال`, `تزامن` | unsafe auto traits | `core/marker.sn` |
| `Detached` | `مستقل` | auto trait: holds no borrow | `core/marker.sn` |
| `Sized` | `محدد_الحجم` | implicit bound | `core/marker.sn` |
| `PartialEq` (`eq`), `Eq` | `تساوي_جزئي` (`يساوي`), `تساوي` | trait, marker | `core/ops/compare.sn` |
| `PartialOrd` (`partial_cmp`), `Ord` (`cmp`) | `ترتيب_جزئي` (`قارن_جزئيا`), `ترتيب` (`قارن`) | traits | `core/ops/compare.sn` |
| `ordering` (`less`, `equal`, `greater`) | `ترتيب_نسبي` (`أصغر`, `مساو`, `أكبر`) | enum | `core/ops/compare.sn` |
| `Add`, `Sub`, `Mul`, `Div`, `Rem`, `Neg` | `جمع`, `طرح`, `ضرب`, `قسمة`, `باقي`, `سالب` | traits | `core/ops/arithmetic.sn` |
| `BitAnd`, `BitOr`, `BitXor`, `Shl`, `Shr`, `Not` | `و_بتي`, `أو_بتي`, `أو_حصري`, `إزاحة_يسرى`, `إزاحة_يمنى`, `نفي` | traits | `core/ops/bits.sn` |
| `Index`, `IndexMutable` | `فهرسة`, `فهرسة_متغيرة` | traits | `core/ops/index.sn` |
| `Iterator`, `IntoIterator`, `Step` | `مكرر`, `قابل_للتكرار`, `خطوة` | traits | `core/iter/iterator.sn` |
| `range`, `range_inclusive`, `range_from`, `range_to`, `range_to_inclusive`, `range_full` | `مدى`, `مدى_شامل`, `مدى_من`, `مدى_إلى`, `مدى_إلى_شامل`, `مدى_كامل` | structs | `core/ops/range.sn` |
| `Display`, `Debug` | `عرض`, `تصحيح` | traits | `alloc/fmt/fmt.sn` |

Arabic names not yet approved by the owner are listed in [Names to confirm](#names-to-confirm). std re-exports the new core folders as
it re-exports the others (`library/std/src/std.sn`). The compiler finds each trait and type it knows about by
canonical module key and declaration name, through one table in a new file,
`compiler/sultanc_middle/src/types/language_traits.sn`; nothing else in the compiler names a std trait.

### Diagnostics

Every new diagnostic has an identity in `compiler/sultanc_error_codes/src/identity.sn`, its code and slug in
`compiler/sultanc_error_codes/src/registry.sn`, a reason in `compiler/sultanc_error_codes/src/reason.sn` where it has one, and
its English and Arabic text in `compiler/sultanc_error_messages/src/locales/{en,ar}/errors.sn`, `templates.sn` and
`explanations.sn`. The tables give the code and the main message in both languages; a message names
traits, types and methods in its own language, as existing messages do. New families are
`SULTANC-TRAIT-`, `SULTANC-IMPL-`, `SULTANC-METHOD-`, `SULTANC-BOUND-`, `SULTANC-COPY-`,
`SULTANC-DERIVE-`, `SULTANC-DYN-` and `SULTANC-FOR-`.

### Tests

Every test is a pair, `tests/en/…` and its Arabic twin `tests/ar/…`, run by `tests/runner/`
([Tests](../contributing/tests.md)). A run test is differential (native and interpreter agree) unless it
says otherwise; a `reject_` test checks the diagnostic code, its span and both languages' messages;
`tests/{ar,en}/diagnostics/e2e/` checks rendered text. The lists name the files to create.

## The rewrite mechanism

Methods, operators on user types, named arguments, implicit reborrows and captured format arguments share
one mechanism, which the compiler already uses for implicit dereference and implicit text borrows
(`compiler/sultanc_typeck/src/expressions/implicit_places.sn`):

1. The Type pass types the source form with the new rule and records what it stands for, keyed by span
   (`موضع_ضمني`, `compiler/sultanc_middle/src/types/expression_types.sn`, which today holds a dereference, a text
   borrow and a writable view).
2. The frontend rebuilds every body that holds a record, with the form written out, and types the rebuilt
   body again; the second pass records nothing.
3. Patterns, the unsafe check, MSIR lowering and the ownership analysis read only the rebuilt body.

The record grows from a kind and a count to an enum with these kinds:

| Kind | Source | Rebuilt as |
|---|---|---|
| method call | `x.f(a)` | `F(adjusted x, a)`, where `F` is the resolved function's Symbol |
| operator call | `a + b` on a user type | `Add.add(&a, &b)` resolved to the impl function |
| argument mapping | `f(a, name: b)` | `f(a, default…, b, …)` in parameter order |
| reborrow | `g(r)` with `r: &mutable T` passed where `&mutable T` is expected | `g(&mutable *r)` |
| conversion | `&c` where `&dyn Shape` is expected | an explicit conversion node the lowering reads |
| format capture | `format("{x}")` | `format("{x}", [fmt_arg.named("x", fmt_arg.int(x))])` |

The rebuilt callee is a name expression with a span no source expression has, bound directly to the
resolved Symbol (`compiler/sultanc_middle/src/names/resolved_bindings.sn`, `أضف_ظهور_اسم_محلول`). Every rebuilt
node keeps a link to its source span, so diagnostics and tooling point at what the programmer wrote.
Because later phases see plain calls, the rules they enforce (moves, the borrow of a reference argument
for the call, the exclusivity of `&mutable`, temporaries, escapes) apply to every rewritten form without a
new rule. That is the main safety argument of this design.

## 1. Traits

### Syntax

```sultan
public trait Shape {
    def area(self: &Self): f64;
    def describe(self: &Self): string {
        return "a shape";
    }
}

public trait Add<Rhs = Self> {
    type Output;
    def add(self: &Self, other: &Rhs): Self.Output;
}

public trait IntoIterator {
    type Item;
    type IntoIter: Iterator<Item = Self.Item>;
    def into_iter(self: Self): Self.IntoIter;
}

public trait Ord: Eq + PartialOrd {
    def cmp(self: &Self, other: &Self): ordering;
    def max(self: Self, other: Self): Self where Self: Sized {
        if (self.cmp(&other) == ordering.less) { return other; };
        return self;
    }
}

public unsafe trait Send { }
```

```sultan
عام سمة شكل {
    عرف المساحة(هذا: &الذات): ع64;
    عرف الوصف(هذا: &الذات): نص {
        أرجع «شكل»;
    }
}

عام سمة جمع<الأيمن = الذات> {
    نوع الناتج;
    عرف اجمع(هذا: &الذات، الآخر: &الأيمن): الذات.الناتج;
}

عام سمة قابل_للتكرار {
    نوع العنصر;
    نوع المكرر: مكرر<العنصر = الذات.العنصر>;
    عرف إلى_مكرر(هذا: الذات): الذات.المكرر;
}

عام سمة ترتيب: تساوي + ترتيب_جزئي {
    عرف قارن(هذا: &الذات، الآخر: &الذات): ترتيب_نسبي;
    عرف الأكبر(هذا: الذات، الآخر: الذات): الذات حيث الذات: محدد_الحجم {
        إذا (هذا.قارن(&الآخر) == ترتيب_نسبي.أصغر) { أرجع الآخر; };
        أرجع هذا;
    }
}

عام خطر سمة إرسال { }
```

Grammar (`compiler/sultanc_parse/src/parser/declarations.sn`, a new `حلل_عنصر_سمة` reached from
`حلل_عنصر_حسب_النوع` on the keyword):

```text
trait_item   := ['public'] ['unsafe'] 'trait' NAME [trait_params] [':' bounds] [where] '{' trait_member* '}'
trait_params := '<' trait_param (',' trait_param)* '>'
trait_param  := NAME [':' bounds] ['=' type]
trait_member := 'type' NAME [':' bounds] ';'
              | 'def' NAME [type_params] '(' params ')' [':' type] [where] (';' | block)
bounds       := bound ('+' bound)*
bound        := ['?'] trait_ref
trait_ref    := NAME ['<' trait_arg (',' trait_arg)* '>']
trait_arg    := type | NAME '=' type
where        := 'where' type ':' bounds (',' type ':' bounds)*
```

`Self.Item` / `الذات.العنصر` and `T.Item` for a type parameter `T` are associated-type projections in type
positions (`compiler/sultanc_parse/src/parser/types.sn`). A module qualifier is still not allowed in a type position.

### Typing rules

- A trait is a declaration of the type namespace (`حيز_اسم.نوع`) with its own Symbol kind
  (`نوع_تصريح.سمة`, `compiler/sultanc_middle/src/names/symbols.sn`). It is not a type: `let s: Shape = …` is
  `SULTANC-TRAIT-NOT-A-TYPE`, whose help names `&dyn Shape` and `box dyn Shape`.
- **Type parameters.** A trait may take type parameters; a parameter may have a default, which may name
  `Self` and earlier parameters (`Rhs = Self`). A trait reference that leaves trailing parameters out takes
  their defaults where it is written: `T: Add` is `T: Add<T>`, `impl Add for Point` is
  `impl Add<Point> for Point`. A parameter without a default must be given.
- **Associated types.** `type Item;` is a name every impl defines; it may carry bounds
  (`type IntoIter: Iterator<Item = Self.Item>`), which every impl's definition must satisfy and which code
  using the projection may rely on. `Self.Item` is a projection: in the trait and in generic code it is an
  opaque type known to satisfy its bounds; it normalizes to the impl's type when the implementing type is
  known (`نوع_مقنن.إسقاط_مرتبط`, `compiler/sultanc_middle/src/types/type_model.sn`).
- **Receivers.** A method's first parameter may be named `self` / `هذا` with the type `Self`, `&Self` or
  `&mutable Self`; a method without one is an associated function (`T.f(…)`).
- **Default bodies** are checked once, at the definition, as generic functions with one implicit type
  parameter `Self` bounded by the trait and its supertraits, and by the method's own `where` clause.
- **Supertraits.** `trait Ord: Eq + PartialOrd` makes every impl of `Ord` for `T` require impls of `Eq`
  and `PartialOrd` for `T`, and lets a bound `T: Ord` use their methods. Cycles are rejected.
- **`Sized`.** Every type parameter, and `Self` in an impl, is implicitly bounded by `Sized`; in a trait
  `Self` is not, so a trait can be implemented for `dyn` types. `T: ?Sized` removes the implicit bound;
  such a `T` appears only behind a reference or a box. A method whose `where` clause says
  `Self: Sized` is not part of the trait's dynamic interface ([8](#8-dynamic-dispatch)).
- **`where` clauses** state bounds on any type the signature names (`I.Item: Ord`), on functions,
  methods, impls and traits; an inline bound `T: B` is the same as `where T: B`.
- **Unsafe traits.** `unsafe trait` declares a trait whose impls promise something the compiler cannot
  check (`Send`, `Sync`); every impl of it is written `unsafe impl` ([2](#2-implementations)).
- Method names are unique within a trait; a method and an associated type may not share a name.

### Ownership and borrowing

A receiver is an ordinary parameter: `&Self` borrows, `&mutable Self` borrows exclusively, `Self`
consumes. A default body is a generic template that the template legality analysis
(`compiler/sultanc_interface/src/msir/template_legality.sn`) checks before substitution, with `Self` and every type
parameter neither `Copy` nor plain unless a bound says so ([6](#6-copy-and-clone)). No borrow rule is new.

### Diagnostics

| Code | English | Arabic |
|---|---|---|
| `SULTANC-TRAIT-NOT-A-TYPE` | `` `Shape` is a trait, not a type: use `&dyn Shape` or `box dyn Shape` `` | `` `شكل` سمة وليست نوعا: استعمل `&ديناميكي شكل` أو `صندوق ديناميكي شكل` `` |
| `SULTANC-TRAIT-DUPLICATE-MEMBER` | `` `area` is declared twice in trait `Shape` `` | `` `المساحة` مصرح بها مرتين في السمة `شكل` `` |
| `SULTANC-TRAIT-INVALID-RECEIVER` | `` the receiver `self` must be `Self`, `&Self` or `&mutable Self` `` | `` يجب أن يكون المستقبل `هذا` من النوع `الذات` أو `&الذات` أو `&متغير الذات` `` |
| `SULTANC-TRAIT-SUPERTRAIT-CYCLE` | `` trait `A` requires itself through `B` `` | `` السمة `أ` تتطلب نفسها عبر `ب` `` |
| `SULTANC-TRAIT-UNKNOWN-ASSOCIATED-TYPE` | `` `Shape` declares no associated type `Item` `` | `` لا تصرح السمة `شكل` بنوع مرتبط اسمه `العنصر` `` |
| `SULTANC-TRAIT-ARGUMENT-COUNT` | `` `Add` takes at most 1 type argument; 2 were given `` | `` تأخذ `جمع` معامل نوع واحدا على الأكثر؛ أُعطيت 2 `` |
| `SULTANC-TRAIT-DEFAULT-ORDER` | `` a type parameter with a default must follow those without `` | `` يأتي معامل النوع ذو القيمة الافتراضية بعد ما لا قيمة له `` |
| `SULTANC-NAME-NOT-A-TRAIT` | `` `Point` is a type, not a trait `` | `` `نقطة` نوع وليست سمة `` |

### Compiler changes

| Layer | Files | Change |
|---|---|---|
| Registry | `tools/generate/registry/token_registry.def` | the keywords become active in this phase |
| AST | `compiler/sultanc_ast/src/declarations.sn`, `unit.sn`, `types.sn` | `تصريح_سمة` (name, parameters with defaults, supertraits, associated types with bounds, method headers, `where` clauses, `unsafe`); `عنصر_وحدة.سمة`; bound and `where` syntax |
| Parser | `compiler/sultanc_parse/src/parser/declarations.sn`, `types.sn` | the trait item; projections; `?Sized` |
| Names | `compiler/sultanc_middle/src/names/symbols.sn`, `declaration_collection.sn`, `name_context.sn` | Symbol kinds `سمة`, `نوع_مرتبط`; per-trait member tables |
| Types | `compiler/sultanc_middle/src/types/type_model.sn`, `type_registry.sn`, `type_resolution.sn`, new `compiler/sultanc_trait_selection/src/solver/traits.sn` | trait references with arguments; projections and their normalization; defaults |
| Templates | `compiler/sultanc_msir_build/src/functions/monomorphization.sn` | default bodies instantiated per implementing type |
| Tooling | `compiler/sultanc_ide/src/names/tooling_queries.sn`, `compiler/sultanc_ide/src/tooling_completion.sn` | traits in hover, outline, completion |
| Formatter | `compiler/sultanc_format/src/format.sn` | trait items, bounds, `where` |

### MSIR and backends

None. A trait has no runtime representation; only the instances of default bodies a program calls reach
MSIR, as ordinary functions. Native x86_64 and arm64, LLVM, wasm32 and the interpreter are
unchanged.

### Tests

- `tests/{ar,en}/language/traits/trait_declaration.sn`, `trait_type_parameters.sn` (defaults, `Rhs =
  Self`), `associated_type_bounds.sn`, `supertraits.sn`, `default_method_instances.sn`,
  `where_self_sized.sn`.
- `reject_trait_as_type.sn`, `reject_trait_duplicate_member.sn`, `reject_trait_invalid_receiver.sn`,
  `reject_trait_supertrait_cycle.sn`, `reject_trait_unknown_associated_type.sn`,
  `reject_trait_argument_count.sn`, `reject_trait_default_order.sn`,
  `reject_default_body_uses_unknown_method.sn`.
- `tests/{ar,en}/format/trait_items.sn`.

## 2. Implementations

### Syntax

```sultan
struct Circle { radius: f64 }

impl Shape for Circle {
    def area(self: &Self): f64 {
        return 3.14159 * self.radius * self.radius;
    }
}

impl Circle {
    public def new(radius: f64): Circle {
        let c: Circle = { radius: radius };
        return c;
    }
    public def grow(self: &mutable Self, by: f64): unit {
        self.radius := self.radius + by;
    }
}

struct vec2 { x: f64, y: f64 }

impl Mul<f64> for vec2 {                  // a mixed-type operator
    type Output = vec2;
    def mul(self: &Self, k: &f64): vec2 {
        let r: vec2 = { x: self.x * *k, y: self.y * *k };
        return r;
    }
}

impl<T: Display> Show for T {             // a blanket impl
    def show(self: &Self): string { return to_text(self); }
}

impl Show for pair<int> { … }            // rejected by overlap if pair<int>: Display
unsafe impl Send for raw_buffer { }
```

```sultan
بنية دائرة { نصف_القطر: ع64 }

نفذ شكل لكل دائرة {
    عرف المساحة(هذا: &الذات): ع64 {
        أرجع 3.14159 * هذا.نصف_القطر * هذا.نصف_القطر;
    }
}

نفذ دائرة {
    عام عرف جديدة(نصف_القطر: ع64): دائرة {
        ليكن د: دائرة = { نصف_القطر: نصف_القطر };
        أرجع د;
    }
    عام عرف كبر(هذا: &متغير الذات، المقدار: ع64): فراغ {
        هذا.نصف_القطر := هذا.نصف_القطر + المقدار;
    }
}

بنية متجه2 { س: ع64، ص: ع64 }

نفذ ضرب<ع64> لكل متجه2 {
    نوع الناتج = متجه2;
    عرف اضرب(هذا: &الذات، ك: &ع64): متجه2 {
        ليكن ر: متجه2 = { س: هذا.س * *ك، ص: هذا.ص * *ك };
        أرجع ر;
    }
}

نفذ<ق: عرض> اعرض لكل ق {
    عرف اعرض(هذا: &الذات): نص { أرجع إلى_نص(هذا); }
}

خطر نفذ إرسال لكل مخزن_خام { }
```

Grammar:

```text
impl_item   := ['unsafe'] 'impl' [type_params] [trait_ref 'for'] type [where] '{' impl_member* '}'
impl_member := 'type' NAME '=' type ';'
             | ['public'] 'def' NAME [type_params] '(' params ')' [':' type] [where] block
```

The parser tells the two forms apart by the `for` / `لكل` keyword after the first type.

### How methods are represented

The parser emits each method of an impl as an ordinary function item (`عنصر_وحدة.دالة`) marked with the
index of its impl (a new field `المالك_التنفيذي: اختياري طبيعي` of `تصريح_دالة`); the impl item
(`عنصر_وحدة.تنفيذ`) holds the trait reference, the self type, the type parameters, the `where` clause,
the associated types and the indices of its methods. Every pass that walks a unit's functions (names,
types, unsafe operations, patterns, lowering, ownership, tooling) visits method bodies with no change.
Only declaration collection treats them differently: an owned function enters its type's member table
(`compiler/sultanc_middle/src/names/declaration_collection.sn`), not the module's value namespace.

### Typing rules

- **Self types.** Any type: a named type, a built-in type, a reference, a tuple, `dyn Trait`, a generic
  type applied to arguments (`pair<int>`, `pair<T>`) or a bare type parameter (`impl<T: Display> Show for
  T`, a blanket impl). Which impls a package may write is the orphan rule's decision
  ([5](#5-coherence-overlap-and-the-orphan-rule)); which impls may coexist is the overlap check's.
- **Parameters.** Every type parameter of an impl appears in the trait reference or the self type.
- **Conformance.** In an impl of a trait reference `Tr<A…>` for `S`: every required method is defined
  and no method the trait lacks is; each signature equals the trait's after `Self` := `S`, the trait's
  parameters := `A…`, and each associated type := its definition (receiver mode, parameter types, result,
  method type parameters, their bounds and `where` clauses; names may differ); defaults are inherited;
  every associated type is defined, once, and satisfies its declared bounds; every supertrait holds for
  `S` (proved by the solver, [4](#4-generic-bounds-and-where-clauses)); methods take the trait's
  visibility.
- **Unsafe impls.** An impl of an `unsafe trait` must be `unsafe impl`, and only such an impl may be.
- **Auto traits** (`Send`, `Sync`, `Detached`) are implemented by the compiler from structure
  ([12](#12-send-sync-and-thread-safety)); an explicit `unsafe impl` adds an impl where structure does not
  give one.
- **Inherent impls.** Each method has its own visibility. Inherent method names are unique per type across
  its inherent impls and may not equal a field or a constructor name.
- **Selection.** Several impls of one trait for one type constructor may coexist when they do not overlap
  (`impl Show for pair<int>` and `impl Show for pair<string>`). A use selects the one impl whose header
  matches; the overlap check guarantees there is at most one.

### Ownership and borrowing

Methods are ordinary functions after parsing, so every ownership rule of functions applies; methods of
generic impls are templates checked before substitution. The receiver is the first parameter and is
evaluated first: `v.push_all(v.len())` is analyzed as `push_all(&mutable v, len(&v))` and conflicts as
that written form does.

### Diagnostics

| Code | English | Arabic |
|---|---|---|
| `SULTANC-IMPL-MISSING-METHOD` | `` `impl Shape for Circle` does not define `area` `` | `` لا يعرّف `نفذ شكل لكل دائرة` الدالة `المساحة` `` |
| `SULTANC-IMPL-UNKNOWN-METHOD` | `` trait `Shape` declares no method `perimeter`; put it in `impl Circle` `` | `` لا تصرح السمة `شكل` بدالة `المحيط`؛ ضعها في `نفذ دائرة` `` |
| `SULTANC-IMPL-SIGNATURE-MISMATCH` | `` `area` does not match its declaration in `Shape`: expected `fn(&Self): f64` `` | `` لا تطابق `المساحة` تصريحها في `شكل`: المتوقع `دالة(&الذات): ع64` `` |
| `SULTANC-IMPL-MISSING-TYPE` | `` `impl Iterator for countdown` does not define `type Item` `` | `` لا يعرّف `نفذ مكرر لكل عد_تنازلي` النوع `العنصر` `` |
| `SULTANC-IMPL-TYPE-BOUND` | `` `type IntoIter = …` does not implement `Iterator<Item = int>` `` | `` لا ينفذ `نوع المكرر = …` السمة `مكرر<العنصر = عدد>` `` |
| `SULTANC-IMPL-SUPERTRAIT-MISSING` | `` `Ord` requires `Eq`, which `Point` does not implement `` | `` تتطلب `ترتيب` السمة `تساوي`، و`نقطة` لا تنفذها `` |
| `SULTANC-IMPL-UNUSED-PARAMETER` | `` the impl's type parameter `U` does not appear in the trait or the type `` | `` لا يظهر معامل النوع `ي` في السمة ولا في النوع `` |
| `SULTANC-IMPL-UNSAFE-MISMATCH` | `` `Send` is an unsafe trait: write `unsafe impl` `` / `` `Shape` is not unsafe: remove `unsafe` `` | `` `إرسال` سمة خطرة: اكتب `خطر نفذ` `` |
| `SULTANC-IMPL-NAME-CONFLICT` | `` `Circle` already has a field (or method, or constructor) named `radius` `` | `` للنوع `دائرة` حقل (أو دالة أو منشئ) اسمه `نصف_القطر` `` |
| `SULTANC-IMPL-VISIBILITY` | `` a trait method takes the trait's visibility: remove `public` `` | `` تأخذ دالة السمة علنية السمة: احذف `عام` `` |

### Compiler changes

| Layer | Files | Change |
|---|---|---|
| AST, parser | `compiler/sultanc_ast/src/declarations.sn`, `unit.sn`, `compiler/sultanc_parse/src/parser/declarations.sn` | `تصريح_تنفيذ`, `عنصر_وحدة.تنفيذ`, the owner field of `تصريح_دالة`; methods emitted as function items |
| Names | `compiler/sultanc_middle/src/names/declaration_collection.sn`, `name_context.sn`, new `compiler/sultanc_middle/src/names/impl_table.sn` | the impl table per trait, the member table per type, `Self` in impl scopes |
| Types | `compiler/sultanc_typeck/src/semantic_pipeline.sn`, `call_signature.sn`, `traits.sn` | conformance, associated-type definitions, `Self` substitution |
| Lowering | `compiler/sultanc_msir_build/src/functions/monomorphization.sn`, `functions.sn` | methods of generic impls as templates |
| Debug data | `compiler/sultanc_middle/src/debuginfo/function.sn`, `type_names.sn` | `Circle.area`, `Shape for Circle.area` |
| Incremental | `compiler/sultanc_ide/src/incremental_analysis.sn` | an impl header is outside the bodies |
| Formatter | `compiler/sultanc_format/src/format.sn` | impl items |

### MSIR and backends

Methods are MSIR functions; their link names carry the self type and the trait reference, so two `new`
functions, or `Show for pair<int>` and `Show for pair<string>`, do not collide. No backend changes.

### Tests

- `tests/{ar,en}/language/traits/impl_trait.sn`, `impl_inherent.sn`, `impl_generic.sn`,
  `impl_blanket.sn`, `impl_per_type_argument.sn` (`pair<int>` and `pair<string>`),
  `impl_trait_arguments.sn` (`Mul<f64>` and `Mul<vec2>` for `vec2`), `associated_functions.sn`,
  `impl_owning_receiver_rss_flat.sn`.
- `reject_impl_missing_method.sn`, `reject_impl_unknown_method.sn`, `reject_impl_signature_mismatch.sn`,
  `reject_impl_missing_type.sn`, `reject_impl_type_bound.sn`, `reject_impl_supertrait_missing.sn`,
  `reject_impl_unused_parameter.sn`, `reject_impl_unsafe_mismatch.sn`, `reject_impl_name_conflict.sn`,
  `reject_impl_visibility.sn`, `reject_method_use_after_move.sn`.
- `tests/{ar,en}/diagnostics/safety/method_body_checks.sn`: an unsafe operation, a non-`Send` capture and a
  non-exhaustive match inside impl methods are each reported, proving every pass visits method bodies.

## 3. Methods and dot calls

### Syntax

```sultan
def main(): int {
    let c: mutable Circle = Circle.new(1.0);
    c.grow(0.5);                    // Circle.grow(&mutable c, 0.5)
    let a: f64 = c.area();          // Shape.area(&c)
    let r: &Circle = &c;
    let b: f64 = r.area();          // Shape.area(r)
    let d: f64 = Shape.area(&c);    // the trait-qualified form
    if (a == b && b == d) { return 0; };
    return 1;
}
```

```sultan
عرف الرئيسية(): عدد {
    ليكن د: متغير دائرة = دائرة.جديدة(1.0);
    د.كبر(0.5);
    ليكن أ: ع64 = د.المساحة();
    ليكن م: &دائرة = &د;
    ليكن ب: ع64 = م.المساحة();
    ليكن ج: ع64 = شكل.المساحة(&د);
    إذا (أ == ب && ب == ج) { أرجع 0; };
    أرجع 1;
}
```

### Resolution of `q.f`

The first rule that applies decides:

1. **Module qualifier.** `q` is an import alias: `q.f` is the module's member, as today
   (`حاول_اربط_عضو_استيراد_مسمى`, `compiler/sultanc_resolve/src/semantic_pipeline.sn`). An alias reaches a type
   too: `geometry.Circle.new(1.0)`.
2. **Type qualifier.** `q` names a type and no value: a constructor of the enum `q`, an inherent function
   of `q`, or a method of a trait implemented for `q` whose name is visible.
3. **Trait qualifier.** `q` names a trait: `Shape.area(&c)` takes the receiver explicitly; a trait with
   parameters may be written with them (`Mul<f64>.mul(&v, &2.0)`) or have them inferred.
4. **Value.** `q`'s type, after references and boxes are stripped, is `R`: a field `f` of `R` wins (a
   function-typed field keeps today's call); otherwise an inherent method of `R`; otherwise a method of a
   trait whose name is visible in the calling module and that `R` implements (proved by the solver, so
   blanket impls count); for a type parameter, a method of its bounds; for `dyn Trait`, a method of the
   trait. Two candidate traits are `SULTANC-METHOD-AMBIGUOUS`.

`q.f` without a call where `f` is a method is `SULTANC-METHOD-NOT-CALLED`; a function value of a method is
written `Circle.area` or `Shape.area`.

### Receiver adjustment

| Receiver | `q` is a place of type `R` | `q` has type `&R` or `&mutable R` | `q` is a temporary |
|---|---|---|---|
| `self: &Self` | `f(&q, …)` | `f(q, …)` after the needed dereferences | `f(&tmp, …)`, by the temporary-borrow rule |
| `self: &mutable Self` | `f(&mutable q, …)`; `q` must be writable | `f(&mutable *q, …)`, a reborrow; every reference on the way must be `&mutable` | `f(&mutable tmp, …)` |
| `self: Self` | `f(q, …)`: copies a `Copy` type, moves any other | `f(*q, …)`: copies a `Copy` type; any other is a move out of a reference | `f(tmp, …)` |

Through a `box R` the receiver is the payload's place. A temporary receiver follows the rule for `&` of a
value that has no place ([Ownership](../reference/ownership.md#borrowing-a-temporary)).

**Reborrows.** `&mutable T` is not `Copy` ([6](#6-copy-and-clone)). Where a value of type `&mutable T` is
passed to a parameter or receiver of type `&mutable T`, the Type pass records a reborrow and the rewrite
writes `&mutable *r`: the callee gets a new exclusive borrow derived from `r`, which ends with the call,
and `r` stays usable afterwards. Anywhere else (`let s: &mutable T = r;`) the reference moves.

### Typing rules

After adjustment the call is checked by the call-signature check (`compiler/sultanc_typeck/src/expressions/call_signature.sn`)
with inference of the method's and the impl's type parameters. A method call on a type parameter requires a
bound that provides it. `self` is not assignable.

### Ownership and borrowing

The adjustment writes only `&`, `&mutable`, `&mutable *`, `*` or nothing, each checked by the ownership
analysis on the rewritten call: `x.f(x.g())` with `f(&mutable Self)` and `g(&Self)` conflicts as
`f(&mutable x, g(&x))` does. Nothing about methods weakens a check.

### Diagnostics

| Code | English | Arabic |
|---|---|---|
| `SULTANC-METHOD-UNKNOWN` | `` `Circle` has no method `perimeter` `` (a help names a trait that has it and is not imported) | `` ليس للنوع `دائرة` دالة اسمها `المحيط` `` |
| `SULTANC-METHOD-AMBIGUOUS` | `` `name` is a method of both `Shape` and `Named` for `Circle`: write `Shape.name(&c)` or `Named.name(&c)` `` | `` `الاسم` دالة للسمتين `شكل` و`مسمى` للنوع `دائرة`: اكتب `شكل.الاسم(&د)` أو `مسمى.الاسم(&د)` `` |
| `SULTANC-METHOD-NOT-CALLED` | `` `area` is a method: call it, `c.area()`, or name it, `Shape.area` `` | `` `المساحة` دالة: استدعها `د.المساحة()` أو سمّها `شكل.المساحة` `` |
| `SULTANC-METHOD-RECEIVER-MOVE` | `` `consume` takes `self` by value and `c` is behind a reference `` | `` تأخذ `استهلك` المستقبل `هذا` بالقيمة و`د` خلف مرجع `` |

### Compiler changes

`compiler/sultanc_resolve/src/semantic_pipeline.sn` (the resolution order), `compiler/sultanc_typeck/src/semantic_pipeline.sn`
and `expression_types.sn` (lookup, adjustment, the method-call and reborrow records),
`compiler/sultanc_typeck/src/expressions/implicit_places.sn` (the two kinds), `compiler/sultanc_ide/src/tooling_completion.sn` and
`compiler/sultanc_ide/src/names/tooling_queries.sn` (completion after `p.` with fields, inherent methods and
methods of visible traits; definition and hover on `.f`), `compiler/sultanc_middle/src/ownership_errors.sn`
(errors on a rewritten call point at the source call).

### MSIR and backends

None: MSIR sees ordinary calls and reborrows it already has (`مرجع_إلى_مكان` then `مكان_إلى_مرجع`).

### Tests

- `tests/{ar,en}/language/methods/dot_calls.sn` (the three receiver modes on a place, through `&`,
  `&mutable`, `&&`, `box`, and on a temporary), `module_and_type_qualifiers.sn`,
  `field_wins_over_method.sn`, `method_on_type_parameter.sn`, `method_from_blanket_impl.sn`,
  `mutable_reference_reborrow.sn` (one `&mutable` passed to three calls).
- `reject_method_unknown.sn`, `reject_method_ambiguous.sn`, `reject_method_not_called.sn`,
  `reject_method_receiver_move.sn`, `reject_method_mutable_receiver_immutable.sn` (with the fix),
  `reject_method_borrow_conflict.sn`, `reject_mutable_reference_moved.sn` (a `let` moves it; a later use is
  `SULTANC-OWNERSHIP-USE-AFTER-MOVE`), `reject_method_temporary_reference_escape.sn`.

## 4. Generic bounds and `where` clauses

### Syntax

```sultan
def max_of<T: Ord>(a: T, b: T): T {
    if (a < b) { return b; };
    return a;
}

def sum_all<I>(items: I): int where I: IntoIterator<Item = int> {
    let total: mutable int = 0;
    for n in items { total := total + n; }
    return total;
}

def largest<I>(items: I): option I.Item where I: Iterator, I.Item: Ord + Copy { … }

def describe_all<T: ?Sized + Shape>(shapes: &vector box T): unit { … }
```

```sultan
عرف الأكبر<ق: ترتيب>(أ: ق، ب: ق): ق {
    إذا (أ < ب) { أرجع ب; };
    أرجع أ;
}

عرف اجمع_الكل<م>(العناصر: م): عدد حيث م: قابل_للتكرار<العنصر = عدد> {
    ليكن المجموع: متغير عدد = 0;
    لكل ن في العناصر { المجموع := المجموع + ن; }
    أرجع المجموع;
}
```

The parser keeps `معاملات_النوع: متجه اسم` of declarations and adds a sibling for bounds and `where`
clauses (`قيود_النوع`), so the existing readers of the parameter list do not change.

### The obligation solver

A new solver (`compiler/sultanc_trait_selection/src/solver/trait_solver.sn`) proves obligations `X: Tr<A…>` and
`X.Item = Y`:

- **Candidates.** The impls of `Tr` whose header unifies with the obligation, the bounds and `where`
  clauses in scope (a parameter's bounds, the method's clause, the impl's clause), the compiler's built-in
  impls (`Copy` for numbers, `Sized` for sized types, `impl Tr for dyn Tr`), and the auto-trait rules.
- **Proof.** A candidate holds when its own bounds hold, recursively. Associated-type equalities
  normalize projections first. Auto traits are proved structurally; a cycle among auto-trait obligations
  holds (a recursive type is `Send` when its members are), any other cycle fails. A depth limit (64) gives
  `SULTANC-BOUND-OVERFLOW`.
- **Uniqueness.** The overlap check ([5](#5-coherence-overlap-and-the-orphan-rule)) guarantees at most one
  impl candidate; a bound in scope and an impl can both apply, and the bound in scope is preferred, so a
  generic body is checked against what it states.
- **Inference.** An obligation whose types still hold inference variables is deferred to the end of the
  function's typing; one that is then still ambiguous is `SULTANC-TYPE-ANNOTATIONS-NEEDED`, with the
  place that needs a written type.
- **Caching.** Results are cached per (obligation, scope), and the cache is cleared with the type
  registry restore of each template analysis.

### When bodies and calls are checked

- **At definition.** In a body, every operation on a value whose type is a type parameter or a projection
  is resolved through its bounds: operators through the operator traits, method calls through the
  bounds' methods, `T.f()` through associated functions, copies through `Copy`. An operation no bound
  provides is `SULTANC-BOUND-MISSING` at the operation, with a help naming the bound to add.
- **At the call.** After inference, every bound of the callee is an obligation on the type arguments,
  proved by the solver; a failure is `SULTANC-BOUND-NOT-SATISFIED` at the argument that fixed the type
  parameter, with the bound as a related span and, where the trait is derivable and the type is the
  program's own, a machine-applicable fix that adds `@@derive(…)`.
- **At instantiation.** Monomorphization (`compiler/sultanc_msir_build/src/functions/monomorphization.sn`) substitutes the
  type arguments and resolves each trait method call to the impl selected for the concrete types (static
  dispatch). For a built-in operand type and an operator trait it emits the machine operation
  ([10](#10-operator-traits)).

### Migration from instantiation-time checks

Today a generic body may apply an operator to a type parameter, and the check runs when MSIR lowering
instantiates it ([Type system](../reference/type-system.md#comparison-operators)). Bounds replace that rule:

1. Bounds land; a type parameter with no bound list keeps today's rule; a parameter with any bound is
   checked at definition.
2. `SULTANC-BOUND-UNDECLARED-OPERATION` (a warning) is reported at each operation on an unbounded
   parameter, with a machine-applicable fix that adds the bound; the repository's std, alloc, core,
   tools, tests and examples apply the fixes, and then the compiler's sources.
3. The warning becomes `SULTANC-BOUND-MISSING`, and the instantiation-time check (`عامل_غير_معرف_لنوع` in
   `compiler/sultanc_msir_build/src/expressions/value.sn`, reported by `compiler/sultanc_interface/src/msir/module_builder.sn`) is removed.

### Typing rules

- A bound is a trait reference; `+` is conjunction; a trait's supertraits are implied by it.
- `I: Iterator<Item = int>` is the conjunction of `I: Iterator` and `I.Item = int`; the projection
  normalizes to `int` in the body.
- `T: ?Sized` drops the implicit `Sized`; such a `T` cannot be a local, a parameter or a field by value.
- Explicit type arguments (`f<int>(…)`) are checked as inferred ones are; so is a generic function taken
  as a value (`let g: fn(int, int): int = max_of<int>;`).

### Ownership and borrowing

Bounds add knowledge and remove no check. Templates are checked before substitution
(`template_legality.sn`), with each type parameter neither `Copy` nor plain unless bounded by `Copy`: the
inferred plain bound of today is replaced by the written `T: Copy` ([6](#6-copy-and-clone)).

### Diagnostics

| Code | English | Arabic |
|---|---|---|
| `SULTANC-BOUND-NOT-SATISFIED` | `` `Point` does not implement `Ord`, which `max_of` requires of `T` `` | `` لا ينفذ `نقطة` السمة `ترتيب` التي تتطلبها `الأكبر` من `ق` `` |
| `SULTANC-BOUND-ASSOCIATED-MISMATCH` | `` `I.Item` is `string`, and `sum_all` requires `int` `` | `` `م.العنصر` من النوع `نص`، و`اجمع_الكل` تتطلب `عدد` `` |
| `SULTANC-BOUND-MISSING` | `` `<` is not available for `T`: add the bound `T: Ord` `` | `` العامل `<` غير متاح لـ`ق`: أضف القيد `ق: ترتيب` `` |
| `SULTANC-BOUND-UNDECLARED-OPERATION` (warning) | `` `<` on `T` relies on its instantiations: add the bound `T: Ord` `` | `` يعتمد `<` على `ق` على مثيلاتها: أضف القيد `ق: ترتيب` `` |
| `SULTANC-BOUND-OVERFLOW` | `` proving `T: Send` did not finish within 64 steps `` | `` لم ينته إثبات `ق: إرسال` في 64 خطوة `` |
| `SULTANC-BOUND-UNSIZED-VALUE` | `` `T` may be `dyn Shape`, which has no size: use `&T` `` | `` قد يكون `ق` من النوع `ديناميكي شكل` ولا حجم له: استعمل `&ق` `` |
| `SULTANC-BOUND-UNKNOWN-TRAIT` | `` `Ordered` is not a trait `` (with a spelling suggestion) | `` `مرتب` ليست سمة `` |
| `SULTANC-TYPE-ANNOTATIONS-NEEDED` | `` the type of `x` cannot be inferred: write it `` | `` لا يُستنتج نوع `س`: اكتبه `` |

### Compiler changes

| Layer | Files | Change |
|---|---|---|
| AST, parser | `compiler/sultanc_ast/src/declarations.sn`, `compiler/sultanc_parse/src/parser/declarations.sn` (`حلل_معاملات_نوع_تصريح`) | `قيود_النوع`, `where` clauses, associated-type arguments, `?` |
| Names | `compiler/sultanc_resolve/src/semantic_pipeline.sn` | bound names resolved to traits |
| Types | new `compiler/sultanc_trait_selection/src/solver/trait_solver.sn`, `call_signature.sn`, `semantic_pipeline.sn`, `traits.sn` | the solver; bound checks at calls and definitions; deferred obligations; the legacy path, then its removal |
| Lowering | `compiler/sultanc_msir_build/src/functions/monomorphization.sn` | impl selection per instance; built-in operators |
| Lowering, removal | `compiler/sultanc_msir_build/src/expressions/value.sn`, `expressions.sn`, `diagnostics.sn`, `compiler/sultanc_interface/src/msir/module_builder.sn` | `عامل_غير_معرف_لنوع` removed in the last step |
| Tooling | `compiler/sultanc_ide/src/tooling_completion.sn` | methods of bounds after `x.` |

### MSIR and backends

None: only monomorphized instances reach MSIR.

### Tests

- `tests/{ar,en}/language/generics/bounded_generics.sn`, `where_clauses.sn`,
  `associated_type_constraints.sn`, `bound_through_blanket_impl.sn`, `bound_supertrait.sn`,
  `unsized_type_parameter.sn` (`T: ?Sized` with `dyn Shape`).
- `tests/{ar,en}/codegen/bounded_generic_builtin_codegen.sn`: `max_of<int>` at `-O0` is one comparison,
  no call.
- `reject_bound_not_satisfied.sn` (with the derive fix), `reject_bound_associated_mismatch.sn`,
  `reject_bound_missing_operator.sn`, `reject_bound_missing_method.sn`, `reject_bound_overflow.sn`,
  `reject_bound_unsized_value.sn`, `reject_bound_unknown_trait.sn`, `reject_type_annotations_needed.sn`,
  `warn_bound_undeclared_operation.sn`.

## 5. Coherence: overlap and the orphan rule

### Definitions

- A **package** is a root of the canonical module key ([Modules](../reference/modules-and-imports.md#roots)):
  the program's own package, each dependency, and the standard library, which is one package (core, alloc
  and std) and declares the built-in types.
- A type is **local** to a package when its head type constructor is declared there. `&T`, `&mutable T`
  and `box T` are **fundamental**: they are local exactly when `T` is.
- A type parameter is **uncovered** in a type when it appears as the type itself or only under fundamental
  constructors (`T`, `&T`, `box T`), and covered when it appears under any other constructor (`vector T`,
  `pair<T>`).

### The orphan rule

An impl `impl<P…> Tr<T1, …, Tn> for T0` is allowed in a package when `Tr` is declared there, or when some
`Ti` (taking `T0` first) is local and no `Tj` before it holds an uncovered type parameter. Inherent impls
(`impl T`) are allowed only in the package that declares `T`'s head; for built-in types, in std only.

```sultan
impl Display for Circle { … }               // allowed: Circle is local
impl<T> From<Circle> for vector T { … }     // allowed: Circle is local and T is covered in vector T
impl<T> Display for T { … }                 // rejected: Display is foreign and T is uncovered
impl Display for vector int { … }           // rejected: neither is local
impl Display for &Circle { … }              // allowed: & is fundamental and Circle is local
```

```sultan
نفذ عرض لكل دائرة { … }               // مقبول: `دائرة` محلية
نفذ<ق> من<دائرة> لكل متجه ق { … }           // مقبول: `دائرة` محلية و`ق` مغطى في `متجه ق`
نفذ<ق> عرض لكل ق { … }               // مرفوض: السمة أجنبية و`ق` غير مغطى
نفذ عرض لكل متجه عدد { … }           // مرفوض: لا شيء محلي
```

### The overlap check

Two impls of one trait overlap when their headers (`Tr<T1…> for T0`, each impl's parameters renamed apart)
unify, unless the bounds of the unified pair are known to fail. A bound `X: B` is known to fail only when
the solver finds no impl for it **and** that is stable:

- no package could later add the missing impl without changing the checking package: `B` is declared in
  the checking package, or `X`'s head is local to it; and
- no package that depends on the checking package could add it under the orphan rule (for example by
  instantiating an uncovered parameter with one of its own types).

Otherwise the impls overlap: a dependency adding the missing impl in a later version must not break a
program that compiled. So in a user package, `impl<T: Display> Show for T` and `impl Show for Circle`
coexist when `Circle` is local and does not implement `Display`, and `impl<T: Display> Show for T` with
`impl Show for vector int` overlap, because std could add `Display for vector int`. There is no
specialization: overlapping impls are an error, never a preference.

### When it is checked

Declaration collection records each impl with its package in the impl table. A program-wide pass runs
after declaration collection and before bodies are typed (`compiler/sultanc_interface/src/analysis/semantic_pipeline.sn`): the
orphan rule per impl, then overlap per pair of impls of one trait, indexed by the head of the self type
so that only candidate pairs are unified (blanket impls pair with every impl of their trait). Tooling runs
it over the loaded modules; incremental analysis reruns it when an impl header changes.

### Ownership and borrowing

None: coherence decides which function a call reaches, not what happens to values.

### Diagnostics

| Code | English | Arabic |
|---|---|---|
| `SULTANC-IMPL-OVERLAP` | `` `impl Show for vector int` overlaps `impl<T: Display> Show for T`: std may implement `Display` for `vector int` `` (both impls as spans) | `` يتداخل `نفذ اعرض لكل متجه عدد` مع `نفذ<ق: عرض> اعرض لكل ق`: قد تنفذ المكتبة `عرض` لـ`متجه عدد` `` |
| `SULTANC-IMPL-DUPLICATE` | `` `Eq` is already implemented for `pair<int>` `` | `` السمة `تساوي` منفذة للنوع `زوج<عدد>` من قبل `` |
| `SULTANC-IMPL-ORPHAN` | `` `impl Display for vector int` must be in the package that declares `Display` or a type it is for `` | `` يجب أن يكون `نفذ عرض لكل متجه عدد` في الحزمة التي تصرح بالسمة أو بنوع تنفذ له `` |
| `SULTANC-IMPL-ORPHAN-UNCOVERED` | `` `T` is uncovered before the first local type in `impl<T> Display for T` `` | `` `ق` غير مغطى قبل أول نوع محلي في `نفذ<ق> عرض لكل ق` `` |
| `SULTANC-IMPL-ORPHAN-INHERENT` | `` methods of `Circle` can only be declared in its package (geometry) `` | `` لا يصرح بدوال `دائرة` إلا في حزمتها (هندسة) `` |

The orphan help suggests a local wrapper struct.

### Compiler changes

`compiler/sultanc_middle/src/names/impl_table.sn` (the table and the coherence pass), `compiler/sultanc_trait_selection/src/solver/trait_solver.sn`
(unification of headers and the stable negative test), `compiler/sultanc_middle/src/names/declaration_collection.sn`,
`compiler/sultanc_middle/src/names/modules.sn` and `module_identity.sn` (the package of a module key),
`compiler/sultanc_interface/src/analysis/semantic_pipeline.sn` (ordering), `compiler/sultanc_ide/src/incremental_analysis.sn`.

### MSIR and backends

None.

### Tests

- `tests/{ar,en}/language/traits/coherence_allowed.sn` with package fixtures under
  `tests/{ar,en}/language/traits/packages/` (`geometry`, a dependency of `geometry`), covering local,
  covered, fundamental and blanket cases, and a blanket impl beside an impl for a local type.
- `reject_impl_overlap_blanket_foreign.sn`, `reject_impl_overlap_unify.sn` (`pair<T>` and `pair<int>`),
  `reject_impl_duplicate.sn`, `reject_impl_duplicate_across_modules.sn`, `reject_impl_orphan.sn`,
  `reject_impl_orphan_uncovered.sn`, `reject_impl_orphan_inherent.sn`, `reject_impl_orphan_builtin.sn`.

## 6. `Copy` and `Clone`

### Syntax

```sultan
public trait Clone { def clone(self: &Self): Self; }
public trait Copy: Clone { }

@@derive(Copy, Clone)
struct point { x: int, y: int }

def main(): int {
    let p: point = { x: 1, y: 2 };
    let q: point = p;              // a copy: point is Copy
    let names: vector string = ["a"];
    let more: vector string = clone(&names);
    return p.x + q.y + length(names) + length(more) - 5;
}
```

```sultan
عام سمة استنساخ { عرف استنسخ(هذا: &الذات): الذات; }
عام سمة نسخ: استنساخ { }

@@اشتق(نسخ، استنساخ)
بنية نقطة { س: عدد، ص: عدد }
```

### Rules

- **A read copies only a `Copy` type.** Reading a place (a local, a field, an element, a dereference) of
  type `T` copies the value when `T: Copy` and moves it otherwise. Nothing is inferred from a type's
  members: a struct of integers without `Copy` is moved, and using it after the move is
  `SULTANC-OWNERSHIP-USE-AFTER-MOVE`, whose help offers `@@derive(Copy, Clone)` when the type is the
  program's own.
- **What is `Copy`.** The compiler implements `Copy` (and `Clone`) for every integer and float type,
  `bool`, `char`, raw pointers, shared references `&T`, read-only views `[] T` and `&string`, function
  values (see below), and tuples, `option T` and `result T, E` whose members are `Copy`. A struct or enum
  is `Copy` only through `@@derive(Copy, Clone)` or `impl Copy for T { }`, which requires every field and
  payload to be `Copy` (`SULTANC-COPY-FIELD-NOT-COPY`). `string`, `vector T`, `box T`, `&mutable T` and
  `mutable [] T` are never `Copy`.
- **`&mutable T` and writable views move**, with the implicit reborrow at arguments and receivers
  ([3](#3-methods-and-dot-calls)).
- **Function values are `Copy`.** A function value is a reference to an immutable, reference-counted
  environment ([Ownership](../reference/ownership.md#closure-environments)): a copy shares it and cannot
  observe a difference from the original, so duplication is a copy in meaning; its cost is the reference
  count's atomic increment, which lowering already emits when it duplicates one.
- **`Clone`** produces an independent value. The compiler implements it for the built-in owning types
  (`string`, `vector T` with `T: Clone`, `box T`, tuples, `option`, `result`) with today's per-type clone
  glue (`compiler/sultanc_msir_transform/src/lowering/ownership_glue.sn`); a struct or enum is `Clone` through
  `@@derive(Clone)` (member-wise) or a written impl. `clone(&x)` (`compiler/sultanc_middle/src/names/primitive_registry.sn`)
  becomes `clone<T: Clone>(value: &T): T`, which calls `Clone.clone`: calling it for a type that is not
  `Clone` is `SULTANC-BOUND-NOT-SATISFIED`.
- **Generic code.** A type parameter is not `Copy` unless bounded by it: a template that copies a `T` out
  of borrowed storage states `T: Copy` or clones. The inferred plain bound
  ([Ownership](../reference/ownership.md#generic-templates-inferred-plain-bounds)) is removed with its
  machinery (`قيد_معامل_نوع_عاديا`, `انشر_قيود_عادية_لتدفق`, `تحقق_قيود_عادية_لتدفق` in
  `compiler/sultanc_interface/src/msir/template_legality.sn`). std's lookups that copy values (`map_get`,
  `btree_map_keys`) gain `V: Copy` or `K: Copy`, and their `_cloned` variants `K: Clone`.
- **Drop.** Whether a type has drop glue is unchanged: memory classification
  (`compiler/sultanc_trait_selection/src/memory/memory_classification.sn`) still decides it. It gains a third class beside
  owning and plain, **move-only**: neither `Copy` nor owning, moved like an owning value and destroyed
  with no code.

### Ownership and borrowing

The rule is strictly stronger than today's: every value that is copied today is either `Copy` (so copied
as before) or moved (so its old place is dead, which can only reject more programs). `Copy` can never be
implemented for a type with drop glue, so no copy duplicates an owned resource; `&mutable T` is not
`Copy`, so no copy duplicates an exclusive borrow.

### Migration

The rule changes the meaning of programs that copy struct and enum values today, which includes many of
the compiler's own records (IDs, spans, positions), std's plain records and most test programs. It is
introduced in three steps, each of which builds and self-hosts:

1. **Warn.** `Copy`, `Clone` and `@@derive` land. A type that is not `Copy` but would have been plain is
   still copied, and each such copy is reported once per type and function as
   `SULTANC-DERIVE-MISSING` (a warning, reason `derive.implicit-copy`), with a machine-applicable fix that
   adds `@@derive(Copy, Clone)` (`@@اشتق(نسخ، استنساخ)` in an Arabic source) to the declaration; a template
   that would infer a plain bound gets the same warning (reason `derive.inferred-plain-bound`) with a fix
   that adds `T: Copy`; a `clone` of a type without `Clone` gets reason `derive.implicit-clone`.
2. **Apply.** The fixes are applied across the repository from the JSON fixes
   (`--diagnostic-format=json`) by the existing rewriting tools (`tools/rename/`): first `library/`,
   `tests/`, `examples/` and the std modules the compiler does not import, then, after the seed has
   `@@derive`, `compiler/`, `tools/` and the std modules the compiler imports. The derives are reviewed by
   module: a type whose copies were accidental gets a `clone` or a borrow instead of the derive.
3. **Flip.** After a seed bump, the warning becomes the rule above: non-`Copy` types move.

### Diagnostics

| Code | English | Arabic |
|---|---|---|
| `SULTANC-COPY-FIELD-NOT-COPY` | `` `line` cannot be `Copy`: field `label` of type `string` is not `Copy` `` | `` لا يكون `خط` من `نسخ`: الحقل `التسمية` من النوع `نص` ليس من `نسخ` `` |
| `SULTANC-COPY-WITH-DROP` | `` `handle` cannot be `Copy`: it owns memory `` | `` لا يكون `مقبض` من `نسخ`: إنه يملك ذاكرة `` |
| `SULTANC-DERIVE-MISSING` (warning) | `` `point` is copied here but does not implement `Copy`: add `@@derive(Copy, Clone)` `` | `` تُنسخ `نقطة` هنا وهي لا تنفذ `نسخ`: أضف `@@اشتق(نسخ، استنساخ)` `` |
| `SULTANC-OWNERSHIP-USE-AFTER-MOVE` (new help) | `` `p` was moved; `point` is not `Copy`: add `@@derive(Copy, Clone)` or clone it `` | `` نُقلت `ن`؛ و`نقطة` ليست من `نسخ`: أضف `@@اشتق(نسخ، استنساخ)` أو استنسخها `` |

### Compiler changes

`library/core/src/marker.sn`, `library/core/src/clone.sn` (new); `compiler/sultanc_middle/src/types/language_traits.sn`
(built-in `Copy` and `Clone`); `compiler/sultanc_trait_selection/src/memory/memory_classification.sn`, `memory_model.sn` (the
move-only class, the `Copy` query); `compiler/sultanc_msir_build/src/expressions/place.sn`, `expressions.sn`, `cleanup.sn` (copy
or move decided by `Copy`); `compiler/sultanc_ssf/src/ownership_legality.sn` (moves of move-only values);
`compiler/sultanc_interface/src/msir/template_legality.sn` (the inferred bound removed); `compiler/sultanc_typeck/src/semantic_pipeline.sn`
(the migration warning); `compiler/sultanc_msir_transform/src/lowering/ownership_glue.sn` (`Clone.clone` of built-ins mapped to
clone glue, of `Copy` types to a load).

### MSIR and backends

None: MSIR already distinguishes a copy (a load) from a move (a load with an ownership event); only the
decision between them changes. Every backend and both interpreters are unchanged.

### Tests

- `tests/{ar,en}/language/ownership/copy_explicit.sn`, `clone_trait.sn`, `move_only_struct.sn`,
  `function_values_copy.sn`, `copy_generic_bound.sn`, `reborrow_not_copy.sn`.
- `reject_copy_field_not_copy.sn`, `reject_copy_with_drop.sn`, `reject_move_only_use_after_move.sn`,
  `reject_generic_copy_without_bound.sn`, `reject_clone_without_clone.sn`, `warn_derive_missing.sn` (in the
  migration step), and a `tools/tests` check that the repository has no `SULTANC-DERIVE-MISSING` warning
  before the flip.

## 7. Derived implementations

### Syntax

```sultan
@@derive(Eq, Ord, Copy, Clone, Debug)
struct version { major: int, minor: int, patch: int }

@@derive(Eq, Clone, Debug)
enum shape { circle of f64, square of f64, empty }

@@derive(Eq, Clone)
struct pair<T> { first: T, second: T }       // impl<T: Eq> Eq for pair<T>, impl<T: Clone> Clone for pair<T>
```

```sultan
@@اشتق(تساوي، ترتيب، نسخ، استنساخ، تصحيح)
بنية إصدار { الرئيسي: عدد، الفرعي: عدد، التصحيح: عدد }
```

`@@derive` / `@@اشتق` is a declaration annotation on a struct or enum, expanded before name binding into
ordinary impl items appended to the unit (`compiler/sultanc_expand/src/builtin/derive.sn`).

### What each derive generates

| Derive | Generated | Requires |
|---|---|---|
| `Clone` | `clone` member-wise (`Clone.clone(&self.f)`); `*self` when the type also derives `Copy` | every member `Clone` |
| `Copy` | `impl Copy for T { }` | every member `Copy`; `Clone` derived or implemented |
| `Eq` | `PartialEq` (`eq` member-wise; for an enum, the same constructor and equal payloads) and the marker `Eq` | every member `Eq` |
| `PartialEq` | `PartialEq` alone | every member `PartialEq` (floats allowed) |
| `Ord` | `PartialOrd` and `Ord`: lexicographic over members in declaration order; an enum by constructor order, then payloads | every member `Ord`; `Eq` |
| `PartialOrd` | `PartialOrd` alone | every member `PartialOrd`; `PartialEq` |
| `Debug` | `Debug.fmt_debug`: `version { major: 1, minor: 2, patch: 0 }`, `shape.circle(2.5)`, with names as written in the declaration; `{:#?}` puts members on their own lines | every member `Debug` |

For a generic type each derived impl takes the type's parameters, each bounded by the derived trait.
Payload-free enums compared with `==` today need `@@derive(Eq)`: the built-in equality of enums is
removed by the same migration as copies (reason `derive.implicit-equality` of `SULTANC-DERIVE-MISSING`).

### Ownership and borrowing

Generated impls are ordinary source, analyzed like hand-written ones: they read members through
`&Self` and never move out of it; a derived `Clone` of an owning member calls that member's `clone`.

### Diagnostics

| Code | English | Arabic |
|---|---|---|
| `SULTANC-DERIVE-UNKNOWN` | `` `Hash` cannot be derived; the derivable traits are `Eq`, `PartialEq`, `Ord`, `PartialOrd`, `Copy`, `Clone`, `Debug` `` | `` لا تُشتق `تجزئة`؛ السمات القابلة للاشتقاق هي … `` |
| `SULTANC-DERIVE-MEMBER-NOT-IMPLEMENTED` | `` cannot derive `Eq` for `line`: field `start` of type `point` does not implement `Eq` `` | `` لا تُشتق `تساوي` للنوع `خط`: الحقل `البداية` من النوع `نقطة` لا ينفذ `تساوي` `` |
| `SULTANC-DERIVE-REQUIRES` | `` deriving `Ord` requires `Eq`: add it to the list `` | `` يتطلب اشتقاق `ترتيب` السمة `تساوي`: أضفها إلى القائمة `` |
| `SULTANC-DERIVE-TARGET` | `` `@@derive` applies to a struct or an enum `` | `` يُطبق `@@اشتق` على بنية أو تعداد `` |

### Compiler changes

New `compiler/sultanc_expand/src/builtin/derive.sn`; `compiler/sultanc_expand/src/builtin/decorators.sn`,
`definition_decorators.sn` (the annotation names); `compiler/sultanc_interface/src/analysis/semantic_pipeline.sn` (the expansion
point); `library/core/src/fmt/fmt.sn` (`Debug`, `Display`, `fmt_arg.debug`,
`fmt_arg.display`); tooling maps generated items back to the annotation's span.

### MSIR and backends

None: derived impls are ordinary functions.

### Tests

- `tests/{ar,en}/language/derive/derive_eq_ord.sn` (structs, enums with payloads, generic types),
  `derive_copy_clone.sn`, `derive_debug.sn` (exact text, Arabic names, `{:#?}`), `derive_partial_floats.sn`.
- `reject_derive_unknown.sn`, `reject_derive_member_not_implemented.sn`, `reject_derive_requires.sn`,
  `reject_derive_target.sn`, `reject_enum_equality_without_eq.sn` (after the flip).

## 8. Dynamic dispatch

### Syntax

```sultan
def total_area(shapes: &vector box dyn Shape): f64 {
    let sum: mutable f64 = 0.0;
    for s in shapes {
        sum := sum + s.area();
    }
    return sum;
}

def drain(source: &mutable dyn Iterator<Item = int>): int {
    let n: mutable int = 0;
    for x in source { n := n + x; }
    return n;
}

def run_later(job: box dyn Job + Send): unit { … }
```

```sultan
عرف مجموع_المساحات(الأشكال: &متجه صندوق ديناميكي شكل): ع64 {
    ليكن المجموع: متغير ع64 = 0.0;
    لكل ش في الأشكال {
        المجموع := المجموع + ش.المساحة();
    }
    أرجع المجموع;
}

عرف استنزف(المصدر: &متغير ديناميكي مكرر<العنصر = عدد>): عدد { … }
```

`dyn Tr<A…, Item = X> + Send + Sync + Detached`: a trait reference with all its type parameters and
associated types given, plus auto traits. It has no size, so it appears behind `&`, `&mutable` or `box`.
`box dyn Tr` means `box dyn Tr + Detached`: a boxed value holds no borrow unless the type says otherwise;
`&dyn Tr` carries the borrow of its reference and needs no such default. A value becomes `dyn` by a
conversion where the expected type asks for it (`&c` to `&dyn Shape`, `box c` to `box dyn Shape`), which
needs `Circle: Shape` (and each auto trait written).

### Object safety

A trait can be used as `dyn` when its supertraits can and every method not marked `where Self: Sized`:

1. has a receiver `&Self` or `&mutable Self`;
2. names `Self` nowhere else in its signature (projections such as `Self.Item` are allowed: the `dyn`
   type fixes them);
3. has no type parameters of its own.

Methods marked `where Self: Sized` are not in the table and cannot be called on `dyn`; `Ord.max` above is
such a method. `dyn Tr` implements `Tr` (the compiler's built-in impl), so `T: ?Sized + Shape` accepts
`dyn Shape`. Associated types must all be given in the `dyn` type
(`SULTANC-DYN-ASSOCIATED-TYPE-UNSPECIFIED`).

### Representation

```text
&dyn Shape, &mutable dyn Shape, box dyn Shape        two words
  | data address | table address |

trait table of (Shape, Circle)                       read-only data, one per (trait reference, type)
  | drop glue or zero | size | align | Shape.area for Circle | Shape.describe (default, for Circle) |
```

- Entry 0 is the concrete type's drop glue (`compiler/sultanc_msir_transform/src/lowering/ownership_glue.sn`), zero when it has
  none; entries 1 and 2 are its size and alignment on the target (`compiler/sultanc_abi/src/layout/layout_resolution.sn`).
- Then one entry per method in the dynamic interface, in declaration order, supertraits first.
- A table is keyed by the full trait reference (`Iterator<Item = int>`) and the concrete type.
- A method entry is the instance a static call reaches, with the data address as its receiver.
- On wasm32 the words are 32-bit and an entry is an index into the module's function table.

### MSIR

| Addition | Shape | Meaning |
|---|---|---|
| `برنامج_مسير.جداول_السمات` | `متجه جدول_سمة_مسير { السمة, المعاملات, النوع, المدمر, الدوال }` | the tables the program needs, built by monomorphization; each is a data object, as static environments are (`البيئات_الساكنة`, `compiler/sultanc_msir_transform/src/interprocedural/static_closure_environments.sn`) |
| `عملية_مسير.بناء_مرجع_ديناميكي` | `{ البيانات: value, الجدول: table index }` | the two-word value |
| `هدف_نداء_مسير.مدخل_جدول` | `(value, entry index)` | a call through an entry; the first argument is the data address |
| canonical type | `نوع_مقنن.ديناميكي (trait reference, auto traits)` | wrapped by `مرجع` and `صندوق` as any type |

The data address is read with `استخراج_حقل` at index 0. Drop elaboration (`compiler/sultanc_msir_transform/src/drop_elaboration.sn`)
destroys a `box dyn T` by calling entry 0, then freeing the storage with the size and alignment where the
allocator takes them. The verifier (`compiler/sultanc_msir_transform/src/validate/verifier.sn`) checks table and entry indices, the
trait of the value and the call's signature; global dead code elimination (`compiler/sultanc_msir_transform/src/interprocedural/global_dead_code_elimination.sn`)
keeps a table a live function makes a `dyn` value with, and the functions that table names;
`compiler/sultanc_middle/src/msir/assembly_writer.sn` prints both additions; the inliner may turn a call through a known table into
a direct call.

### Backends

| Backend | Table | Call through an entry |
|---|---|---|
| x86_64 native | read-only data, 64-bit absolute relocations (ELF `R_X86_64_64`, Mach-O `X86_64_RELOC_UNSIGNED`, COFF `IMAGE_REL_AMD64_ADDR64`) | load the entry, `call` the register |
| arm64 native | the same with `R_AARCH64_ABS64`, `ARM64_RELOC_UNSIGNED`, `IMAGE_REL_ARM64_ADDR64` | `ldr`, `blr` |
| wasm32 native | a data segment of function table indices placed by element segments | `i32.load`, `call_indirect` with the method's type index |
| LLVM | a constant global `{ ptr, iN, iN, ptr, … }` | load the entry, call with the method's function type |
| interpreter | the LLVM provider's global, laid out in the process's memory | load the entry (a function handle), call the function it names |

The two-word value is laid out, passed and returned as a record of two pointers
(`compiler/sultanc_abi/src/layout/layout_resolution.sn`, `compiler/sultanc_abi/src/calling_conventions/portable_abi.sn`,
`aggregate_leaves.sn`). Files: `compiler/sultanc_interface/src/output/native_output.sn`,
`compiler/backend/architectures/{x86_64,arm64,wasm32}/selector.sn`, the object writers under
`compiler/backend/object/`, `compiler/sultanc_codegen_llvm/{types,values,functions,module}.sn`,
`compiler/sultanc_interpreter/src/code/assembler.sn`, `compiler/sultanc_middle/src/debuginfo/types.sn`.

### Ownership and borrowing

`&dyn T` and `&mutable dyn T` have the origin of the reference they came from, so the conversion keeps
every borrow; `box dyn T` owns its payload and destroys it through the table. Because `box dyn T` implies
`Detached`, a boxed value cannot smuggle a borrow past its source's lifetime, and the conversion checks it.
`Send` and `Sync` of a `dyn` type are exactly those written in it, so a `box dyn Job` is not `Send` unless
written `box dyn Job + Send`, and the conversion checks the concrete type ([12](#12-send-sync-and-thread-safety)).

### Diagnostics

| Code | English | Arabic |
|---|---|---|
| `SULTANC-DYN-NOT-OBJECT-SAFE` | `` `Eq` cannot be used as `dyn`: `eq` takes another `Self`; mark it `where Self: Sized` to leave it out `` | `` لا تُستعمل `تساوي` مع `ديناميكي`: تأخذ `يساوي` قيمة `الذات` أخرى؛ علّمها `حيث الذات: محدد_الحجم` لتُستثنى `` |
| `SULTANC-DYN-ASSOCIATED-TYPE-UNSPECIFIED` | `` `dyn Iterator` must give `Item`: `dyn Iterator<Item = int>` `` | `` يجب أن يحدد `ديناميكي مكرر` النوع `العنصر`: `ديناميكي مكرر<العنصر = عدد>` `` |
| `SULTANC-DYN-BY-VALUE` | `` `dyn Shape` has no size: use `&dyn Shape` or `box dyn Shape` `` | `` ليس لـ`ديناميكي شكل` حجم: استعمل `&ديناميكي شكل` أو `صندوق ديناميكي شكل` `` |
| `SULTANC-DYN-NOT-IMPLEMENTED` | `` `point` does not implement `Shape`, so `&p` is not a `&dyn Shape` `` | `` لا ينفذ `نقطة` السمة `شكل`، فليس `&ن` من النوع `&ديناميكي شكل` `` |
| `SULTANC-DYN-SIZED-METHOD` | `` `max` requires `Self: Sized` and cannot be called on `dyn Ord` `` | `` تتطلب `الأكبر` أن تكون `الذات: محدد_الحجم` فلا تُستدعى على `ديناميكي ترتيب` `` |

### Tests

- `tests/{ar,en}/language/dyn/dyn_reference.sn`, `dyn_box_vector.sn`, `dyn_default_method.sn`,
  `dyn_supertrait_methods.sn`, `dyn_mutable_receiver.sn`, `dyn_associated_types.sn`
  (`dyn Iterator<Item = int>`), `dyn_trait_arguments.sn`, `dyn_sized_method_excluded.sn`,
  `dyn_in_generic_unsized.sn`, `dyn_box_drop_rss_flat.sn`.
- `tests/{ar,en}/codegen/dyn_table_layout.sn` on x86_64-linux, arm64-darwin, x86_64-windows-msvc and
  wasm32-wasi objects.
- `reject_dyn_not_object_safe.sn` (each reason), `reject_dyn_associated_type_unspecified.sn`,
  `reject_dyn_by_value.sn`, `reject_dyn_not_implemented.sn`, `reject_dyn_sized_method.sn`,
  `reject_dyn_box_borrowed_value.sn` (a borrowing value boxed as `box dyn T`),
  `reject_dyn_not_send.sn`; differential on every backend and both interpreters.

## 9. Ranges, iterators and `for … in`

### Ranges as values

The syntax wave parses the six forms and rewrites existing ranges; this wave gives them types:

| Expression | Type | Contains |
|---|---|---|
| `a..b` | `range<T>` | `a` up to and not including `b` |
| `a..=b` | `range_inclusive<T>` | `a` through `b` |
| `a..` | `range_from<T>` | `a` and every value after it |
| `..b` | `range_to<T>` | every value before `b` |
| `..=b` | `range_to_inclusive<T>` | every value through `b` |
| `..` | `range_full` | everything |

They are public structs of `core/ops/range.sn`, `Clone` but not `Copy` (a range is also an iterator,
and a silent copy would iterate from the start again), `Eq` when `T` is, `Debug`, with `contains(&x)` and
`is_empty()`. A range is an expression anywhere (an argument, a `let`, a field), with a precedence below
`||`. Slicing takes a range value: `v[a..b]`, `v[a..=b]`, `&s[a..]` and the others stay the built-in
slices of vectors, slices and text, lowered as today to the checked `مقطع_تسلسل`, with the bounds rule
`0 <= a <= b <= length` for a half-open range (the syntax wave's rewrite keeps every existing slice's
meaning). Range patterns in `match` are the syntax wave's (`1..=9`, `'a'..='z'`).

### The traits

```sultan
public trait Iterator {
    type Item;
    def next(self: &mutable Self): option Self.Item;
}

public trait IntoIterator {
    type Item;
    type IntoIter: Iterator<Item = Self.Item>;
    def into_iter(self: Self): Self.IntoIter;
}

impl<I: Iterator> IntoIterator for I { … }     // an iterator iterates itself

public trait Step: Clone + Ord {
    def successor(self: &Self): option Self;
}
```

```sultan
عام سمة مكرر {
    نوع العنصر;
    عرف التالي(هذا: &متغير الذات): اختياري الذات.العنصر;
}

عام سمة قابل_للتكرار {
    نوع العنصر;
    نوع المكرر: مكرر<العنصر = الذات.العنصر>;
    عرف إلى_مكرر(هذا: الذات): الذات.المكرر;
}
```

core implements `Step` for every integer type and `char`, `Iterator` for `range<T>`, `range_inclusive<T>`
and `range_from<T>` with `T: Step`, and std implements `IntoIterator` for `vector T` (items `T`),
`&vector T` (items `&T`), `&mutable vector T` (items `&mutable T`), `[] T`, `mutable [] T`, and the text
iterators `s.chars()`, `s.bytes()` and `s.char_indices()`. Adapters (`map`, `filter`, `enumerate`, `zip`,
`take`, `rev` for double-ended ranges and sequences, `sum`, `count`, `collect` into a vector) are default
methods of `Iterator` marked `where Self: Sized`, so `dyn Iterator<Item = X>` stays object safe.

### Syntax of the loop

```sultan
def main(): int {
    let v: vector int = [1, 2, 3];
    let total: mutable int = 0;
    for i in 0..length(v) { total := total + v[i]; }   // 0, 1, 2: empty when v is empty
    for x in &v { total := total + *x; }
    for (i, c) in "سلام".char_indices() { total := total + i; }   // byte offsets 0, 2, 4, 6
    for k in 1..=3 { total := total - k; }
    return total - 18;
}
```

```sultan
عرف الرئيسية(): عدد {
    ليكن م: متجه عدد = [1، 2، 3];
    ليكن المجموع: متغير عدد = 0;
    لكل ف في 0..الطول(م) { المجموع := المجموع + م[ف]; }
    لكل س في &م { المجموع := المجموع + *س; }
    لكل ك في 1..=3 { المجموع := المجموع - ك; }
    أرجع المجموع - 6;
}
```

The pattern is a name, `_` or a tuple of those (nested), the patterns a tuple `let` accepts
(`SULTANC-PARSE-FOR-PATTERN` otherwise). The three-part loop `for (let …; …; …)` stays: `for (` followed by
`let` is that loop.

### Meaning and lowering

`for p in e { body }` means

```text
let it: mutable E.IntoIter = IntoIterator.into_iter(e);
while (true) {
    match Iterator.next(&mutable it) with
    | option.some(p) -> { body }
    | option.none -> { break; };
}
```

with `continue` going to the next `next`. MSIR lowering (`compiler/sultanc_msir_build/src/statements/statement.sn`, a new
`اخفض_لكل_في_إلى_مسير`) emits exactly that through the loop machinery of `while` (`اخفض_بينما_إلى_مسير`)
and the arm binding of `match` (`compiler/sultanc_msir_build/src/statements/pattern.sn`). For the built-in collections and
ranges of built-in types the Type pass classifies the loop (`حقيقة_لكل_في`,
`compiler/sultanc_middle/src/types/expression_types.sn`) and lowering emits a direct form instead, which behaves
exactly as the std impl it stands for:

```text
range a..b (built-in T)       let end = b; let cur: mutable T = a;
                              header: if (cur >= end) break;  let i = cur;  body
                              latch:  cur := cur + 1 (wrapping: cur < end holds)       continue -> latch
range a..=b                   if (a <= b) { body: let i = cur;  body
                              latch: if (cur == end) break;  cur := cur + 1 }        continue -> latch
range a..                     body: let i = cur;  body;  latch: cur := checked(cur + 1)   (traps past the maximum)
&v, [] T, &mutable v          let n = length(view);  header: if (k == n) break;
                              let x = &view[k] (bounds check removed: k < n);  body;  latch: k := k + 1
vector T (owning)             reverse in place;  header: match pop(owned) with | some(x) -> body | none -> break
                              exit: the elements a break or return left are destroyed with owned
s.chars(), s.bytes()          decode at k (بدائي_فك_حرف_نص) or read byte k;  latch: k := k + width
```

`tests/{ar,en}/language/loops/for_direct_matches_generic.sn` runs each direct form and the same loop
through a generic function over `IntoIterator`, and requires identical output.

### Borrows across the loop

The iterator (or, in a direct form, the view) is a local live from the loop's entry to its exit, so the
ownership analysis (`compiler/sultanc_msir_dataflow/src/borrow_flow.sn`, `borrow_liveness.sn`) sees its borrow across the
whole body:

- `for x in &v`: writing, appending to, moving or taking `&mutable` of `v` in the body is
  `SULTANC-BORROW-CONFLICT` (reason `borrow.loop-iteration`, with the loop header as the related span);
  `&T` items may be kept as long as `v` lives.
- `for x in &mutable v`: any use of `v` other than through `x` conflicts, and an `x` kept past its
  iteration conflicts with the next iteration (reason `borrow.loop-item-outlives-iteration`).
- A user iterator's `next` takes `&mutable it`, and a returned reference is derived from its arguments
  ([Ownership analysis](ownership-analysis.md#borrow-regions)), so a reference item of a user iterator
  lives only for its iteration; the direct forms derive items from the collection instead.
- Owning forms borrow nothing; the moved collection is not used afterwards.

### Typing rules

The item type is `E.Item`; names in the pattern take it as arm bindings do; a tuple pattern needs a tuple
item (`SULTANC-FOR-PATTERN-THROUGH-REFERENCE` for `&(A, B)`). Loop names are immutable. `for` is a
statement.

### Diagnostics

| Code | English | Arabic |
|---|---|---|
| `SULTANC-FOR-NOT-ITERABLE` | `` `point` cannot be iterated: it implements neither `IntoIterator` nor `Iterator` `` | `` لا يُكرَّر على `نقطة`: لا تنفذ `قابل_للتكرار` ولا `مكرر` `` |
| `SULTANC-FOR-TEXT-DIRECT` | `` text is iterated through `s.chars()` or `s.bytes()` `` (machine-applicable fix: `.chars()`) | `` يُكرَّر على النص عبر `ن.الحروف()` أو `ن.البايتات()` `` |
| `SULTANC-PARSE-FOR-PATTERN` | `` a `for` pattern is a name, `_` or a tuple of them `` | `` نمط `لكل` اسم أو `_` أو صف منها `` |
| `SULTANC-FOR-PATTERN-THROUGH-REFERENCE` | `` the items are `&(int, string)`: bind a name, then read its fields `` | `` العناصر من النوع `&(عدد، نص)`: اربطها باسم ثم اقرأ حقوله `` |
| `SULTANC-TYPE-RANGE-BOUNDS` | `` both ends of a range have one type; found `int` and `u8` `` | `` طرفا المدى من نوع واحد؛ الموجود `عدد` و`ط8` `` |

### Compiler changes

| Layer | Files | Change |
|---|---|---|
| AST, parser | `compiler/sultanc_ast/src/statements.sn`, `compiler/sultanc_parse/src/parser/statements.sn`, `expressions.sn` | `عبارة.لكل_في (span, pattern, expression, body)`; range expressions typed as values |
| Names | `compiler/sultanc_resolve/src/semantic_pipeline.sn`, `extract_queries.sn`, `reference_queries.sn` | pattern names in the body's scope |
| Types | `compiler/sultanc_typeck/src/semantic_pipeline.sn`, `expression_types.sn`, `language_traits.sn` | range types, `IntoIterator` resolution, `حقيقة_لكل_في` |
| Desugar, patterns | `compiler/sultanc_typeck/src/expressions/implicit_places.sn`, `propagation.sn`, `compiler/sultanc_typeck/src/match_checking.sn` | walks of the statement; the pattern checked irrefutable |
| Lowering | `compiler/sultanc_msir_build/src/statements/statement.sn`, `place.sn`, `functions.sn`, `patterns.sn`, `ownership_glue.sn`, `ownership_markers.sn`, `monomorphization.sn` | the generic and direct forms; slices from range values; the reversal glue |
| Primitive | `compiler/sultanc_middle/src/names/primitive_registry.sn`, `compiler/sultanc_interpreter/src/code/assembler.sn` | the character decoder |
| std | new `library/core/src/ops/range.sn`, `library/core/src/iter/traits/iterator.sn`; impls in alloc and std | the types, traits, adapters and impls |

Most statement walks match `عبارة` exhaustively, so the compiler's own exhaustiveness check lists every walk
the new statement must reach.

### MSIR and backends

None beyond the text primitive: loops are blocks, branches, calls and tag tests; ranges are structs.

### Tests

- `tests/{ar,en}/language/loops/for_ranges.sn` (all six forms where iterable, `0..0` empty, `0..=255`
  over `u8`, `250..` trapping past the maximum in `tests/{ar,en}/runtime/failure/`), `range_values.sn`
  (ranges as arguments and fields, `contains`), `for_borrowed_vector.sn`, `for_mutable_vector.sn`,
  `for_slices.sn`, `for_text_chars.sn` (Arabic text), `for_owning_vector.sn`, `for_user_iterator.sn`,
  `for_into_iterator.sn`, `for_dyn_iterator.sn`, `for_adapters.sn`, `for_break_continue.sn`,
  `for_direct_matches_generic.sn`, `for_owning_vector_break_rss_flat.sn`.
- `tests/{ar,en}/codegen/for_range_no_overflow_check.sn`.
- `reject_for_mutation_during_loop.sn`, `reject_for_mutable_item_escapes.sn`,
  `reject_for_use_after_owning_loop.sn`, `reject_for_not_iterable.sn`, `reject_for_text_direct.sn`,
  `reject_for_pattern.sn`, `reject_for_pattern_through_reference.sn`, `reject_range_bounds.sn`,
  `reject_for_iterator_item_outlives_iteration.sn`; `tests/{ar,en}/format/for_in.sn`.

## 10. Operator traits

### The traits

```sultan
public trait Add<Rhs = Self> { type Output; def add(self: &Self, other: &Rhs): Self.Output; }
// Sub, Mul, Div, Rem, BitAnd, BitOr, BitXor, Shl, Shr: the same shape
public trait Neg { type Output; def neg(self: &Self): Self.Output; }
public trait Not { type Output; def not(self: &Self): Self.Output; }

public trait PartialEq<Rhs = Self> { def eq(self: &Self, other: &Rhs): bool; }
public trait Eq: PartialEq { }
public enum ordering { less, equal, greater }
public trait PartialOrd<Rhs = Self>: PartialEq<Rhs> { def partial_cmp(self: &Self, other: &Rhs): option ordering; }
public trait Ord: Eq + PartialOrd { def cmp(self: &Self, other: &Self): ordering; }

public trait Index<Key> { type Output; def at(self: &Self, key: Key): &Self.Output; }
public trait IndexMutable<Key>: Index<Key> { def at_mutable(self: &mutable Self, key: Key): &mutable Self.Output; }
```

```sultan
عام سمة جمع<الأيمن = الذات> { نوع الناتج; عرف اجمع(هذا: &الذات، الآخر: &الأيمن): الذات.الناتج; }
عام سمة تساوي_جزئي<الأيمن = الذات> { عرف يساوي(هذا: &الذات، الآخر: &الأيمن): منطقي; }
عام سمة تساوي: تساوي_جزئي { }
عام تعداد ترتيب_نسبي { أصغر، مساو، أكبر }
عام سمة ترتيب: تساوي + ترتيب_جزئي { عرف قارن(هذا: &الذات، الآخر: &الذات): ترتيب_نسبي; }
عام سمة فهرسة<المفتاح> { نوع الناتج; عرف عند(هذا: &الذات، المفتاح: المفتاح): &الذات.الناتج; }
```

Operands are taken by reference, so an operator on an owning type moves neither operand.

| Source | Rewritten as |
|---|---|
| `a + b` … `a >> b` | `Add.add(&a, &b)` … `Shr.shr(&a, &b)`, with `Rhs` the type of `b` |
| `-a`, `!a` | `Neg.neg(&a)`, `Not.not(&a)` |
| `a == b`, `a != b` | `PartialEq.eq(&a, &b)`, `!PartialEq.eq(&a, &b)` |
| `a < b`, `a <= b`, `a > b`, `a >= b` | `PartialOrd.partial_cmp(&a, &b)` compared with `option.some(ordering.less)`, `less` or `equal`, `greater`, `greater` or `equal` |
| `v[k]`, `&v[k]` | `*Index.at(&v, k)`, `Index.at(&v, k)` |
| `v[k] := x`, `&mutable v[k]` | `*IndexMutable.at_mutable(&mutable v, k) := x`, `IndexMutable.at_mutable(&mutable v, k)` |

### How `a + b` resolves without slowing built-ins

1. **Built-in operands.** The existing test `هل_عامل_ثنائي_معرف_للنوع` (`compiler/sultanc_typeck/src/semantic_pipeline.sn`)
   runs first and unchanged: for numbers, `char`, `bool`, text equality, raw pointers, and built-in
   indexing and slicing, the operator is today's operation, with no trait lookup and no record, and
   lowering emits today's machine operation and overflow traps.
2. **User types.** The solver proves `A: Add<B>` for the operand types `A` and `B` and the result type is
   `Output`. A literal operand takes its type from the impls of the other operand's type: when exactly
   one impl's `Rhs` (or `Self`, for a left literal) is a number type the literal fits, the literal takes
   it; otherwise `SULTANC-TYPE-OPERATOR-AMBIGUOUS-LITERAL` asks for a typed literal.
3. **Bounded type parameters** use the bound's trait ([4](#4-generic-bounds-and-where-clauses)).

core implements the traits for the built-in types: arithmetic and bit traits for integers, arithmetic for
floats, `Eq` and `Ord` for integers, `bool`, `char` and text (byte-wise lexicographic, so `<` on text
becomes available), `PartialEq` and `PartialOrd` alone for floats (a NaN compares unordered). Monomorphization
does not call these impls: a table in `compiler/sultanc_middle/src/types/language_traits.sn` maps (operator trait,
built-in type) to the MSIR operation or to today's text comparison loop, so generic code over `int` is one
machine instruction at every `-O`, with the same trap on overflow.

### Ownership and borrowing

The rewrite writes `&a` and `&b`, borrowed for the call; `a + a` is two shared borrows. A user `Index`
returns a reference derived from `&v`: copying a `Copy` element out is fine, moving another is
`SULTANC-OWNERSHIP-MOVE-OUT-OF-REFERENCE`. `v[k] := v[j]` is analyzed as its rewritten form with the
evaluation order assignments have today (the value first, then the place), so the two borrows do not
overlap. A user `Index` is safe code: a wrong index can trap, never produce a bad reference.

### Diagnostics

| Code | English | Arabic |
|---|---|---|
| `SULTANC-TYPE-MISMATCH` (reason `type.operator-not-defined`, new help) | `` `*` is not defined for `vec2` and `int`: implement `Mul<int>` for `vec2` `` | `` العامل `*` غير معرف للنوعين `متجه2` و`عدد`: نفّذ `ضرب<عدد>` للنوع `متجه2` `` |
| `SULTANC-TYPE-OPERATOR-AMBIGUOUS-LITERAL` | `` the literal `2` could be `f32` or `f64` here: write `2.0 as f64` `` | `` قد يكون الحرفي `2` هنا `ع32` أو `ع64`: اكتب `2.0 مثل ع64` `` |
| `SULTANC-TYPE-INDEX-NOT-WRITABLE` | `` `grid` implements `Index<int>` but not `IndexMutable<int>`, so `grid[k]` cannot be written `` | `` ينفذ `الشبكة` السمة `فهرسة<عدد>` لا `فهرسة_متغيرة<عدد>`، فلا يُكتب في `الشبكة[ك]` `` |
| `SULTANC-TYPE-ORDER-PARTIAL` | `` `f64` is only `PartialOrd`; `sort` requires `Ord` `` | `` `ع64` من `ترتيب_جزئي` فقط؛ و`رتب` تتطلب `ترتيب` `` |

### Compiler changes

`compiler/sultanc_typeck/src/semantic_pipeline.sn` (resolution order, literal typing),
`compiler/sultanc_middle/src/types/language_traits.sn`, `compiler/sultanc_middle/src/types/expression_types.sn` and
`compiler/sultanc_typeck/src/expressions/implicit_places.sn` (the operator-call kind), `compiler/sultanc_msir_build/src/functions/monomorphization.sn`
(built-in instances to operations), new `library/core/src/ops/arith.sn`, `bits.sn`, `compare.sn`,
`index.sn`.

### MSIR and backends

None: user operators are calls, built-in ones today's operations.

### Tests

- `tests/{ar,en}/language/operators/user_arithmetic.sn`, `mixed_operands.sn` (`vec2 * f64`, `f64 * vec2`),
  `operator_output_type.sn`, `user_bits.sn`, `user_equality.sn`, `partial_order_floats.sn` (NaN),
  `user_index.sn` (`Index<int>` and `Index<range<int>>` on one type), `user_index_mutable.sn`,
  `owning_operands_not_moved.sn`, `generic_operators.sn`, `text_ordering.sn`.
- `tests/{ar,en}/codegen/builtin_operators_unchanged.sn`: the MSIR of built-in operators is byte-identical
  to the compiler before this phase.
- `reject_user_operator_not_defined.sn`, `reject_operator_ambiguous_literal.sn`,
  `reject_index_not_writable.sn`, `reject_order_partial.sn`, `reject_index_move_out.sn`.

## 11. Named and default arguments

### Syntax

```sultan
def connect(host alias المضيف: &string, port alias المنفذ: u16 = 80, secure alias آمن: bool = false): bool {
    …
}

def main(): int {
    let h: string = "example.org";
    let a: bool = connect(&h);
    let b: bool = connect(&h, secure: true);
    let c: bool = connect(&h, المنفذ: 8080);   // either spelling of a parameter
    return 0;
}
```

```sultan
عرف اتصل(المضيف مرادف host: &نص، المنفذ مرادف port: ط16 = 80، آمن مرادف secure: منطقي = خطأ): منطقي {
    …
}

عرف الرئيسية(): عدد {
    ليكن م: نص = «example.org»;
    ليكن أ: منطقي = اتصل(&م);
    ليكن ب: منطقي = اتصل(&م، آمن: صواب);
    أرجع 0;
}
```

A default follows a parameter's type with `=`. A named argument is a parameter's name, `:` and the value.
A parameter may declare other spellings with `alias` / `مرادف`, the word function declarations use for
their aliases (`حلل_أسماء_دالة_بديلة`, `compiler/sultanc_parse/src/parser/declarations.sn`); a named argument may use
any spelling, and diagnostics print the spelling of their language. The parser produces
`تعبير.حجة_مسماة (span, name, boxed value)`, valid only as a call argument; `معامل` gains its aliases and
an optional default.

### Rules

- **Defaults are constants**, by the rule for module constants (literals, negated numbers, constructor
  calls of constants, named constants declared before, the null pointer, an empty vector literal), checked
  against the parameter's type at the declaration.
- **Mapping.** Positional arguments fill parameters from the first; each named argument fills the
  parameter it names; every parameter without a default must be filled; an empty one takes its default.
  A positional argument after a named one, a parameter filled twice and an unknown name are errors.
- **Evaluation order.** Written arguments are evaluated left to right as written; defaults have no
  effects. A default of an owning type builds a fresh value at each call.
- **Generics.** A parameter whose type mentions a type parameter cannot have a default.
- **Function values** take their arguments by position; names and defaults belong to the declaration.
- **Traits.** A trait method may declare defaults and names; an impl's method takes the trait's (it may
  not declare its own, `SULTANC-CALL-DEFAULT-IN-IMPL`), so a call through a bound or a `dyn` type uses
  the trait's.
- **Extern functions** may take defaults; the call is complete before the foreign call.
- **Names are interface**: renaming a public function's parameter, or removing an alias, breaks callers
  that name it.

### Ownership and borrowing

The rewrite writes the call in parameter order with the defaults in place; written arguments keep their
evaluation order and defaults have no effects, so moves and borrows are those of the written arguments.

### Diagnostics

| Code | English | Arabic |
|---|---|---|
| `SULTANC-CALL-UNKNOWN-ARGUMENT-NAME` | `` `connect` has no parameter `prot`; did you mean `port`? `` | `` ليس للدالة `اتصل` معامل اسمه `المنفد`؛ هل تقصد `المنفذ`؟ `` |
| `SULTANC-CALL-DUPLICATE-ARGUMENT` | `` `port` is given twice `` | `` أعطي `المنفذ` مرتين `` |
| `SULTANC-CALL-POSITIONAL-AFTER-NAMED` | `` a positional argument cannot follow a named one `` | `` لا تأتي حجة موضعية بعد حجة مسماة `` |
| `SULTANC-CALL-MISSING-ARGUMENT` | `` `connect` needs `host`, which has no default `` | `` تحتاج `اتصل` إلى `المضيف`، وليس له قيمة افتراضية `` |
| `SULTANC-CALL-DEFAULT-NOT-CONSTANT` | `` the default of `port` must be a constant `` | `` يجب أن تكون القيمة الافتراضية لـ`المنفذ` ثابتة `` |
| `SULTANC-CALL-DEFAULT-GENERIC` | `` `value: T` cannot have a default: its type depends on `T` `` | `` لا تكون لـ`القيمة: ق` قيمة افتراضية: نوعها يتعلق بـ`ق` `` |
| `SULTANC-CALL-NAMED-ON-FUNCTION-VALUE` | `` a function value takes its arguments by position `` | `` تأخذ قيمة الدالة حججها بالموضع `` |
| `SULTANC-CALL-DEFAULT-IN-IMPL` | `` defaults are declared on the trait's method, not in the impl `` | `` تُعلن القيم الافتراضية في دالة السمة لا في التنفيذ `` |
| `SULTANC-CALL-ALIAS-CONFLICT` | `` the alias `port` is already a name of another parameter `` | `` المرادف `المنفذ` اسم لمعامل آخر `` |

### Compiler changes

`compiler/sultanc_ast/src/declarations.sn`, `statements.sn`; `compiler/sultanc_parse/src/parser/declarations.sn`
(`حلل_معاملات`), `expressions.sn`; `compiler/sultanc_resolve/src/semantic_pipeline.sn` (a named argument's name
is resolved against the callee's parameters, not as a value); `compiler/sultanc_typeck/src/expressions/call_signature.sn`
(mapping before inference), `semantic_pipeline.sn`; `compiler/sultanc_typeck/src/expressions/implicit_places.sn`;
`compiler/sultanc_ide/src/tooling_completion.sn` (parameter names after `(` and `,`); `compiler/sultanc_format/src/format.sn`.

### MSIR and backends

None: calls reach MSIR complete and positional.

### Tests

`tests/{ar,en}/language/calls/named_arguments.sn`, `parameter_aliases.sn` (an English call naming an
Arabic parameter and the reverse), `default_arguments.sn`, `named_argument_evaluation_order.sn`,
`default_owning_value_rss_flat.sn`, `named_arguments_methods.sn`, `trait_method_defaults.sn`,
`default_arguments_extern.sn`, and one `reject_` test per diagnostic.

## 12. `Send`, `Sync` and thread safety

### The traits

```sultan
public unsafe auto trait Send { }     // a value of the type may move to another thread
public unsafe auto trait Sync { }     // a shared reference to it may be used from several threads
public auto trait Detached { }        // the type holds no borrow

public def spawn(work: fn(): unit + Send + Detached): result join_handle, thread_error { … }

struct raw_buffer { data: *mutable u8, size: uint }
unsafe impl Send for raw_buffer { }   // the programmer vouches for the pointee
```

```sultan
عام عرف أطلق(العمل: دالة(): فراغ + إرسال + مستقل): نتيجة مقبض_خيط، خطأ_خيط { … }

بنية مخزن_خام { البيانات: *متغير ط8، الحجم: طبيعي }
خطر نفذ إرسال لكل مخزن_خام { }
```

`auto trait` is a declaration form reserved to core. These three traits replace the thread-capture check
(`compiler/frontend/types/thread_capture.sn`, removed with its diagnostics `SULTANC-THREAD-CAPTURE-RAW-POINTER`,
`SULTANC-THREAD-CAPTURE-REFERENCE` and `SULTANC-THREAD-CAPTURE-NON-ATOMIC-SHARED`).

### Structural rules

| Type | `Send` | `Sync` | `Detached` |
|---|---|---|---|
| numbers, `bool`, `char`, `string`, `unit` | yes | yes | yes |
| `*T`, `*mutable T` | no | no | yes |
| `&T`, `[] T`, `&string` | when `T: Sync` | when `T: Sync` | no |
| `&mutable T`, `mutable [] T` | when `T: Send` | when `T: Sync` | no |
| `vector T`, `box T`, `option T`, `result T, E`, tuples, structs, enums | when every member is | when every member is | when every member is |
| `fn(A): R` | no | no | no |
| `fn(A): R + Send + Sync + Detached` | as written | as written | as written |
| `dyn Tr + …` | as written | as written | as written (`box dyn Tr` implies `Detached`) |
| opaque types | no | no | yes |
| a type parameter | by its bounds | by its bounds | by its bounds |

An explicit `unsafe impl Send for T` (or `Sync`) adds the trait where structure does not give it; std does
so for `arc<T>` (`Send` and `Sync` when `T: Send + Sync`), `mutex<T>` (when `T: Send`), the channel ends
(when `T: Send`), the atomics and the OS handles of `std.sync` and `std.thread`. A type with a raw pointer
member is therefore neither by default: interior mutability built on raw pointers is excluded until its
author vouches for it.

**Function values.** A closure literal converts to a type with `+ Send` (`+ Sync`, `+ Detached`) only
when every captured value's type has that trait; a named function, which captures nothing, converts to
any of them. `fn(): unit + Send` converts to `fn(): unit`, not the reverse. The check is at the
conversion, with the captured name and its type in the message.

**Writable module variables.** A read or write of a writable module variable (`let x: mutable T` at
module level) is an unsafe operation everywhere (`SULTANC-SAFETY-UNSAFE-OPERATION`, reason
`unsafe.mutable-global`), since any thread may reach it through any call; an immutable module value must
have a `Sync` type. The repository's 79 writable module variables (in `library/std/src/sys`, `std/async`,
`compiler/driver` and others) are migrated: each use is wrapped in an
`unsafe` block with a comment that says why it is single-threaded, or the variable becomes an atomic.

**The closure-address intrinsics** (`بدائي_عنوان_دالة`, `بدائي_مدخل_سي_لدالة`, `بدائي_دالة_من_عنوان`),
through which std hands a function value to the OS, become unsafe operations: they forget the value's
type, so std's thread code calls them inside `unsafe` and states `Send` and `Detached` in its public
signatures.

### Why it is as safe or safer

Everything the old check rejected is still rejected: a raw pointer in a sent closure makes it not `Send`;
a reference or view makes it not `Detached`; a writable module variable is unsafe to touch at all. Its
three documented gaps close: a closure passed through a variable carries `+ Send` in its type, a captured
closure is checked through its type, and a writable module variable reached through a call is unsafe at
the access. The `unsafe` exception at the sending call is replaced by an `unsafe impl` on the type,
which states the promise once, where the type is defined.

### Diagnostics

| Code | English | Arabic |
|---|---|---|
| `SULTANC-THREAD-NOT-SEND` | `` the closure is not `Send`: it captures `p` of type `*u8`, which is not `Send` `` | `` ليس الإغلاق `إرسال`: يلتقط `م` من النوع `*ط8`، وهو ليس `إرسال` `` |
| `SULTANC-THREAD-NOT-SYNC` | `` `&cell` is sent to another thread, and `cell` is not `Sync` `` | `` يُرسل `&الخلية` إلى خيط آخر، و`خلية` ليست `تزامن` `` |
| `SULTANC-THREAD-BORROW-CAPTURE` | `` the closure captures `view` of type `[] int`, a borrow the thread may outlive `` | `` يلتقط الإغلاق `العرض` من النوع `[] عدد`، وهو استعارة قد يعيش الخيط بعدها `` |
| `SULTANC-SAFETY-UNSAFE-OPERATION` (reason `unsafe.mutable-global`) | `` `counter` is a writable module variable: access it inside `unsafe` or make it atomic `` | `` `العداد` متغير وحدة قابل للكتابة: اقرأه داخل `خطر` أو اجعله ذريا `` |
| `SULTANC-IMPL-AUTO-TRAIT` | `` `Send` is implemented from structure: only `unsafe impl Send` can add it `` | `` تُنفَّذ `إرسال` من البنية: لا يضيفها إلا `خطر نفذ إرسال` `` |

During the migration the writable-global rule is first the warning `SULTANC-SAFETY-MUTABLE-GLOBAL`, with
a machine-applicable fix that wraps the access in `unsafe`, and becomes the error with the flip.

### Compiler changes

New `compiler/sultanc_trait_selection/src/solver/auto_traits.sn` (the structural rules, used by the solver);
`compiler/sultanc_trait_selection/src/solver/trait_solver.sn`; `compiler/sultanc_middle/src/types/compatibility.sn` (function-type
conversions with auto traits); `compiler/sultanc_parse/src/parser/types.sn` (`fn(…): R + Send`);
`compiler/sultanc_lint/src/unsafe_operations.sn` (writable globals, the address intrinsics);
`compiler/frontend/types/thread_capture.sn` removed, with its call in `compiler/sultanc_interface/src/analysis/semantic_pipeline.sn`;
`library/core/src/marker.sn`; `library/std/src/thread/join_handle.sn`, `library/std/src/sync/`, the thread layers under `library/std/src/sys/`
(signatures and `unsafe impl`s).

### MSIR and backends

None: auto traits are type facts.

### Tests

- `tests/{ar,en}/language/threads/send_sync_structural.sn`, `unsafe_impl_send.sn`,
  `closure_send_conversion.sn`, `arc_mutex_threads.sn` (the concurrency example of today, unchanged in
  output).
- Every existing `reject_thread_capture_*` test is kept with its new code: `reject_thread_not_send.sn`
  (raw pointer), `reject_thread_borrow_capture.sn` (reference, view), `reject_mutable_global_outside_unsafe.sn`,
  plus the three closed gaps: `reject_send_through_variable.sn`, `reject_send_captured_closure.sn`,
  `reject_global_through_call.sn`; `reject_thread_not_sync.sn`, `reject_impl_auto_trait.sn`.

## 13. Smaller features

### 13.1 `i128` and `u128`

**Syntax.** `i128` / `ص128`, `u128` / `ط128`, keywords and registry rows like `i64`
(`tools/generate/registry/type_registry.def`, `SULTANC__TYPE_MACHINE__`). Literals up to 2^128 - 1; `as`
to and from every integer and float type.

**Typing and ownership.** As every fixed integer: `Copy`, `Eq`, `Ord`, `Step`, the arithmetic and bit
traits, trapping `+ - * <<` on overflow, wrapping and checked forms in `core/math/wrapping.sn`,
`fmt_arg.i128` / `fmt_arg.u128`.

**Diagnostics.** None new.

**Compiler and backends.** The lexer's literal payload (`compiler/sultanc_lexer/src/scan/numbers.sn`, `values.sn`)
and MSIR's integer constants (`ثابت_مسير`, `compiler/sultanc_middle/src/msir/module.sn`) widen to 128 bits (two 64-bit
halves). Size 16 and alignment 16 on every target, as the platforms' C ABIs give their 128-bit integer
(`compiler/sultanc_abi/src/layout/layout_resolution.sn`); passed in a register pair or memory
(`compiler/sultanc_abi/src/calling_conventions/`, `architectures/*/systems/*/abi_rules.sn`). Native x86_64 and arm64 lower add and
subtract to carry pairs, multiply to `MUL`/`UMULH` sequences, shifts and comparisons to two-word sequences,
and division and remainder to a 128-bit routine written in SultanC in core and inlined by MSIR (no SultanC
link provides a compiler runtime library, the reason `compiler/sultanc_codegen_llvm/src/lowering/wide_division.sn`
exists). LLVM uses `i128` and the same division routine; wasm32 lowers to `i64` pairs; the interpreter
runs the LLVM form's 64-bit words, and compile-time evaluation computes on 128-bit values
(`compiler/sultanc_const_eval/src/operators.sn`).

**Tests.** `tests/{ar,en}/language/numeric/int128_arithmetic.sn` (every operation at the boundaries,
differential on every backend and both interpreters), `int128_casts.sn`, `int128_format.sn`,
`int128_abi.sn`, `reject_int128_overflow.sn`, and the runtime overflow traps.

### 13.2 SIMD types

**Syntax.** `simd<T, N>` / `حزمة<ن، ع>`: N lanes of a number type T filling 128 bits (`simd<f32, 4>`,
`simd<i32, 4>`, `simd<u8, 16>`, `simd<f64, 2>`). `simd` / `حزمة` is a keyword; N is an integer literal in
the type argument list.

**Typing and ownership.** `Copy`; lane-wise operators through the arithmetic and bit traits, implemented
by core and lowered to lane operations; comparisons give a mask `simd<uN, N>` through `std.simd`
functions (`lanes_less`, …) since `PartialOrd` returns one ordering; `splat`, `lane`, `with_lane`, `load`
from a `[] T` of at least N elements, `store` into a `mutable [] T`, `select`, `min`, `max`, `sum`.
Integer lanes wrap; float lanes follow IEEE 754.

**Diagnostics.** `SULTANC-TYPE-SIMD-SHAPE` (`` `simd<f32, 3>` is not a supported shape: the lanes must
fill 128 bits `` / `` `حزمة<ع32، 3>` ليس شكلا مدعوما: يجب أن تملأ المسارات 128 بتا ``); a short `load` is the
existing slice-bounds failure at run time.

**Compiler and backends.** `نوع_مقنن.حزمة (lane type, count)` (`type_model.sn`); MSIR operations
`حساب_حزمة`, `مقارنة_حزمة`, `استخراج_مسار`, `إدراج_مسار`, `تعميم_مسار` (`sultanc_middle/src/msir/module.sn`, verifier, text).
x86_64 lowers to SSE2 (the baseline; `i32` lane multiply, SSE4.1's `PMULLD`, is expanded), arm64 to NEON,
LLVM to `<N x T>`, wasm32 to SIMD128 when the target enables it and to lane loops otherwise; both
interpreters loop over the lanes. Size and alignment 16; passed in a vector register where the platform does.

**Tests.** `tests/{ar,en}/language/simd/lanes_arithmetic.sn`, `masks_select.sn`, `load_store.sn`,
`reject_simd_shape.sn`; differential on every backend, and wasm32 with and without SIMD128.

### 13.3 Intrinsics instead of inline assembly

Later than this wave, [inline assembly](../reference/inline-assembly.md) was added as `asm!(...)`; `asm` without `!`
is still rejected.

`asm` / `تجميع` stays reserved and is always rejected. Today it parses into the AST (`عنصر_وحدة.تجميع`,
`عبارة.تجميع`) and is rejected by lowering; the wave moves the rejection to the parser and removes both
nodes and the lowering path. `SULTANC-ASM-UNSUPPORTED` keeps its code with a new message:
`` `asm` is reserved and not part of SultanC: use `std.intrinsics` or a C import `` /
`` `تجميع` كلمة محجوزة وليست من السلطان: استعمل `المكتبة.مضمنات` أو استيراد C ``.

`std.intrinsics` exposes safe compiler primitives, each one `هوية_بدائي_مترجم` that every backend lowers to
its instruction and the interpreters compute: `count_leading_zeros`, `count_trailing_zeros`, `count_ones`,
`byte_swap`, `rotate_left`, `rotate_right` for every integer type; `spin_hint`; `fence_acquire`,
`fence_release`, `fence_sequential`; `cycle_counter` (an error result where the target has none). Files:
`compiler/sultanc_middle/src/names/primitive_registry.sn`, `compiler/sultanc_runtime/src/primitives/primitive_identity.sn`,
`compiler/sultanc_trait_selection/src/intrinsics/primitive_call.sn`, the selectors, `compiler/sultanc_codegen_llvm/src/lowering/lowering.sn`,
`compiler/sultanc_interpreter/src/code/assembler.sn`, `compiler/sultanc_const_eval/src/primitives.sn`. Tests: `library/coretests/tests/{ar,en}/intrinsics/bit_operations.sn`
(every type and boundary, differential), `spin_and_fences.sn`, and the existing `asm_module.sn` moved to
`tests/{ar,en}/diagnostics/syntax/reject_asm.sn`.

### 13.4 Scoped threads

```sultan
import std.thread.scoped;

def halves(s: &mutable thread_scope, low: [] int, high: [] int): int {
    let a: mutable scoped_handle<int> = s.spawn(fn(): int -> sum(low));
    let b: mutable scoped_handle<int> = s.spawn(fn(): int -> sum(high));
    return a.join() + b.join();
}

def main(): int {
    let data: vector int = [1, 2, 3, 4];
    let low: [] int = data[0..2];
    let high: [] int = data[2..4];
    let total: int = scope(fn(s: &mutable thread_scope): int -> halves(s, low, high));
    return total - 10;
}
```

```sultan
استورد المكتبة.خيوط.محدود_النطاق;

عرف النصفان(ن: &متغير نطاق_خيوط، الأدنى: [] عدد، الأعلى: [] عدد): عدد {
    ليكن أ: متغير مقبض_محدود<عدد> = ن.أطلق(دالة(): عدد -> مجموع(الأدنى));
    ليكن ب: متغير مقبض_محدود<عدد> = ن.أطلق(دالة(): عدد -> مجموع(الأعلى));
    أرجع أ.انضم() + ب.انضم();
}
```

`scope` runs its closure on the calling thread and joins, before it returns, every thread spawned through
the scope that the closure did not join. `thread_scope.spawn<R: Send>(self: &mutable Self, work: fn(): R +
Send): scoped_handle<R>` requires `Send` and not `Detached`, so a spawned closure may capture views and
references of the caller's locals: `[] int` is `Send` because `int` is `Sync`. Its parameter is marked
`@@scoped_spawn` (`@@إطلاق_محدود`, `compiler/sultanc_attr_parsing/src/definition_decorators.sn`), and the
ownership analysis treats every borrow such a closure captures as held from the `spawn` call to the end
of the enclosing `scope` call, each captured exclusive borrow as an exclusive use of its own: two closures
capturing one writable view, or writing `data` while a thread reads it, are `SULTANC-BORROW-CONFLICT`. A
`thread_scope` or `scoped_handle` cannot leave the `scope` call (`SULTANC-THREAD-SCOPE-ESCAPE`:
`` the scope handle `s` cannot leave the `scope` call `` / `` لا يخرج مقبض النطاق `ن` من نداء `نطاق_خيوط` ``).
Without threads (WASI) `spawn` runs the closure at once. Tests:
`library/std/tests/{ar,en}/thread/scoped_threads.sn`, `scoped_threads_unjoined.sn`,
`reject_scoped_thread_mutable_twice.sn`, `reject_scoped_thread_write_while_shared.sn`,
`reject_scoped_thread_handle_escape.sn`, `reject_scoped_thread_not_send.sn`.

### 13.5 Format strings: named and captured arguments

```sultan
let name: string = "Sultan";
let count: int = 3;
let s: result string, fmt_error = format("{name} has {count:>4} items, {extra}", [fmt_arg.named("extra", fmt_arg.int(7))]);
let p: result string, fmt_error = format("{v:?}");     // v: version, which derives Debug
```

```sultan
ليكن الاسم: نص = «السلطان»;
ليكن العدد: عدد = 3;
ليكن ن: نتيجة نص، خطأ_تنسيق = نسق(«{الاسم} لديه {العدد:>4} عناصر»);
```

- **Named arguments.** The grammar's `argument` becomes `integer | identifier` (`library/core/src/fmt/fmt.sn`),
  with SultanC's identifier rules (Arabic included, normalized as identifiers are); `fmt_arg.named(name,
  arg)` (`قيمة_تنسيق.مسمى`) gives an argument a name, and width and precision may name one (`{:w$}`).
- **Captured arguments.** In a call of a std format function whose template is a literal, a placeholder
  `{x}` that no named argument provides captures `x`: a local, a parameter or a module constant in scope,
  an identifier only (`{p.x}` is not a capture). The name pass binds it, so tooling finds the reference;
  the Type pass picks the argument for its type (a number's own constructor, `fmt_arg.text(&x)` for text,
  `fmt_arg.display(&x)` for a type implementing `Display`, `fmt_arg.debug(&x)` for `{x:?}` with `Debug`);
  the rewrite appends `fmt_arg.named("x", …)` to the literal argument vector, which the format functions'
  `الوسائط` parameter now defaults to `[]`. A captured value is borrowed or copied for the call, never
  moved.
- **Checks.** The compile-time check (`format_compile_time_check`) sees the rewritten call, so names,
  types and use are checked as for written arguments, with new reasons of `SULTANC-FORMAT-STRING`:
  `fmt.unknown-name` (`` no argument or local is named `nmae` `` / `` لا وسيط ولا محلي اسمه `الاسن` ``),
  `fmt.duplicate-name`, `fmt.capture-not-display` (`` `point` does not implement `Display`; use `{p:?}`
  or implement it ``), and `fmt.capture-needs-literal-arguments` when the argument vector is not a
  literal.
- **Files.** `compiler/sultanc_resolve/src/semantic_pipeline.sn` (placeholder names),
  `compiler/sultanc_typeck/src/semantic_pipeline.sn` and `compiler/sultanc_typeck/src/expressions/implicit_places.sn` (the
  format-capture kind), `compiler/sultanc_msir_build/src/expressions/expression.sn` (`أصدر_تحقق_تنسيق_خفض`, unchanged in role),
  `library/alloc/src/fmt/fmt.sn`.
- **Tests.** `library/coretests/tests/{ar,en}/fmt/named_arguments.sn`, `captured_arguments.sn` (locals, parameters,
  constants, Arabic names, `Display` and `Debug` types), `reject_format_unknown_name.sn`,
  `reject_format_duplicate_name.sn`, `reject_format_capture_not_display.sn`,
  `reject_format_capture_needs_literal_arguments.sn`.

## Implementation order

Each phase is a change that builds, passes the suites and self-hosts (`./build.sh verify`), lands with its
seed regenerated, and uses its own feature nowhere the previous compiler builds
([The bootstrap constraint](#the-bootstrap-constraint)). Each lands its English and Arabic reference
pages, book sections and `--explain` texts with the code.

| Phase | Content | Depends on |
|---|---|---|
| 0 | The syntax wave: `struct`, `enum`, renamed keywords; `trait`, `impl`, `dyn`, `simd` reserved with clashing identifiers renamed; `..` and `..=` syntax and the rewrite of every existing range | none |
| 1 | Traits and impls without generics: declarations, member and impl tables, conformance, `T.f()` and `Trait.f(&x)` calls, default bodies | 0 |
| 2 | Generic impls, traits with type parameters and defaults, associated types, blanket impls; the orphan rule and the overlap check | 1 |
| 3 | The obligation solver; bounds, `where` clauses, associated-type constraints, `Sized` and `?Sized`; unbounded parameters keep the legacy rule | 2 |
| 4 | Dot calls, receiver adjustment, `&mutable` reborrows, tooling completion | 3 |
| 5 | `Copy` and `Clone` traits and built-in impls; `@@derive(Copy, Clone)`; the implicit copies kept with the `SULTANC-DERIVE-MISSING` warning | 3 |
| 6 | `PartialEq`, `Eq`, `PartialOrd`, `Ord`, `Debug`, `Display`; `@@derive(Eq, PartialEq, Ord, PartialOrd, Debug)`; the enum-equality warning | 5 |
| 7 | Operator traits with `Rhs` and `Output`; user and mixed operators; built-in impls lowered to machine operations | 4, 6 |
| 8 | Range types and values; `Step`, `Iterator`, `IntoIterator`; `for … in`, its direct forms and the adapters | 4, 6 |
| 9 | `dyn`: types with arguments, associated types and auto traits; object safety with `where Self: Sized`; tables in MSIR, every backend and both interpreters | 4 |
| 10 | `Send`, `Sync`, `Detached`; function types with auto traits; std's thread and sync signatures and `unsafe impl`s; the writable-global warning; `thread_capture.sn` still runs beside them | 3, 9 |
| 11 | Named and default arguments, parameter aliases | 4 |
| 12 | Format strings: named and captured arguments | 6, 9, 11 |
| 13 | Scoped threads | 10 |
| 14 | `i128` / `u128` | 0 |
| 15 | Intrinsics; `asm` rejected by the parser | 0 |
| 16 | `simd` | 7, 14 |
| 17 | Migration of `library/`, `tests/`, `examples/`: derives, bounds, unsafe globals from the fixes | 5, 6, 10 |
| 18 | Migration of `compiler/`, `tools/` and the std modules the compiler imports, one subsystem per change | 17 and their seeds |
| 19 | The flip: non-`Copy` types move; enum equality needs `Eq`; bound and writable-global warnings become errors; the inferred plain bound, the instantiation-time operator check and `thread_capture.sn` are removed | 18 |

Phases 11, 14 and 15 are independent of the trait phases after 4 and may proceed in parallel. Phase 9 is
the largest backend change and comes after static dispatch, so a defect in it never blocks traits.
Phase 18 is long but each of its changes is mechanical: the fixes are machine-applicable and reviewed by
module.

## The bootstrap constraint

The compiler is built by the previous compiler: the committed seed's Stage1 on a cold machine, and
`build/sultanc` otherwise ([Bootstrap](bootstrap.md#roots-and-policy)). A feature reaches the compiler's
own sources in three steps: it lands with nothing the previous compiler builds using it; the seed is
regenerated (`./build.sh seed-update`) so Stage1 has it; a later change may use it. CI requires the
committed seed to be what the current sources build when a commit lands on `main`
(`./build.sh seed-check`), so each phase is the feature commit followed by its seed commit, and a compiler
source may use the feature from the next change on.

"What the previous compiler builds" is `compiler/`, `tools/build/` and every core, alloc and std module
that `compiler/sultanc/src/main.sn` or `tools/build/main.sn` imports, transitively. Modules neither imports
(`core/ops/`, `core/iter/`, `core/marker.sn` while they are new) are compiled only by the compiler under
test and may use the feature in the commit that adds them. The constraint shapes three phases:

- **Phase 0** is the syntax wave's: hard renames make the old spellings errors, so that wave carries its
  own transition, and no phase here starts before its seed bump.
- **Phase 18** may add `@@derive`, bounds and `unsafe` blocks to compiler sources only once the seed has
  them (phases 3, 5, 6 and 10), and may import the new core modules from compiler sources only then.
- **Phase 19** removes legacy rules the compiler's own sources relied on; it lands only after phase 18 has
  migrated them, and its seed bump is the first seed whose compiler rejects implicit copies. Removing a
  rule from the compiler never needs the seed to have changed, but compiling the compiler with the new
  rule does, which phase 18 ensures.

The frozen C Stage0 compiles the pinned commit's compiler only, so nothing here changes it. When the
compiler first uses a feature of this wave, `bootstrap/FROZEN` gains a `step` line naming that feature's
seed commit, so the release check (`./build.sh chain`) climbs through a compiler that has it; phase 18's
first and phase 19 each add one.

## Risks

| Risk | Effect | Mitigation |
|---|---|---|
| The obligation solver is new and central | wrong impl selection, slow type checking, divergence | depth limit, caching, tests for every candidate kind; the compiler's self-host time is measured per phase |
| Overlap with negative reasoning is subtle | an accepted pair of impls breaks when a dependency adds an impl | the stability conditions are the rule; package fixtures test adding an upstream impl |
| The `Copy` migration is large | hundreds of derives in the compiler; accidental copies made permanent | machine-applicable fixes; review per module; accidental copies replaced by borrows; a warning-free check before the flip |
| Move-only types change performance | moves where copies were | a move is the same machine copy; drop elaboration emits nothing for move-only types |
| Function values stay `Copy` | a copy costs an atomic increment | already the cost today; documented |
| Writable globals become unsafe | 79 globals and their uses to migrate | a warning with a fix first; atomics where the variable is shared |
| `Send` on function types needs annotations | std signatures and user callbacks change | only functions that hand work to threads take `+ Send`; the conversion is automatic for literals |
| User iterator items cannot borrow past an iteration | some iterator designs need restructuring | direct forms for built-in collections; documented limit of the borrow rule for returned references |
| A pass misses method bodies or the new statement | unchecked code | methods are function items; exhaustive matches over `عبارة`; `method_body_checks.sn` |
| The rewrite loses source spans | diagnostics at synthetic code | every rewritten node keeps its source span; `e2e` tests |
| Operator traits slow built-ins | slower programs | built-in operands never reach the solver; `builtin_operators_unchanged.sn` |
| `dyn` tables across object formats | a defect in one format | object tests per format; differential runs |
| Range rewrite changes meaning | off-by-one errors | the syntax wave rewrites closed ranges to `..=`; the suites run unchanged before and after |
| A feature used before the seed has it | a broken cold build | the three-step rule; CI's cold build fails at once |

## Names to confirm

The owner approved every Arabic name in this design. `عند` (`at`) is a method name, so a later keyword or
folder must not take that spelling.

## As built

Where the implementation differs from this design:

- **SIMD.** The `simd` types are records of their lanes (`library/portable-simd/crates/core_simd/src/core_simd.sn`),
  aligned to their size. The LLVM and native backends
  compile their operations to vector instructions (SSE2 on x86-64, NEON on ARM64); wasm32 and the interpreters
  run them lane by lane. A literal operand nested inside another operand of a vector operation is
  not given the vector's lane type: write the `splat` with its type ([SIMD](../reference/simd.md)).
- **The spawn capture codes** (`SULTANC-THREAD-CAPTURE-RAW-POINTER`, `…-REFERENCE`, `…-NON-ATOMIC-SHARED`)
  and `SULTANC-BOUND-UNDECLARED-OPERATION` stay registered and are no longer reported.
- **C imports.** Records Jisr imports derive `Copy` and `Clone`; a C global read or written from SultanC is a
  writable module variable, used inside `unsafe`.

## See also

- [Compiler architecture](compiler-architecture.md)
- [MSIR and native code generation](msir-and-codegen.md)
- [Ownership analysis](ownership-analysis.md)
- [Safety flow](safety-flow.md)
- [Bootstrap](bootstrap.md)
- [Type system](../reference/type-system.md)
- [Ownership and destruction](../reference/ownership.md)
- [Modules and imports](../reference/modules-and-imports.md)
- [Formatting](../reference/formatting.md)
- [Concurrency](../reference/concurrency.md)
