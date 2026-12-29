[العربية](../../ar/reference/traits.md) | **English**

# Traits and Implementations

A trait names a set of methods; an implementation (`impl`) of the trait for a type defines them for that
type. A type's own methods are declared in an `impl` of the type. This page gives the syntax, the rules
the compiler checks, how calls of methods are resolved, and the diagnostics. It is written for
programmers who use traits and for people who change the compiler.

A trait may take type parameters with defaults, declare associated types and require supertraits; an
impl may be generic, including a blanket impl for every type. A type parameter may be bounded by
traits (`T: Shape`, inline or in a `where` clause), and an obligation solver proves each bound where it
is needed. Which impls a package may write is the orphan rule's decision, and which impls may coexist is
the overlap check's. A method is called on a value (`c.area()`), with its receiver adjusted to the
method's first parameter, or through its trait or its type (`Shape.area(&c)`, `Circle.area(&c)`). A
value whose type is known only when the program runs is held as `&dyn Shape` or `box dyn Shape`, and
its calls go through a table (dynamic dispatch).

## Declaring a trait

```sultan
trait Shape {
    def area(self: &Self): int;
    def sides(self: &Self): int;
    def describe(self: &Self): int {
        return Self.area(self) * 10 + Shape.sides(self);
    }
}
```

```sultan
سمة شكل {
    عرف المساحة(هذا: &الذات): عدد;
    عرف الأضلاع(هذا: &الذات): عدد;
    عرف الوصف(هذا: &الذات): عدد {
        أرجع الذات.المساحة(هذا) * 10 + شكل.الأضلاع(هذا);
    }
}
```

- `trait` / `سمة` declares a name of the type namespace. A trait is not a type: `let s: Shape` is
  `SULTANC-TRAIT-NOT-A-TYPE`.
- Each member is a method: `def NAME(parameters): RESULT` followed by `;` (no default body) or by a
  block (a default body). A method is declared once (`SULTANC-TRAIT-DUPLICATE-MEMBER`).
- `Self` / `الذات` is the implementing type. A method's first parameter may be the receiver `self` /
  `هذا`, of type `Self`, `&Self` or `&mutable Self` (`SULTANC-TRAIT-INVALID-RECEIVER` otherwise); a
  method without one is an associated function.
- A trait's methods have the trait's visibility; `public` is written on the trait, not on a method
  (`SULTANC-IMPL-VISIBILITY`).
- A default body is checked once, as a function generic over `Self`, and is instantiated for each type
  a call needs it for. Inside it, the trait's methods are called on `Self`: `Self.area(self)` or
  `Shape.area(self)` reach the impl of the implementing type.

## Implementing a trait

```sultan
struct Square { side: int }

impl Shape for Square {
    def area(self: &Self): int {
        return self.side * self.side;
    }
    def sides(self: &Self): int { return 4; }
}

impl Shape for int {
    def area(self: &int): int { return *self; }
    def sides(self: &Self): int { return 0; }
}
```

```sultan
بنية مربع { الضلع: عدد }

نفذ شكل لكل مربع {
    عرف المساحة(هذا: &الذات): عدد {
        أرجع هذا.الضلع * هذا.الضلع;
    }
    عرف الأضلاع(هذا: &الذات): عدد { أرجع 4; }
}
```

`impl TRAIT for TYPE` / `نفذ سمة لكل نوع` implements a trait for any type, a built-in type included.
The compiler checks that:

- the name after `impl` is a trait (`SULTANC-NAME-NOT-A-TRAIT`);
- every method the trait gives no default body is defined (`SULTANC-IMPL-MISSING-METHOD`), and no
  method the trait does not declare is (`SULTANC-IMPL-UNKNOWN-METHOD`);
- each method's parameters and result are the trait's with `Self` as the impl's type; parameter names
  may differ (`SULTANC-IMPL-SIGNATURE-MISMATCH`);
- it asks of its lifetimes no more than the trait's method says, since a call through the trait checks that alone
  (`SULTANC-IMPL-SIGNATURE-MISMATCH`): it may not take `&'static T` for `&T`, relate the lifetimes of two
  parameters, or lend the result an argument the trait's does not. Where the trait's result cannot be the borrow of a
  parameter itself (`option Self.Item`), an elided reference of the impl's (`option &int`) is one of what `Self`
  holds, and the body may not return a borrow of the receiver's own fields (`SULTANC-LIFETIME-TOO-SHORT`);
- a method is defined once in an impl (`SULTANC-IMPL-NAME-CONFLICT`) and is written without `public`;
- a type implements a trait once (`SULTANC-IMPL-DUPLICATE`).

A method the impl leaves out uses the trait's default body.

## Type parameters and defaults

```sultan
trait Plus<Rhs = Self> {
    type Output;
    def plus(self: &Self, other: &Rhs): Self.Output;
}

struct vec2 { x: int, y: int }

impl Plus for vec2 {
    type Output = vec2;
    def plus(self: &Self, other: &vec2): vec2 {
        let r: vec2 = { x: self.x + other.x, y: self.y + other.y };
        return r;
    }
}

impl Plus<int> for vec2 {
    type Output = vec2;
    def plus(self: &Self, k: &int): vec2 {
        let r: vec2 = { x: self.x + *k, y: self.y + *k };
        return r;
    }
}
```

```sultan
سمة زائد<الأيمن = الذات> {
    نوع الناتج;
    عرف زد(هذا: &الذات، الآخر: &الأيمن): الذات.الناتج;
}

نفذ زائد لكل متجه2 {
    نوع الناتج = متجه2;
    عرف زد(هذا: &الذات، الآخر: &متجه2): متجه2 {
        ليكن ر: متجه2 = { س: هذا.س + الآخر.س، ص: هذا.ص + الآخر.ص };
        أرجع ر;
    }
}
```

- A trait's type parameters follow its name: `trait Plus<Rhs>`. A parameter may have a default, which may
  name `Self` and the parameters before it (`Rhs = Self`). The parameters without a default come first
  (`SULTANC-TRAIT-DEFAULT-ORDER`).
- A trait reference gives the trait's arguments in order: `impl Plus<int> for vec2`. One that leaves its
  last arguments out takes their defaults where it is written: `impl Plus for vec2` is
  `impl Plus<vec2> for vec2`. At most one argument per parameter is given, and one for each parameter
  without a default (`SULTANC-TRAIT-ARGUMENT-COUNT`).
- A type may implement a trait once for each list of arguments: `Plus<vec2>` and `Plus<int>` for `vec2`
  are two impls, and a call selects one by the types of its arguments.
- A method's signature in the trait may name the trait's parameters; an impl's method names their
  values (`other: &vec2` for `other: &Rhs`).

## Associated types

`type Output;` / `نوع الناتج;` in a trait declares an associated type: a type each impl of the trait
defines, `type Output = vec2;` / `نوع الناتج = متجه2;`.

- `Self.Output` / `الذات.الناتج` names it. In the trait, in a signature and in a default body, it is an
  opaque type; in an impl it is the impl's definition.
- A call's result is the selected impl's type: `Plus.plus(&a, &b)` with `a, b: vec2` is a `vec2`.
- An impl of the trait defines each associated type the trait declares, once
  (`SULTANC-IMPL-MISSING-TYPE`, `SULTANC-IMPL-NAME-CONFLICT`), and no other
  (`SULTANC-TRAIT-UNKNOWN-ASSOCIATED-TYPE`, which is also the error for `Self.X` naming no associated
  type of the trait). An associated type and a method of one trait have different names
  (`SULTANC-TRAIT-DUPLICATE-MEMBER`). A type's own impl has no associated types.

## Generic and blanket impls

```sultan
struct pair<T> { first: T, second: T }

impl<T> Size for pair<T> {
    def size(self: &Self): int { return 2; }
}

impl Code for pair<int> { def code(self: &Self): int { return 1; } }
impl Code for pair<string> { def code(self: &Self): int { return 2; } }

impl<T> Tagged for T {
    def tag(self: &Self): int { return 10; }
}

impl<T> pair<T> {
    def left(self: &Self): T { return self.first; }
}
```

```sultan
بنية زوج<ق> { الأول: ق، الثاني: ق }

نفذ<ق> حجم لكل زوج<ق> {
    عرف الحجم(هذا: &الذات): عدد { أرجع 2; }
}

نفذ<ق> موسوم لكل ق {
    عرف الوسم(هذا: &الذات): عدد { أرجع 10; }
}
```

- `impl<T, ...>` / `نفذ<ق، ...>` declares the impl's type parameters. Each one appears in the trait's
  arguments or in the type (`SULTANC-IMPL-UNUSED-PARAMETER`), so every use of the impl gives it a type.
- The impl's header, `Tr<A...> for S`, is a pattern over its parameters. A call selects the impl whose
  header matches `Self` and the trait's arguments, and gives the impl's parameters the types that make it
  match: `Size.size(&p)` with `p: pair<int>` reaches `impl<T> Size for pair<T>` at `T = int`. The impl's
  methods are generic over its parameters and are instantiated once for each type a call needs.
- Several impls of one trait for one type constructor coexist when their types differ:
  `impl Code for pair<int>` and `impl Code for pair<string>`.
