[العربية](../../ar/internals/msir-and-codegen.md) | **English**

# MSIR and Native Code Generation

MSIR is SultanC's target-neutral intermediate representation. The frontend decides source-language
semantics before lowering; the native backends, the LLVM provider and the interpreter consume
verified MSIR and never reinterpret the AST. This page covers the MSIR contract, how lowering and
the verifier bound it, and how each backend turns it into machine code and object files. It is
written for compiler contributors.

## Pipeline

```text
source
  |
  v
lexer / parser
  |
  v
module + name + type + pattern + safety analysis
  |
  v
semantic lowering
  |
  v
initial MSIR  -->  structural verification
  |
  v
drop elaboration + ownership glue   (ownership-analysis.md)
  |
  v
finalized MSIR  -->  scalar promotion
  |
  v
MSIR verifier
  |
  +--------------------+
  |                    |
  v                    v
code generation      interpreter
  |
  v
instruction selection
  |
  v
register allocation / frame lowering
  |
  v
machine encoding
  |
  v
Mach-O, ELF or WebAssembly object
  |
  v
linker -> executable
```

The verifier is the boundary between semantic lowering and execution or code generation. An
optimization that changes MSIR must produce a program that verifies again before it reaches a
consumer.

### Optimization levels

One MSIR optimization pipeline (`compiler/msir/msir_optimization_pipeline.sn`) runs on lowered MSIR
before the canonical verification, for every request: `check` (for compile-time evaluation), `run`,
and Native and LLVM code generation. Its level is the command's `-O` (`مستوى_تحسين_مسير_من_طلب`,
`compiler/driver/compiler_driver.sn`); a command without `-O` is `-O0`, so nothing is optimized by
default:

| `-O` | `مستوى_تحسين_مسير` | Passes |
|---|---|---|
| `-O0`, none | `بلا` | none; capture-free closures still get their static environment, named locals stay in their frame slots, every call stays a call |
| `-O1` | `منخفض` | scalar promotion, control-flow simplification, a second promotion, static environments; no inlining |
| `-O2` | `افتراضي` | `-O1` plus the inlining of small functions (3 rounds) |
| `-O3` | `عال` | `-O2` with 6 inlining rounds, so deeper chains of small calls are inlined |

LLVM takes the same level for its own `default<On>` pass pipeline and its code generator
(`compiler/backend/provider/llvm/optimization.sn`, `target.sn`); at `-O0` it runs no pass. The
Native backend keeps every source variable readable at `-O0` (`متغيرات_كاملة_لمستوى`). The
compiler builds itself at an explicit `-O2`, so its bytes, the seed and the self-host fixpoint do
not depend on the default.

## Verification boundary

The driver applies the boundary once (`compiler/driver/compiler_driver.sn`, `تحقق_برنامج_مسير`
right after lowering). `check`, the interpreter, and Native and LLVM code generation for objects,
executables, shared libraries, relocatable objects and target modules all consume only a program
that the canonical verifier accepted. There is no backend-specific verifier.

Several rules follow from sharing one verifier between consumers.

- A constructor pattern of a single-constructor type emits no tag test
  (`compiler/msir/lowering/patterns.sn`). The test would be always true, and its failure edge
  targets the arm body itself for an irrefutable arm, so payload bindings would not dominate
  their uses.
- A raw kernel call without an attested operation contract is valid but untrusted MSIR. Compiled
  code executes it as written and the interpreter refuses it at the call. Only a contracted call
  must carry exactly one proven memory descriptor per pointer operand
  (`compiler/msir/msir_verifier.sn`), so programs that build `execve` argv and envp arrays verify.
- No compiler primitive exposes facts of the compiling toolchain. The libLLVM that the running
  compiler uses is discovered by the LLVM provider (`compiler/backend/provider/llvm/toolchain.sn`)
  and recorded by the driver in the link plan together with the compiler's registered host
  target. The link applies it only to outputs for that host target
  (`compiler/link/dependency/llvm.sn`).
- Which functions an output defines is one MSIR policy shared by both backends
  (`compiler/msir/msir_consumer.sn`, `دوال_مسير_مطلوبة_لمخرج`). An executable keeps only what its
  entry and startup roots reach; objects, shared libraries, relocatable objects and target modules
  keep every function.

## What MSIR owns

MSIR owns the target-neutral execution model used after semantic analysis:

- typed SSA-style values;
- functions, blocks, block parameters and control flow;
- integer and floating-point operations;
- calls and external calls;
- places used for load and store semantics;
- function and global identities;
- constants and mutable module-level globals;
- runtime primitive identities;
- the operations the interpreter and native backends need.

MSIR carries canonical type IDs. It does not duplicate the frontend type system or target-specific
physical layout.

### Constants and globals

Immutable top-level scalar constants are substituted during lowering and need no writable runtime
storage. Mutable module-level values are MSIR globals with a canonical `GlobalID`, a type, an
initializer and a writability flag. Native output materializes their layout once using the target
data model, and backends refer to the same global identity. The object writers decide how that
identity is represented in Mach-O, ELF or WebAssembly.

An immutable top-level value built by an enum constructor (`let c: Color = Color.Red();`,
`let s: Shape = Shape.Circle(2);`, `let o: option int = option.some(3);`) has no MSIR constant, since
MSIR has no tagged constant. Lowering evaluates it once into a tagged value of constants
(`ثابت_موسوم_خفض`, `compiler/msir/lowering/constant_evaluation.sn`: the constructor's ordinal, the
value's Type, and each payload as a number, boolean, character, text, null pointer or nested
constructor value), and every read builds the value where it is read with the instructions of the
constructor call itself: its payload constants, then the tagged construction
(`compiler/msir/lowering/expressions.sn`, `اخفض_ثابتا_موسوما_إلى_مسير`). A read used as a place gets
a temporary place, as a scalar constant does. Finalized MSIR thus holds only ordinary instructions,
which the native backends, the LLVM provider, the wasm backend and the interpreter already handle;
no consumer reads a tagged global. A value that names another such value declared before it copies
it. A `mutable` one, a vector whose elements are built by constructors, and a constructor whose
argument is no such constant (a call, a vector) are `SULTANC-COMPTIME-NON-CONSTANT` with the reason
`comptime.module-constructor-not-constant`, a user error at the declaration.

### Dynamic dispatch

