[العربية](../../ar/reference/comptime.md) | **English**

# Compile-Time Evaluation

This page specifies compile-time expressions and blocks (`comptime`), compile-time parameters,
reflection and validation functions, declaration annotations and decorators, and the always-on assertions of
`std.panicking`. It is for programmers who move work from run time to compile time and for contributors working
on the evaluator.

## How evaluation works

The type checker evaluates compile-time code, as the last step of its work on a completed program
(`compiler/sultanc_const_eval/`). The evaluator runs the checked program itself: the syntax trees with the
facts the type checker recorded for them (the Type of each expression, the Symbol of each name, the function and the
type arguments each call resolved to, the constructors of each pattern). It computes on values of its own
(`values.sn`): an integer is its exact number with its kind, a record or an enum value carries its Type, text and
vectors live in the evaluation's heap, and a reference is a place of the evaluation, never a machine address. The
operators keep the meaning they have at run time (`operators.sn`): an integer operation that overflows its Type
traps, so does a division by zero, and floats are computed on their bits in software, the same on every host.

The constants it finds, and the instances of the functions with compile-time parameters, are recorded for the
lowering (`results.sn`): lowering emits each site's constant in its place, and a call that also has run-time
arguments calls its instance. Nothing of the evaluation reaches MSIR, the optimizer, the backends or `run`. A
failure is a compile-time diagnostic at the failing source, with the function it was in and each call on the way
there (at most sixteen); there is no run-time fallback for an explicitly compile-time expression.

Each evaluation has a budget of steps (a statement, an expression and a call are a step each), ten million by
default. `--comptime-budget=N`, or the environment variable `SULTANC_COMPTIME_BUDGET`, sets it for the compilation,
and `comptime_budget(n)` (`std.mem`) lets the evaluation it runs in spend `n` more steps
(`tests/{en,ar}/language/comptime/budget_override.sn`). Calls nest at most 128 deep. Either limit reached is
`SULTANC-COMPTIME-LIMIT-EXCEEDED`, with the limit, and for the budget how to raise it.