- A blanket impl, `impl<T> Tagged for T`, implements the trait for every type, a type parameter of a
  generic function included, so it is its trait's only impl. With a bound, `impl<T: Named> Show for T`
  implements the trait for each type that implements `Named` ([Bounds](#bounds-and-where-clauses)).
- A type's own impl may be generic too (`impl<T> pair<T>`); its methods are called through the type:
  `pair.left(&p)`.

## Bounds and `where` clauses

```sultan
trait Shape { def area(self: &Self): int; }
trait Named { def name(self: &Self): int; }

def total<T: Shape>(a: &T, b: &T): int {
    return Shape.area(a) + T.area(b);
}

def score<T>(x: &T): int where T: Shape + Named {
    return Shape.area(x) * Named.name(x);
}

impl<T: Shape> Named for vector T {
    def name(self: &Self): int { return length(*self); }
}
```

```sultan
سمة شكل { عرف المساحة(هذا: &الذات): عدد; }

عرف المجموع<ق: شكل>(أ: &ق، ب: &ق): عدد {
    أرجع شكل.المساحة(أ) + ق.المساحة(ب);
}

عرف النتيجة<ق>(س: &ق): عدد حيث ق: شكل + مسمى {
    أرجع شكل.المساحة(س) * مسمى.الاسم(س);
}
```

- A bound `T: Tr` / `ق: سمة` is written inline in a type parameter list (of a function, a method, an
  impl or a trait) or in a `where` / `حيث` clause: after a function's or a method's result type, after
  an impl's type, or after a trait's supertraits. `+` joins bounds; a bound is a trait reference with
  its arguments (`T: Plus<int>`), the trait's defaults filling those left out. `where` and `حيث` are
  words only there; anywhere else they are ordinary names. A bound names a trait
  (`SULTANC-BOUND-UNKNOWN-TRAIT` for a name that names nothing, with a help naming a visible trait of
  close spelling when there is one; `SULTANC-NAME-NOT-A-TRAIT` for a type).
- **In a body**, a trait method called for a bounded type parameter is resolved through the bound:
  `Shape.area(a)` with `a: &T` and `T: Shape`. `T.f(...)` names a method of the traits `T`'s bounds give
  it. A trait method called for a type parameter that no bound gives the trait is
  `SULTANC-BOUND-MISSING`, which names the bound to add. Operators on type parameters are checked where
  the generic function is defined, never where it is instantiated: `==`, `!=`, `<`, `<=`, `>` and `>=`
  on a value whose type is a type parameter that no bound gives the operator are `SULTANC-BOUND-MISSING`
  too, naming the bound the operation needs (`T: Eq` for equality, `T: Ord` for ordering, `ق: تساوي`,
  `ق: ترتيب`), whether the parameter has other bounds or none. For a parameter with no bounds the error
  carries a machine-applicable fix that adds the bound to its declaration in the source's language
  (`<T>` becomes `<T: Ord>`).
- **At a call**, each bound of the callee is proved for the types the call gives its type parameters:
  by an impl whose header matches and whose own bounds hold, or, in a generic body, by a bound in scope
  (which is preferred, so a generic body is checked against what it states). A bound that does not hold
  is `SULTANC-BOUND-NOT-SATISFIED` at the argument that gave the type parameter its type. A bounded type
  parameter the call gives no type is `SULTANC-TYPE-ANNOTATIONS-NEEDED`: write the type argument,
  `make<int>()`. A proof that does not end within 64 steps (an impl that requires the bound of an ever
  larger type) is `SULTANC-BOUND-OVERFLOW`.
- **An impl's bounds** limit it to the types they hold for: `impl<T: Shape> Named for vector T`
  implements `Named` for `vector Square` when `Square: Shape`. A call selects an impl whose header
  matches and whose bounds hold.
- A method of a trait or of an impl may take its own type parameters, with their bounds
  (`def map<U: Shape>(self: &Self, u: &U): int`). An impl's method takes those of the trait's method by
  position, and asks no more of them than the trait's method does (`SULTANC-IMPL-SIGNATURE-MISMATCH`).
- **A generic function read as a value** with explicit type arguments is its instance:
  `let g: fn(&Square): int = area_twice<Square>;` / `ليكن ج: دالة(&مربع): عدد = ضعف_المساحة<مربع>;`.
  It is checked as a call is (each bound of the function holds for the arguments,
  `SULTANC-BOUND-NOT-SATISFIED` at the value) and is a function of the instance's type. Explicit type
  arguments end the value: `f<int>` before `;`, `,`, `)` or `]`, or before the `(` of a call.

## Supertraits

```sultan
trait Named { def name(self: &Self): int; }
trait Titled: Named {
    def title(self: &Self): int;
    def label(self: &Self): int { return Named.name(self) + Titled.title(self); }
}
```

```sultan
سمة مسمى { عرف الاسم(هذا: &الذات): عدد; }
سمة معنون: مسمى {
    عرف العنوان(هذا: &الذات): عدد;
}
```

`trait Titled: Named` / `سمة معنون: مسمى` makes every impl of `Titled` for a type require an impl of
`Named` for that type (`SULTANC-IMPL-SUPERTRAIT-MISSING`), and gives a bound `T: Titled` the methods of
`Named` too. `where Self: Named` in the trait's header means the same. Inside the trait's default
bodies, `Self` implements its supertraits, and `Self.Item` names an associated type a supertrait declares
(`trait Counted: Source` with `Source` declaring `type Item`): opaque in the trait, and at each use the
type the supertrait's impl for the type defines. A trait may not be among its own supertraits
(`SULTANC-TRAIT-SUPERTRAIT-CYCLE`).

## Associated types in bounds

```sultan
trait Source {
    type Item;
    def next(self: &mutable Self): Self.Item;
}

def first<S: Source>(s: &mutable S): S.Item { return Source.next(s); }

def twice<S>(s: &mutable S): int where S: Source<Item = int> {
    return Source.next(s) + Source.next(s);
}

trait Pipe {
    type Out: Source;
    def open(self: &Self): Self.Out;
}
```

- `S.Item` / `م.العنصر` on a bounded type parameter names an associated type of a trait of its bounds
  (or of their supertraits): an opaque type in the body, and at each use the type the selected impl
  defines. A name no such trait declares is `SULTANC-TRAIT-UNKNOWN-ASSOCIATED-TYPE`.
- `S: Source<Item = int>` fixes it: in the body `S.Item` is `int`, and at a call the type's impl must
  define it as `int` (`SULTANC-BOUND-ASSOCIATED-MISMATCH`, which names both types).
- An associated type of a trait may carry bounds (`type Out: Source;`): each impl's definition of it
  satisfies them (`SULTANC-IMPL-TYPE-BOUND`), and code that names the projection may rely on them.

## `Sized` and `?Sized`

Every type parameter, and `Self` in an impl, is implicitly bounded by `Sized` / `محدد_الحجم`: its values
have a size known when the program is compiled. `T: ?Sized` / `ق: ؟محدد_الحجم` removes the bound; such a
`T` appears only behind a reference, a pointer or a box, and a parameter, a result or a local of type
`T` (or holding a `T` by value) is `SULTANC-BOUND-UNSIZED-VALUE`. In a trait, `Self` is not bounded by
`Sized`: a default body that holds a `Self` by value (`self: Self`, a local of type `Self`) is
`SULTANC-BOUND-UNSIZED-VALUE` unless the method states `where Self: Sized` or the trait has `Sized` among
its supertraits (`trait Owned: Sized`). A method declared without a body may take `Self` by value: an
impl's `Self` has a size. A `dyn` type is the one type without a size: `T: ?Sized` lets a generic take
`dyn Shape` for `T` ([Dynamic dispatch](#dynamic-dispatch)), and passing it for a `T` without `?Sized`
is `SULTANC-BOUND-NOT-SATISFIED` (`` `dyn Shape` does not implement `Sized` ``).

`Sized` is a marker trait of core, `library/core/src/marker.sn` (`std.marker`), declared as `محدد_الحجم` with
the public alias `Sized`. The compiler knows it by that module's canonical key and its declared name
(`compiler/sultanc_middle/src/types/language_traits.sn`), not by a spelling: core's marker module joins every
program, and a bound names `Sized` without an import (an import of `std.marker.Sized` names the same
trait). It takes no type argument (`SULTANC-TRAIT-ARGUMENT-COUNT`), the compiler proves it without an
impl, and only the standard library may declare a type or a trait with its name
(`SULTANC-NAME-RESERVED-TYPE-NAME`).

## `Copy` and `Clone`

```sultan
public trait Clone { def clone(self: &Self): Self; }
public trait Copy: Clone { }

@@derive(Copy, Clone)
struct point { x: int, y: int }

def main(): int {
    let p: point = { x: 1, y: 2 };
    let q: point = p;                       // a copy: point is Copy
    let names: vector string = ["a"];
    let more: vector string = clone(&names); // an independent value
    return p.x + q.y + (length(names) as int) + (length(more) as int) - 5;
}
```

`Clone` / `استنساخ` (`library/core/src/clone.sn`, `std.clone`) gives a type the method `clone` /
`استنسخ`, which makes an independent value from a borrowed one. `Copy` / `نسخ` (`library/core/src/marker.sn`)
is a marker trait with `Clone` as its supertrait: a read of a place whose type is `Copy` copies the value
bit for bit. Both join every program with core's marker module, and a bound, an impl header, a path or a
dot call names them without an import, as it names `Sized`. Only the standard library may declare a type
or a trait with their names (`SULTANC-NAME-RESERVED-TYPE-NAME`).

The compiler implements both, with no impl, for:

| Type | `Copy` | `Clone` |
|---|---|---|
| integers, floats, `bool`, `char`, `unit` | yes | yes |
| raw pointers, shared references `&T`, read-only views `[] T`, function values | yes | yes |
| tuples, `option T`, `result T, E` | when every member is | when every member is |
| `string` | no | yes |
| `vector T`, `box T` | no | when `T` is |
| `&mutable T`, `mutable [] T`, `any` | no | no |

A function value is a reference to an immutable, reference-counted environment
([Ownership](ownership.md#closure-environments)): a copy shares it and cannot be told apart from the
original. `&mutable T` is not `Copy`, so no copy duplicates an exclusive borrow; a `&mutable T` passed as an
argument or a receiver is reborrowed ([Calling methods](#calling-methods)).

A struct or an enum is `Copy` or `Clone` only through `@@derive` ([Derived
implementations](#derived-implementations)) or a written impl, `impl Copy for point { }`. An impl of
`Copy` requires every field and payload to be `Copy` (`SULTANC-COPY-FIELD-NOT-COPY`), the bounds of a
generic impl included: `impl<T: Copy> Copy for pair<T> { }` makes a field of type `T` `Copy`. A member
that owns memory is `SULTANC-COPY-WITH-DROP`: a copy would share its memory, so such a type implements
`Clone` instead. A type that implements `Drop` is never `Copy`, which is also `SULTANC-COPY-WITH-DROP`: each copy would
run its destructor ([Destructors](ownership.md#destructors)). `Copy` requires `Clone` as any supertrait does
(`SULTANC-IMPL-SUPERTRAIT-MISSING`).

`clone(&x)` / `استنسخ(&س)` is `clone<T: Clone>(value: &T): T`, which calls `Clone.clone`; `x.clone()` and
`Clone.clone(&x)` call the same method. For a struct or an enum that implements `Clone` the call is a
call of its impl's function; for a built-in type it is the clone glue
([Ownership](ownership.md#copies)), and for a `Copy` type a read. In a generic function a type parameter
is `Clone` through a bound: with `T: Shape` and no `Clone` among `T`'s bounds, `clone(&x)` for `x: &T` is
`SULTANC-BOUND-NOT-SATISFIED`. A type parameter is `Copy` only through a bound too:
`def first<T: Copy>(items: &vector T): T` reads its element by copy.

A read of a type that is not `Copy` moves the value: a use after the move is
`SULTANC-OWNERSHIP-USE-AFTER-MOVE`, with a help that names the derive to add. `clone(&x)` of a type without
`Clone`, and a template that copies a value of a type parameter without a bound out of borrowed storage, are
`SULTANC-DERIVE-MISSING`, with a fix ([Ownership](ownership.md#copy-and-move)). An impl of `Copy` for a type with
a member that is not `Copy` is `SULTANC-COPY-FIELD-NOT-COPY` (or `SULTANC-COPY-WITH-DROP`); the impl is kept, so
the type's copies are not reported again.

## Default

```sultan
import std.default;

struct counter { hits: int }

impl Default for counter {
    def default(): counter { let c: counter = { hits: 0 }; return c; }
}

def fresh<T: Default>(): T { return T.default(); }
```

`Default` / `افتراضي` (`library/core/src/default.sn`, `std.default`) gives a type the static method
`default` / `افتراضي`, its default value. It is implemented for the integers and floats (0), `bool`
(`false`), `char` (the character 0), `string` (empty), `vector T` (empty) and `option T` (none). A struct
or an enum implements it with an impl of its own, or derives it, `@@derive(Default)`: a struct's default
holds each field's own default, and an enum's is the one constructor without fields marked `@@default`
(`@@افتراضي`) ([Derived implementations](#derived-implementations)). A thread-local
key's `take` leaves the default in place of the value it answers
([Concurrency](concurrency.md#thread-local-values)).

Every module names `Default` without an import. A call with no receiver, `Default.default()`, takes `Self`
from where its value goes: `let n: int = Default.default();`, or a struct field's type in a struct literal.

## Hash and Hasher

```sultan
from std.hash import hash_one;

@@derive(PartialEq, Eq, Hash)
struct key { name: string, id: u32 }

def same_hash(a: &key, b: &key): bool {
    return hash_one(a) == hash_one(b);
}
```

`Hash` / `تجزئة` and `Hasher` / `مجزئ` (`library/core/src/hash/hash.sn`, `std.hash`) split hashing in two.
A value that implements `Hash` writes its parts, in a fixed order, to a hasher with
`hash<H: Hasher>(self: &Self, state: &mutable H)` (`جزئ`); the hasher folds the bytes it is given into one
64-bit value, `write(self: &mutable Self, bytes: [] u8)` (`اكتب`) and `finish(self: &Self): u64`
(`اختم`). One `Hash` impl therefore serves every hashing algorithm. `Hasher` also gives `write_u8` …
`write_u64`, `write_i8` … `write_i64`, `write_usize` and `write_isize` (`اكتب_ط8` …), which write an
integer's bytes little-endian on every target, so a hash is the same on x86-64 and ARM64.

A type that implements both `PartialEq` and `Hash` must keep `a == b` implying equal hashes: derive both, or
write both from the same members. `Hash` is implemented for the integers, `bool`, `char`, `void`, `string`
(its bytes, then the byte 0xFF, so that no text is a prefix of another), `vector T` (its length, then its
elements), `option T`, `result T, E` and `box T`. A module names both traits through an import of `std.hash`
(`import std.hash;`), as Rust's prelude has neither (`library/core/prelude/v1.rs`): another module's
import does not bring them in, and `T: Hash` or `H: Hasher` without one is `SULTANC-BOUND-UNKNOWN-TRAIT`.
`@@derive(Hash)` needs no import: the derived impl names `Hash` and `Hasher` by their place in std.hash, as
rustc's derive writes `$crate::hash::Hash` and `$crate::hash::Hasher`. Tests:
`tests/{ar,en}/language/derive/derive_hash_ord_without_import.sn` and
`tests/{ar,en}/language/traits/reject_hasher_without_import.sn`.

`DefaultHasher` / `المجزئ_الافتراضي` is the standard hasher: SipHash-1-3 (`std.hash.sip`, `SipHasher13` /
`مجزئ_سيب13`), a keyed hash with a 128-bit key. `DefaultHasher.new()` (`جديد`) keys it with (0, 0), so its
hashes are the same on every run and target; `DefaultHasher.new_with_keys(k0, k1)` (`بمفتاحين`) takes a key.
`hash_one(value: &T): usize` (`جزئ_قيمة`, in `std.hash`) hashes one value with `DefaultHasher.new()`.

`BuildHasher` / `باني_مجزئ` makes hashers: its associated type `Hasher` (`المجزئ`) and
`build_hasher(self: &Self): Self.Hasher` (`ابن_مجزئا`). A hashed map keeps one builder and makes a fresh
hasher for every key it hashes; `hash_with(builder, value): u64` (`جزئ_بباني`) hashes one value so. The
builders are:

| English | Arabic | Hashers it makes |
|---|---|---|
| `RandomState` (`std.hash.random`) | `الحالة_العشوائية` | `DefaultHasher` with a random key |
| `BuildDefaultHasher` (`std.hash`) | `باني_المجزئ_الافتراضي` | `DefaultHasher.new()`, deterministic |

`RandomState.new()` (`جديد`) takes the process's key, which the process draws once from the operating system's
random source (`std.sys.random`), and adds a counter to its first word, so every builder hashes differently.
Without the key, keys chosen to collide in a map cannot be prepared in advance (hash flooding). On a target
with no random source a program that makes one does not compile.

`std.collections.hash.map.new_hashed_map()` / `new_hashed_map_with_capacity(n)` and `new_hashed_set()`
(`أنشئ_خريطة_مجزأة`, `أنشئ_خريطة_مجزأة_بسعة`, `أنشئ_مجموعة_مجزأة`, in `std.collections.hash.map`) make a map or a
set whose keys hash through a new `RandomState` and compare with `==`, for any key type that implements `Hash`
and `Eq`. `new_map_with_hasher(builder)`, `new_map_with_capacity_and_hasher(n, builder)` and
`new_set_with_hasher(builder)` (`أنشئ_خريطة_بباني`, `أنشئ_خريطة_بباني_وسعة`, `أنشئ_مجموعة_بباني`) take another
builder, such as a deterministic one where the order of a map's entries must repeat across runs.

## Derived implementations

```sultan
@@derive(Copy, Clone)
struct point { x: int, y: int }

@@derive(Clone)
enum shape { circle of int, polygon of vector point }

@@derive(Copy, Clone)
struct pair<T> { first: T, second: T }
```

```sultan
@@اشتق(نسخ، استنساخ)
بنية نقطة { س: عدد، ص: عدد }
```

`@@derive(…)` / `@@اشتق(…)` on a struct or an enum writes an impl of each trait it lists from the type's
members; on any other declaration it is `SULTANC-DERIVE-TARGET`. The list names the traits as a bound
does, in either language; a name that is not a derivable trait is `SULTANC-DERIVE-UNKNOWN`. The derivable
traits are `Copy`, `Clone`, `PartialEq`, `Eq`, `PartialOrd`, `Ord`, `Debug`, `Default` and `Hash`.

| Derive | Generated | Requires |
|---|---|---|
| `Clone` | `clone`, member-wise: `{ x: clone(&(*self).x), … }`; an enum matches `*self` and clones each payload into the same constructor; `*self` when the type also derives `Copy` and has no type parameter | every member `Clone` (`SULTANC-DERIVE-MEMBER-NOT-IMPLEMENTED`) |
| `Copy` | `impl Copy for T { }` | every member `Copy` (`SULTANC-COPY-FIELD-NOT-COPY`); `Clone` derived or implemented (`SULTANC-DERIVE-REQUIRES`) |
| `PartialEq` | `eq`: the members compared in order, `a.x == b.x && …`; an enum: the same constructor and equal payloads | every member `PartialEq` |
| `Eq` | `impl Eq for T { }` | every member `Eq`; `PartialEq` derived or implemented |
| `PartialOrd` | `partial_cmp`: the first member that differs gives the order; an enum: constructors by their position, then their payloads | every member `PartialOrd`; `PartialEq` |
| `Ord` | `cmp`, as `partial_cmp` | every member `Ord`; `PartialOrd` and `Eq` |
| `Debug` | `fmt_debug`: the value as it is written, `point { x: 1, y: 2 }`, `shape.line(5)`; one member per line, indented, in the pretty form (`{:#?}`) | every member `Debug` |
| `Default` | `default`: a struct literal whose every field is `Default.default()`; on an enum, the constructor marked `@@default`, which must be the only one marked and have no fields, `SULTANC-DERIVE-DEFAULT-VARIANT` | every field `Default` (a struct) |
| `Hash` | `hash`: each member's `hash` in order; an enum of more than one constructor writes the constructor's position as an `int`, then its payloads | every member `Hash` |

For a generic type each derived impl takes the type's parameters, each bounded by the derived trait:
`@@derive(Copy, Clone)` on `pair<T>` writes `impl<T: Clone> Clone for pair<T>` and
`impl<T: Copy> Copy for pair<T>`. The impls name each trait as the list writes it, are appended to the
unit before names are bound (`compiler/sultanc_expand/src/builtin/derive.sn`), and checked and analyzed as written
impls are: a diagnostic about one is at the trait's name in the derive list. A derived `Clone` reads its
members through `&Self` and never moves out of it; it calls each member's `clone`.

`Display` and `Debug` are declared by std.fmt (`library/core/src/fmt/fmt.sn`), which joins a program only
through an import, or when one of its modules derives `Debug`: the derived impl calls the impls std.fmt
holds for the built-in types, as Rust's derive writes `::core::fmt` paths. Unlike `Copy` or `Eq`, they are
not names of every module: a module that names `Display` or `Debug` imports `std.fmt.fmt` itself, as a
Rust module imports `std::fmt::Display`, and another module's import does not bring them
(`SULTANC-BOUND-UNKNOWN-TRAIT` for a bound). A module that only derives `Debug` imports nothing: the
derived impl names the trait by its place in std.fmt, as `::core::fmt::Debug` does in Rust. Tests:
`tests/{ar,en}/language/derive/derive_debug_without_import.sn` and
`tests/{ar,en}/language/traits/reject_display_without_import.sn`.

## Comparison traits

```sultan
trait PartialEq<Rhs = Self> { def eq(self: &Self, other: &Rhs): bool; }
trait Eq: PartialEq { }
trait PartialOrd<Rhs = Self>: PartialEq<Rhs> { def partial_cmp(self: &Self, other: &Rhs): option ordering; }
trait Ord: Eq + PartialOrd { def cmp(self: &Self, other: &Self): ordering; }
enum ordering { less, equal, greater }
```

`a == b` and `a != b` on a type that is not built-in are `PartialEq.eq(&a, &b)` (and its negation); `<`,
`<=`, `>` and `>=` are `PartialOrd.partial_cmp(&a, &b)` compared with `ordering`. The operands are borrowed.
A bound `T: Eq` lets a generic function compare its values with `==`, `T: Ord` with `<`. The built-in types
implement them: every one `PartialEq`, all but the floats `Eq`, the numbers, `bool`, `char` and text
`PartialOrd`, and those but the floats `Ord`. A float is only `PartialOrd`, because a NaN is unordered, so
a bound asking for `Ord` does not hold for it (`SULTANC-TYPE-ORDER-PARTIAL`). These traits are named
without an import (core's `ops/compare.sn`), as they are in Rust's prelude; `ordering` / `ترتيب_نسبي` is not,
as Rust's prelude has no `Ordering`: a module names it through `import std.cmp;`, and without one it
is `SULTANC-NAME-UNKNOWN`. A derived `PartialOrd` or `Ord` names it by its place in the library, as rustc's
derives write `$crate::cmp::Ordering`, so `@@derive(PartialOrd, Ord)` needs no import. Tests:
`tests/{ar,en}/language/derive/derive_hash_ord_without_import.sn` and
`tests/{ar,en}/language/traits/reject_ordering_without_import.sn`.

## Operator traits

```sultan
import std.ops.arith;

struct point { x: int, y: int }

impl Add for point {
    type Output = point;
    def add(self: &Self, other: &point): point { return { x: self.x + other.x, y: self.y + other.y }; }
}

def twice<T: Add<Output = T> + Copy>(value: T): T { return value + value; }
```

| Operator | Trait (method) | Module |
|---|---|---|
| `+ - * / %` | `Add` (`add`), `Sub` (`sub`), `Mul` (`mul`), `Div` (`div`), `Rem` (`rem`) | `std.ops.arith` |
| unary `-` | `Neg` (`neg`) | `std.ops.arith` |
| `& \| ^ << >>` | `BitAnd` (`bitand`), `BitOr` (`bitor`), `BitXor` (`bitxor`), `Shl` (`shl`), `Shr` (`shr`) | `std.ops.bit` |
| `!`, `~` | `Not` (`not`) | `std.ops.bit` |

Each binary trait takes the right operand's type, `Rhs`, which defaults to `Self`, and gives the result
type `Output`. `a + b` on operands that are not both built-in is `Add.add(&a, &b)`; `-a` is `Neg.neg(&a)`.
On built-in operands an operator is the machine operation it has always been, with no trait call. A
literal operand takes the type of the other operand; against a type that is not built-in it takes the one
number type that type's impls accept, and where two would fit it asks for a typed literal
(`SULTANC-TYPE-OPERATOR-AMBIGUOUS-LITERAL`). An operator with no impl for its operands is
`SULTANC-TYPE-MISMATCH`. A module implementing or bounding by an operator trait imports its module.

## Indexing

```sultan
import std.ops.index;

struct grid { cells: vector int }

impl Index<int> for grid {
    type Output = int;
    def at(self: &Self, key: int): &int { return &self.cells[key]; }
}
```

`v[k]` on a type that is not built-in is `*Index.at(&v, k)` and `&v[k]` is `Index.at(&v, k)`;
`v[k] := x` and `&mutable v[k]` go through `IndexMutable.at_mutable(&mutable v, k)`. A type implementing
only `Index` is read at a key, never written (`SULTANC-TYPE-INDEX-NOT-WRITABLE`). Vectors, slices and text
keep their built-in indexing.

## Iterators and `for … in`

```sultan
trait Iterator { type Item; def next(self: &mutable Self): option Self.Item; }
trait IntoIterator { type Item; type IntoIter: Iterator<Item = Self.Item>; def into_iter(self: Self): Self.IntoIter; }
```

```sultan
struct countdown { left: int }

impl Iterator for countdown {
    type Item = int;
    def next(self: &mutable Self): option int {
        if (self.left == 0) { return option.none(); };
        self.left := self.left - 1;
        return option.some(self.left + 1);
    }
}

def main(): int {
    let total: mutable int = 0;
    for i in 0..4 { total := total + i; }
    let values: vector int = [1, 2, 3];
    for value in &values { total := total + *value; }
    let counter: countdown = { left: 3 };
    for step in counter { total := total + step; }
    return total;
}
```

An iterator's default methods adapt it, each taking it by value: `map`, `filter`, `enumerate`, `zip`,
`take` and `rev` (of a double-ended iterator) give iterators, `count`, `sum` and `collect` (into a vector) consume it. Every iterator
is an `IntoIterator` of itself.

`for p in e { body }` runs the body once per item of `e`, in order:

| `e` | Items |
|---|---|
| `a..b`, `a..=b`, `a..` | the values from `a`, up to `b` excluded, up to `b` included, or without end; both ends have one type (`SULTANC-TYPE-RANGE-BOUNDS`), which implements `Step` |
| `&v`, a slice `[] T` | `&T`, each element by reference |
| `&mutable v`, `mutable [] T` | `&mutable T`, each element written in place |
| `v`, a `vector T` | `T`, each element moved out; the vector is consumed |
| `s.chars()`, `s.bytes()` | the characters or the bytes of text; text itself is not iterated (`SULTANC-FOR-TEXT-DIRECT`) |
| any other type | `Iterator.next` (an `Iterator`) or `IntoIterator.into_iter` then `next` (an `IntoIterator`); neither is `SULTANC-FOR-NOT-ITERABLE` |

The pattern `p` is a name, `_` or a tuple of them (`SULTANC-PARSE-FOR-PATTERN`); a tuple pattern does not
destructure through a reference (`SULTANC-FOR-PATTERN-THROUGH-REFERENCE`). Each name is immutable and
belongs to one iteration. `e` is evaluated once, before the first iteration; `break` and `continue` work as
in `while`. The ranges are the structs `range`, `range_inclusive`, `range_from`, `range_to`,
`range_to_inclusive` and `range_full` of `std.ops.range`; a module naming one imports it. The three-part
`for (let …; …; …)` loop is unchanged.

## Dynamic dispatch

```sultan
trait Shape {
    def area(self: &Self): int;
    def sides(self: &Self): int { return 4; }
    def scaled(self: &Self, k: int): Self where Self: Sized;
}

struct square { side: int }
struct triangle { base: int, height: int }

impl Shape for square {
    def area(self: &Self): int { return self.side * self.side; }
    def scaled(self: &Self, k: int): square { let r: square = { side: self.side * k }; return r; }
}

impl Shape for triangle {
    def area(self: &Self): int { return self.base * self.height / 2; }
    def sides(self: &Self): int { return 3; }
    def scaled(self: &Self, k: int): triangle {
        let r: triangle = { base: self.base * k, height: self.height * k };
        return r;
    }
}

def main(): int {
    let q: square = { side: 3 };
    let t: triangle = { base: 6, height: 4 };
    let s: &dyn Shape = &t;
    let sides: int = s.sides();
    let first: box dyn Shape = box q;
    let second: box dyn Shape = box t;
    let shapes: mutable vector box dyn Shape = [];
    append(shapes, first);
    append(shapes, second);
    let sum: mutable int = 0;
    let i: mutable int = 0;
    while (i < length(shapes)) { sum := sum + shapes[i].area(); i := i + 1; }
    // 9 + 12 + 3
    return sum + sides;
}
```

```sultan
سمة شكل {
    عرف المساحة(هذا: &الذات): عدد;
    عرف الأضلاع(هذا: &الذات): عدد { أرجع 4; }
}

عرف أضلاع(ش: &ديناميكي شكل): عدد { أرجع ش.الأضلاع(); }
```

`dyn Shape` / `ديناميكي شكل` is the type of a value of some type that implements `Shape`, which type
being known only when the program runs. Such a value has no size of its own, so `dyn Shape` is written
only directly behind a reference or a box: `&dyn Shape`, `&mutable dyn Shape` and `box dyn Shape`
(`&ديناميكي شكل`, `&متغير ديناميكي شكل`, `صندوق ديناميكي شكل`), or as the type argument of a `T: ?Sized`.
Anywhere else, and as a local, a parameter or a result by value, it is `SULTANC-DYN-BY-VALUE`. A
`dyn` type names one trait reference, with every type argument of the trait and every associated type of
the trait and of its supertraits (`dyn Plus<int>`, `dyn Source<Item = int>`; a missing associated type is
`SULTANC-DYN-ASSOCIATED-TYPE-UNSPECIFIED`, a wrong count of type arguments `SULTANC-TRAIT-ARGUMENT-COUNT`).
A type argument with a default may be left out, and takes the default at the arguments before it (`dyn
Measure` of `trait Measure<By = int>` is `dyn Measure<int>`); a default that names `Self` gives a `dyn`
type nothing, since the value's type is not known, so that argument is written.
After it, `+` names auto traits (`dyn Job + Send`), which a type has through what it holds
([Send, Sync and Detached](#send-sync-and-detached)); any other trait there is
`SULTANC-DYN-NOT-AUTO-TRAIT`. The auto traits of a `dyn` type are exactly those written in it, except that a
`box dyn Job` holds no borrow and is always `Detached`.

A value becomes a `dyn` value where a `dyn` type is expected, at a `let` with its type, an assignment, an
argument, a field, an element or a `return`: `&c` as `&dyn Shape`, `&mutable c` as `&dyn Shape` or
`&mutable dyn Shape`, and `box c` as `box dyn Shape`. The type of `c` implements the trait with the
associated types the `dyn` type gives, and each auto trait it names, and `Detached` for a box
(`SULTANC-DYN-NOT-IMPLEMENTED` otherwise, naming the trait the type lacks); a `dyn` value becomes one of
a supertrait by [upcasting](#upcasting). `&*b`
of a `box dyn Shape` is a `&dyn Shape` for the box's contents, and `&*r` of a `&mutable dyn Shape` a
`&dyn Shape`.

A method of the trait or of its supertraits is called on a `dyn` value as on any value (`s.area()`,
`Shape.area(s)`): the compiler gives `dyn Shape` the impl `impl Shape for dyn Shape` and its
supertraits', whose methods call through the value's table, so a generic `def f<T: Shape + ?Sized>(x:
&T)` takes a `&dyn Shape` too. A default body the impl does not replace is in the table, made for the
value's type. Dropping a `box dyn Shape` drops the value it holds, as that type's own drop does, and
frees the box.

A trait can be used as `dyn` when every method of its dynamic interface (its own and its supertraits')
takes `&self` or `&mutable self` (`self: &Self`, `self: &mutable Self`), names `Self` nowhere else in its
signature (`Self.Item` may appear), and has no type parameters of its own, and when the trait does not
require `Sized` (`trait Owned: Sized`). A method that breaks this rule is left out of the interface by
`where Self: Sized`: it is called on a value of a type with a size, and calling it on a `dyn` value is
`SULTANC-DYN-SIZED-METHOD`. A `dyn` type of a trait with any other such method is
`SULTANC-DYN-NOT-OBJECT-SAFE`, which names the method and the reason.

### Upcasting

```sultan
trait Base { def id(self: &Self): int; }
trait Top: Base { def top(self: &Self): int; }

def id_of(b: &dyn Base): int { return b.id(); }

def f(t: &dyn Top, boxed: box dyn Top): int {
    let b: box dyn Base = boxed;   // the box moves
    return id_of(t) + b.id();
}
```

A `dyn` value of a trait is a `dyn` value of each of its supertraits, near or distant, where that type is
expected: `&dyn Top` as `&dyn Base`, `&mutable dyn Top` as `&mutable dyn Base` or `&dyn Base`, and `box dyn
Top` as `box dyn Base`, which moves the box. A supertrait with type arguments takes the ones the bound
gives it at the value's arguments (`trait Wide<T>: Conv<T>`, so `&dyn Wide<int>` as `&dyn Conv<int>`), and
the associated types the target names are those the value's type fixes. The target names only auto traits
the value's type names; the same conversion drops auto traits of one trait (`&dyn Top + Send` as `&dyn
Top`). Any other `dyn` type is `SULTANC-TYPE-MISMATCH`: a trait the value's type implements but that is no
supertrait, `&dyn Top` as `&mutable dyn Base`, or an auto trait the value lacks.

An upcast keeps the data and changes the table: each table holds, after its methods, one entry per
upcast the program makes of its trait reference, which returns the same data with the table of the
supertrait for the same type ([MSIR and code generation](../internals/msir-and-codegen.md#upcasting)).

## Send, Sync and Detached

```sultan
import std.thread.join_handle;

struct raw_buffer { data: *mutable u8, size: uint }
unsafe impl Send for raw_buffer { }   // the author vouches for what `data` reaches

def run_later(job: fn(): unit + Send + Detached): unit { }
```

```sultan
بنية مخزن_خام { البيانات: *متغير ط8، الحجم: طبيعي }
خطر نفذ إرسال لكل مخزن_خام { }

عرف شغل_لاحقا(العمل: دالة(): فراغ + إرسال + مستقل): فراغ { }
```

Three auto traits of core (`library/core/src/marker.sn`) say what a value may do across threads, and every
module names them without an import:

| English | Arabic | A value of the type |
|---|---|---|
| `Send` | `إرسال` | may move to another thread |
| `Sync` | `تزامن` | may be read through shared references from several threads at once |
| `Detached` | `مستقل` | holds no borrow, so it may outlive the frame that made it |

A type holds each one through its structure, which the compiler proves (`compiler/sultanc_trait_selection/src/solver/auto_traits.sn`):

| Type | `Send` | `Sync` | `Detached` |
|---|---|---|---|
| numbers, `bool`, `char`, `string`, `unit` | yes | yes | yes |
| `*T`, `*mutable T` | no | no | yes |
| `&T`, `[] T`, `&string` | when `T: Sync` | when `T: Sync` | no |
| `&mutable T`, `mutable [] T` | when `T: Send` | when `T: Sync` | no |
| `vector T`, `box T`, `option T`, `result T, E`, tuples, structs, enums | when every member is | when every member is | when every member is |
| `fn(A): R` | no | no | no |
| `fn(A): R + Send + Sync + Detached` | as written | as written | as written |
| `dyn Tr + …` | as written | as written | as written; `box dyn Tr` always |
| opaque types | no | no | yes |
| a type parameter | by its bounds | by its bounds | by its bounds |

A recursive type holds an auto trait when nothing else in it breaks it. A bound names them as any trait
(`T: Send + Detached`). Where the structure does not give one, `unsafe impl` (`خطر نفذ`) adds it: the
author vouches for what the type's raw pointers reach, and the impl's bounds decide
(`unsafe impl<T: Send> Send for mutex<T> { }`). A plain `impl Send for T` is `SULTANC-IMPL-AUTO-TRAIT`.
std vouches this way for `arc<T>` (`Send` and `Sync` when `T: Send + Sync`), `mutex<T>` and the channel
ends (when `T: Send`), `rwlock<T>` and `once_lock<T>`.

`unsafe trait` (`خطر سمة`) declares a trait whose promise the compiler cannot check: each impl of it is
written `unsafe impl`, and `unsafe impl` of any other trait, or of a type's own methods, is
`SULTANC-IMPL-UNSAFE-MISMATCH`. `auto trait` (`تلقائية سمة`) is reserved to core's three
(`SULTANC-TRAIT-AUTO-RESERVED`); core declares them as plain traits while the previous compiler builds it.

**Function types.** `fn(A): R + Send` (`دالة(أ): ن + إرسال`) is a function type that carries auto traits:
`+` after the result names only `Send`, `Sync` and `Detached`, and the call traits `FnMut` and `FnOnce`
([The call traits](#the-call-traits); `SULTANC-DYN-NOT-AUTO-TRAIT` otherwise). A
function value of a type with more auto traits converts to one with fewer. Where a function type with an
auto trait is expected, a closure literal converts to it when the type of every value it captures holds
that trait, and a named function always does (it captures nothing); any other function value holds only
what its type names. The error names the first capture that breaks one, at its first use in the closure:
`SULTANC-THREAD-NOT-SEND`, `SULTANC-THREAD-NOT-SYNC` (a captured shared reference to a type that is not
`Sync`) or `SULTANC-THREAD-BORROW-CAPTURE` (a borrow, for `Detached`). A closure literal written where
a function type with `Detached` is expected takes its captures by value. std's `spawn` takes
`fn(): unit + Send + Detached + FnOnce`.

## The call traits

```sultan
def twice<F>(f: mutable F): int where F: FnMut(): int { return f() + f(); }

def apply(f: fn(int): int + FnOnce, x: int): int { return f(x); }
```

```sultan
عرف مرتين<د>(د1: د): عدد حيث د: قابل_للاستدعاء_بتغيير(): عدد { أرجع د1() + د1(); }

عرف طبق(د1: دالة(عدد): عدد + قابل_للاستدعاء_مرة, س: عدد): عدد { أرجع د1(س); }
```

Three traits of core (`library/core/src/ops/function.sn`) say how a function value may be called, and every
module names them without an import:

| English | Arabic | A value of it |
|---|---|---|
| `FnOnce<Signature>` | `قابل_للاستدعاء_مرة<التوقيع>` | may be called at least once |
| `FnMut<Signature>: FnOnce<Signature>` | `قابل_للاستدعاء_بتغيير<التوقيع>` | may be called again; a call may change what it captured |
| `Fn<Signature>: FnMut<Signature>` | `قابل_للاستدعاء<التوقيع>` | may be called again; a call only reads what it captured |

The type parameter is the function type of the signature. A bound writes it after the trait:
`F: Fn(int): int` is `F: Fn<fn(int): int>`, and a call `f(x)` on a value of a type parameter bounded so
is checked against that signature.

**Kinds of function types.** Every function type names one: `fn(A): R` is `Fn`, `fn(A): R + FnMut` is
`FnMut` and `fn(A): R + FnOnce` is `FnOnce`. A function value converts to a type whose kind comes later
in that order (`Fn` to `FnMut` to `FnOnce`), never back; a mismatch is `SULTANC-TYPE-MISMATCH` or
`SULTANC-CALL-ARGUMENT-TYPE-MISMATCH`, and `SULTANC-BOUND-CLOSURE-KIND` for a closure literal, naming the
capture that raised its kind. A named function is `Fn`. A closure literal's kind comes from its
body ([Ownership](ownership.md#capture-modes)): `FnOnce` when it moves a captured value, `FnMut` when it
changes one (or writes through a captured `&mutable`), `Fn` otherwise. The solver proves
`fn(A): R: Fn<fn(A): R>` and the others by the kind and the signature, so a function value meets a call-trait
bound of its own kind or a later one. Calling an `FnMut` value needs a `mutable` place or `&mutable`
access; calling an `FnOnce` value moves it ([Ownership](ownership.md#capture-modes)).

**Copy.** Only an `Fn` value is `Copy` and `Clone`: copies share one environment, and nothing in it
changes. An `FnMut` or `FnOnce` value moves.

## Coherence: the orphan rule and overlap

A package is the standard library (core, alloc and std together) or a package of the package graph
(`--package-graph`; [Modules and imports](modules-and-imports.md#roots)), and a program without a graph
is one package. A type is local to a package when the package declares its head type constructor: a
struct, an enum or an opaque type of one of its modules, through any alias of it. `&T`, `&mutable T` and
`box T` are fundamental: they are local exactly when `T` is. The built-in types (`int`, `vector T`,
`string`, tuples, `option T`, ...) are the standard library's.

**The orphan rule.** An impl `impl<P...> Tr<T1, ..., Tn> for T0` is allowed in the package that declares
`Tr`, or when some `Ti` (`T0` first) is local and no type parameter stands uncovered in a `Tj` before it.
A type parameter stands uncovered when it is the type itself or appears only under fundamental types
(`T`, `&T`, `box T`); in `vector T` or `pair<T>` it is covered.

```sultan
impl Shape for Square { ... }             // allowed: Square is local
impl Shape for &Square { ... }            // allowed: & is fundamental and Square is local
impl<T> Measure<Square> for vector T { ... }   // allowed: Square is local, T is covered
impl<T> Shape for T { ... }               // rejected when Shape is foreign: T is uncovered
impl Shape for vector int { ... }         // rejected when Shape is foreign: nothing is local
```

```sultan
نفذ شكل لكل مربع { ... }                  // مقبول: `مربع` محلي
نفذ<ق> شكل لكل ق { ... }                  // مرفوض إن كانت السمة أجنبية: `ق` غير مغطى
نفذ شكل لكل متجه عدد { ... }              // مرفوض إن كانت السمة أجنبية: لا شيء محلي
```

An impl with nothing local is `SULTANC-IMPL-ORPHAN`, one with a type parameter uncovered before the first
local type is `SULTANC-IMPL-ORPHAN-UNCOVERED`. A type's own methods (`impl T`) are declared only in the
package that declares `T`'s head, and a built-in type's only in the standard library
(`SULTANC-IMPL-ORPHAN-INHERENT`). The help is the same each time: wrap the foreign type in a struct of
this package.

**The overlap check.** Two impls of one trait overlap when their headers unify, each impl's type
parameters renamed apart: some use would match both. `impl<T> Size for pair<T>` overlaps
`impl Size for pair<int>`, and a blanket impl overlaps every other impl of its trait
(`SULTANC-IMPL-OVERLAP`, with the other impl as a second span). Two impls with the same header written
twice (`impl<T> Size for pair<T>` and `impl<U> Size for pair<U>`) are `SULTANC-IMPL-DUPLICATE`. There is
no specialization: overlapping impls are an error, never a preference. The check runs over every impl of
the program, in every module and package, before any body is typed.

**Bounds and overlap.** Two impls whose headers unify still do not overlap when a bound of the unified
pair is known to fail: its types hold no type parameter, no impl proves it, and no other package can
add one, because the bound's trait or its type's head is declared in the package of the later impl. So
`impl<T: Named> Show for T` and `impl Show for Square` coexist when `Square` is local and does not
implement `Named`. When the trait and the type of the failing bound both belong to other packages, one
of them could add the impl in a later version, so the impls overlap, and the message names the package:
`` `impl Show for vector int` overlaps `impl<T: Named> Show for T`: geometry may implement `Named` for
`vector int` ``.

## A type's own methods

```sultan
struct Counter { value: int }

impl Counter {
    public def new(start: int): Counter {
        let c: Counter = { value: start };
        return c;
    }
    def add(self: &mutable Self, by: int): unit {
        (*self).value := (*self).value + by;
    }
    def get(self: &Self): int { return self.value; }
}
```

```sultan
بنية عداد { القيمة: عدد }

نفذ عداد {
    عام عرف جديد(البداية: عدد): عداد {
        ليكن ع: عداد = { القيمة: البداية };
        أرجع ع;
    }
    عرف أضف(هذا: &متغير الذات، المقدار: عدد): فراغ {
        (*هذا).القيمة := (*هذا).القيمة + المقدار;
    }
}
```

`impl TYPE` / `نفذ نوع` declares methods of a struct, an enum or an opaque type this package declares,
written by its name or by an alias of it (`type ring = circle; impl ring { ... }` declares methods of
`circle`, called as `circle.area(&c)` or `ring.area(&c)`); a built-in type, or another package's type,
has none here (`SULTANC-IMPL-ORPHAN-INHERENT`). Each method has its own visibility. A type's
methods, its fields and its constructors have distinct names (`SULTANC-IMPL-NAME-CONFLICT`). Inside an
impl, `Self` names the type, in a type (`let c: Self`) and as a qualifier (`Self.new(1)`).

## Calling methods

| Written | Means |
|---|---|
| `Counter.new(10)` | the associated function `new` of `Counter` |
| `Counter.add(&mutable c, 5)` | the method `add` of `Counter`, with the receiver passed explicitly |
| `Square.area(&s)` | the method `area` of the impl of a trait for `Square` |
| `Shape.area(&s)` | the method `area` of `Shape`; the receiver's type selects the impl |
| `Self.area(self)` | inside a trait's default body: the method of the implementing type's impl |

`T.f` names, in order: an enum constructor of `T`, a method of `T` itself, the method of an impl of a
trait for `T`, or a trait's default body for `T`. A value of the name `T` wins over all of these. When
several impls of one trait for `T`'s constructor give the method (`pair<int>` and `pair<string>`), or a
blanket impl does, `T.f` is the trait's method and the receiver's type selects the impl. When two traits
implemented for `T` give it a method of one name, `T.f` is ambiguous and the call is written through the
trait.

A call through a trait needs `Self: Tr` to hold: an impl of the trait whose header matches the type of
`Self` and the trait's arguments and whose bounds hold, or a bound in scope. `Shape.area(&5)` without
`impl Shape for int` is `SULTANC-BOUND-NOT-SATISFIED`. Inside a default body, `Self` implements its own
trait and its supertraits; another type parameter needs a bound that gives it the trait
(`SULTANC-BOUND-MISSING`), or a blanket impl that applies to it.

### Dot calls

```sultan
struct Circle { radius: int }

impl Circle {
    def grow(self: &mutable Self, by: int): unit { self.radius := self.radius + by; }
}

impl Shape for Circle {
    def area(self: &Self): int { return self.radius * self.radius; }
    def sides(self: &Self): int { return 0; }
}

def main(): int {
    let c: mutable Circle = { radius: 1 };
    c.grow(2);                  // Circle.grow(&mutable c, 2)
    let a: int = c.area();      // Shape.area(&c)
    let r: &Circle = &c;
    let b: int = r.area();      // Shape.area(r)
    return a + b - 18;
}
```

```sultan
عرف الرئيسية(): عدد {
    ليكن د: متغير دائرة = { نصف_القطر: 1 };
    د.كبر(2);
    ليكن أ: عدد = د.المساحة();
    ليكن م: &دائرة = &د;
    ليكن ب: عدد = م.المساحة();
    أرجع أ + ب - 18;
}
```

`q.f(a)` with q a value calls the method f with q as its receiver. `q.f` resolves by the first rule that
applies:

1. **Module qualifier.** q is an import alias: `q.f` is the module's member. An alias reaches a type too:
   `geometry.Circle.new(2)`.
2. **Type qualifier.** q names a type and no value: `q.f` is an enum constructor of q or a function of q,
   as in the table above.
3. **Trait qualifier.** q names a trait: `Shape.area(&c)` passes the receiver explicitly.
4. **Value.** The type of q, through its references and boxes, is R. A field f of R wins (a field that
   holds a function is called, `p.callback(1)`); otherwise a method of R itself, which wins over every
   trait; otherwise the method f of the one trait that gives it to R: a trait whose name the calling module
   sees (declared in it, or imported into it by name) and that R implements, or, for a type parameter, a
   trait of its bounds or one of their supertraits. "Implements" is proved by the obligation solver, so a
   blanket impl counts. Two such traits make the call ambiguous (`SULTANC-METHOD-AMBIGUOUS`); none is
   `SULTANC-METHOD-UNKNOWN`, whose message names a trait that has the method when the module does not see
   its name. A method is a function whose first parameter is the receiver `self` / `هذا`; an associated
   function has none and is called through its type.

`q.f` without a call where f is a method is `SULTANC-METHOD-NOT-CALLED`: the function value of a method is
written through its trait or its type, `Shape.area` or `Circle.area`. A dot call may name the method's type
arguments, `v.map<int>(f)`, and its result may be the receiver of another call: `Counter.new().bumped(1).get()`.

The receiver is adjusted to the method's first parameter:

| Receiver | q is a place of type R | q has type `&R` or `&mutable R` | q is a temporary |
|---|---|---|---|
| `self: &Self` | `f(&q, …)` | `f(q, …)`, after the dereferences a `&&R` needs; through `&mutable` or a box, `f(&*q, …)` | `f(&tmp, …)` |
| `self: &mutable Self` | `f(&mutable q, …)`: q must be writable | `f(&mutable *q, …)`, a reborrow: every reference on the way is `&mutable` | not allowed |
| `self: Self` | `f(q, …)`: copies a value that owns no memory, moves any other | `f(*q, …)`: copies a value that owns no memory | `f(tmp, …)` |

Through a `box R` the receiver is the box's contents, written through it when they are `mutable`,
unless a trait the box itself implements has the method: `b.clone()` clones the box (each type on the
way is tried before the one it dereferences to), `(*b).clone()` its contents. A
temporary receiver is borrowed for `&Self` to the end of the statement, whatever the call returns
([Ownership](ownership.md#borrowing-a-temporary)).
A `&mutable Self` method is called on a place only, since the language has no `&mutable` of a temporary;
a receiver that is not writable is `SULTANC-MUTABILITY-WRITE-TO-IMMUTABLE`. `self: Self` reached through
a reference copies a value that owns no memory; one that owns memory is not moved out of the reference
(`SULTANC-METHOD-RECEIVER-MOVE`).

**Reborrows.** A `&mutable T` reference used as a `&mutable Self` receiver is reborrowed: the method gets
`&mutable *r`, a new exclusive borrow derived from r that ends with the call, and r stays usable
afterwards. A place of type `&mutable T` passed as an argument to a function's `&mutable T` parameter is
reborrowed for the call in the same way: the ownership analysis takes it as a borrow derived from r that
ends with the call, starting where the call is made, once its arguments are evaluated (so
`add_to(r, (*r).value)` reads through r first):

```sultan
def add_to(c: &mutable Counter, by: int): unit { c.bump(by); }

def main(): int {
    let counter: mutable Counter = { value: 0 };
    let r: &mutable Counter = &mutable counter;
    add_to(r, 10);              // r is reborrowed for the call
    r.bump(20);                 // Counter.bump(&mutable *r, 20)
    return r.get() - 30;
}
```

## Ownership

A receiver is an ordinary parameter: `&Self` borrows, `&mutable Self` borrows exclusively, `Self` takes
the value. A method is an ordinary function after name resolution, so every ownership rule of
functions applies to it and to its calls: `Consume.take(t)` with `take(self: Self)` moves `t`, and a
second use of `t` is `SULTANC-OWNERSHIP-USE-AFTER-MOVE`. A call of a trait's method is a call of the
impl's function, chosen at compile time, except on a `dyn` value, whose table gives the function when the
program runs. A `&dyn Shape` borrows what it was made from as the reference it was made from does, a
`box dyn Shape` owns its value as the box did, and `&*b` of a `box dyn Shape` borrows the box.

A dot call is the call its receiver adjustment writes, and the ownership analysis checks that call: the
adjustment adds only `&`, `&mutable`, `&mutable *`, `*` or nothing. The receiver is the first argument and
is evaluated first, so `c.add(c.get())` with `add(&mutable Self)` and `get(&Self)` is
`Counter.add(&mutable c, Counter.get(&c))` and is `SULTANC-BORROW-CONFLICT`, as that written call is.

## Diagnostics

| Code | Message |
|---|---|
| `SULTANC-TRAIT-NOT-A-TYPE` | `` `Shape` is a trait, not a type `` |
| `SULTANC-TRAIT-DUPLICATE-MEMBER` | `` `area` is declared twice in trait `Shape` `` |
| `SULTANC-TRAIT-INVALID-RECEIVER` | `` the receiver `self` must be `Self`, `&Self` or `&mutable Self` `` |
| `SULTANC-NAME-NOT-A-TRAIT` | `` `Point` is a type, not a trait `` |
| `SULTANC-IMPL-MISSING-METHOD` | `` `impl Shape for Circle` does not define `area` `` |
| `SULTANC-IMPL-UNKNOWN-METHOD` | `` trait `Shape` declares no method `perimeter`; put it in `impl Circle` `` |
| `SULTANC-IMPL-SIGNATURE-MISMATCH` | `` `area` does not match its declaration in `Shape`: expected `fn(&Circle): int` `` |
| `SULTANC-IMPL-NAME-CONFLICT` | `` `Circle` already has a field (or method, or constructor) named `radius` `` |
| `SULTANC-IMPL-VISIBILITY` | `` a trait method takes the trait's visibility: remove `public` `` |
| `SULTANC-IMPL-DUPLICATE` | `` `Shape` is already implemented for `Circle` `` |
| `SULTANC-IMPL-ORPHAN-INHERENT` | `` methods of `int` can only be declared in its package (std) `` |
| `SULTANC-BOUND-NOT-SATISFIED` | `` `int` does not implement `Shape`, which `area` requires of `Self` `` |
| `SULTANC-TRAIT-ARGUMENT-COUNT` | `` `Plus` takes at most 1 type argument; 2 were given `` |
| `SULTANC-TRAIT-DEFAULT-ORDER` | `` a type parameter with a default must follow those without `` |
| `SULTANC-TRAIT-UNKNOWN-ASSOCIATED-TYPE` | `` `Container` declares no associated type `Element` `` |
| `SULTANC-IMPL-MISSING-TYPE` | `` `impl Container for bag` does not define `type Item` `` |
| `SULTANC-IMPL-UNUSED-PARAMETER` | `` the impl's type parameter `U` does not appear in the trait or the type `` |
| `SULTANC-IMPL-OVERLAP` | `` `impl Size for pair<int>` overlaps `impl<T> Size for pair<T>` `` |
| `SULTANC-IMPL-ORPHAN` | `` `impl Shape for vector int` must be in the package that declares the trait or a type it is for `` |
| `SULTANC-IMPL-ORPHAN-UNCOVERED` | `` `T` is uncovered before the first local type in `impl<T> Shape for T` `` |
| `SULTANC-BOUND-NOT-SATISFIED` | `` `Point` does not implement `Shape`, which `total` requires of `T` `` |
| `SULTANC-BOUND-MISSING` | `` `area` is not available for `T`: add the bound `T: Shape` `` |
| `SULTANC-BOUND-ASSOCIATED-MISMATCH` | `` `S.Item` is `string`, and `twice` requires `int` `` |
| `SULTANC-BOUND-OVERFLOW` | `` proving `wrap<int>: Shape` did not finish within 64 steps `` |
| `SULTANC-BOUND-UNSIZED-VALUE` | `` `T` may be `dyn Shape`, which has no size: use `&T` `` |
| `SULTANC-BOUND-UNKNOWN-TRAIT` | `` `Shaped` is not a trait `` (help: a visible trait of close spelling, `Shape`) |
| `SULTANC-BOUND-MISSING` (operator) | `` `<` is not available for `T`: add the bound `T: Ord` `` |
| `SULTANC-TYPE-ANNOTATIONS-NEEDED` | `` the type of `T` cannot be inferred: write it `` |
| `SULTANC-TRAIT-SUPERTRAIT-CYCLE` | `` trait `Titled` requires itself through `Named` `` |
| `SULTANC-IMPL-SUPERTRAIT-MISSING` | `` `Titled` requires `Named`, which `Square` does not implement `` |
| `SULTANC-IMPL-TYPE-BOUND` | `` `type Out = …` does not implement `Source` `` |
| `SULTANC-METHOD-UNKNOWN` | `` `Circle` has no method `perimeter` ``, and with a trait the module does not see: `` …; the trait `Measured` gives it: import it `` |
| `SULTANC-METHOD-AMBIGUOUS` | `` `name` is a method of both `Shape` and `Named` for `Circle`: write `Shape.name(&c)` or `Named.name(&c)` `` |
| `SULTANC-METHOD-NOT-CALLED` | `` `area` is a method: call it, `c.area()`, or name it, `Shape.area` `` |
| `SULTANC-METHOD-RECEIVER-MOVE` | `` `consume` takes `self` by value and `r` is behind a reference `` |
| `SULTANC-COPY-FIELD-NOT-COPY` | `` `line` cannot be `Copy`: field `start` of type `point` is not `Copy` `` |
| `SULTANC-COPY-WITH-DROP` | `` `handle` cannot be `Copy`: it owns memory through field `data` of type `vector int` `` |
| `SULTANC-TYPE-ORDER-PARTIAL` | `` `f64` is only `PartialOrd`; `largest` requires `Ord` `` |
| `SULTANC-TYPE-OPERATOR-AMBIGUOUS-LITERAL` | `` the literal `2.0` could be `f32` or `f64` here: give it a type `` |
| `SULTANC-TYPE-INDEX-NOT-WRITABLE` | `` `grid` implements `Index<int>` but not `IndexMutable<int>`, so its elements cannot be written `` |
| `SULTANC-FOR-NOT-ITERABLE` | `` `point` cannot be iterated: it implements neither `IntoIterator` nor `Iterator` `` |
| `SULTANC-FOR-TEXT-DIRECT` | `` text is iterated through `s.chars()` or `s.bytes()` `` |
| `SULTANC-PARSE-FOR-PATTERN` | `` a `for` pattern is a name, `_` or a tuple of them `` |
| `SULTANC-FOR-PATTERN-THROUGH-REFERENCE` | `` the items are `&(int, int)`: bind a name, then read its fields `` |
| `SULTANC-TYPE-RANGE-BOUNDS` | `` both ends of a range have one type; found `int` and `u8` `` |
| `SULTANC-DERIVE-UNKNOWN` | `` `Iterator` cannot be derived; the derivable traits are `Eq, PartialEq, Ord, PartialOrd, Copy, Clone, Debug, Default, Hash` `` |
| `SULTANC-DERIVE-DEFAULT-VARIANT` | `` deriving Default on an enum needs exactly one unit variant marked @@default `` |
| `SULTANC-DERIVE-MEMBER-NOT-IMPLEMENTED` | `` cannot derive `Clone` for `line`: field `start` of type `point` does not implement `Clone` `` |
| `SULTANC-DERIVE-REQUIRES` | `` deriving `Copy` requires `Clone`: add it to the list `` |
| `SULTANC-DERIVE-TARGET` | `` `@@derive` applies to a struct or an enum `` |
| `SULTANC-DERIVE-MISSING` | `` `point` is cloned here but does not implement `Clone`: add `@@derive(Clone)` `` |
| `SULTANC-DYN-NOT-OBJECT-SAFE` | `` `Shape` cannot be used as `dyn`: `scaled` takes another `Self`; mark it `where Self: Sized` to leave it out `` |
| `SULTANC-DYN-ASSOCIATED-TYPE-UNSPECIFIED` | `` `dyn Source` must give `Item`: `dyn Source<Item = …>` `` |
| `SULTANC-DYN-BY-VALUE` | `` `dyn Shape` has no size: use `&dyn Shape` or `box dyn Shape` `` |
| `SULTANC-DYN-NOT-IMPLEMENTED` | `` `point` does not implement `Shape`, so `&p` is not a `&dyn Shape` `` |
| `SULTANC-DYN-SIZED-METHOD` | `` `scaled` requires `Self: Sized` and cannot be called on `dyn Shape` `` |
| `SULTANC-DYN-NOT-AUTO-TRAIT` | `` `Named` is not an auto trait: after `+` a `dyn` type names only auto traits `` |
| `SULTANC-THREAD-NOT-SEND` | `` the closure is not `Send`: it captures `p` of type `*u8`, which is not `Send` `` |
| `SULTANC-THREAD-NOT-SYNC` | `` `r` is sent to another thread, and `cell` is not `Sync` `` |
| `SULTANC-THREAD-BORROW-CAPTURE` | `` the closure captures `view` of type `[] int`, a borrow the thread may outlive `` |
| `SULTANC-IMPL-AUTO-TRAIT` | `` `Send` is implemented from structure: only `unsafe impl Send` can add it `` |
| `SULTANC-IMPL-UNSAFE-MISMATCH` | `` `Show` is not an `unsafe trait`: implement it with `impl`, without `unsafe` `` |
| `SULTANC-TRAIT-AUTO-RESERVED` | `` `Portable` cannot be an auto trait: `auto trait` declares only core's `Send`, `Sync` and `Detached` `` |

## How the compiler represents them

The parser emits a trait as an item that holds its methods' signatures, its type parameters and its
associated types, and each default body and each method of an impl as an ordinary function item owned
by its trait or impl; a method of a generic impl is a template over the impl's type parameters. Name
resolution keeps a trait table and an impl table (`compiler/sultanc_middle/src/names/impl_table.sn`): a trait's
methods and associated types and an impl's methods and associated types' definitions are member
Symbols, not names of the module; the frontend records the package of every source and the type each
alias names before it registers the impls. The type checker records every trait (with its parameters,
defaults and associated types) and every impl of a trait with its header
(`compiler/sultanc_middle/src/types/trait_table.sn`), checks the orphan rule and the overlap of each impl before
any signature is typed, checks each impl against its trait, and checks each call of a trait method
against the impl table, completing the call's type arguments with what the selected impl gives the
trait's parameters and associated types (`traits.sn`). MSIR lowering and the instantiation of templates
turn a call of a trait method into a call of the selected impl's function at the types its header
matched, or of the default body instantiated at the call's types, so MSIR, the backends and the
interpreter see ordinary calls.

Bounds are checked by an obligation solver (`compiler/sultanc_trait_selection/src/solver/trait_solver.sn`). It proves
`X: Tr<A...>` from the bounds in scope, with the supertraits and associated-type bounds they imply, or
from an impl whose header matches and whose own bounds hold, recursively, with a limit of 64 steps; an
obligation met again on its own path fails. `Copy` and `Clone` of a built-in type are proved by the compiler's rules (`التزام_مدمج`,
the evidence `دليل_التزام.مدمج`), not by an impl. Name resolution gives each projection on a type parameter
(`T.Item`) a Symbol of its own, which the type checker makes the type a bound fixes or an opaque type
parameter, and each use of the generic function or impl fills it in from the impl its types select;
`Self.Item` of a supertrait's associated type is such a projection on the trait's `Self`.
The answers for types with no type parameter are kept with the impl table, so MSIR lowering selects an
impl among headers that bounds keep apart without proving anything again; the instantiation of templates
proves each instance's obligations first.

A dot call is resolved by the type checker. Name resolution records, for each module, the traits whose
names it sees, by their own names or through an alias such as `Hasher` for `مجزئ` (`السمات_المرئية`,
`compiler/sultanc_middle/src/names/impl_table.sn`), as rustc takes every trait a module's names reach, under any
name (`rustc_resolve/src/lib.rs`, `ensure_traits`), and binds `q.f` only when q is a
qualifier; for a value q the member f stays unbound. The type checker types q, finds the method
(`ابحث_طريقة_داخلي`, `compiler/sultanc_typeck/src/semantic_pipeline.sn`), adjusts the receiver to the method's
first parameter, types the call as the call it stands for and records it (`موضع_ضمني` of kind 3,
`compiler/sultanc_middle/src/types/expression_types.sn`). The frontend then rewrites each such call to `F(adjusted q, a)` (`compiler/sultanc_typeck/src/expressions/implicit_places.sn`),
binds the name f as written to the method's Symbol, and types the body again, so patterns, the unsafe
check, MSIR lowering and the ownership analysis see an ordinary call, and diagnostics, hover and
go-to-definition at f name the method. Completion after `q.` offers q's fields, then the methods of its
type, then those of the traits in scope that the type implements (`compiler/sultanc_ide/src/tooling_completion.sn`).

A `dyn` type is a canonical type that holds its trait reference: the trait, its type arguments, the
associated types it gives (by name) and its auto traits (`ديناميكي`, `compiler/sultanc_middle/src/types/type_model.sn`).
The type checker checks each written `dyn` type once its signatures are typed (object safety, the
associated types, the auto traits), and gives the methods of its dynamic interface their table entries
(`compiler/sultanc_trait_selection/src/solver/dynamic_dispatch.sn`). The obligation solver proves `dyn Tr: Tr` and the
supertraits of `Tr` with evidence of its own, so a call of a trait method at `Self` := a `dyn` type is
typed as any call; MSIR lowering turns it into a call through the receiver's table, and the instantiation
of templates makes no instance for it. A conversion to a `dyn` type is no node of its own: the type
checker accepts it where the expected type asks for it and records, at the expression, a call of each
method of the table at `Self` := the value's type, so the instantiation of templates makes each method
the table holds; MSIR lowering builds the value where it converts the expression to the expected type.
The tables, the operation that builds a `dyn` value and the call through an entry are described in
[MSIR and Native Code Generation](../internals/msir-and-codegen.md#dynamic-dispatch).

## See also

- [Type system](type-system.md)
- [Ownership and destruction](ownership.md)
- [Arabic terminology](arabic-terminology.md)