A `dyn` value (`&dyn Tr`, `&mutable dyn Tr`, `box dyn Tr`; [Traits](../reference/traits.md#dynamic-dispatch))
is two pointer words: word 0 is the address of the value (for a box, the box), word 1 the address of the
table of the value's type for the trait reference. The program keeps its tables
(`برنامج_مسير.جداول_السمات`, `جدول_سمة_مسير` in `compiler/msir/msir_model.sn`), one per trait reference
(the trait, its type arguments, then the associated types the `dyn` type gives) and concrete type, each
made the first time lowering converts a value to such a `dyn` type (`جدول_سمة_للخفض`,
`compiler/msir/lowering/expressions.sn`). A table is read-only data of pointer-sized words:

| Word | Holds |
|---|---|
| 0 | the drop function: the drop glue of `box C`, which drops the value and frees the box |
| 1 | the size of `C` in bytes |
| 2 | the alignment of `C` in bytes |
| 3 and on | one function per method of the trait's dynamic interface, in its order: the supertraits first (the most distant first), each trait's methods in declaration order, every method stated `where Self: Sized` left out (`compiler/frontend/types/dynamic_dispatch.sn`) |

Each method word holds the function a call of the method at `Self` := `C` stands for: the impl's method,
or the trait's default body instantiated at `C`. The type checker records those calls where the value is
made, so the instantiation of templates makes each one, and lowering fills the words once every instance
is lowered (`املأ_جداول_السمات_مسير`, `compiler/msir/semantic_lowering.sn`); the ownership glue fills word 0
(`compiler/msir/lowering/ownership_glue.sn`). The tables are data objects named as globals after the static
closure environments (`معرف_عام_جدول_سمة_مسير`), and the consumer keeps every function a table holds.

Two MSIR forms use them. `بناء_مرجع_ديناميكي` (`dyn %data, table N` in MSIR text) builds a `dyn` value from
its data and a table of the program, or `dyn %data, table of %v` with the table of the `dyn` value `%v` (the
reborrow `&*q`, and `&*b` of a box, whose data is word 0 of `b`). It consumes its data, so `box c` as
`box dyn Tr` moves the box. The call target `مدخل_جدول(%v, N)` (`call table %v[N]`) calls the function at
word N of `%v`'s table; its first argument is `%v`'s word 0. The verifier checks that a table position
names a table of the program, that an entry lies within the trait's interface, and that every function a
table holds exists. The drop of a `box dyn Tr` reads word 0 of the value and calls entry
0 with it.

Each consumer lowers them with what it has for tuples and function values. The x86-64 and AArch64
selectors build the value in a frame slot (the data word, then the table's address or the other value's
word 1) and call an entry as they call a function value: the entry's address stands where a closure
environment would, whose first word is the code address, and the callee ignores the environment
register. wasm32 does the same with the table index the entry holds (`call_indirect`); the LLVM provider
loads the function pointer from the table and calls it with a null environment. Native output emits each
table after the static environments, with relocations for its functions (table indices on wasm); the LLVM
provider emits `sultanc_dyn_table_N` globals. The machine interpreter runs the x86-64 selected code and
places the tables with the other data objects. The checked interpreter keeps a `dyn` value as the pair
(data, table position) and calls the function the program's table holds, giving a box's data to a method
as a reference to its contents. DWARF and LLVM debug information describe a `dyn` value as its two words.

### Upcasting

An upcast (`&dyn Sub` as `&dyn Super`, [Traits](../reference/traits.md#upcasting)) needs the table of
`Super` for the value's type, which only the value's table knows. The program records each upcast it
makes (`برنامج_مسير.طلبات_الرفع_الديناميكي`, `طلب_رفع_ديناميكي_مسير`): the source's trait reference as a
table keys it and the target type. Each table of that reference holds, after its methods, one function per
such upcast, in their order (`مدخل_رفع_ديناميكي_للخفض`, `compiler/msir/lowering/expressions.sn`). The
function takes the data as `&T`, `&mutable T` or `box T` and returns `dyn %0, table N` with the target's
table for `T` (`ابن_دالة_رفع_ديناميكي_مسير`), so the conversion is `call table %v[E] (%data)` and every backend
and interpreter runs it as a method call; the tables of `Super` it names are made while the tables are
filled. A `box dyn Sub` moves into the result: the source is stored in a slot no drop reads. The checked
interpreter gives such a function the box itself, as its parameter is a box. Dropping auto traits keeps
the table: `dyn %data, table of %v`. The verifier allows entries up to the methods plus the upcasts of the
trait reference.

### Pattern dispatch

A `match` whose arms are constructor patterns of the scrutinee's type, with or without payload
patterns and optionally ending in one irrefutable arm, lowers to one multiway branch on the
constructor tag (`compiler/msir/lowering/statements.sn`), before any sub-pattern is
tested. The branch enters the first arm of each tag. A failing payload test
continues with the next arm of the same tag and then with the final irrefutable arm or a trap.
Other matches keep ordered tests, and so does any match with a guarded arm (a guard can fail
after its pattern matched).

An or-pattern whose alternatives bind names lowers each alternative's test in turn; the matched
alternative branches to one join block with the values it bound, its position, and the positions
of the or-patterns inside it, as block arguments (`compiler/msir/lowering/patterns.sn`,
`اخفض_بدائل_رابطة_إلى_مسير`). The arm's drops branch on a position to destroy the unbound parts of
the alternative that matched. A vector or slice pattern is one length test, then one indexed read
per element, with no bounds check (the length test proves it). Its `rest name` is one subslice
operation (as is a slice expression `v[a..b]`, after its bounds checks), `مقطع_تسلسل(source, start, length)` (`compiler/msir/msir_model.sn`): a slice of the
source's elements from `start` on, with the slice representation and no copy. The native selectors
and the LLVM and wasm32 providers build a new header in a frame slot of the result (data = the
address of element `start`, length = capacity = `length`); the verifier requires a vector or slice
source, integer operands and a slice result of the source's element type, or a text source and a `&string`
result: a slice of text `&s[a..b]` is the same operation on the text's header, and a `&string` is a text
header value with the sequence layout, held by the address of its storage like every aggregate, so `&s`
(`مكان_إلى_مرجع`) and `*w` (`مرجع_إلى_مكان`) stay register moves on the native backends and address
passes in LLVM and wasm32 ([Type system](../reference/type-system.md#text-slices-and-str)). The checked interpreter
holds the view as a view of the source's buffer (`مقطع_مخزن_تشغيل`: the buffer, the start and the
length), so reads and writes through it reach the source's own elements as on the other consumers;
the borrow rules keep the source unchanged while a read-only view lives. A subslice owns nothing, so drop elaboration never destroys one. A guard is lowered in
its own block, with the bindings placed as views; its false edge goes to the next arm's test.

Each consumer handles the multiway branch its own way.

- Native x86-64 and ARM64 share one jump-table policy
  (`compiler/backend/codegen/selection_contract.sn`), taken from LLVM's switch lowering: at least
  4 cases, `cases * 100 >= range * 10`, an unsigned 32-bit selector, edges without block arguments,
  and a table indexed by `selector - lowest case` with an unsigned bounds check. Each architecture
  only encodes the plan; ARM64 compares through W17 when the last index exceeds the 12-bit CMP
  immediate. A switch the policy rejects keeps ordered comparisons, so dispatch is O(1) only for
  accepted switches. Tags need not be dense from zero.
- LLVM receives an LLVM `switch` and applies its own target lowering.
- The interpreter derives, once per switch block, a table (same density rule, offset by the lowest
  tag) or a sorted tag array. Selection is O(1) or O(log n) independent of arm order
  (`compiler/interpreter/execution/execution_state.sn`).

### Member reads through places

A read of a member of storage is lowered through its place. Such storage is an owner local or
parameter (owners live in storage, `drops.sn`), a local whose address or member was taken, a local
alive across control flow, a global, a dereference or a raw-pointer element. Every local has a
place ([Ownership Analysis](ownership-analysis.md), "Source locals in initial MSIR"), but one read
only whole so far is not such storage. The read goes through any chain of record
field and vector element projections (`x.a.b`, `v[i].f`, `(*r).f`) as `مكان_حقل` or `مكان_فهرس`
followed by one `تحميل` of the member (`جذر_مكان_قراءة_للخفض`,
`compiler/msir/lowering/expressions.sn`), a read through a place projection. Loading the
whole root and extracting the member would make every backend copy the whole aggregate and the
interpreter copy its member list. A local read only whole keeps the whole load and the extraction:
promotion replaces the load by the stored value, and the extraction addresses the member in the
value's storage without a copy. A use of the root local that moves its value out still gives up
the owner's value.

### Scalar promotion

Lowering keeps every local in a place (`drops.sn`, `ثبّت_محلي_خفض`), so each use of a local is a
load and each assignment a store. One pass, `compiler/msir/msir_promotion.sn`
(`رقّ_محليات_برنامج_مسير`), the first of the optimization pipeline, promotes those places to SSA
values (Cytron et al., TOPLAS 1991). At -O0 no pass runs and every local stays in its frame slot.
A local of any other Type is promoted when it is stored once, before every load of it: each load
becomes the stored value. A promoted place's debug variables move to its stored values and added
parameters; a value an assignment already bound to the variable keeps that binding.

A local place is promoted when its type is an integer, a float or a bool, every use is a whole
load or store, and its loads, its stored values and the place have one exact type. Block
parameters are added at the iterated dominance frontier (Cooper-Harvey-Kennedy frontiers over
`حلل_هيمنة_مسير`) of the blocks that store it. One walk of the dominator tree replaces every load
by the reaching value, and parameters that nothing reads are removed (pruned SSA). A path on which
the local holds no value passes the type's zero, as LLVM passes undef. The place's debug variables
are bound to the stored values and the added parameters, so both backends still describe the local.

A place whose address is taken, a member place, an aggregate stored more than once, or a place in
a function whose entry block has predecessors keeps its storage. The verifier then checks the promoted program like any
other. Renumbering lookups answer a dense map (entry i maps value i) by index
(`msir_renumbering.sn`), so the pass stays linear per function.

### Float primitives

The IEEE operations of [Type System](../reference/type-system.md) ("Float operations") are one
primitive, `هوية_بدائي_مترجم.عملية_عائمة`, lowered to the target's float instructions or LLVM
intrinsics.

| Operation | x86-64 native | ARM64 native | WebAssembly | LLVM |
|---|---|---|---|---|
| sqrt | SQRTSD / SQRTSS | FSQRT | f64.sqrt | llvm.sqrt |
| abs | ANDPD with ~sign | FABS | f64.abs | llvm.fabs |
| copysign | ANDPD/ANDNPD/ORPD | BIT with the sign mask | f64.copysign | llvm.copysign |
| minimum, maximum | MINSD/MAXSD, CMPSD masks and a+b for NaN (LLVM's FMINIMUM lowering) | FMIN / FMAX | f64.min / f64.max | llvm.minimum on AArch64, wasm32 and x86-64; compare/select elsewhere |
| floor, ceil, trunc, round-even | not provided | FRINTM/P/Z/N | f64.floor/ceil/trunc/nearest | llvm.floor/ceil/trunc/roundeven |
| fma | not provided | FMADD | not provided | llvm.fma |

Floats live in general registers in the native backends, so each operation moves its operands into
scratch vector registers (x86-64 XMM0..XMM5, ARM64 D0..D2, all caller-saved) and moves the result
back. Integral rounding is supported where the baseline instruction set has it (AArch64 and
WebAssembly), and fused multiply-add on AArch64, RISC-V, POWER, z/Architecture and LoongArch
(`يدعم_عملية_عائمة_للهدف`, `runtime_primitive_query_context.sn`). On the other targets std.math
uses exact bit-level forms, so LLVM never emits a libm call such as `floor` or `fma` that SultanC
executables do not link. The interpreter computes every operation on the raw bits
(`compiler/interpreter/operations/float_software.sn`): fdlibm's bit-by-bit square root, integral
rounding by masking the fraction, IEEE minimum and maximum, and SoftFloat's mulAdd for fma, which
give the hardware's bits. The verifier checks a float primitive's result against its first
argument's type.

### Bit intrinsics

std.intrinsics' bit operations are one primitive, `هوية_بدائي_مترجم.عملية_بتية` (leading and trailing zeros,
one bits, byte swap, rotations), lowered by each selector to one selected instruction (`عملية_بتية_إكس`,
`عملية_بتية_ذراع`) that the encoder spells out, by the wasm32 selector to its numeric instructions, and by LLVM
to `llvm.ctlz`, `llvm.cttz`, `llvm.ctpop`, `llvm.bswap`, `llvm.fshl` and `llvm.fshr`; the spin hint
(`تلميح_انتظار`) and the cycle counter (`عداد_الدورات`) are one instruction each. The x86-64 and AArch64
sequences copy the value to an encoder scratch register first (R11, X16) and write the destination last.
[Intrinsics](../reference/intrinsics.md) gives the instructions per target and the fallbacks.

### Division and remainder by a constant

When the divisor of a division or remainder is an MSIR integer constant (`ثابت_صحيح_لقيمة_مسير`,
`msir_consumer.sn`), the x86-64 and ARM64 selectors emit a multiply instead of DIV, UDIV or SDIV.
The plans follow LLVM's `UnsignedDivisionByConstantInfo` and `SignedDivisionByConstantInfo`
(Hacker's Delight, 2nd ed., chapter 10; Granlund and Montgomery, PLDI 1994) and are computed in
`compiler/backend/codegen/division_by_constant.sn`:

- unsigned values use `mulhu(x >> pre, magic)`, with the add-and-shift form when the magic needs
  65 bits;
- signed values use `mulhs(x, magic)` with the plus-or-minus x correction, an arithmetic shift and
  a sign-bit add;
- powers of two use shifts and masks.

Every width is computed on the 64-bit register after zero- or sign-extending the operand, because
the 64-bit quotient of the extended value is the N-bit quotient. A remainder is `x - q * d`. A zero
divisor, and -1 or 1 for signed values, keep the trapping divide, since MIN / -1 must still trap.
LLVM receives the constant and does the same itself at O2. The tests are
`tests/*/language/numeric/division_by_constant_*.sn`: every u8 and i8 divisor over every dividend,
u16 and i16 divisors over every dividend, and 32- and 64-bit edges plus pseudo-random dividends.

### Checked arithmetic with an overflow exit

`runtime_checks.sn` makes a checked add, subtract or multiply report its overflow: it splits the
block before the operation, ends the first half (K) in a test of the operands and a branch to a
cold block that calls std's report and traps, and leaves the checked operation itself at the head
of the continuation (C). The test is exact, so it is the same fact the machine computes with the
operation itself: `compiler/msir/checked_arithmetic.sn` (`حسابات_بمخرج_تجاوز_مسير_في`) recognizes
it, once for every consumer, and names K, C, the report block, the blocks only the test runs (a
multiply's slow path) and the values only it reads.

- add and subtract are matched by the test's exact form (`T = a +% b; (a ^ T) & (b ^ T) <s 0`,
  `(a ^ b) & (a ^ T) <s 0`, `T <u a`, `a <u b`), which also gives their signedness;
- a multiply is matched by its shape: K computes the operands' wrapping product (or that of their
  widenings), and K's branch reaches, through blocks only K enters that compute pure values,
  exactly one report block and C. Only `runtime_checks.sn` makes a block that calls the report and
  then traps, and the passes after it keep what such a test computes.

Each consumer then lowers the operation once, with its overflow branching to the report block:

| Consumer | Fused form |
| --- | --- |
| x86-64 (`selected_simplification.sn`) | the wrapping ADD, SUB or IMUL at the operation's width, then `jo` (signed) or `jb` (unsigned carry or borrow) to the report block; a later step gives it an immediate (`sub rax, 1; jo`) |
| ARM64 (`selected_simplification.sn`, `حساب_صحيح_بمخرج_ذراع`) | the checked operation's own code with each `b.cond +8; brk` guard replaced by one `b.!cond` to the report block: `adds; b.vs`, `adds; b.cs`, `subs; b.cc`, a narrow result's extension compare and `b.ne`, `smulh`/`umulh` compare and `b.ne` |
| LLVM (`lowering.sn`) | `llvm.{s,u}{add,sub,mul}.with.overflow` and a conditional branch on its overflow bit |

The test's instructions and blocks are not emitted, and C's checked operation is not emitted again:
the fused operation defines its value. The report block is unchanged, so the message, the place and
the exit status are the same. On x86-64 a multiply IMUL's flags do not decide (unsigned, or narrower
than 64 bits) keeps its test; LLVM targets that spell overflow arithmetic out by hand keep theirs.
The machine interpreter translates the selectors' own code, before these native simplifications,
and fuses 64-bit add and subtract itself (`machine_optimizer.sn`). Fusing is a lowering of one
operation, so it is done at every optimization level. The tests are
`tests/*/runtime/overflow_bounds/` (every width and signedness at its bounds, trapping and not) and
the object checks in `tests/runner/suites/objects.sn` (`تحقق_أنماط_التحسين`).

### Integer strength reduction

`compiler/msir/msir_strength.sn` runs in the optimization pipeline (every level but -O0), so the
native backends, LLVM and both interpreters receive its forms:

- `x %u 2^k` is `x & (2^k - 1)`;
- `x %s 2^k` whose every use compares it with 0 for equality is `x & (2^k - 1)` (a remainder is 0
  exactly when the low k bits are, at either sign): `n % 2 == 0` is a bit test, TBZ/TBNZ or TST on
  AArch64 and AND then JE on x86-64 (`selected_simplification.sn` drops the compare of an AND, OR or
  XOR result with 0 before JE or JNE, since the operation set ZF);
- a remainder `x % c` after the quotient `x / c` of the same operands in the same block, `c` a
  constant other than 0 and -1, is `x -% (x / c) *% c`: one division by `c` instead of two.

On x86-64 a 64-bit wrapping multiply by a constant takes it as an immediate (`imul r, r/m, imm`),
which keeps OF for a fused checked multiply (`imul rax, rax, 3; jo`); above -O0 a wrapping multiply
by 2, 3, 5 or 9 that no branch reads the flags of is `lea r, [r + r*k]`. Division and remainder by
other constants use `codegen/division_by_constant.sn` (above). The tests are
`tests/*/language/optimization/strength_reduction.sn` and the object checks (LEA, AND then JE, the
AArch64 bit test).

### Range-based check removal

`compiler/msir/msir_check_ranges.sn` runs right after strength reduction (every level but -O0). It
proves, from the ranges of its operands, that a checked add or subtract with an overflow exit
(above) cannot overflow, and then makes K branch to C and C's operation the wrapping one; flow
simplification then drops the test and the report block. An operand's range is its Type's,
narrowed by its definition (a constant; `x & m` for a non-negative constant `m`: `[0, m]`;
`x %u c`: `[0, c - 1]`; `x >>u c`; a zero extension) and by every compare that holds where the
check runs: the condition of a block D that dominates K along an edge into a block entered only
from D (the true edge: the compare; the false edge: its negation). So `while (i < n) { i + 1 }`
(`i <= MAX - 1`), `if (n < 2) { ... } else { n - 1 }` (`n >= 2`) and `if (d > 0) { d - 1 }` lose
their checks. The sum or difference of the two ranges must fit the Type; anything else keeps the
check, and so do multiplies and an operation whose value a call or a multiply reads (a memory
range's length the verifier proves from the checked operation). It benefits every consumer,
the interpreters included. The tests are `tests/*/object/source/proven_checks.sn` (read through
`--emit=msir` by `تحقق_الفحوص_المثبتة`), `tests/*/language/optimization/strength_reduction.sn` and
`tests/*/runtime/overflow_bounds/loop_le_bound.sn` (`i <= n` proves nothing: the check stays and
reports).

### 128-bit integers on words

`compiler/msir/wide_integers.sn` runs on the verified program the driver hands to a consumer
(`مدى_تفكيك_عريض_لطلب`, `compiler/driver/compiler_driver.sn`), whose changed functions are verified again. For
the native backends and `sultanc run` it expands every 128-bit operation into operations on 64-bit words. A
128-bit value is the aggregate of its two words (`تجميع`, the low word first, read back with `استخراج_حقل`),
which the selectors hold by address as they hold a 16-byte record and pass in the ABI's register pair. Add and
subtract propagate a branch-free carry or borrow; multiply builds the high word from four 32-bit products; shifts
and comparisons are two-word sequences; the 128-bit parameters of every block but the entry are split into their
words. Division and remainder call `sultanc.udivmod128`, an MSIR function the pass adds once to the program (a
64-bit fast path, else a restoring loop from the dividend's highest bit), with the signs applied around it; float
conversions go through `f64` with explicit rounding. For the LLVM backend the pass expands only what LLVM would
lower to compiler-rt calls, which no SultanC link provides (the reason `compiler/backend/provider/llvm/wide_division.sn`
exists): the multiply on 32-bit targets, the checked multiply, division and remainder, and float conversions; LLVM
keeps `i128` for the rest. `check` and `--emit=msir` expand nothing, and compile-time evaluation computes on 128-bit
values directly (`compiler/interpreter/operations/operations.sn`).

### AArch64 selected-code simplification and branch layout

Before register allocation (native objects only; the machine interpreter translates the selector's
own code), `arm64/selected_simplification.sn` rewrites a selected function, as the x86-64
`selected_simplification.sn` does:

- the checked operations with an overflow exit (above);
- a compare against a constant 0..4095 takes it as an immediate (`cmp x0, #1`), swapping the
  operands and the condition when the constant is on the left;
- a compare whose truth value only feeds the block's two-way branch sets the flags for it: the
  selector's `cmp; cset c; cmp c, #0; b.ne` becomes `cmp; b.cond` (the compare moves down over the
  constant materializations between, which leave the flags);
- a branch on a value against 0 is CBZ or CBNZ, and on `a & 2^k` against 0 (read only there) a bit
  test of `a`;
- a wrapping add or subtract of a constant 0..4095 or its negation takes it as an immediate, and so
  do AND, ORR and EOR of a logical immediate, and a checked add or subtract with an overflow exit
  (`adds x0, x0, #1; b.vs`; a negative signed constant is the other operation's immediate);
- constant materializations nothing reads any more are dropped.

The encoder then lays branches out (`شفّر_فرع_مخطط_ذراع`): a jump to the block laid out next is left
out, a conditional branch whose true edge is the next block branches on the inverse condition to
the false edge, every branch goes straight to the final target of a chain of blocks that only jump,
and a move of a register onto itself encodes nothing. A bit test is one TBZ or TBNZ to a block
already laid out within its 32 KiB reach, else TST and B.EQ or B.NE (B.cond reaches 1 MiB, like
every other branch the encoder makes). The object check `تحقق_أنماط_التحسين` looks for `cmp #0` then
B.cond, CBZ/CBNZ and the bit test.

### AArch64 constants

The ARM64 encoder materializes a 64-bit constant in the fewest instructions
(`ألحق_مادي_فوري_ذراع`, `arm64/encoder.sn`): MOVZ of its first non-zero halfword and a MOVK for
each other non-zero one, or MOVN and a MOVK for each halfword that is not 0xFFFF, whichever is
shorter; when that still takes two or more, `ORR Xd, XZR, #bitmask` when the value is a logical
immediate (`فوري_منطقي_ذراع`: a 2- to 64-bit element, one rotated run of ones, repeated across the
register). So 0, every 16-bit value, -1, -2 and `0x5555555555555555` are one instruction, and no
MOVK writes a zero halfword. Every sequence that branches over a materialization measures it
instead of assuming four words. The object check `تحقق_أنماط_التحسين` looks for the single
MOVZ, MOVN and ORR and for the absence of a MOVK of 0.

### AArch64 stack offsets, copies and saves

The ARM64 encoder forms an offset from a register (above all from SP) as LLVM
(`emitFrameOffset`, `rewriteAArch64FrameIndex`) and GCC (`aarch64_add_offset_1`,
`aarch64_legitimize_address_displacement`) do, within the A64 encodings (`ألحق_جمع_إزاحة_ذراع`,
`ألحق_ذاكرة_بإزاحة_ذراع`, `arm64/encoder.sn`):

- an address below 16 MiB is `add xd, sp, #hi, lsl #12` then `add xd, xd, #lo` (one instruction
  when either part is 0); ADD (immediate) reads register 31 as SP;
- a load or store keeps the low 12 bits in its own scaled immediate: a slot past the immediate
  costs `add x17, sp, #hi, lsl #12` and `ldr xt, [x17, #lo]`; an unaligned offset below 256 is
  LDUR/STUR; anything larger is MOVZ/MOVK into a scratch register and the register-offset form
  `ldr xt, [sp, x17]` (an address, the extended-register ADD `add xd, sp, xm, uxtx`), both of which
  read register 31 as SP;
- SP itself moves by `sub/add sp, sp, #hi, lsl #12` and `#lo`; each step keeps SP 16-byte aligned,
  and the pages of a large allocation are still probed (`ألحق_طرح_مكدس_بمسبار_ذراع`);
- a copy of an aggregate moves 32 bytes per `ldp/stp q16, q17` and 16 per `ldp/stp d16, d17` or
  `ldr/str q16`, then 8, 4, 2 and 1 bytes through X15. V16..V31 are caller-saved temporaries that
  carry no argument or result in AAPCS64 and Apple's arm64 ABI, and no value of this encoder lives in
  a vector register between instructions (x86-64 copies through XMM0/XMM1 the same way). When only
  one side of a copy lies past the immediates, its address is formed once in X17;
- the callee-saved registers are saved and restored in STP/LDP pairs, from X17 when the save area
  lies past the pairs' 504-byte reach. Windows keeps one STR/LDR per register at `[sp, #n]`, the form
  its unwind codes describe one by one (`object/coff`, which also reads `sub/add sp, sp, #n, lsl #12`
  as an allocation of n * 4096 bytes).

X15, X16 and X17 are the encoder's scratch registers; X18 is never written (Apple reserves it). The
object check `تحقق_أنماط_إطار_ذراع` (`tests/runner/suites/objects.sn`) looks in the arm64-darwin
objects of `tests/{en,ar}/codegen/arm64/large_frame_copies.sn` for `add xd, sp, #hi, lsl #12`, the
Q and D pairs and `stp x19, x20`, and for the absence of two consecutive `add #4095`.

### Register allocation and vector length reads

When no register is free, the linear-scan allocator (`compiler/backend/codegen/register_allocator.sn`,
`خصص_السجلات_مع_انسكاب`) spills whichever of the new interval and the active, unfixed, unbound
intervals it could take over ends last (Poletto and Sarkar, TOPLAS 1999). A short-lived value
therefore does not go to the stack while a long-lived one holds the register.

Both native targets allocate with lifetime holes (`بالمقاطع`): two values whose live positions only
interleave may share a register, so a value read at the top of a loop and again in one arm leaves
its register free elsewhere. Copies are coalesced by hints (`ابن_تلميحات_نقل_تخصيص`), never by
merging values, so every value keeps one location for its whole life (debug information at -O0
still names one place per value):

- a value defined by a move, or by an operation that reads its left operand only in its first
  instruction (x86-64 two-address forms; AArch64 add, subtract, wrapping multiply and the bitwise
  operations, register or immediate, `يقرأ_أولا_ذراع`), first tries its source's register, which
  that source may hold up to this very instruction;
- a block parameter tries its edge argument's register, and an edge argument that no move defines
  tries its parameter's register. A loop's next value (`i + 1`) then lands in the register of the
  value it replaces whenever their lives do not meet, and the back edge's move becomes a self-move,
  which emits nothing;
- a register a call would rather read an argument from is carried back along the moves that build
  that argument, so the value is computed in the argument register instead of being copied there.

A checked multiply, a division, a remainder and a shift read their operands again after writing
the destination on AArch64, so they take no hint. Block layout (fall-through, inverted conditional
branches and jump threading) belongs to each encoder: `شفّر_فرع_مخطط_ذراع` on AArch64 and
`شفّر_فرع_مخطط_إكس` on x86-64, so a conditional branch whose edges carry no moves is never
followed by a jump to the block laid out next. Coalesced edge moves make more edges move-free.

A bounds check loads the whole vector to take its length. When that load has no other use and the
length call follows it, the native selectors read the length through the place
(`تحميلات_للطول_فقط_مسير`, `compiler/msir/msir_analysis.sn`) instead of copying the whole header to
the stack first.

## Target boundary

Target selection is separate from source-language semantics. A resolved target describes the
architecture and platform contracts that native code generation needs:

- architecture;
- operating system and environment;
- data model;
- ABI;
- object format;
- runtime provider;
- register rules;
- executable finalization.

The Native backend is registered for these target families.

| Target | Architecture | ABI | Object format |
| --- | --- | --- | --- |
| `arm64-darwin` | AArch64 | Darwin ARM64 | Mach-O |
| `x86_64-linux` | x86-64 | System V AMD64 | ELF |
| `wasm32-wasi`, `wasm32-browser` | wasm32 | portable SultanC ABI | WebAssembly relocatable object |

The target registry records support maturity; no backend infers it. The LLVM provider covers every
other registered target, and [Targets](../reference/targets.md) lists what each one supports.

## Backend responsibilities

Architecture backends own machine-specific code generation:

1. Instruction selection maps MSIR operations to architecture-level instructions.
2. Allocation constraints describe register classes, clobbers, fixed registers and operand
   requirements.
3. Register allocation and frame lowering assign physical locations and construct the final frame.
4. Encoding produces machine bytes and symbolic relocation requests.

Backends do not decide operating-system policy, object format, runtime selection or target
maturity. Those decisions belong to the target layer.

## ABI and layout

Physical layout and calling convention are distinct concerns. Layout answers questions about size
and alignment, field offsets and the representation of aggregate values. The ABI answers questions
about argument and return placement, call-preserved and call-clobbered registers, stack-call
requirements and architecture or platform calling-convention details. Code generation queries these
owners instead of keeping backend-local copies of their policy.

SultanC keeps its own internal ABI for calls between SultanC functions, std and runtime functions
(`حل_خطة_واجهة_دالة_للهدف`: the target's registered ABI identity, or the portable SultanC ABI on
delegated targets). On the native targets that identity is the platform's register convention
(AAPCS64-Darwin, SysV AMD64), the machine-level realization of SultanC's calling contract on that
architecture. Only declared external functions cross a foreign boundary. They are resolved by
`حل_خطة_واجهة_دالة_خارجية_للهدف` in `compiler/backend/target/target_abi_resolution.sn` and used by
Native and LLVM alike for external declarations, calls and WebAssembly imports.

Each foreign classifier file documents the specification it implements and the mature
implementation it was checked against.

| Targets | Classifier |
|---|---|
| arm64-darwin | `architectures/arm64/systems/macos/abi_rules.sn` (registered ABI) |
| x86_64-linux and delegated x86-64 Unix | `architectures/x86_64/systems/linux/abi_rules.sn` (SysV AMD64) |
| x86_64-windows-msvc | `architectures/x86_64/systems/windows/abi_rules.sn` (Microsoft x64) |
| aarch64 Linux, Android, FreeBSD, Windows | `architectures/arm64/systems/aapcs64/abi_rules.sn` (AAPCS64) |
| riscv64 (lp64d), riscv32 (ilp32) | `architectures/riscv/systems/elf/abi_rules.sn` |
| loongarch64 (lp64d) | `architectures/loongarch/systems/linux/abi_rules.sn` (RISC-V rules, LoongArch parameters) |
| powerpc64le | `architectures/powerpc64/systems/linux/abi_rules.sn` (ELFv2) |
| s390x | `architectures/systemz/systems/linux/abi_rules.sn` |
| mips64el | `architectures/mips64/systems/linux/abi_rules.sn` (n64) |
| sparcv9 | `architectures/sparc64/systems/linux/abi_rules.sn` (float members coerced to floating parts; packed `inreg` parts with single floats) |
| ve | `architectures/ve/systems/linux/abi_rules.sn` |
| every other target | scalars and pointers only; structures are rejected explicitly |

A plan entry carries the register positions, the register part shapes of a value passed in
registers (`شكل_جزء_واجهة`: offset, size, integer or floating class), the extension of narrow
integers, whether the parts form one consecutive block, and whether an indirect argument points to
a caller-owned copy (always true at the foreign boundary). The LLVM provider spells these in IR in
one place (`compiler/backend/provider/llvm/abi_parts.sn`): float, double and iN parts, `[N x T]`
blocks, `zeroext` and `signext`, and copies for indirect arguments. The native backends read the
register positions and keep narrow integers normalized to their type in full registers, which meets
the extension requirement. The target owner also supplies the code-generation baseline that a
platform C ABI depends on (`أساس_توليد_شفرة_للهدف`: RV64GC/lp64d, RV32IMAC/ilp32, LoongArch64
lp64d), which the LLVM target machine applies.

SPARC V9 structures with float members are split as the SPARC V9 ABI requires. Each naturally
aligned float or double is a floating part at its offset and the bytes around them are integer
parts. With a single-precision member the plan marks the parts packed
(`تصنيف_قيمة_واجهة.أجزاء_مرصوصة`), which the LLVM provider spells as `inreg` on each part and on a
multi-part result (checked against the SPARC V9 ABI for the same C declarations). The native
backends pass every indirect aggregate argument as the address of a per-call copy in the outgoing
call area (the AArch64 encoder, the only native target whose C ABI passes structures by address), so
a foreign callee may write it. x86-64 SysV passes large structures by value on the stack.

### Release and drop glue

Release (`release`) of an affine box lowers in every backend to an ordinary call of the std release
provider bound by MSIR (`مزودات_تخصيص_الذاكرة.التحرير`), shared through `نداء_تحرير_مكيف_للهدف` in
`compiler/backend/target/runtime_primitive_query_context.sn`. Releases of other owned values, that
is the drops MSIR lowering schedules and explicit `release`, never reach the backends as such. The
ownership-glue pass (`compiler/msir/lowering/ownership_glue.sn`) rewrites each into the type's drop
glue, whose storage releases are calls of the same provider. See [Safety Flow](safety-flow.md).

### LLVM aggregate copies

The LLVM provider emits fixed-size aggregate copies as `llvm.memcpy.inline`
(`ابن_نسخ_ذاكرة_ثابتة_إل_إل_في_إم`, `compiler/backend/provider/llvm/values.sn`), because plain
`llvm.memcpy` becomes a call of libc `memcpy` above LLVM's inline threshold and SultanC executables
link no C library.

## The LLVM provider

`compiler/backend/provider/llvm` lowers verified MSIR to LLVM IR through the LLVM C API and runs
LLVM's optimization and code-generation pipelines.

The driver passes the `-O` level, so the provider runs the `default<On>` pipeline and the On code
generator of that level, and at `-O0` (the level of a command without `-O`) no pipeline and the
level-0 code generator. At O2 LLVM promotes the allocas, hoists the vector data pointers and lengths
out of loops, removes the bounds checks it can prove, and turns divisions by constants into
multiplies. `--emit=llvm-ir` prints the optimized module before code generation.

With the inliner running, every instruction inside a function that has a subprogram needs a debug
location, because LLVM keeps the callee's locations when a call site has none. Compiler-generated
instructions therefore take an artificial line-0 location in the function's subprogram
(`debuginfo.sn`, `ابدأ_دالة_تصحيح_إل_إل_في_إم`).

At O2 the loop idiom recognizer turns copy and fill loops into `llvm.memcpy` and `llvm.memset`,
which become calls of libc `memcpy` and `memset`, and SultanC executables link no C library. Before
the passes, every defined function gets the `"no-builtins"` attribute (`optimization.sn`,
`علّم_دوال_مستقلة_إل_إل_في_إم`), as a freestanding build requires. After them, each remaining
constant-length `llvm.memcpy` or `llvm.memset` is switched to its `.inline` form
(`ضمن_نسخ_مضمن_إل_إل_في_إم`), which the code generator always expands inline.

The provider reports the kind of output it emitted, object or assembly. An object request for a
target whose declared machine output is assembly (NVPTX, XCore) fails with
`llvm.object-output-unsupported`; assembly is never reported or written as an object.

## Compiler working memory

The compiler releases its working data as it goes (see "Storage reclamation" in
[Safety Flow](safety-flow.md)), but allocation volume is still CPU time and peak memory, so
per-function working data is sized and reused deliberately.

- MSIR verification (`compiler/msir/msir_verifier.sn`) owns one value-definition index for the whole
  program, rebuilt in place per function with a logical length (`فهرس_تعريفات_قيم_مسير.العدد`).
- The x86-64 allocation problem (`compiler/backend/architectures/x86_64/allocation_constraints.sn`)
  builds the target's caller-saved register list once per function. Every call fact shares that
  read-only list, and liveness copies clobbers into its own interval lists. The spill
  scratch-register list is likewise built once per function in `allocated_code.sn`. CFG edge
  de-duplication scans only the current block's edges.
- The linear-scan worklists (`compiler/backend/codegen/register_allocator.sn`, `جدول_تخصيص_خطي`) are
  compressed arrays (offset plus flat) filled by a stable counting sort, the layout LLVM's
  linear-scan allocators use for start-ordered interval lists. Iteration order is the order of the
  start positions.
- MSIR lowering scope exits (`اقصر_محليات_حالة_خفض`, `compiler/msir/lowering/msir_context.sn`) make
  one private prefix copy of the locals table, and none when the table is already private and no
  longer than the prefix.

## Object emission

The object layer serializes already-selected machine code and data. It owns sections, symbols,
relocation encoding, object-format metadata, and Mach-O, ELF or WebAssembly serialization.
Architecture encoders emit relocation intent and the object writer maps that intent to the
format-specific relocation. For mutable globals, the shared native-output model provides
initialized bytes, alignment and the canonical global identity, and the Mach-O and ELF writers place
the data and create the required symbols without a second global model.

### ARM64 and Mach-O

The ARM64 path lowers symbolic addresses through ARM64 address materialization and Mach-O
relocations. Writable global data is emitted through the Mach-O data-section path and stays separate
from executable text.

### x86-64 and ELF

The x86-64 path distinguishes call relocations from ordinary PC-relative address materialization.
Calls use the PLT-oriented relocation path when required, and data and function addresses use
PC-relative address relocations. Writable global data is emitted in ELF data sections and resolved
into writable executable mappings by finalization.

LLVM at O2 folds a GOT load into its use (`sub rcx, [rip + foo@GOTPCREL]`) for symbols without
`dso_local`. The internal linker accepts `R_X86_64_REX_GOTPCRELX` and `R_X86_64_GOTPCRELX` on MOV and
on the ALU and TEST forms (`object_ingest.sn`). An executable link relaxes MOV to LEA and the ALU
forms to `binop $foo, %reg`, as GNU ld's `elf_x86_64_convert_load_reloc` does (`final_image.sn`). The
ALU rewrite uses opcode 81 /n or F7 /0, moves the register from ModRM.reg to ModRM.rm and REX.R to
REX.B, and takes the symbol's address as the immediate when it fits. A shared library rejects the ALU
forms.

### wasm32 and WebAssembly

WebAssembly has typed locals and structured control instead of registers and jumps, so
`compiler/backend/architectures/wasm32/` replaces the selection, allocation and encoding stages with
one lowering. Every MSIR value owns a local: a scalar, or the i32 address of aggregate storage in a
shadow-stack frame. The CFG is structured over the dominator tree (`control_flow.sn`): loop headers
become `loop` and merge nodes `block`, after Ramsey's "Beyond Relooper", and irreducible CFGs are
rejected. Calls follow the portable SultanC ABI plan from the target ABI owner.

One local per value makes most of a selected body local traffic, so each finished function goes
through `local_optimizer.sn`, the job of Binaryen's coalesce-locals and simplify-locals and of LLVM's
WebAssembly register coloring and stackification:

1. A local written once by `const; local.set` and not live at entry is replaced by the constant
   wherever it is read.
2. Liveness over the function's control-flow graph gives the locals that interfere. A copy does not
   make its two locals interfere, and the locals live at entry interfere with each other (entry is
   where parameters and the zero of every other local are defined). Locals of one type that never
   interfere share one local, the two sides of a copy first, and a copy within one local is deleted.
3. `local.set x; local.get x` keeps the value on the operand stack (`local.tee x` when x is read again),
   and a write nothing reads becomes nothing (`local.tee`) or `drop` (`local.set`).

Every other instruction is kept byte for byte, so relocations, origin ranges and value locations move
with their instruction. A body with an instruction the pass does not decode is left unchanged. On the
compiler itself (the bootstrap seed) the pass removes 95% of the locals and 20% of the instructions.

Relocatable fields are 5-byte LEB128 slots recorded as relocation intent (`encoded_code.sn`).
`compiler/backend/object/wasm/wasm_object.sn` maps them to the tool-conventions relocations, symbols
and segments of a relocatable WebAssembly object, which SultanC's WebAssembly linker
(`compiler/link/wasm/linker.sn`) links into the final module. Storage services are the std
allocation providers bound in MSIR, and the WASI `_start` passes the entry's status to the std
process-exit provider. No C runtime is involved, and the LLVM provider follows the same contracts.

Debug information follows the same owners as the other native paths. The selector records the source
origin of every MSIR instruction's byte range and the local of every MSIR value (`encoded_code.sn`).
`native_output.sn` turns them into the machine debug context: line ranges, and value locations as the
`محلي_ويب_أسمبلي` kind of `backend/codegen/debug/model.sn`, serialized as `DW_OP_WASM_location`. The
shared DWARF producer builds the sections, and `wasm_object.sn` writes them as `.debug_*` custom
sections with section symbols and `reloc..debug_*` relocations: `R_WASM_FUNCTION_OFFSET_I32` for code
addresses (CODE-section offsets), `R_WASM_MEMORY_ADDR_I32` for data and `R_WASM_SECTION_OFFSET_I32`
between sections. No `.debug_frame` is written.

Shared modules (`--emit=shared`, WebAssembly DynamicLinking.md) need position-independent code. The
driver passes that fact to both backends (`compiler_driver.sn`, `مخرج_مستقل_الموضع_لربط`, and the
LLVM PIC relocation model). The native selector then addresses data and functions as
`global.get <base>; i32.const <offset>; i32.add` (`encoded_code.sn`, `قاعدة_موضعية`), and
`wasm_object.sn` turns each pair into `R_WASM_GLOBAL_INDEX_LEB` against `__memory_base`,
`__table_base` or the symbol's `GOT.mem` import, plus `R_WASM_MEMORY_ADDR_REL_SLEB` or
`R_WASM_TABLE_INDEX_REL_SLEB`. The WebAssembly linker (`link/wasm/linker.sn`) owns everything else:
the `dylink.0` section, GOT entries, the imported memory, table and bases, runtime data fixups in
`__wasm_apply_data_relocs`, and exports. Shared-module inputs are read by
`link/wasm/dynamic_ingest.sn`.

## Runtime calls

Runtime primitives are identified independently of their platform implementation. The target runtime
provider maps those identities to the implementation available for the selected target. This keeps
system services, memory operations, networking, synchronization and other runtime mechanisms out of
frontend semantics and out of bootstrap C.

## Interpreter

The interpreter executes verified MSIR. It shares the semantic program model of native code
generation and does not become an alternate parser, type or safety implementation. Host interaction
goes through the interpreter's runtime and host adapters, so platform-specific operating-system
behavior stays behind them and out of the MSIR operation dispatcher. See [Interpreter](interpreter.md).

## Extension rule

A new backend or execution engine begins at verified MSIR. It may provide its own instruction
selection or execution mechanism, but it consumes the same semantic decisions, type identities,
runtime contracts and verified control-flow model as the existing consumers.

## Not implemented

Variadic foreign calls and C function pointers called from SultanC have no syntax and are not
implemented.

## See also

- [Compiler Architecture](compiler-architecture.md)
- [Safety Flow](safety-flow.md)
- [Interpreter](interpreter.md)
- [Targets](../reference/targets.md)
- [Type System](../reference/type-system.md)