A primitive may compute on values or change a value the evaluation owns (lengths, append, pop, truncate, extend,
clone, the wrapping arithmetic, float and bit operations), so compile-time code can build and shrink vectors and
text. A raw pointer to a value the evaluation owns reads and writes it: a field, an element of a vector of bytes, or
some bytes of an integer, at the target's layout, and it may be held as an address-sized integer and moved by `+` and
`-`. A pointer that names nothing the evaluation owns (null, or made from a number) can be held and compared with null
but not read, and a pointer cannot be the result. A C function, a writable module variable and a primitive that
observes the machine or the host
(memory, the kernel, atomics, a C function's address) are effects the evaluation refuses
(`SULTANC-COMPTIME-PROHIBITED-EFFECT`), by the primitive's own semantic contract (`primitives.sn`). Target-specific
values follow the selected target's registered layout.

The lexer's canonical token registry is `tools/generate/registry/token_registry.def`, and the generated C and
SultanC token surfaces must match. The C Stage0 seed need not use new syntax while compiling frontend support for
it; once the compiler's own source uses a construct, the seed must be advanced or the source must remain
Stage0-compatible.

## Expressions and blocks

- `comptime E` and the braced expression form `comptime { e1; e2; }` (expressions only, the last
  one supplying the value) are evaluated by the evaluator, calls of ordinary functions included, and their constant
  replaces them.
- A statement `comptime { statements }` runs once, for what it checks, and leaves no code.
- A value block assigns the result of statements to a place. It is written as a `let` initializer or after `:=`.
  The block's final expression, or a final call statement, is the value. The block is evaluated once and the
  place receives the constant. Like a statement block, it cannot use the enclosing function's run-time locals
  (`SULTANC-COMPTIME-NON-CONSTANT`) or return from it, and its value must be a compile-time constant: an integer, a
  boolean, a character, a float, text, a vector of these, or a function named as a value.

```sultan
def main(): int {
    let squares: int = comptime {
        let total: mutable int = 0;
        let i: mutable int = 1;
        while (i <= 4) { total := total + i * i; i := i + 1; }
        total
    };
    return squares;
}
```

Nested explicit compile-time subexpressions, such as `comptime (comptime 20) + (comptime { 22; })`, are evaluated
in the same evaluation, with no separate context. English and Arabic examples are in
`tests/{en,ar}/language/comptime/nested_constant_expression.sn`.

Module-level `let` declarations are constants evaluated at compile time with the run-time semantics. An operation
that would trap at run time makes the constant a `SULTANC-COMPTIME-EVALUATION-FAILED` error
(see [Type system](type-system.md#negation-and-constant-arithmetic)). The initializer may be any expression that is
evaluated at compile time: a literal, a record, a tuple, an enum value, the name of a function, a call of a function
or a `comptime` block.
Vectors, records, tuples and enum values may hold one another to any depth, but not a box:

```sultan
struct point { x: int, y: int }
def twice(n: int): int { return n * 2; }

let origin: point = { x: 3, y: 4 };
let rows: vector vector int = [[1], [2, 3]];
let answer: int = twice(21);
let step: fn(int): int = twice;
```

Compile-time code reads a module constant by
evaluating its initializer the first time it reads it. A writable module variable is the running program's state,
and reading it is a prohibited effect.

## Compile-time parameters

A function with a `comptime` parameter is a template.

- If every parameter is `comptime`, each call is evaluated at compile time.
- Otherwise each call is specialized. Its compile-time arguments must be compile-time known (constants,
  compile-time results, or a function name used as a value), and the call goes to the instance of the function for
  those arguments, as a call of a generic function goes to the instance for its type arguments: the function with
  those parameters bound to their constants, where only the run-time parameters remain. Instances are shared per
  (function, compile-time arguments), so each distinct set of compile-time arguments is instantiated once. Inside
  the instance, `comptime` expressions may use the compile-time parameters. At most 4096 instances are created, so
  a recursion on a compile-time parameter without a compile-time base case is a diagnostic
  (`comptime.specialization-limit-exceeded`).

```sultan
def scale(comptime factor: int, x: int): int { return x * comptime (factor + 0); }

def main(): int {
    let n: int = 7;
    return scale(6, n);   // specialized for 6
}
```

A compile-time parameter is a constant of the instance everywhere a `comptime` expression can use it: alone
(`comptime factor`), in arithmetic, as a call argument (`comptime double(factor)`), and in a block after run-time
control flow. Each new instance is walked with its parameters bound (`sites.sn`), so every compile-time site in it
sees them, and lowering makes each parameter a local that holds the instance's constant.

### Branches the compile-time arguments decide

In an instance, an `if`, `while` or `for` condition that the compile-time arguments decide chooses the branch that
is walked, so only that branch's compile-time work is done, and only it is lowered (`شرط_مطوي_ترجمة`, `sites.sn`).
The arguments decide a condition made of constants, the compile-time parameters, arithmetic, comparisons and casts,
and immutable locals made of them. Nothing that needs a call or run-time data decides one. As a result:

- `comptime` expressions and calls of compile-time templates on a branch not taken are never evaluated;
- a `compile_error` left on a walked path of the instance fails the compilation with its message
  (`SULTANC-COMPTIME-FAILED`), whether the compile-time arguments take that path or run-time data decides it. An
  analyzed `compile_error` is always rejected, and in specialized code it is never a run-time trap.

```sultan
import std.mem.type_info;

def checked(comptime n: int, x: int): int {
    if (n > 10) { compile_error("n must be at most 10"); };
    return n + x;
}

def main(): int {
    let x: int = 7;
    return checked(4, x);    // compiles: the branch is folded away
    // checked(42, x) would fail: SULTANC-COMPTIME-FAILED: n must be at most 10
}
```

Tests: `tests/{ar,en}/language/comptime/parameter_in_comptime_expression.sn`, `folded_compile_error.sn`,
`reject_folded_compile_error.sn` and `reject_runtime_branch_compile_error.sn`.

## Reflection and validation

`std.mem.type_info` provides facts of the type a reference refers to, for the selected target. Compile-time code
gets them from the evaluator; in run-time code the driver folds them into constants before any backend or the
interpreter sees the program (`compiler/sultanc_interface/src/session/target_folding.sn`).

| Function | Result |
|---|---|
| `size_of(&v)` | target byte size (layout owner `backend/layout`) |
| `align_of(&v)` | target alignment |
| `field_count(&v)` | record fields or tuple elements, else 0 |
| `constructor_count(&v)` | enum constructors, else 0 |
| `compile_error(msg)` | fails compile-time evaluation |
| `comptime_budget(n)` | the evaluation it runs in may spend `n` more steps; nothing at run time |

```sultan
import std.mem;
import std.mem.type_info;

struct Pair { left: i32, right: i32 }
enum Shape { Circle, Square, Triangle }

def main(): int {
    let p: Pair = { left: 1, right: 2 };
    let s: Shape = Shape.Square();
    let size: u64 = size_of(&p);
    let fields: u64 = field_count(&p);
    let ctors: u64 = constructor_count(&s);
    return (size + fields + ctors) as int;
}
```

A type whose physical layout is intentionally not fixed (text, vectors, slices, function values) has no size or
alignment, and asking for one is a compile-time diagnostic. A `compile_error` reached during compile-time
evaluation, or left on a walked path of an instance, reports `SULTANC-COMPTIME-FAILED` with its message.
In an ordinary function, a run-time path that reaches it traps. The compiler primitives behind these functions
(`بدائي_حجم_النوع` and the others) are registered like every other compiler primitive.

### Checks the compiler inserts

The format check of std.fmt is compile-time work the type checker adds for a call of a std format function whose
format string is a literal. It evaluates std.fmt's own checker on the literal and the argument kinds, like any
compile-time call, and leaves no code ([Formatting](formatting.md), "Compile-time check"; `تحقق_تنسيق_ترجمة`,
`sites.sn`).

## Declaration annotations and decorators

`@public` is the public declaration modifier. Any other annotation on a function is a decorator: an
ordinary function applied to the decorated function, resolved like any call target (`@d`, `@d(args)`,
`@module.d(args)`).

```text
@d(a1, a2) def f(x: T): R { body }
// f is bound to:  def f(y: T): R { return d(a1, a2, <original f>, y); }
```

The decorator receives its arguments, the original function as a value of type `fn(T...): R`, and the call's
arguments, and returns `R`. Everything is checked as an ordinary call, including the ownership of the forwarded
arguments. Decorators compose from the declaration outwards, so `@a @b def f` is `a` applied to (`b` applied to
`f`). Declaring the decorator's function parameter `comptime` specializes each application at compile time with a
direct function value, where the decorator can validate its compile-time arguments. Decorator arguments are
evaluated at each call.

```sultan
def add_one(comptime f: fn(int): int, x: int): int { return f(x) + 1; }

@add_one
def triple(x: int): int { return x * 3; }

def main(): int {
    let n: int = 7;
    return triple(n);
}
```

The frontend performs the expansion on source text appended after the unit
(`compiler/sultanc_expand/src/builtin/decorators.sn`), so diagnostics in a decorator application point into that generated
text. Decorators on types and module values, and on functions that are external, generic or have compile-time
parameters, are rejected with `SULTANC-ANNOTATION-UNSUPPORTED`. Behavior such as HTTP route registration, caching
or test discovery belongs to libraries, not to the compiler.

## Built-in attributes

An annotation written `@@name` whose name is one of the table below is a built-in attribute: the compiler reads it
and removes it before name resolution (`compiler/sultanc_attr_parsing/src/definition_decorators.sn`), so it is never a
call. Every attribute has an English and an Arabic spelling. Any other `@@name` is a decorator, as above.

| English | Arabic | Applies to | Effect |
| --- | --- | --- | --- |
| `@@test` | `@@اختبار` | functions | a test function ([Writing tests](../book/ch11-01-writing-tests.md)) |
| `@@track_caller` | `@@يتتبع_المستدعي` | functions | each call fills the last parameter, a std.panic location, with its own place ([Functions and calls](functions-and-calls.md)) |
| `@@panic_handler` | `@@معالج_الانهيار` | functions | the program's panic handler |
| `@@c_abi` | `@@اصطلاح_سي` | functions | compiled with the platform's standard calling convention, so foreign code can call it at its address |
| `@@export_name("NAME")` | `@@اسم_التصدير(«NAME»)` | `@@c_abi` and `@@gpu_kernel` functions | C code calls the function by `NAME`, in the program or linked to its object or shared library ([Callbacks](../internals/jisr.md#callbacks-functions-with-the-c-calling-convention)) |
| `@@naked` | `@@عارية` | `@@c_abi` functions | the code of the function is the text of its one `asm!`, with nothing before or after ([Inline assembly](inline-assembly.md#functions-made-only-of-assembly)) |
| `@@gpu_kernel` | `@@نواة_رسومية` | functions | a program a graphics card runs on its threads ([Graphics cards](targets.md#graphics-cards)) |
| `@@global_alloc`, `@@global_realloc`, `@@global_dealloc` | `@@تخصيص_عام`, `@@إعادة_تخصيص_عام`, `@@تحرير_عام` | functions | the global allocator's entry points |
| `@@scoped_spawn` | `@@إطلاق_محدود` | functions | a scoped thread's spawn: its closures may borrow |
| `@@derive(...)` | `@@اشتق(...)` | structs, enums | implements the listed traits ([Traits](traits.md#derived-implementations)) |
| `@@must_use`, `@@must_use("message")` | `@@يجب_استعماله` | functions, methods, structs, enums | a call whose result is dropped is a warning |
| `@@deprecated`, `@@deprecated("note")`, `@@deprecated(since: "v", note: "text")` | `@@مهمل`, with `منذ:` and `ملاحظة:` | functions, methods, types, module values, struct fields, enum constructors | every use is a warning |
| `@@inline`, `@@inline(always)`, `@@inline(never)` | `@@تضمين`, `@@تضمين(دائما)`, `@@تضمين(أبدا)` | functions, methods | asks the optimizer to inline calls, always or never |
| `@@cold` | `@@بارد` | functions, methods | the function is rarely called |
| `@@repr(...)` | `@@تمثيل(...)` | structs, enums | fixes the type's layout ([Type layout](type-system.md#type-layout)) |
| `@@default` | `@@افتراضي` | a constructor without fields of an enum that derives `Default` | the enum's default value ([Traits](traits.md#derived-implementations)) |
| `@@allow(deprecated, unused_must_use)` | `@@اسمح(مهمل, ناتج_غير_مستعمل)` | functions, methods, types, trait and impl blocks, module values, statements, expressions | turns the named warnings off over what it precedes ([allow](#allow)) |

An attribute on a declaration it does not apply to, with arguments it does not take, or given twice, is the error
`SULTANC-ANNOTATION-INVALID`. Struct fields and enum constructors take `@@deprecated` (and `@@default`, as above)
and no other attribute; statements and expressions take `@@allow` and no other.

### must_use

`@@must_use` on a function or method makes a call to it whose result is dropped as an expression statement a
warning, `SULTANC-UNUSED-MUST-USE`. On a struct or an enum it does the same for every call that returns that type.
The optional string is added to the warning. A result that is bound to a name, returned, passed on or used in an
expression is used:

```sultan
@@must_use("the sum is the point")
def add(a: int, b: int): int { return a + b; }

def main(): int {
    add(1, 2);                     // warning: unused result of `add`
    let kept: int = add(1, 2);     // used
    return kept - 3;
}
```

A program that means to drop the value binds it to a name it does not read.

### deprecated

`@@deprecated` makes every use of the declaration a warning, `SULTANC-DEPRECATED`: a call, a function named as
a value, a type in a signature or a `let`, a module value read, and a method call. The declaration itself is not
a use, nor is a use inside the deprecated declaration, such as a recursive call. A single string is the note;
the named form gives the version it was deprecated in (`since:`, Arabic `منذ:`) and the note (`note:`, Arabic
`ملاحظة:`), and the warning shows both:

```sultan
@@deprecated(since: "1.2", note: "use `add`")
def old_add(a: int, b: int): int { return a + b; }
```

On a decorated function, `@@must_use` and `@@deprecated` apply to the name callers see, the decorated function.

### inline and cold

These attributes change only how the optimizer treats calls, never what a program computes. They take effect at
`-O2` and above, where the inliner runs, and the MSIR program carries them per function
(`برنامج_مسير.سمات_تحسين_الدوال`) as LLVM's function attributes:

- `@@inline` (inlinehint) raises the inliner's size limit for calls to the function.
- `@@inline(always)` (alwaysinline) inlines every direct call whatever the callee's size, wherever the callee's
  body can be copied into the caller (a closure that captures, or a call that depends on the callee's own frame,
  cannot be).
- `@@inline(never)` (noinline) keeps every call.
- `@@cold` (cold) marks a rarely called function: it is not inlined unless it is also `@@inline(always)`, and a
  block that calls it is treated as unlikely, so block placement lays it out after the function's hot path, on
  x86-64 and ARM64 alike.

The LLVM backend passes the same four attributes to LLVM.

### repr

`@@repr(…)` (`@@تمثيل(…)`) on a struct or an enum takes a list of hints:

| English | Arabic | Applies to |
| --- | --- | --- |
| `C` | `سي` | structs, enums with at least one constructor |
| `transparent` | `شفاف` | structs with at most one field that takes room, enums with one constructor whose payloads are so |
| `packed`, `packed(N)` | `معبأ`, `معبأ(ع)` | structs |
| `u8` `u16` `u32` `u64` `i8` `i16` `i32` `i64` | `ط8` … `ص64` | enums with at least one constructor, whose constructors the type counts |
| `align(N)` | `محاذاة(ع)` | structs, enums |
| `complex` | `عقدي` | structs with exactly two fields |
| `long_double` | `عائم_طويل` | structs with exactly two fields |

`N` is a power of two no larger than 2^29. `transparent` takes no other hint, `packed` and `align` do not go
together, `complex` goes with none of the three, `long_double` with none of them but `align`, an enum takes at most one integer type, and a packed struct may not hold a type with `align`. Any
other hint, or a hint on a declaration it does not apply to, is `SULTANC-ANNOTATION-INVALID`. What each
hint does to the layout is in [Type layout](type-system.md#type-layout).

### Attributes on fields and constructors

`@@deprecated` on a struct field or an enum constructor makes each use of it a `SULTANC-DEPRECATED` warning: a
field read or written, a field in a struct literal, a field named in a record pattern, and a constructor called or
named.

```sultan
struct config {
    @@deprecated(note: "use `limit`")
    max: int,
    limit: int
}

enum mode { fast, @@deprecated slow }
```

### allow

`@@allow(...)` (`@@اسمح(...)`) names warnings to turn off: `deprecated` (`مهمل`) for `SULTANC-DEPRECATED`,
`unused_must_use` (`ناتج_غير_مستعمل`) for `SULTANC-UNUSED-MUST-USE`, `unused_variables` (`متغيرات_غير_مستعملة`) for
`SULTANC-UNUSED-VARIABLE`, `dead_code` (`شيفرة_ميتة`) for `SULTANC-DEAD-CODE`, `unused_imports`
(`استيرادات_غير_مستعملة`) for `SULTANC-UNUSED-IMPORT`, `unused_mut` (`قابلية_تغيير_غير_مستعملة`) for
`SULTANC-UNUSED-MUT`, `unused_assignments` (`إسنادات_غير_مستعملة`) for `SULTANC-UNUSED-ASSIGNMENT`, the group
`unused` (`غير_مستعمل`) for those six, `asm_sub_register` (`سجل_جزئي_في_تجميع`) for `SULTANC-ASM-SUBREGISTER`, and
`unknown_lints` (`لوائح_مجهولة`) for `SULTANC-UNKNOWN-LINT`. Any other name is the warning `SULTANC-UNKNOWN-LINT`, and
the other names in the list still apply; a name given twice is the same as once. It covers what it precedes: a declaration, with everything
inside it, a trait or `impl` block, a method of either, an import, or a statement or an expression. An expression takes
attributes where it is an element of a vector or tuple literal, an argument of a call, or the value of a field in
a struct literal (the attributes go before the field name); a statement takes them before it in a block. A binary
expression takes none, since an attribute before it would read as applying to its left operand only.

```sultan
def main(): int {
    @@allow(deprecated)
    let c: config = { max: 3, limit: 3 };
    return show(@@allow(deprecated) c.max);
}
```

### Unused names

Once names are resolved, the compiler warns about names the program declares and never uses:

- `SULTANC-UNUSED-VARIABLE`: a local binding, a pattern binding, a `for` variable or a parameter of a function
  or closure with a body that nothing names. Writing to it counts as using it. The parameter names of a public
  function, and of a method of a trait or of a trait's `impl`, are part of an interface (a call may name them), so
  they are not reported, and neither is a method's receiver (`self`).
- `SULTANC-DEAD-CODE`: a private function, struct, enum, type alias, trait or module value that nothing
  reachable names. Reachable starts from the program's entry, every public item (any module can be imported by
  another program), every `impl` block, every function that carries an attribute (`@@test`, `@@c_abi`, a link
  name and so on), every item `@@allow(dead_code)` covers (so what it names is not reported either) and the
  language items the compiler calls. A function that only calls itself is still dead. Methods are not reported.
- `SULTANC-UNUSED-IMPORT`: an import statement through which no name of the module resolves, or a name a used
  `from ... import` selects that nothing names. An import of a module that declares a trait counts as used,
  since a dot call may call that trait's methods, and so does an import of a module that registers a function
  when it is loaded (a definition-time decorator). A second import of the same module is not reported: under
  another `@@cfg` it may be the one a different target keeps. A C import (`import "x.c";`) is not reported
  either: it compiles and links its C code whether or not the program names what it declares. An import used
  only under one target's `@@cfg` takes the same `@@cfg`.
- `SULTANC-UNUSED-MUT`: a local or a parameter declared `mutable` (`let x: mutable T`) that nothing writes. A
  write is an assignment to it, or to a field or an element of it, after the one that initializes it where it is
  declared; `&mutable` of it or of a part of it; a method call, index or operator that borrows it `&mutable`; a
  primitive that changes its argument (`append`, `pop`, `swap` and the like); and a call of it as an `FnMut`
  function. A view `mutable [] T` is a type, not a writable variable, and is not reported. Remove `mutable`.
- `SULTANC-UNUSED-ASSIGNMENT`: a value assigned to a local, by its initializer or by `:=`, that no path reads
  before the next assignment to the local or the end of the function. Reading it, moving it, borrowing it, reading
  a member of it, a closure that refers to it, and a write through `&mutable` or by an `FnMut` closure that the
  function reads after all count as reads; dropping it does not. An initializer that every path overwrites is
  written as a declaration without a value (`let x: int;`), and an assignment no one reads is removed. A parameter's
  value is not reported. `@@allow(unused_assignments)` on the declaration of the local, or on the function, turns the
  warning off for every assignment to it.

A name that starts with `_` says it is unused on purpose and is not reported. Only the root module's package is
checked: the standard library and other packages report their own. Names a macro or a derive writes are not
reported (a name a generator makes from one of the program's, as `with_suffix` does, stands at that name and is
reported there), nor the declarations an imported C header is translated to, and no warning is given for a module the
compiler rejects before its names are resolved.

```sultan
def area(w: int, _h: int): int {   // `_h`: unused on purpose
    let unused: int = 0;           // SULTANC-UNUSED-VARIABLE
    return w * w;
}

def old_area(w: int): int { return w; }   // SULTANC-DEAD-CODE

@@allow(dead_code)
def kept(): unit { }
```

## std.panicking

`assert(condition: bool)` is the English alias of the canonical Arabic declaration. `assert_with_message`
takes a boolean and a borrowed message string. Both are always active, including in
optimized and release output. They evaluate the condition exactly once and, on failure, write the diagnostic to
standard error and terminate the process with exit code 1. They use the existing `std.io` and `std.process`
facilities, not a compiler primitive. See [Errors](errors.md#assertions) for the failure frame.

```sultan
import std.panicking;

def main(): int {
    assert(2 + 2 == 4);
    let message: string = "invariant failed";
    assert_with_message(true, &message);
    return 0;
}
```

The optional message expression is evaluated by the caller as an ordinary function argument, so it is
not lazy. A failing assertion needs the interpreter's `std.io` and `std.process` effects to
complete, and it is not a compile-time diagnostic.

## Limitations

- Compile-time results must be compile-time constants: integers, booleans, characters, floats, text, vectors,
  records, tuples and enum values of these, and functions named as values.
- A value block and a statement block cannot use the enclosing function's locals or return from it.
- At most 4096 instances of functions with compile-time parameters are created for one program.
- Decorators on types, module values, external functions, generic functions and functions with compile-time
  parameters are not supported.
- Compile-time evaluation has a budget of steps (ten million by default) and a call depth of 128, no I/O and no
  host state.

## See also

- [Type system](type-system.md)
- [Errors](errors.md)
- [Formatting](formatting.md)
- [Interpreter](../internals/interpreter.md)
- [The SultanC Book](../book/ch00-00-introduction.md)
