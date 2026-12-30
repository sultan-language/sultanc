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
compile-time evaluation   (reference/comptime.md)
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
global dead code elimination
  |
  v
runtime checks
  |
  v
LLVM form: getelementptr, load, store, insertvalue, extractvalue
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

One MSIR optimization pipeline (`compiler/sultanc_msir_transform/src/pass_builder_pipelines.sn`) runs on lowered MSIR
before the canonical verification, for every request that produces code: `run`, and Native and LLVM
code generation. `check` optimizes nothing, since compile-time evaluation is the type checker's. Its level is the command's `-O` (`مستوى_تحسين_مسير_من_طلب`,
`compiler/sultanc_interface/src/compiler_driver.sn`); a command without `-O` is `-O0`, so nothing is optimized by
default:

| `-O` | `مستوى_تحسين_مسير` | Passes |
|---|---|---|
| `-O0`, none | `بلا` | none; capture-free closures still get their static environment, named locals stay in their frame slots, every call stays a call |
| `-O1` | `منخفض` | state machines, scalar promotion, control-flow simplification, a second promotion, static environments; no inlining |
| `-O2` | `افتراضي` | `-O1` plus the inlining of small functions (3 rounds, and into themselves) and loop vectorization |
| `-O3` | `عال` | `-O2` with 6 inlining rounds, so deeper chains of small calls are inlined |

LLVM takes the same level for its own `default<On>` pass pipeline and its code generator
(`compiler/sultanc_codegen_llvm/src/back/optimization.sn`, `target.sn`); at `-O0` it runs no pass. The
Native backend keeps every source variable readable at `-O0` (`متغيرات_كاملة_لمستوى`). The
compiler builds itself at an explicit `-O2`, so its bytes, the seed and the self-host fixpoint do
not depend on the default.

### Global dead code elimination

The functions, globals, static closure environments and `dyn` tables that nothing the output keeps
reaches are erased before the program is first verified, and again after the pipeline's inlining
above `-O0`
(`compiler/sultanc_msir_transform/src/interprocedural/global_dead_code_elimination.sn`). It follows LLVM's
GlobalDCE (`llvm/lib/Transforms/IPO/GlobalDCE.cpp`), which LLVM also runs after its inliner
(`llvm/lib/Passes/PassBuilderPipelines.cpp`). The tables are LLVM's vtables, and a static
environment is a global the program defines for a closure that captures nothing:

- The roots are the entry and the functions the program's facts name: the process exit, the
  allocation providers and counters, the runtime-check and stack-overflow reports, the task context
  switch, the caller-context capture, the interpreter's frame query and the module initializer.
- An object, a shared library, a relocatable object and a target module also keep the definitions of
  the root module's package, reached or not: its functions and globals, and the non-`static` ones of
  the `.c` files it imports. The standard library's functions, other packages', those of an imported
  header and every instance of a generic function are LLVM's discardable definitions
  (`isDiscardableIfUnused`): the output holds them only when something it keeps uses them.
- A live function makes live what it calls, the function constants it holds, the closures it builds
  with their destructors and, for a closure that captures nothing, its static environment, the
  globals it addresses, and the tables of the `dyn` values it makes.
- A live global makes live the functions its initializer names; a live table its drop function and
  its methods; a live static environment its function and destructor.
- Everything else is erased. Functions, globals and tables are referred to by position, so those
  after an erased one are renumbered. Their Value and Block IDs, every call, constant, closure, kernel
  selector, global place and `dyn` construction that names them, the program's facts and the debug
  contract are rewritten. The data identities of static environments and tables follow from the
  counts.

The test harness becomes the entry before the first erasure, so that the erasure keeps what it runs.
The target's facts (`size_of`, `align_of`, `field_count`, `constructor_count`) are folded in every
function before the first erasure (`compiler/sultanc_interface/src/session/target_folding.sn`), so a size the target cannot
answer is reported wherever it is written, reached or not. Every backend and the interpreter then
compile everything they receive, so a target never has to compile a library function the program does
not use. `check` of a library, which has no entry and no output, keeps everything.

## MSIR text form

`sultanc --emit=msir foo.sn` writes the optimized program to `foo.msir` (`-o` names another file,
`-o -` writes to stdout). The text follows LLVM IR:

- **Two spellings, one IR.** `--msir-lang=en` (the default) writes the text in English,
  `--msir-lang=ar` in Arabic: `%2 = add i64 %0, 1` is `%2 = جمع ص64 %0, 1`, `define` is `عرف`,
  `!msir.local` is `!مسير.محلي`. The words are one table, both ways
  (`compiler/sultanc_middle/src/msir/assembly_vocabulary.sn`), translated by their
  dot-separated segments: `iN` is `صN` (SultanC's own name for the type), `tN` is `نN` (a named
  type), numbers stay, strings are data and are never translated, and `llvm`
  keeps its spelling. The writer writes English and the driver respells it; the lexer reads every
  word as its English spelling, so the parser, and everything after it, sees one language. A file
  read and written again in its language gives the same bytes.

- **Types** are MSIR's own (`compiler/sultanc_middle/src/msir/type.sn`), each held once in
  the module's type context (`برنامج_مسير.الأنواع`, filled by
  `compiler/sultanc_abi/src/layout/code_generation_types.sn`): `iN` (signless), `float`, `double`, `ptr`, a
  record as an identified structure `%t17 = type { i64, ptr }` (a record of std.simd as a vector
  `<4 x float>`), a tuple as a literal structure `{ i64, i1 }`, text, a vector, a slice and
  `&string` as their header `{ ptr, i64, i64 }`, a `dyn` reference as `{ ptr, ptr }`, and an enum,
  an option or a result as its bytes, an array of integers as wide as its alignment (`[2 x i64]`).
  Only a type without a layout (a type parameter, a `dyn` type) is `%t20 = type opaque ; dyn`.
- **DataLayout.** The module starts with `target datalayout = "e-p:64:64-..."` and
  `target triple = "..."` (`compiler/sultanc_middle/src/msir/data_layout.sn`, from the
  target). The DataLayout gives each type's size, alignment and member offsets
  (`حجم_نوع_مسير`, `محاذاة_نوع_مسير`, `تخطيط_بنية_نوع_مسير`, as LLVM's `getTypeAllocSize`,
  `getABITypeAlign` and `StructLayout`), and they are the ones `compiler/sultanc_abi/src/layout` gives: every
  scalar aligned to its size, members in order, an enum's tag at 0 and its payload after it. The
  type context keeps each type's size and alignment once its types are known
  (`احفظ_أحجام_أنواع_مسير`).
- **The consumers read MSIR's layout.** The native selectors (x86-64, AArch64, wasm32), native
  data output and the LLVM provider get every size, alignment and offset from the module's type context and DataLayout
  (`compiler/sultanc_abi/src/layout/code_generation_layout.sn`: `تخطيط_نوع_مصدر_مسير`,
  `تخطيط_منشئ_نوع_مصدر_مسير`), through the backend query context, which carries them
  (`سياق_استعلام_اختيار_خلفية`). The kind of layout (a record, a tuple, an enum, a pointer) is the
  Type's; its numbers are MSIR's. Before the switch, the two layouts were compared for every Type of
  the compiler on x86_64-linux, arm64-darwin, aarch64-linux-gnu and wasm32-wasi (23,117 Types on
  x86-64, 9,255 constructor layouts): 0 differences. The LLVM provider builds its LLVM types from
  the MSIR types: `%tN` identified structures for records, literal structures for tuples and
  headers, `[N x iA]` for enums, `<N x T>` for records of std.simd, keeping the layout's bytes
  should LLVM ever lay one out otherwise. `compiler/sultanc_abi/src/layout` stays for the ABI classifiers,
  object and debug output and compile-time evaluation.
- **Signedness lives in operations**, never in types: `icmp slt`/`icmp ult` (the predicates are
  `عملية_مقارنة_صحيح`, with `مقارنة_صحيح_موقعة`, `مقارنة_صحيح_بإشارة`, `عكس_مقارنة_صحيح`,
  `تبديل_مقارنة_صحيح` as LLVM's `CmpInst` helpers), `sdiv`/`udiv`, `sext`/`zext`, `fptosi`/`fptoui`.
- **Values and blocks are numbered as LLVM's slot tracker numbers them**: inside each function, in
  order, the parameters (`%0`, `%1`), then each block and its phis and results; the entry block takes
  its number without a label (`define i64 @1() {` then `%1 = call i64 @0(i64 20)`), every
  other block is written `3:` after an empty line and named `label %3`. The writer numbers them as
  it writes (`هيئ_كاتب_دالة_نص_مسير`); the numbers are the text's, not the IR's value positions. A
  function is named by its identity, `@N`, which is its symbol, as LLVM names a function by its
  symbol; its source name is debug metadata, as LLVM keeps it in a `DISubprogram`. An external
  function and an external global are written by their symbols too (`declare i64 @"write"(...)`,
  `@"environ" = external global ptr`), quoted so that both spellings keep a symbol as written; a
  symbol written again (another call shape of a variadic function) takes `.1`, `.2`, as LLVM makes a
  clashing name unique, with the symbol itself in `!msir.name`. A global of which only the address is
  taken (`!msir.address_only`) may name a symbol that a function or another global declares. A global the module defines stays
  `@global.N`. A `define` line
  carries no metadata: each function's source facts are debug metadata at the end of the module
  (below).
- **Constants are operands** (`دالة_مسير.الثوابت`): a value is a parameter, a block parameter, an
  instruction result or a constant. A constant has no number: it is written where it is used, its
  type before it (`add i64 %4, 7`), and the reader keeps one constant per literal and source type in
  a function, as LLVM uniques its constants. A call through a constant says so
  (`call i64 ptr @4(...)`). The interpreter gives
  a block's constants their values when the block is first entered in an activation (a scalar
  constant keeps its slot for the rest of it; text is made again on each entry, since the program
  may move it), and the native selectors materialize them at the start of each block that uses
  them, wasm32 into one local per constant (its blocks are emitted as a tree, so a terminator may
  follow another block's code); the object writers keep one read-only object per (function,
  constant) (`أضف_بيانات_ثابتة_كائن`).
- **Places are addresses**: `alloca`, `getelementptr`, `load`, `store`; a place operand is `ptr`.
  Every program a consumer sees is in the LLVM form (below).
- **Block parameters are written as phis** (`%2 = phi i64 [ %9, %4 ], [ 0, %1 ]`) and edges as
  `br label %2`; the entry block comes first. As in LLVM, a phi has one value per predecessor: a
  conditional branch never enters one block twice with different arguments. The builder
  (`اختم_بفرع_شرطي_مسير`) routes such edges through a block of their own each, jump threading keeps an edge unthreaded rather than make such a pair (SimplifyCFG's
  `CanPropagatePredecessorsForPHIs`), and the verifier rejects one.
- **Tuples are literal structures** (`{ i64, i1 }`), written where they are used; records are
  identified structures (`%t17 = type { i64, ptr }`).
- **Checked add, subtract and multiply of 64 bits or fewer are LLVM's overflow intrinsics**
  (`%p = call { i64, i1 } @llvm.sadd.with.overflow.i64(i64 %a, i64 %b)`, `extractvalue` and a branch
  on the bit; below).
- **MSIR operations LLVM has no instruction for** are intrinsic calls: checked arithmetic that traps
  (division, shifts, 128-bit arithmetic: `call i64 @msir.ushl.checked(i64 %a, i64 %b)`),
  `@msir.closure`, `@msir.box`, `@msir.primitive.*` (the runtime primitives), and the ownership
  markers `@msir.storage.live`, `@msir.initialize`, `@msir.move`, `@msir.drop`, which drop
  elaboration replaces before any consumer other than the ownership check sees the program.
- **Facts LLVM keeps as metadata** are metadata attachments: `!msir.local` (a local's symbol),
  `!msir.mutable`, `!msir.library`, `!msir.name`, `!msir.address_only`.
- **Checked arithmetic says its signedness**: `@msir.sadd.checked` / `@msir.uadd.checked` (and
  `sub`, `mul`, and `shl`: `@msir.sshl.checked` / `@msir.ushl.checked`, LLVM's `shl nsw` / `shl nuw`
  with a trap), as LLVM's `sadd.with.overflow` / `uadd.with.overflow`; codegen chooses from the
  source type, and before the LLVM form the verifier rejects a mismatch.
- **Values are typed by MSIR types.** Each value (`قيمة_مسير`) has its MSIR type, `النوع`, a
  position in the module's type context, signless (u64 and i64 are both `i64`), as LLVM's
  `Value::getType()`; its source Type, `المصدر`, is debug metadata only, for the debug
  information and the source-level facts that need it (ownership and drop glue before the LLVM
  form, a runtime primitive's element type, a declared external function's ABI). The LLVM form's
  pass lays every value out (`أعد_أنواع_قيم_مسير`), and each later pass that adds values types them
  (`ضع_أنواع_قيم_مسير`: after each pipeline pass, the 128-bit legalization, the longhand overflow
  tests and the reader). The verifier holds each value to the MSIR type of its source Type, checks
  operand and result types by MSIR type, and no longer checks an operation's signedness against
  its operands' in the LLVM form: signedness lives in the operations only (sdiv/udiv, slt/ult,
  sext/zext, fptosi/fptoui, the signed and unsigned checks, `حساب_صحيح_يقرأ_بإشارة`). The text
  writes each value's MSIR type. The consumers read a value's MSIR type (`نوع_مسير_لقيمة_مسير`,
  `بتات_صحيح_قيمة_مسير`, `بتات_عائم_قيمة_مسير`, `قيمة_مؤشر_مسير`) and its source Type only through
  `نوع_مصدر_قيمة_مسير`. The consumers legalize narrow integers as LLVM's backends do
  (SIGN_EXTEND_INREG, ZERO_EXTEND_INREG): a register's or a local's bits above a narrow value's
  width carry nothing, a narrow integer is loaded zero-extended, and each operation whose result
  depends on those bits extends its operands as it reads them, signed or not as the operation
  says. On x86-64 the operations do it at their width (division, the checks); on AArch64 the
  selector extends the operand into a new register first (`وسع_معامل_ضيق_ذراع`: checked
  arithmetic, division and division by a constant, shifts, compares, the bit primitives,
  integer-to-float, a switch's discriminant with its tags as the width's patterns); on wasm32 the
  operand's i32 local is extended in place (`نسق_محلي_ضيق_ويب_أسمبلي`), and the classifier holds
  values by their MSIR types. The LLVM provider builds its scalar types from MSIR types too,
  and a 32-bit switch takes a jump table whatever its signedness (the table reads the low 32
  bits).

### The LLVM form

Lowering writes memory and aggregates as structured operations (a field's or an element's place, a
record built from its members, an enum built from a constructor and read by tag and payload, a
vector literal, and the conversions between a reference, a place and a pointer), because the
ownership check (`compiler/sultanc_ssf/`) and drop elaboration name which field
or payload of which local is moved, borrowed or read. Once they ran, the first step of the MSIR
pipeline, at every level (`compiler/sultanc_msir_transform/src/lowering/llvm_form.sn`,
`حول_برنامج_إلى_صورة_إل_إل_في_إم_مسير`), rewrites them into the instructions LLVM has, laid out
by the module's DataLayout (`data_layout.sn`), as an LLVM front end's code generation ends in
LLVM IR:

| Structured operation | LLVM form |
|---|---|
| a field's place | `getelementptr %T, ptr %p, i64 0, i32 K` |
| an element of a vector, a slice or text | the data pointer (`getelementptr { ptr, i64, i64 }, ptr %h, i64 0, i32 0`, `load ptr`), then `getelementptr E, ptr %data, i64 %i` |
| an element a raw pointer addresses | `getelementptr E, ptr %p, i64 %i` |
| an element of a header value | `extractvalue` of its data pointer, the element's `getelementptr`, `load` |
| a record or a tuple from its members | `insertvalue %T poison, ...`, then `insertvalue %T %agg, ...` per member |
| a record of std.simd from its lanes | `insertelement <4 x float> poison, ...`, then one per lane |
| a lane of a record of std.simd | `extractelement <4 x float> %v, i32 K`; its place `getelementptr float, ptr %v, i64 K` |
| an enum value | an `alloca` slot of the enum, its tag stored at offset 0 (`store i8 2, ptr %e`), each payload at its offset (`getelementptr i8, ptr %e, i64 8`), then `load` |
| an enum's tag (a u32) | `load iN` at offset 0 (N from the constructor count: 8, 16, 32 or 64), then `zext`/`trunc` to `i32` |
| an enum's payload | `load` at the payload's offset |
| a vector literal | its header slot zeroed, one exact `@msir.primitive.reserve`, one `@msir.primitive.append` per element, `load` |
| a reference, a place, a box and a pointer converted | nothing: each use of the converted value uses the address |
| a raw pointer's address as an integer, and back | `ptrtoint ptr %p to i64`, `inttoptr i64 %a to ptr`; a reference or a box taken as a raw pointer and then as its address is `ptrtoint` of the reference itself, which the verifier accepts in this form, as `ptrtoint` reads any `ptr` |

An enum's tag and payloads are read from the place the value was loaded from in the same block when
nothing was written since. A value another block reads (a match reads its scrutinee in each arm's
block) is stored once, right after its definition, to a slot of its own that every such read
reads, as LLVM's `DemoteRegToStack` puts a value in memory: the definition dominates each use and
nothing else writes the slot (`قيم_تعداد_بين_الكتل_صورة`, `خزن_قيمة_تعداد_صورة`). Any other read
stores the value to a slot first. An enum the very next instruction stores to a local's slot is
built in that slot, as an aggregate is built in its destination place, and that store is gone
(`وجهة_بناء_تعداد_صورة`). An enum block parameter other blocks read, every use of which reads its
tag or payload, is demoted as LLVM's `DemotePHIToStack` demotes a PHI: each predecessor stores its
incoming value to one slot right before its terminator, the edge argument and the parameter go, and
the reads read the slot, so an incoming enum built right before the terminator is built in the slot
itself (`اخفض_معاملات_تعداد_إلى_خانات_صورة`; not a parameter a source variable is bound to, nor a
block a predecessor reaches by more than one edge). An enum loaded through a shared-reference
parameter (`&T`, also when read back from the parameter's own slot, which nothing else uses and one
store writes) is read where it is in every block, a match on the place `*s` copying nothing: the
caller holds the borrow for the whole call, so nothing writes the referent (in LLVM's terms, the
parameter is `noalias readonly`; `معاملات_مراجع_مشتركة_صورة`). An enum is laid out as
`compiler/sultanc_abi/src/layout` lays it out: the tag at 0, as wide as the constructor count needs, the
payload area at the next offset the payloads' alignment allows, each constructor's payloads laid
out as a structure's members there (`تخطيط_تعداد_مسير`, `إزاحة_حمولة_تعداد_مسير`). Every offset
a `getelementptr` names comes from the DataLayout (`إزاحة_عنوان_عنصر_في_نوع_مسير`: a structure's
index must be a constant in range, an array's or a vector's a constant or a value). A
same-width reinterpretation of a 64-bit integer (an `int` as a `nat`) is `bitcast i64 %x to i64`,
which LLVM's IRBuilder never builds (CreateCast returns the value itself when the types match): the
value itself, its uses and debug variables moved to it, after the optimization pipeline (whose
folds take an operation's Type from its operands'; `أزل_تحويلات_بالعرض_نفسه_مسير`, which the
driver runs right after it). It stays where its readers hold their
operands to the source Types (a primitive's typing, a kernel call's memory contract and everything
its proof is computed from, arithmetic, a terminator), for a constant, and below 64 bits, where the native targets keep a
narrow value normalized by its sign (`تحويلات_مزالة_صورة`).

A value keeps a source Type until values are typed by MSIR types, and every address is a pointer
(`compiler/sultanc_middle/src/msir/address_type.sn`): an `alloca`, a global's address and a
`getelementptr` have the Type `*T` of the T they address (MSIR types it `ptr`), and a reference, a
box or a raw pointer used as an address keeps its own. So a conversion between them has nothing
left to do and is gone: the pass replaces each use of the converted value with the address, and
renumbers the function's values densely (debug bindings follow). What an address holds is its
pointer's pointee (`نوع_مشار_مسير`): the `alloca`'s slot, the vector a primitive appends to. A
load or a store names the type it reads or writes. In the LLVM form two pointers to one Type are one
value type for the verifier (`نوعا_قيمة_صورة_متكافئان`), as LLVM types both `ptr`.

The module records that it is in this form (`برنامج_مسير.صورة_إل_إل_في_إم`), and the verifier then
rejects every structured operation (`عملية_مهيكلة_مسير`, reason
`msir.structured-operation-in-llvm-form`), checks each `getelementptr`'s indices against its
type's layout and each `insertvalue`/`extractvalue` index against the structure's members, and
takes any value as an address (LLVM has no read-only places and no place/value split). Its proofs
of a call's memory ranges and of a kernel call's operation read the LLVM form too (an address as the
reference and the pointer, an enum without payloads as a slot whose one store is its tag). The
ownership markers, closures, boxes, `dyn` references and the runtime primitives stay.

The driver runs the pass right before the pipeline (it registers the pointer Types), and every pass
of the pipeline, the text form and every consumer see only this form, the interpreter included: `run`
executes it after the pipeline at the requested level ([Interpreter](interpreter.md)). The x86-64, AArch64 and
wasm32 selectors and the LLVM provider select `getelementptr` as the base plus the DataLayout's
offsets and `insertvalue` as the aggregate's bytes plus the member's store, and size an `alloca`
and a primitive's vector place by what the address holds. The 128-bit expansion joins a value's
words with two `insertvalue`s, and `extractvalue` reads its words.

The native backends copy a composite value only when something can tell the copy from the original
(`compiler/sultanc_msir_dataflow/src/memory_copy_optimizer.sn`). A load that nothing writes over
before its last use stands for the place itself, and an `insertvalue` whose aggregate is another
`insertvalue` nothing else uses builds in that aggregate's storage. Above `-O0`, a local place and
the value stored to it are one storage in three cases, none of which holds for a place whose address
escapes:

- The place is written by that one store, before every read, and the value does not change either:
  the place is the value's storage.
- Nothing reads or writes the place between the instruction that builds the value and the store: the
  value is built in the place, a call's result included.
- Every return returns the whole place: it is the caller's result storage.

### Reading MSIR text

`sultanc foo.msir` (and `sultanc run foo.msir`, `--emit=msir foo.msir`) reads a file `--emit=msir`
wrote (`compiler/sultanc_interface/src/msir/msir_lexer.sn`, `msir_parser.sn`, as LLVM's LLLexer and
LLParser), verifies it as lowering's program is verified, and gives it to the interpreter or to
code generation. A malformed file stops at `FILE:LINE:COLUMN: error: ...`. What the reader needs
besides the code is written as metadata:

- the source types (`!msir.type.N`, `!msir.named.S`, `!msir.instance.N`,
  `!msir.type_parameter.S`), as LLVM's debug-info metadata keeps source types beside the IR's, and
  each function's source facts, `!msir.function.N = !{!"name", i64 R, !{captures}, !{values},
  !{constants}}` (`ألحق_بيانات_دالة_وصفية`): its source name (empty: none), its result's source
  type + 1 (0: none), its capture types, the source
  type of each numbered value in the order of its number, and for each constant in the order it is
  written its source type + 1, or 0 for a `getelementptr`'s constant index into an array (`i64 8`:
  MSIR tells a constant index from an index that is a value, which its proofs rely on, and LLVM's
  text does not; a constant index into a structure is `i32`). They come after the functions, as
  LLVM's metadata does; the reader takes them in a first pass (`عقد_الدوال_الوصفية`);
- the program facts: trait tables, static environments, upcasts, kernel sources, runtime check
  sites, allocation counters, calling conventions, and the method count of each `dyn` trait
  (`!msir.dynamic_interfaces`, an IR fact the verifier checks table entries against).

The reader numbers each function's values and blocks as the writer did, in a first pass over its
body (`رقم_جسم_دالة`), and works out every value's MSIR type from the instruction text, as LLParser
does (`أجل_نوع_ناتج`, `حل_أنواع_القيم`): a parameter's, a phi's, a load's or a call's written type,
an operation's operand type, the type after `to`, `ptr` for an address, `i1` for a comparison, a
member of the aggregate's type for `extractvalue`, and a constant's type written before it. A
constant's kind comes from its literal and its source type (signed, unsigned or 128-bit for an
integer, `حل_الثوابت`). The verifier then holds each value's MSIR type to its source type's.
Reading a file and writing it again gives the same text (the CLI suite checks it); a function's
source name comes back from its debug metadata into the debug data. The text is the LLVM form only:
the reader marks the module so, and reads each `getelementptr`'s source element type into the
module's types once they are read (`حل_أنواع_العناوين`). `alloca T` writes what the slot holds;
a lane of a record of std.simd is written `extractelement`/`insertelement`. The structured
operations have no text: the writer never sees one, and the reader takes no `@msir.*` call for a
place, a conversion, an enum or an aggregate.

## Verification boundary

The driver applies the boundary once (`compiler/sultanc_interface/src/compiler_driver.sn`, `تحقق_برنامج_مسير`
right after lowering). `check`, the interpreter, and Native and LLVM code generation for objects,
executables, shared libraries, relocatable objects and target modules all consume only a program
that the canonical verifier accepted. There is no backend-specific verifier.

Several rules follow from sharing one verifier between consumers.

- A constructor pattern of a single-constructor type emits no tag test
  (`compiler/sultanc_msir_build/src/statements/pattern.sn`). The test would be always true, and its failure edge
  targets the arm body itself for an irrefutable arm, so payload bindings would not dominate
  their uses.
- A raw kernel call without an attested operation contract is valid but untrusted MSIR. Compiled
  code executes it as written and the interpreter refuses it at the call. Only a contracted call
  must carry exactly one proven memory descriptor per pointer operand
  (`compiler/sultanc_msir_transform/src/validate/verifier.sn`), so programs that build `execve` argv and envp arrays verify.
- No compiler primitive exposes facts of the compiling toolchain. The libLLVM that the running
  compiler uses is discovered by the LLVM provider (`compiler/sultanc_codegen_llvm/src/back/toolchain.sn`)
  and recorded by the driver in the link plan together with the compiler's registered host
  target. The link applies it only to outputs for that host target
  (`compiler/sultanc_link/src/dependency/llvm.sn`).
- Which functions an output defines is decided in MSIR, before any backend: the program of an
  executable holds only what its entry and roots reach (Global dead code elimination, above);
  objects, shared libraries, relocatable objects and target modules also keep the definitions of the
  root module's package.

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

A mutable module-level vector owns its storage, so it starts empty and one routine gives it its elements before the
program's first statement (in an object without an entry, when the loader runs the object's initializers). When its
constant is longer than 64 bytes and its elements are integers of up to 64 bits, the constant is a read-only global of
its own and the routine copies it in one block; a shorter one is built element by element
(`أصدر_تهيئة_عوام_مملوكة_مسير`, `compiler/sultanc_interface/src/msir/module_builder.sn`). The MSIR verifier admits
nothing else in that routine.

Every top-level value whose initializer is not a literal is evaluated once, when the program is analyzed
(`compiler/sultanc_const_eval/src/sites.sn`), and its result is what the later stages read. A record, a tuple or an
enum value is the constant `ثابت_مسير.تجميع` (`compiler/sultanc_middle/src/msir/constants.sn`): the constructor's
ordinal and the members in order. A function is the constant `ثابت_مسير.قيمة_دالة`: the address of its static
environment. The address of a global (external data whose link name is `"symbol[]"`) is the constant
`ثابت_مسير.عنوان_عام`, written `address @global.N`, which the linker fills in. All three are valid only as a global's
initializer. A read of an immutable value builds what it reads, and
only that: `origin.x` is a number, `square.sides` a vector, `step` a closure that captures nothing
(`compiler/sultanc_msir_build/src/expressions/constant_value.sn`).

A reference to an immutable top-level value refers to storage that lasts as long as the program: the first `&origin`,
or the first reference to one of its members, makes one read-only global that every other reference uses
(`مكان_ساكن_لثابت_وحدة_خفض`, `compiler/sultanc_msir_build/src/expressions/expression.sn`). The simplifier reads such a
global back as its constant where the member is known
(`compiler/sultanc_msir_transform/src/instruction_combining/match_and_simplify.sn`).

A mutable record or enum value that owns text or vectors starts with them empty, and the routine above gives it its
whole value.

### Dynamic dispatch

A `dyn` value (`&dyn Tr`, `&mutable dyn Tr`, `box dyn Tr`; [Traits](../reference/traits.md#dynamic-dispatch))
is two pointer words: word 0 is the address of the value (for a box, the box), word 1 the address of the
table of the value's type for the trait reference. The program keeps its tables
(`برنامج_مسير.جداول_السمات`, `جدول_سمة_مسير` in `compiler/sultanc_middle/src/msir/module.sn`), one per trait reference
(the trait, its type arguments, then the associated types the `dyn` type gives) and concrete type, each
made the first time lowering converts a value to such a `dyn` type (`جدول_سمة_للخفض`,
`compiler/sultanc_msir_build/src/expressions/expression.sn`). A table is read-only data of pointer-sized words:

| Word | Holds |
|---|---|
| 0 | the drop function: the drop glue of `box C`, which drops the value and frees the box |
| 1 | the size of `C` in bytes |
| 2 | the alignment of `C` in bytes |
| 3 and on | one function per method of the trait's dynamic interface, in its order: the supertraits first (the most distant first), each trait's methods in declaration order, every method stated `where Self: Sized` left out (`compiler/sultanc_trait_selection/src/solver/dynamic_dispatch.sn`) |

Each method word holds the function a call of the method at `Self` := `C` stands for: the impl's method,
or the trait's default body instantiated at `C`. The type checker records those calls where the value is
made, so the instantiation of templates makes each one, and lowering fills the words once every instance
is lowered (`املأ_جداول_السمات_مسير`, `compiler/sultanc_interface/src/msir/module_builder.sn`); the ownership glue fills word 0
(`compiler/sultanc_msir_transform/src/lowering/ownership_glue.sn`). The tables are data objects named as globals after the static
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
provider emits `sultanc_dyn_table_N` globals. The interpreter keeps a `dyn` value as the pair
(data, table position) and calls the function the program's table holds, giving a box's data to a method
as a reference to its contents. DWARF and LLVM debug information describe a `dyn` value as its two words.

### Upcasting

An upcast (`&dyn Sub` as `&dyn Super`, [Traits](../reference/traits.md#upcasting)) needs the table of
`Super` for the value's type, which only the value's table knows. The program records each upcast it
makes (`برنامج_مسير.طلبات_الرفع_الديناميكي`, `طلب_رفع_ديناميكي_مسير`): the source's trait reference as a
table keys it and the target type. Each table of that reference holds, after its methods, one function per
such upcast, in their order (`مدخل_رفع_ديناميكي_للخفض`, `compiler/sultanc_msir_build/src/expressions/expression.sn`). The
function takes the data as `&T`, `&mutable T` or `box T` and returns `dyn %0, table N` with the target's
table for `T` (`ابن_دالة_رفع_ديناميكي_مسير`), so the conversion is `call table %v[E] (%data)` and every backend
and interpreter runs it as a method call; the tables of `Super` it names are made while the tables are
filled. A `box dyn Sub` moves into the result: the source is stored in a slot no drop reads. Dropping auto traits keeps
the table: `dyn %data, table of %v`. The verifier allows entries up to the methods plus the upcasts of the
trait reference.

### Pattern dispatch

A `match` whose arms are constructor patterns of the scrutinee's type, with or without payload
patterns and optionally ending in one irrefutable arm, lowers to one multiway branch on the
constructor tag (`compiler/sultanc_msir_build/src/statements/statement.sn`), before any sub-pattern is
tested. The branch enters the first arm of each tag. A failing payload test
continues with the next arm of the same tag and then with the final irrefutable arm or a trap.
A `match` whose arms are integer literals over an `i32` or a `u32` lowers to the same branch, on the
value itself (each case by its 32-bit pattern). Other matches keep ordered tests, and so does any
match with a guarded arm (a guard can fail after its pattern matched).

An or-pattern whose alternatives bind names lowers each alternative's test in turn; the matched
alternative branches to one join block with the values it bound, its position, and the positions
of the or-patterns inside it, as block arguments (`compiler/sultanc_msir_build/src/statements/pattern.sn`,
`اخفض_بدائل_رابطة_إلى_مسير`). The arm's drops branch on a position to destroy the unbound parts of
the alternative that matched. A vector or slice pattern is one length test, then one indexed read
per element, with no bounds check (the length test proves it). Its `rest name` is one subslice
operation (as is a slice expression `v[a..b]`, after its bounds checks), `مقطع_تسلسل(source, start, length)` (`compiler/sultanc_middle/src/msir/module.sn`): a slice of the
source's elements from `start` on, with the slice representation and no copy. The native selectors
and the LLVM and wasm32 providers build a new header in a frame slot of the result (data = the
address of element `start`, length = capacity = `length`); the verifier requires a vector or slice
source, integer operands and a slice result of the source's element type, or a text source and a `&string`
result: a slice of text `&s[a..b]` is the same operation on the text's header, and a `&string` is a text
header value with the sequence layout, held by the address of its storage like every aggregate, so `&s`
(`مكان_إلى_مرجع`) and `*w` (`مرجع_إلى_مكان`) stay register moves on the native backends and address
passes in LLVM and wasm32 ([Type system](../reference/type-system.md#text-slices-and-str)). The interpreter
holds the view by the address of its header, as the LLVM provider does, so reads and writes through it reach
the source's own elements as on the other consumers; the borrow rules keep the source unchanged while a read-only view lives. A subslice owns nothing, so drop elaboration never destroys one. A guard is lowered in
its own block, with the bindings placed as views; its false edge goes to the next arm's test.

Each consumer handles the multiway branch its own way.

- Native x86-64 and ARM64 lower it before selection
  (`compiler/sultanc_msir_transform/src/lowering/switch_lowering.sn`). Above -O0 a match
  whose arms only pick constants is a computation: a line `a * x + b`, or a load from a table of the
  values (`sultanc_codegen_ssa/src/selection/switch_conversion.sn`). Else the values are grouped into
  clusters: a **bit test** (at most three targets, values
  within a 64-bit word), a **jump table** (dense enough: at most eight times as many entries as
  values), or a single value or range. The clusters are reached by a balanced tree of comparisons,
  so a sparse match takes a logarithmic number of them. What is left as a multiway branch is a table:
  `compiler/sultanc_codegen_ssa/src/selection/selection_contract.sn` plans it, indexed by
  `selector - lowest tag` with an unsigned bounds check, signed or unsigned, of 32 or 64 bits, and
  each architecture only encodes the plan. An edge of a table that carries block arguments gets a
  block of its own, which only branches to the old target with those arguments
  (`break_critical_edges.sn`, `اقسم_حواف_فروع_الجداول_مسير`), because a table entry is a plain jump.
  A chain of tests of one value against constants, and an or-pattern, become one multiway branch
  first. The tests are `tests/*/language/optimization/match_shapes.sn`.
- LLVM receives an LLVM `switch` and applies its own target lowering.
- The interpreter's assembler gives a switch whose tags are dense (the same density rule) a table
  indexed by the tag, and compares any other switch's cases in order
  (`compiler/sultanc_interpreter/src/code/assembler.sn`).

### Member reads through places

A read of a member of storage is lowered through its place. Such storage is an owner local or
parameter (owners live in storage, `cleanup.sn`), a local whose address or member was taken, a local
alive across control flow, a global, a dereference or a raw-pointer element. Every local has a
place ([Ownership Analysis](ownership-analysis.md), "Source locals in initial MSIR"), but one read
only whole so far is not such storage. The read goes through any chain of record
field and vector element projections (`x.a.b`, `v[i].f`, `(*r).f`) as `مكان_حقل` or `مكان_فهرس`
followed by one `تحميل` of the member (`جذر_مكان_قراءة_للخفض`,
`compiler/sultanc_msir_build/src/expressions/expression.sn`), a read through a place projection. Loading the
whole root and extracting the member would make every backend copy the whole aggregate and the
interpreter copy its member list. A local read only whole keeps the whole load and the extraction:
promotion replaces the load by the stored value, and the extraction addresses the member in the
value's storage without a copy. A use of the root local that moves its value out still gives up
the owner's value.

A payload of a constructor has a place of its own, `مكان_حمولة` (origin place, constructor,
payload): the enum place's address plus the payload store's offset and the payload's offset in
the constructor's layout. It names storage only while the tag holds that constructor. A match arm
that moves payloads out of a local enum loads them through it, and drop elaboration destroys the
payloads left behind through it. LLVM, the native x86-64, ARM64 and wasm32 selectors lower it,
and the LLVM form the interpreter runs turns it into a byte address.

### State machines

A loop that switches on a local whose arms store the next state, a constant, and go back to the switch is a state
machine; the block dispatcher of compiled C is one. `compiler/sultanc_msir_transform/src/scalar/dfa_jump_threading.sn`
(`مرر_حالات_برنامج_مسير`), LLVM's DFAJumpThreading, runs before promotion at -O1 and above and sends each such edge
straight to the case its state selects. The switch's block then holds only the load of the state, so nothing is cloned.
After promotion every local of the function would be a parameter of that block, passed on every edge into it. An edge
whose state is computed still goes through the switch. The result may have a cycle entered at two places; every
backend compiles one.

### Scalar promotion

Lowering keeps every local in a place (`cleanup.sn`, `ثبّت_محلي_خفض`), so each use of a local is a
load and each assignment a store. One pass, `compiler/sultanc_msir_transform/src/utilities/promote_memory_to_register.sn`
(`رق_محليات_برنامج_مسير`), the first of the optimization pipeline after it, promotes those places to SSA
values (Cytron et al., TOPLAS 1991). At -O0 no pass runs and every local stays in its frame slot.
A local of any other Type is promoted when it is stored once, before every load of it: each load
becomes the stored value, and a load of one member through its address an extraction of that member from
the stored value. A promoted place's debug variables move to its stored values and added
parameters; a value an assignment already bound to the variable keeps that binding.

A local place is promoted when its type is an integer, a float, a bool, a vector or a raw pointer (as
LLVM's mem2reg promotes a pointer alloca; a path with no store passes the null pointer), every use is a whole
load or store, and its loads, its stored values and the place have one exact type. Block
parameters are added at the iterated dominance frontier (Cooper-Harvey-Kennedy frontiers over
`حلل_هيمنة_مسير`) of the blocks that store it. One walk of the dominator tree replaces every load
by the reaching value, and parameters that nothing reads are removed (pruned SSA). A path on which
the local holds no value passes the type's zero, as LLVM passes undef. The place's debug variables
are bound to the stored values and the added parameters, so both backends still describe the local.

A place whose address is taken for more than loads of its members, an aggregate stored more than once, or a place in
a function whose entry block has predecessors keeps its storage. The verifier then checks the promoted program like any
other. Renumbering lookups answer a dense map (entry i maps value i) by index
(`sultanc_msir_transform/src/utilities/value_mapper.sn`), so the pass stays linear per function.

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

On both native targets a 64-bit float can live in a register of the float class (below, "The
float register classes"). On x86-64 an operation then reads it in its XMM register and stages in
XMM0..XMM5 only what is in a general register. On ARM64 FADD, FSUB, FMUL and FDIV read and write
its V register in place; the other operations take their operands in scratch vector registers
(D0..D2, caller-saved), with one FMOV from a V register or from a general one, and move the result
back the same way. Integral rounding is supported where the baseline instruction set has it (AArch64 and
WebAssembly), and fused multiply-add on AArch64, RISC-V, POWER, z/Architecture and LoongArch
(`يدعم_عملية_عائمة_للهدف`, `runtime_primitive_query_context.sn`). On the other targets std.num
uses exact bit-level forms, so LLVM never emits a libm call such as `floor` or `fma` that SultanC
executables do not link. Compile-time evaluation computes every operation on the raw bits
(`compiler/sultanc_apfloat/src/float_software.sn`): fdlibm's bit-by-bit square root, integral
rounding by masking the fraction, IEEE minimum and maximum, and SoftFloat's mulAdd for fma, which
give the hardware's bits. The interpreter computes the same way what IEEE 754 does not make one
instruction ([Interpreter](interpreter.md)). The verifier checks a float primitive's result against its first
argument's type.

### Bit intrinsics

std.intrinsics' bit operations are one primitive, `هوية_بدائي_مترجم.عملية_بتية` (leading and trailing zeros,
one bits, byte swap, rotations), lowered by each selector to one selected instruction (`عملية_بتية_إكس`,
`عملية_بتية_ذراع`) that the encoder spells out, by the wasm32 selector to its numeric instructions, and by LLVM
to `llvm.ctlz`, `llvm.cttz`, `llvm.ctpop`, `llvm.bswap`, `llvm.fshl` and `llvm.fshr`; the spin hint
(`تلميح_انتظار`) and the cycle counter (`عداد_الدورات`) are one instruction each. The x86-64 and AArch64
sequences copy the value to an encoder scratch register first (R11, X16) and write the destination last.
[Intrinsics](../reference/intrinsics.md) gives the instructions per target and the fallbacks.

### Graphics cards

What a kernel's thread asks its card (std.gpu) is one primitive too, `هوية_بدائي_مترجم.عملية_بطاقة`, which only a
graphics card supports. The places are pure; the barrier orders memory, so no pass moves an access across it.
`sultanc_codegen_llvm/src/lowering/gpu_operations.sn` lowers it to the card's own intrinsics, and every function of
such a build is `convergent`. `sultanc_codegen_llvm/src/back/gpu_kernels.sn` builds the function the card starts,
which gives the SultanC function its slices, its `disjoint_slice` and its `group_memory` as the headers it expects.

Metal's text comes from `sultanc_codegen_native/src/metal/`, straight from MSIR. Its language has no jump, no recursion
and no pointer without a memory, so:

- `ضمن_كل_نداءات_الأنوية_مسير` inlines everything a kernel reaches, at every level, before the other passes.
- `metal_values.sn` cuts each value into scalars, turns local storage into variables where its address is not computed,
  and follows every address back to its memory (`device`, `threadgroup`, `constant` or the thread's own).
- `kernel_writer.sn` writes the CFG as loops and blocks over the dominator tree, with the wasm32 selector's analysis
  (`structured_control_flow.sn`); a jump out of several of them sets a number each one tests. A loop that is not shown
  to end counts its turns, because Metal may otherwise take it as one that ends.
- `metal_operations.sn` writes each operation, and `metal_text.sn` holds the names and the helper functions.
  A comparison that divides a 64-bit product back to see whether it fitted is written from the halves of its operands:
  Apple's compiler of kernels fails on what LLVM makes of the division. That compiler optimizes at every level, so
  Metal's text is written from the program that the pipeline of `-O1`, or of the level asked for above it, leaves.

With `--offload-arch=` one analysis serves the processor and every card. `حمل_شفرات_البطاقات` (`compiler_driver.sn`)
copies the lowered program before what only the processor needs, and compiles each copy for its card. The kernel's name
is lowered to a `gpu_kernel` record of two addresses: that of its name, and that of the module value which holds the
code of all the cards. `sultanc_interface/src/output/offload_images.sn` fills that value in LLVM's OffloadBinary format,
where `kernel.NAME` gives the name the card's code has for each kernel. AMD's runtime loads a shared object, so the
object of an AMD card is linked first by `ld.lld -shared` (`external_linker.sn`, `اربط_شفرة_إيه_إم_دي`).

Metal and SPIR-V have nothing that stops a kernel and says so. For them the copy keeps the report of the runtime checks,
and `sultanc_msir_transform/src/lowering/kernel_panics.sn` gives each check's report the number of its place and, once
the kernel is whole and optimized, makes it an atomic write to the kernel's added last parameter, followed by a return.
The key `panics` of the image holds the places, a line `file:line:column` for each number from 2; 1 is a check that
stayed inside an operation, whose place is not known.

### Division and remainder by a constant

When the divisor of a division or remainder is an MSIR integer constant (`ثابت_صحيح_لقيمة_مسير`,
`sultanc_middle/src/msir/module.sn`), the x86-64 and ARM64 selectors emit a multiply instead of DIV, UDIV or SDIV.
The plans follow LLVM's `UnsignedDivisionByConstantInfo` and `SignedDivisionByConstantInfo`
(Hacker's Delight, 2nd ed., chapter 10; Granlund and Montgomery, PLDI 1994) and are computed in
`compiler/sultanc_codegen_ssa/src/selection/division_by_constant.sn`:

- unsigned values use `mulhu(x >> pre, magic)`, with the add-and-shift form when the magic needs
  65 bits;
- signed values use `mulhs(x, magic)` with the plus-or-minus x correction, an arithmetic shift and
  a sign-bit add;
- powers of two use shifts and masks.

A value of 32 bits or fewer is multiplied at 32 or 64 bits after zero- or sign-extending the
operand, a 64-bit one takes the high half of the product. A remainder is `x - q * d`. Where the
ranges of the operands prove that the divisor is not zero, and that MIN / -1 cannot happen, a division
by a value that is not constant leaves out its guard (`selection/proven_division.sn`). A zero
divisor, and -1 for signed values, keep the trapping divide. LLVM receives the constant and does the same itself at O2. The
tests are `tests/*/language/numeric/division_by_constant_*.sn`: every u8 and i8 divisor over every
dividend, u16 and i16 divisors over every dividend, and 32- and 64-bit edges plus pseudo-random
dividends.

A multiply by a constant is a chain of shifts and shifted additions where that costs less than the
multiply (`selection/multiplication_by_constant.sn`): LEA and SHL on x86-64, the shifted-register ADD
and SUB on ARM64.

### Checked arithmetic with an overflow exit

An add, subtract or multiply of 64 bits or fewer is checked with LLVM's overflow intrinsic:

```llvm
3:
  %5 = call { i64, i1 } @llvm.smul.with.overflow.i64(i64 %2, i64 31)
  %6 = extractvalue { i64, i1 } %5, 1
  br i1 %6, label %36, label %7      ; %36 calls std's report, then traps

7:
  %8 = extractvalue { i64, i1 } %5, 0
```

The intrinsic never traps; the branch on its bit does (`حساب_بتجاوز_مسير`). The interpreter
executes it (the pair stays unboxed in its slot, `خانة_تنفيذ_مسير.ناتج_بتجاوز`), and the LLVM
provider emits it as it is. The native backends and wasm32, whose selectors have no overflow
intrinsic, get the longhand test below back before selection (`وسع_حسابات_بتجاوز_مسير`), as an
LLVM target expands what it has no instruction for; the recognizer and the fused forms below then
apply unchanged. The verifier checks the intrinsic's signature (two operands of one integer Type,
signedness agreeing with the operation, a `{ T, i1 }` result) and reads its result as the checked
operation in its memory-range proofs. 128-bit operations keep the longhand test.

`runtime_checks.sn` makes a checked add, subtract or multiply report its overflow: it splits the
block before the operation, ends the first half (K) in a test of the operands and a branch to a
cold block that calls std's report and traps, and leaves the checked operation itself at the head
of the continuation (C). The test is exact, so it is the same fact the machine computes with the
operation itself: `compiler/sultanc_middle/src/msir/intrinsics.sn` (`حسابات_بمخرج_تجاوز_مسير_في`) recognizes
it, once for every consumer, and names K, C, the report block, the blocks only the test runs (a
multiply's slow path) and the values only it reads.

- add and subtract are matched by the test's exact form (`T = a +% b; (a ^ T) & (b ^ T) <s 0`,
  `(a ^ b) & (a ^ T) <s 0`, `T <u a`, `a <u b`), which also gives their signedness;
- a multiply is matched by its shape: K computes the operands' wrapping product (or that of their
  widenings), and K's branch reaches, through blocks only K enters that compute pure values,
  exactly one report block and C. Only `runtime_checks.sn` makes a block that calls the report and
  then traps, and the passes after it keep what such a test computes.

A left shift is tested by shifting the wrapping result back. When its amount is a constant below the
width, one comparison is the whole test: an unsigned operand loses a bit when it is over the bits
the shift keeps, a signed one when it plus half of that range is. The operation at the head of C is
then the wrapping shift. `correlated_value_propagation.sn` removes what the ranges of the operands
decide: a test, a checked operation that has no branch of its own (it becomes the wrapping one) and
any branch on a comparison of integers.

Each consumer then lowers the operation once, with its overflow branching to the report block:

| Consumer | Fused form |
| --- | --- |
| x86-64 (`selected_simplification.sn`) | the wrapping ADD, SUB or IMUL at the operation's width, then `jo` (signed) or `jb` (unsigned carry or borrow) to the report block; a later step gives it an immediate (`sub rax, 1; jo`) |
| ARM64 (`selected_simplification.sn`, `حساب_صحيح_بمخرج_ذراع`) | the checked operation's own code with each `b.cond +8; brk` guard replaced by one `b.!cond` to the report block: `adds; b.vs`, `adds; b.cs`, `subs; b.cc`, a narrow result's extension compare and `b.ne`, `smulh`/`umulh` compare and `b.ne` |
| LLVM (`lowering.sn`) | `llvm.{s,u}{add,sub,mul}.with.overflow` and a conditional branch on its overflow bit |

The test's instructions and blocks are not emitted, and C's checked operation is not emitted again:
the fused operation defines its value. A constant operand is materialized right before C's
operation (a selector materializes a constant right before its first reader); it moves to K with
the fused operation, and a register every definition of which materializes the same constant (a
constant is materialized in each block that reads it, as LLVM's selection makes a constant node in
each block) is that constant, so the later step gives the operation its immediate. The report block is unchanged, so the message, the place and
the exit status are the same. On x86-64 a multiply IMUL's flags do not decide (unsigned, or narrower
than 64 bits) keeps its test; LLVM targets that spell overflow arithmetic out by hand keep theirs.
The interpreter executes the intrinsic form itself (see above). Fusing is a lowering of one
operation, so it is done at every optimization level. The tests are
`tests/*/runtime/overflow_bounds/` (every width and signedness at its bounds, trapping and not) and
the object checks in `tests/runner/suites/objects.sn` (`تحقق_أنماط_التحسين`).

### Integer strength reduction

`compiler/sultanc_msir_transform/src/instruction_combining/instruction_combining_multiply_divide_remainder.sn` runs in the optimization pipeline (every level but -O0), so the
native backends, LLVM and the interpreter receive its forms:

- `x %u 2^k` is `x & (2^k - 1)`;
- `x %s 2^k` whose every use compares it with 0 for equality is `x & (2^k - 1)` (a remainder is 0
  exactly when the low k bits are, at either sign): `n % 2 == 0` is a bit test, TBZ/TBNZ or TST on
  AArch64 and AND then JE on x86-64 (`selected_simplification.sn` drops the compare of an AND, OR or
  XOR result with 0 before JE or JNE, since the operation set ZF, also past the immediate moves
  between them, which leave the flags);
- a remainder `x % c` after the quotient `x / c` of the same operands in the same block, `c` a
  constant other than 0 and -1, is `x -% (x / c) *% c`: one division by `c` instead of two.

On x86-64 a 64-bit wrapping multiply by a constant takes it as an immediate (`imul r, r/m, imm`),
which keeps OF for a fused checked multiply (`imul rax, rax, 3; jo`); above -O0 a wrapping multiply
by 2, 3, 5 or 9 that no branch reads the flags of is `lea r, [r + r*k]`. Division and remainder by
other constants use `codegen/division_by_constant.sn` (above). The tests are
`tests/*/language/optimization/strength_reduction.sn` and the object checks (LEA, AND then JE, the
AArch64 bit test).

### Range-based check removal

`compiler/sultanc_msir_transform/src/scalar/correlated_value_propagation.sn` runs right after strength reduction (every level but -O0). It
proves, from the ranges of its operands, that a checked add, subtract or multiply with an overflow
exit (above, in either form) cannot overflow, and then makes K branch to C and C's operation the
wrapping one (the intrinsic and its bit go); flow simplification then drops the test and the report
block. An operand's range is its Type's, narrowed by its definition (a constant; `x & m` for a
non-negative constant `m`: `[0, m]`; `x %u c`: `[0, c - 1]`; `x %s c`: `[-(c - 1), c - 1]`;
`x >>u c`; a zero extension; an intrinsic's result, a checked add, subtract or multiply, or a
wrapping one where nothing wraps: the exact result of its operands' ranges, each read in the
operation's own block as LLVM's LazyValueInfo reads a binary operator's operands, so `i * n + k` in
loops over `i < n` and `k < n` is bounded by both tests; a
block parameter: the union of what its edges pass, and a parameter that only grows by a positive
checked step from the other edges' values, an induction variable, is at least their minimum) and
by every compare that holds where the
check runs: the condition of a block D that dominates K along an edge into a block entered only
from D, or from D and back edges only (a loop header: what D compares is defined before the loop, as
LLVM's ConstraintElimination adds a branch's facts to such a successor) (the true edge: the compare;
the false edge: its negation). So `while (i < n) { i + 1 }`
(`i <= MAX - 1`), `if (n < 2) { ... } else { n - 1 }` (`n >= 2`) and `if (d > 0) { d - 1 }` lose
their checks, and `while (i < 1000000) { s := (s * 31 + i) % 1000003; i := i + 1; }` loses all
three. The sum, difference or product of the two ranges must fit the Type; anything else keeps the
check, and so does an operation whose value a call or a multiply reads (a memory
range's length the verifier proves from the checked operation). It benefits every consumer,
the interpreter included. The tests are `tests/*/object/source/proven_checks.sn` (read through
`--emit=msir` by `تحقق_الفحوص_المثبتة`), `tests/*/language/optimization/strength_reduction.sn` and
`tests/*/runtime/overflow_bounds/loop_le_bound.sn` (`i <= n` proves nothing: the check stays and
reports).

### Tail-call elimination

`compiler/sultanc_msir_transform/src/scalar/tail_call_elimination.sn` runs after value numbering (every
level but -O0), as LLVM's TailRecursionElimination: a call of the function itself that ends its
block, whose result (or nothing) the block returns, becomes a jump back to the function's start. The
function's code moves to a new block right after the entry, whose parameters take the place of the
function's (LLVM's `tailrecurse` block and its PHIs); the entry jumps there with the parameters, and
each such call with its arguments. The loop it makes is then rotated and hoisted from like any
other. As LLVM marks a call a tail call only when no stack slot of the caller reaches it, a function
with a stack slot is left alone, and so is a call whose result feeds anything but the return
(`n * f(n - 1)`, LLVM's accumulator case). A parameter of a structure or array type (a slice, a
tuple, a record, an enum) becomes an aggregate block parameter. The interpreter and every
backend hold an aggregate by the address of its storage, which the instruction that made it writes
again on the next iteration, so, as LLVM's code generator gives a PHI its own storage, an aggregate
block parameter has storage of its own and receives its argument's bytes: the interpreter, the
WebAssembly backend and the LLVM provider copy them on the edge (in LLVM IR, a block of the edge's own
after a conditional branch), x86-64 and ARM64 at the block's start, each through a temporary slot when
the block has more than one aggregate parameter. The tests are
`tests/*/language/optimization/tail_call_aggregates.sn`,
`tests/*/language/optimization/tail_call_loop.sn` and `tests/*/language/patterns/rest_patterns.sn`.

### Dead allocation removal

`compiler/sultanc_msir_transform/src/scalar/dead_allocation_elimination.sn` runs after tail-call
elimination (every level but -O0). A box whose address is only loaded whole, offset to a field of a
structure (`getelementptr %T, ptr %b, 0, k`) that is only loaded, and released, is its value: each
whole load is the boxed value, each field load reads that member (`extractvalue`), and the
construction, the addresses and the release go. This is what LLVM does in two steps: GVN forwards the
stored value to the loads, then InstCombine deletes an allocation whose only users are its free and
addresses leading there (`isAllocSiteRemovable`). A store into the box, a call, jump or return that
takes its address, or a drop that takes the box keeps the allocation. The test is
`tests/*/language/optimization/box_to_value.sn`.

### Loop rotation

`compiler/sultanc_msir_transform/src/scalar/loop_rotation.sn` runs after range-based check removal (every
level but -O0), as LLVM's LoopRotate: a loop whose header H tests and leaves, re-entered from one
latch that only jumps back, gets H's instructions copied into its preheader, which then branches as
H does (a loop entered by more than one edge, or by a branch, first gets a preheader of its own, as
LoopSimplify inserts one). The block H enters inside the loop, and the block it leaves to when only
H enters it, take the values of H read beyond it as new block parameters (LLVM: the PHIs SSAUpdater
places), and H, entered from the latch alone then, merges into the latch (flow simplification).
Each iteration then ends in one conditional branch back: `while (m <= limit) { flags[m] := false;
m := m + p; }` ends in `add; jo; cmp; jle` instead of `add; jo; jmp` to the test and its branch. A
header is copied only when it has at most 16 instructions (LLVM's rotation-max-header-size), none
with an identity of its own (a frame slot, a call or a store), and no checked operation: the native
backends expand an overflow intrinsic back into the longhand test, with its (T, bool) pair read
where it is made (above), so a header that makes such a pair or reads one (it continues a check's
branch) keeps its loop as it is. Running after check removal keeps that pass reading a loop's test
where the test dominates the body. The preheader's copy of the test usually compares constants (the
first value against the bound, `0 < 200`), and the flow simplification that follows folds it and
drops the branch, as LLVM's LoopRotate folds a constant guard. An inner loop's guard compares
constants only once the outer loop's blocks merge: a block parameter that one constant feeds on
every edge then becomes that constant, which counts as a new constant, and the simplification rounds
repeat until none appears, as SimplifyCFG iterates to a fixed point; nested loops no longer test
`0 < 200` on every iteration of the loop around them. The test is
`tests/*/language/optimization/loop_rotation.sn`.

### Block placement

`compiler/sultanc_msir_transform/src/scalar/block_placement.sn` runs last (every level but -O0) and lays
out each function's exits after its other blocks. An exit is a block that ends in a trap (a failed
check's report, a panic) or whose every successor is an exit: the path it starts can only stop the
program. This follows LLVM, whose branch probabilities give a path ending in `unreachable` no weight
and whose block placement keeps the existing order of the rest absent a stronger signal: the other
blocks keep the order loop rotation chose, and the exits keep theirs. Every consumer lays blocks out
in MSIR's order (the native encoders and the interpreter's assembler), so an index check's failure
path no longer sits inside its loop, and the check's branch falls through into the block that
continues (`cmp; jae` to the end of the function instead of `cmp; jb; jmp` around the failure). A
function whose entry is itself an exit is left as it is.

Before the exits go last, a block whose only non-exit successor is entered from it alone (and is not
the entry, and sits in the same loops) is placed right after it, so the jump between them becomes a
fall-through; this is the chain LLVM's MachineBlockPlacement builds with `selectBestSuccessor`
when a successor has no better layout predecessor. Then each loop is made contiguous, the smallest
loop first: a block that lies between a loop's first and last block but is not in the loop moves to
just after it, as LLVM's `buildLoopChains` keeps a loop's blocks together. A loop body then no longer
jumps over an unrelated block on every iteration.

### Products of a loop's counter

`compiler/sultanc_msir_transform/src/scalar/loop_strength_reduce.sn` runs after loop vectorization (every level
but -O0), as LLVM's LoopStrengthReduce. A counter that steps by a constant makes its product step by a
constant too, so `b[k * n + j]` in the loop over `k` keeps `k * n + j` in a variable of its own and adds `n`
to it at each iteration; the multiplication and the addition of `j` go. It takes innermost loops without a
call, a 64-bit counter, and a factor that is a constant or that the loop does not change, at most four
products a loop. A product by a power of two (a shift), or by 3, 5 or 9 with nothing added to it (one
address computation), stays. The test is `tests/*/language/optimization/loop_products.sn`.

### Vector literals

`compiler/sultanc_msir_transform/src/scalar/expand_vector_literals.sn` runs after inlining (every level but
-O0). Lowering writes `[a, b, c]` as an empty vector, a reservation and one append for each element; this
pass makes it the reservation, a store of each element at its place, and one store of the length. The
length is then a constant that global value numbering carries to the reads after it, so `v[1]`, and a loop
over `v` that counts to its known length, check nothing. The test is
`tests/*/language/optimization/vector_literals.sn`.

### Alias analysis

`compiler/sultanc_msir_dataflow/src/alias_analysis.sn` answers whether an operation may write the memory an
address names (`عملية_قد_تكتب_عند_مسير`), for the passes that reuse a load or move one. It needs no
fact of its own in MSIR; it reads two kinds.

- **Where an address comes from**, as LLVM's basic alias analysis finds a pointer's underlying
  object: element and field addresses and the conversions between a place and a reference lead back
  to a frame slot, a module global, a parameter, or an address read from memory. Two slots, a slot
  and a global, and two globals are different memory, and a parameter never refers into the
  function's own frame. A slot whose address never escapes (capture tracking: it is only loaded,
  stored to, offset, converted, or given to a call that keeps it) is reached through no address read
  from memory and no parameter. A runtime primitive that changes a vector in place (append, reserve,
  append of a range) keeps no address of the header it is given as its place, as LLVM declares the
  pointer arguments of its memory intrinsics `nocapture` (`بدائي_في_مكان_لا_يلتقط_مسير`), so a
  vector that is appended to still lives in a slot no other address reaches. In sieve, loads of
  the sieve vector's header are then reused across the marking loop: 479.6M instructions became
  403.9M. Before region splitting (register allocation, below), the same change made matrix
  slower, from 161.0M to 184.8M: it kept the two data pointers live across the inner loop, and
  they were reloaded there on every iteration.
- **What the borrow rules guarantee for references** (LLVM states the same of an argument with
  `readonly` and `noalias`). A shared reference to a frozen Type is read-only while it lives: no store and no call
  writes what it refers to. Frozen means no interior mutability: atomics write a 32-bit, 64-bit or
  pointer-sized integer through a shared reference, and a mutex hands out `&mutable` to what a shared
  reference holds, so a Type that contains such an integer is not frozen; floats, bytes, booleans,
  characters and sequence headers are. A unique reference (`&mutable`) whose address the function
  keeps to itself is reached through no other address. A reference given to a direct call does not
  outlive the call when the call's result can hold no address and no other argument can keep one;
  given as a shared reference to a frozen Type, the call does not write through it either, so what
  `f(&v)` reads is known after the call as before it. An
  argument that is the address of a slot or a global (the LLVM form types every address `*T`) keeps
  an address only if its Type `T` can hold one, as a reference to `T` would.

The facts cover what a slot or a parameter holds directly (a vector's header); memory behind an
address read from it (the vector's elements) is memory read from memory.

**What a function does to memory** is found from its body
(`compiler/sultanc_msir_dataflow/src/function_effects.sn`), as LLVM's FunctionAttrs does: it only
computes from its arguments, only reads, or does more. A function's effect is the worst of its
operations' and of the functions it calls; its own frame slots and the constants of the program count
for nothing, functions that call each other are first taken to have no effect and then raised until
nothing changes, and a block that ends in a trap is left out, because a call that runs it never comes
back. A call of a function that only computes or only reads writes nothing, so what was loaded before it
is still known after it, and two equal calls of a function that only computes are one (value numbering,
below). A call may not end, so it is never moved, nor dropped because nothing reads its result.

### Copies of a function in itself

The inliner (`compiler/sultanc_msir_transform/src/interprocedural/inliner.sn`) also copies a small function
into itself in the place of its own calls (-O2 and above), the shallowest first, up to 64 instructions and
8 deep, as GCC's recursive inlining: fewer calls and returns for the same work, as an unrolled loop has
fewer tests. Every copy is made from the body the function had before. A call on the way to a trap stays,
and so does one whose result the function returns, which becomes a jump (tail-call elimination, below).
`fib(41)` takes 0.41 s instead of 0.82 s. The test is
`tests/*/language/optimization/calls_of_pure_functions.sn`.

### Global value numbering

`compiler/sultanc_msir_transform/src/scalar/global_value_numbering.sn` runs after block threading (every
level but -O0), as LLVM's GVN: a value computed again in a dominated position is the earlier one. A
walk of the dominator tree keeps two scoped tables. Pure values (the integer operations, conversions
and field reads of the common-subexpression pass, float operations, element and field addresses, and
the length and capacity of a value) are numbered by operation and operands; compares are still
recomputed, so each feeds its own branch's flags. Memory is numbered by address: a load of an address
whose contents are known (an earlier load of it, or the value an earlier store put there, of the same
Type) is that value, which is redundant load elimination and store-to-load forwarding. The
length of a vector whose length was stored as a constant is that constant. A store, a call
or an owned sequence's move ends what it may write (alias analysis, above); what a shared reference to
a frozen Type refers to stays known everywhere below its load. A block entered by more than one edge
starts with what its immediate dominator knew and no write on the paths between can change (at most 100
writes are looked at, as LLVM's MemorySSA walk does), and at most 256 loads are known at a time, the oldest going
first. A function with a kernel call whose memory ranges are attested keeps its loads as lowering wrote
them, as range-based check removal keeps a length a call reads: the verifier proves each range from that
shape (the storage a borrow comes from, the length from that sequence's own length); its pure values are
still numbered. A vector read through `&vector f64` in a loop then reads its header once per block
instead of once per element. The test is `tests/*/language/optimization/value_numbering.sn`.

### Loop-invariant code motion

`compiler/sultanc_msir_transform/src/scalar/loop_invariant_code_motion.sn` runs after loop rotation (every
level but -O0), as LLVM's LICM: an instruction of a loop whose operands the loop does not change, and
that may run wherever the loop is entered, moves to the loop's preheader and runs once. A loop is a
header with one back edge; one without a preheader (a block outside it that only jumps to the
header) gets one when something would move, as LoopSimplify inserts it, and inner loops go first, so
what leaves one can leave the loop around it too. What moves: pure values that cannot trap (element
and field addresses, field reads, float operations, conversions, integer operations other than
division and remainder, the length and capacity of a value), and loads that nothing in the loop may
write (alias analysis, above) from an address that is always valid: a frame slot, a module global,
what a reference parameter refers to. A load through an address read from memory, such as a vector's
element, stays, as the loop may not have run it. A compare stays with the branch that reads it:
native code tests and branches in one place, and a bool held across the whole loop only costs a
register (LLVM hoists it, then CodeGenPrepare sinks it back to its branch); trivial unswitching,
below, moves the two out together. Likewise an element address that only the loop's own loads and
stores use as their address, and that stay in the loop, stays with them: the access takes base, index
and offset into its addressing mode for nothing, while each address held across the loop costs a
register (CodeGenPrepare's address-mode sinking). In the n-body benchmark's inner loop ten such
addresses were hoisted and spilled; kept in place, the program runs 6.5% fewer instructions
(373.0M to 348.8M) and takes 0.0150 s instead of 0.0160 s. Global value numbering runs again on the functions that
changed, so a load the preheader already had is reused. A vector's header and length, read through
`&vector f64` or from a local nothing in the loop writes, are then read once before the loop. The
test is `tests/*/language/optimization/loop_invariant_motion.sn`.

### Trivial loop unswitching

`compiler/sultanc_msir_transform/src/scalar/simple_loop_unswitch.sn` runs after loop-invariant code motion
(every level but -O0), as LLVM's SimpleLoopUnswitch does its trivial unswitching
(unswitchAllTrivialConditions, unswitchTrivialBranch): a branch on what the loop does not change,
that leaves the loop on one side, is taken once where the loop is entered. The preheader branches
on the condition to the exit or, through a new block laid out before the header, into the loop,
and the branch inside the loop becomes a jump. The search starts at the header and follows jumps
(and the jumps it makes) through blocks that do nothing but compute values, so taking the branch
first changes nothing the program does; it stops at a branch on a constant and at the first branch
it cannot unswitch. Inner loops go first, and a branch taken out of one may be taken out of the loop
around it next; a loop without a preheader gets one, as LoopSimplify gives it. The exit's arguments
must come from outside the loop, and no block reached from the exit may read a value of the loop
directly: MSIR does not route a loop's values through exit parameters, as LLVM's LCSSA form does,
so such a read is dominated only through the branch inside the loop. A compare of values from
outside the loop that only the branch reads moves out with it. A checked operation's test moves
with its operation: the overflow intrinsic, its bit and the branch to the cold block go to the end
of the preheader, and the read of the result moves to the head of the new block, the one shape the
native backends expand (above); motion leaves the intrinsic where it is. In the matrix benchmark the
row offset `i * n`, with its overflow check, is computed once per row instead of once per inner
iteration: 9% fewer instructions, 0.0128 s to 0.0108 s. The test is
`tests/*/language/optimization/loop_unswitch.sn`.

### Loop vectorization

At `-O2` and `-O3`, for x86-64 and ARM64, `compiler/sultanc_msir_transform/src/vectorize/loop_vectorize.sn` makes an
innermost loop over consecutive elements do several iterations at once, as LLVM's LoopVectorize does. It uses the
128-bit vectors and operations of `std.simd` (SSE2, and what the target's features add; NEON). It runs after the other
passes, on the bodies in their last form.

The original loop stays, and does what is left. A vector loop goes before it and does only iterations that take no exit:

- **Before the loop.** The number of iterations is looked at first, so a loop shorter than a vector goes straight to the
  original one. Each other check (the length another exit leaves, an index that would wrap, two ranges of memory that
  overlap) is one comparison and one branch to the original loop, in
  `compiler/sultanc_msir_transform/src/vectorize/loop_entry_checks.sn`.
- **After the loop.** When the vectors did every iteration, control goes past the original loop. What the code after it
  reads, such as the index or a sum, is then the value the vectors ended with
  (`compiler/sultanc_msir_transform/src/vectorize/loop_exit_values.sn`).
- **Exits.** A loop is counted when an exit compares an index that grows by one with a value the loop does not change. Any
  other exit (`return` at the element looked for, the overflow of a checked operation) is a mask: when an element of
  the vector takes it, the original loop does those iterations again from the first, and takes the exit itself. So an
  overflow or an index out of range is reported at the same element as without vectors.
- **Sums.** A checked sum stops at the first partial sum that overflows, which sums by lanes do not see. The vector loop
  runs in strips too short for any partial sum to overflow. Sums of floats stay one by one, as another order would give
  another result.
- **Counters of 32 bits.** `int i` in C and `i32` count in a type narrower than an address. The loop is then one of 64 bits
  (`compiler/sultanc_msir_transform/src/scalar/widen_induction_variables.sn`), or its vectors stop before the counter
  could wrap. Where the loop uses the index as a value, the index is a vector of its own.
- **Indexes.** An index is a counter plus what the loop does not change, through any conversion between widths
  (`compiler/sultanc_msir_transform/src/vectorize/index_recurrences.sn`): `a[i + k]`, `a[i - low]`, `a[row * n + j]`, and
  a counter kept in a `short` or an `unsigned char`. Its start is computed once before the vector loop, which stops
  before the index could wrap in its own width.
- **Narrow values.** C computes a `char` or a `short` as an `int`. Where the loop keeps only the low bits, it is computed in
  8 or 16 bits (`compiler/sultanc_msir_transform/src/scalar/narrow_truncated_values.sn`), so a vector holds more of them.
- **Memory.** The vector loop loads before it stores. When a store and another access may be in the same memory, they are
  compared before the loop. Two that move together, such as `a[i]` and `b[i]`, only need to be a vector apart, or in the
  order that the vectors keep; for others the two ranges must not overlap. Otherwise the original loop does all of it. A
  value read from one place at each iteration, such as `a[i * n + k]` in the loop over `j`, is read once, when no store
  of the loop is in that place.
- **Conditions.** What an `if` in the body computes is computed for every lane, and a mask chooses. A store under a condition
  is not vectorized.

The loops of an imported C file are treated the same way. A loop too short for its cost, one with a call, or one whose elements are not consecutive stays as it is. The tests are
`tests/*/language/optimization/loop_vectorize.sn` and `tests/*/compiler/c_import_vectorized_loops`.

### Index checks the dominating branches prove

`compiler/sultanc_msir_transform/src/scalar/prove_index_checks.sn` runs right after range-based check
removal and before loop rotation (every level but -O0), as LLVM's ConstraintElimination removes a
condition its dominating conditions imply. An index check is `index <u length` whose false edge leads
only to an exit (block placement, above). It holds where a dominating edge (D -> T, T entered only from
D and dominating the check) established `index <u length` itself, or `index <s length` with the index
non-negative there (its range, which knows a counter that starts at 0 and steps up) and the length
non-negative (a length or capacity always is), or where the length is a number and the index's range is below it. Values are the same through reinterpretations of one
width, so `length as int` is the length. `while (i < (length(*v) as int)) { ... (*v)[i] ... }` and
`if (i >= 0 && i < (length(*v) as int)) { (*v)[i] }` then check nothing at the read; the check's branch
becomes a jump, and flow simplification drops its test and report block. It runs before rotation,
while a loop's test still enters the body by one edge. The test is
`tests/*/language/optimization/proven_index_checks.sn`.

Checks inside a loop that no dominating branch proves stay; the loop is not versioned for them.
LLVM's InductiveRangeCheckElimination (IRCE) splits a loop into pre, main and post loops so the main
one runs without its range checks, but it only takes a check whose index is an affine recurrence of
step 1 or -1 (`InductiveRangeCheck::computeSafeIterationSpace`). The checks this would remove are
almost all of that kind already proven by the loop's own test, through the rule above and the
operand ranges of range-based check removal (`i * n + k` included). What remains in the benchmarks
is an index that steps by a row, such as `b[k * n + j]` in the inner loop over k, which IRCE does not
take either, so copying loops for it would add code without removing those checks.

### Dead-store elimination

`compiler/sultanc_msir_transform/src/scalar/dead_store_elimination.sn` runs after loop-invariant code motion
and the value numbering that follows it (every level but -O0), as LLVM's DSE: a store nothing can read
goes. A store to a private frame slot (its address does not escape) that nothing in the function reads,
no load through it and no call given it, goes; value numbering forwards stored values to the loads that
follow, so a slot that only carried a value from one place to another is left with stores alone, and
dropping them is the copy and destination propagation of a slot. A store overwritten in its block by a
store to the same address of the same type goes when nothing between them may read it (a load that may
reach it, a call that may read it) and, unless the memory is a private slot, nothing may stop the
program, since what a store left is observable after it. A slot a debug variable is bound to keeps its
stores, so a debugger reads the variable's current value at every level; what the dropped stores leave
unused goes with them. The test is `tests/*/language/optimization/dead_stores.sn`.

### If-conversion

`compiler/sultanc_msir_transform/src/scalar/if_conversion.sn` runs after dead-store elimination, once the
loop passes have read the branches (every level but -O0). A conditional branch whose two ways meet at
one block, each way either straight there or through a block of its own (no parameters, entered only
from the branch, at most 2 instructions that neither trap nor have an effect, then a jump on),
becomes one jump to the meeting block: the ways' instructions run before it, and each parameter the
ways give differently is a `select i1 %c, T %a, T %b` on the branch's condition. This is LLVM
SimplifyCFG's FoldTwoEntryPHINode and SpeculativelyExecuteBB, with its PHINodeFoldingThreshold of 2
and isSafeToSpeculativelyExecute (here `عملية_بلا_أثر_تدفق`, the same test dead-code elimination
uses). Only integers of at most 64 bits and pointers are selected. x86-64 lowers `select` to `TEST`
and `CMOVcc` (CMOV64rr), ARM64 to `CMP #0` and `CSEL` (CSELXr), wasm32 to `select`, the LLVM provider
to LLVM's `select`, and the interpreter to one instruction. When the condition is a compare whose
only uses are the selects right after it, the selected-code simplification makes them read the
compare's flags (`CMP` then `CMOVcc` or `CSEL` on its condition, the `SETcc`/`CSET` gone), as LLVM
folds the SETCC into the CMOVs and CSELs it feeds. The register allocator hints a select's
destination to its false value's register, where that value ends: LLVM ties CMOV64rr's destination
to that operand, so a loop-carried select (a running maximum) is one `CMOVcc` or `CSEL` with no move
before it and none on the back edge. The test is
`tests/*/language/optimization/if_conversion.sn`.

### Scalar replacement of aggregates and what follows it

`compiler/sultanc_msir_transform/src/scalar/scalar_replacement_of_aggregates.sn` runs after flow
simplification and before the second promotion (every level but -O0), as LLVM's SROA splits an
alloca into one alloca per slice so that mem2reg makes each slice a value. A frame slot no source
variable names (an expression's temporary, the slot `pop` writes its optional into) is split when
every use of it is a load or a store of a scalar at a constant offset, directly or through a
getelementptr with constant indices that only loads and stores use; the accesses at one offset
have one type, no two slices overlap, every slice holds an integer, a float or a bool, and a
pointer type to it already exists. The promotion then makes the slices values. A slot loaded or
stored whole, whose address escapes or that a debug variable is bound to keeps its storage.

What the promotion made values is then cleaned up in `compiler/sultanc_msir_transform/src/scalar/block_threading.sn`, for
the functions the split or the promotion changed:

- repeated expressions go (EarlyCSE);
- in the blocks that a block entered only through the case K of a switch on S dominates,
  `icmp P S, C` for an integer constant C becomes the bool K P C (LLVM's CorrelatedValuePropagation
  with LazyValueInfo's edge values, and GVN's propagateEquality on a unique case edge;
  `correlated_value_propagation.sn`, `اطو_مقارنات_حواف_التفرع_مسير`): an enum matched by a switch
  and tested again before its payload is read loses the second test;
- an entering jump whose constant arguments decide the branch of a block of at most 6 integer
  conversions and compares (LLVM's jump-threading-threshold) goes straight to the block the branch
  would take: the instructions are copied to the end of the entering block, and the block's values
  read in the part the target dominates become new parameters of the target, as loop rotation adds
  them (LLVM's JumpThreading, with SSAUpdater). A block that is a loop header, a target that dominates
  the block and a value of the block read where the new entry would reach it without passing the
  block keep the edge.

In `match pop(v) with | option.some(x) -> ... | option.none -> ...` the optional's slot, its tag
test and the switch on it are gone: each entry goes to its arm with the payload as a value. The
test is `tests/*/language/optimization/enum_slots.sn`.

### Stack coloring for Native frames

Frame slots of the entry block (static slots) whose lifetimes never meet share one slot
(`sultanc_msir_transform/src/scalar/stack_coloring.sn`, `لون_مواضع_برنامج_مسير`), as LLVM's
StackColoring merges allocas whose live ranges do not overlap. The driver runs it after the whole
pipeline and only for the Native backend (LLVM colors its own frames). LLVM takes a slot's lifetime
from its lifetime markers; MSIR has none, so a slot qualifies only when every use of its address is
visible:

- it is an expression's temporary: no source variable, and no debug variable bound to it or to an
  address into it;
- its address is only loaded or stored through (a stored address leaves it out), offset by a
  getelementptr whose result is only loaded or stored through, or named as the place an append
  changes. Any other use (a call argument, a terminator, a reference made of it) leaves it out.

The first and last accesses then stand for the markers: the slot is live at a point that some access
precedes and some access follows on a path through it (forward reach and backward liveness over the
blocks, with no kills, so the range can only be too large). Two slots of the same source Type
(backends lay a place out from it: append takes the element size from it) whose ranges never meet
share the first one's slot, and the second's slot instruction goes. A function with a kernel call
that declares memory ranges keeps its slots apart: the verifier proves such a buffer from where its
origin was stored and loaded.

### 128-bit integers on words

`compiler/sultanc_msir_transform/src/scalar/expand_wide_integers.sn` runs on the verified program the driver hands to a consumer
(`مدى_تفكيك_عريض_لطلب`, `compiler/sultanc_interface/src/compiler_driver.sn`), whose changed functions are verified again. For
the native backends and `sultanc run` it expands every 128-bit operation into operations on 64-bit words. A
128-bit value is the aggregate of its two words (`تجميع`, the low word first, read back with `استخراج_حقل`),
which the selectors hold by address as they hold a 16-byte record and pass in the ABI's register pair. Add and
subtract propagate a branch-free carry or borrow; multiply builds the high word from four 32-bit products; shifts
and comparisons are two-word sequences; the 128-bit parameters of every block but the entry are split into their
words. Division and remainder call `sultanc.udivmod128`, an MSIR function the pass adds once to the program (a
64-bit fast path, else a restoring loop from the dividend's highest bit), with the signs applied around it; float
conversions go through `f64` with explicit rounding. For the LLVM backend the pass expands only what LLVM would
lower to compiler-rt calls, which no SultanC link provides (the reason `compiler/sultanc_codegen_llvm/src/lowering/wide_division.sn`
exists): the multiply on 32-bit targets, the checked multiply, division and remainder, and float conversions; LLVM
keeps `i128` for the rest. `check` and `--emit=msir` expand nothing, and compile-time evaluation computes on 128-bit
values directly (`compiler/sultanc_const_eval/src/operators.sn`).

### AArch64 selected-code simplification and branch layout

Before register allocation, `arm64/selected_simplification.sn` rewrites a selected function, as the x86-64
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
- an address computed in a block is the operand of the block's loads and stores, as LLVM's
  selection forms its addressing modes: a slot's as the frame index (`ldr x0, [sp, #16]`), a base
  plus an element index times the access's own size as the register offset (`ldr x0, [x1, x2,
  lsl #3]`, `strb w0, [x1, x2]`; SelectAddrModeXRO), and a stored register that holds zero is the
  zero register (`str xzr, [sp]`, `strb wzr, [x1, x2]`);
- constant materializations nothing reads any more are dropped.

The encoder then lays branches out (`شفّر_فرع_مخطط_ذراع`): a jump to the block laid out next is left
out, a conditional branch whose true edge is the next block branches on the inverse condition to
the false edge, every branch goes straight to the final target of a chain of blocks that only jump,
and a move of a register onto itself encodes nothing. A bit test is one TBZ or TBNZ to a block
within its 32 KiB reach, else TST and B.EQ or B.NE (B.cond reaches 1 MiB, like every other branch
the encoder makes). The object check `تحقق_أنماط_التحسين` looks for `cmp #0` then B.cond, CBZ/CBNZ and
the bit test.

### Combining selected instructions

Above -O0 each of the two native targets then merges an instruction into its one reader in the same block
where the machine has one instruction for both (`instruction_combining.sn` in `x86_64/` and
`arm64/`). The merge happens only when nothing between the two changes what is read, and no flag that
is still needed is lost.

- On x86-64: a load becomes the memory operand of an integer or float operation or a compare; a
  load, an operation and a store to the same address become one operation on memory; additions,
  shifts and constants become the address of a LEA, a load or a store; a compare with zero reads the
  flags of the operation before it, and a compare of the two values just compared reads the flags that
  still stand; a bit picked by a register is BT, and one constant bit BTS, BTR or BTC; two opposite
  shifts are ROL or ROR.
- On ARM64: a shift or an extension becomes part of the operand that reads it (`add x0, x0, w1, sxtw
  #2`); a multiply and an addition or subtraction are MADD, MSUB, SMADDL or UMADDL; shifts and masks are
  UBFX, SBFX, UBFIZ or EXTR; a second compare of a condition is CCMP; a select of a value plus one, its
  complement or its negation is CSINC, CSINV or CSNEG; an operation compared with zero is ADDS, SUBS
  or TST.

`arm64/load_store_pairs.sn` joins loads and stores of neighboring addresses into LDP and STP. An
instruction with the same operands as an earlier one (a compare, an extension, the page of a global)
is not repeated in its block. Above -O0 a small structure on the stack that is only read and written field by
field, or copied as a whole, lives in registers (`slot_scalar_replacement.sn` in
`compiler/sultanc_codegen_ssa/src/selection/`), and a float constant with no instruction of its own is loaded from the read-only data, where each
value is once (`emit/constant_pool.sn`, `native_output.sn`).

The tests are `tests/*/language/optimization/narrow_values.sn`, besides those of each form's own section.

### Tail duplication of jump-table blocks

Above -O0, the last step of selected-code simplification on x86-64 and on ARM64 duplicates a block
that ends in a jump table into each predecessor that leaves by one unconditional jump to it
(`sultanc_codegen_ssa/src/emit/tail_duplication.sn`). It follows LLVM's `TailDuplicator`
(`llvm/lib/CodeGen/TailDuplicator.cpp`):

- the block has at most 20 instructions (`tail-dup-indirect-size` in
  `llvm/lib/CodeGen/CodeGenOptions.td`), no call and no return, is not the entry block and is not its
  own successor;
- the predecessor has that block as its only successor;
- a duplicated block that no block reaches any more is removed.

Each instruction handler of the interpreter ends with a jump back to its dispatch, so each handler gets
its own indirect branch, which the processor predicts from that handler alone. The interpreter's run
loop is written for it: the inner loop tests nothing per instruction, and an instruction that ends it
leaves it at once.

Selected code keeps block arguments as the edge moves of a jump until register allocation, where LLVM
has removed its PHIs. So the predecessor keeps its jump, with its moves, to a copy of the block of its
own placed right after it, and the encoders drop a jump to the next block. For the same reason
LLVM's limit for blocks with many predecessors and successors, which exists for the PHI nodes
duplication adds, does not apply. Each copy of a jump table has its own table, where LLVM's copies
share one.

The copies keep the virtual registers of the block they copy. LLVM gives each copied definition a new
virtual register and merges them with PHIs, because its pass runs on SSA form; this pass runs right
before allocation, where a virtual register may already be defined in several places (a block
argument by each edge into its block), as in LLVM after `PHIElimination`
(`llvm/lib/CodeGen/PHIElimination.cpp`). Afterwards the blocks are numbered again in their order,
because the allocator's liveness reads a block's number as its position (`liveness.sn`); LLVM's
`MachineFunction::RenumberBlocks` keeps its block numbers sequential, dense and in block order the
same way.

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
(`emitFrameOffset`, `rewriteAArch64FrameIndex`) does, within the A64 encodings (`ألحق_جمع_إزاحة_ذراع`,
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

X15, X16 and X17 are the encoder's scratch registers; X18 is never written (Apple reserves it). X14
carries a closure's environment. The allocator gives out X0..X13 and, for values live across calls,
the callee-saved X19..X28, as LLVM allocates them; a function saves only the ones it uses. A spilled
operand has a register of its own, made by spilling around uses (below), except a spilled branch
condition or jump-table index: it is reloaded into X15, since a conditional branch tests it before
its edge moves (which use X15 and X16) run and a jump table copies it to W16 first. The
object check `تحقق_أنماط_إطار_ذراع` (`tests/runner/suites/objects.sn`) looks in the arm64-darwin
objects of `tests/{en,ar}/codegen/arm64/large_frame_copies.sn` for `add xd, sp, #hi, lsl #12`, the
Q and D pairs and `stp x19, x20`, and for the absence of two consecutive `add #4095`.

### Call lowering

The x86-64 selector lowers a call the way LLVM's `X86TargetLowering::LowerCall` does
(`ألحق_نداء_مخفض_إكس`, `compiler/sultanc_codegen_native/src/x86_64/selector.sn`); the encoder then
emits only the CALL (or SYSCALL). In order:

- stack arguments are stored into the outgoing area at the bottom of the frame, addressed from a
  value fixed in RSP that emits nothing (`مؤشر_مكدس_إكس`, LowerCall's `CopyFromReg` of the stack
  pointer and `LowerMemOpCallTo`); an aggregate passed in memory is copied there in one piece (the
  byval memcpy);
- an aggregate's register parts are loaded into values of their own, a part of 3, 5, 6 or 7 bytes
  as narrower loads joined with SHL and OR, as LLVM legalizes an odd-width load (the selector's
  `SHL`/`SHR r64, imm8` forms are `SHL64ri`/`SHR64ri`);
- every register argument is copied into a fresh value fixed in its register (`CopyToReg`): the
  integer and vector argument registers, the closure in the environment register (LLVM's `nest`
  parameter), the aggregate result's storage address in the hidden pointer's register (sret), AL
  for a C variadic callee, and RAX, RDI, RSI, RDX, R10, R8 and R9 for a kernel call;
- the call reads those values and its target, a register or the spill slot it lives in
  (`call *r` or `call *m`, as LLVM folds a spilled callee into `CALL64m`); it defines its results
  in fresh values fixed in RAX, RDX, XMM0 and XMM1, and clobbers the caller-saved registers;
- the results are copied out of those values (a 4-byte float with MOVD, `نقل_بعرض_إكس`, so its upper
  bits stay zero) or an aggregate's parts stored into its storage.

Each carrier prefers its register and the hints carry that back along its copy, so an argument is
usually computed in its register and the copy is a self-move, which emits nothing. Nothing is
staged through memory: no argument, address or target is saved and reloaded around a call. The
frame reserves the largest outgoing area of the function's calls at its bottom from the prologue
on (LLVM's reserved call frame, `hasReservedCallFrame` and `MaxCallFrameSize`;
`المنطقة_الصادرة_إكس`, `allocated_code.sn`), including the 32-byte home area of a Microsoft x64
foreign call, so no call adjusts RSP. Fixed values meet in a register as LLVM's slot indexes let
them: an instruction reads its operands before it writes its results, so a value read last at an
instruction and a value it defines (without reading it) share the register, as a kernel call's
number and result share RAX (`مقاطع_ثابتة_تتقاطع`, `register_allocator.sn`); an early clobber is
never such a definition.

The ARM64 selector lowers a call the same way, as LLVM's `AArch64TargetLowering::LowerCall` does
(`ألحق_نداء_مخفض_ذراع`, `compiler/sultanc_codegen_native/src/arm64/selector.sn`): carriers fixed in
X0..X7 and V0..V7, the aggregate result's address in X8, the closure in X14; an integer narrower
than 32 bits extended first (the SExt or ZExt of its `CCValAssign`), and a narrow integer result
taken extended; an aggregate's register parts loaded at their offsets (an HFA's elements, else its
eightbytes), a part of 3, 5, 6 or 7 bytes with LSL and ORR (`UBFM`, LLVM's `LSLXri`/`LSRXri`); an
aggregate a C callee receives by address copied into a frame slot of its own (LLVM's
`CreateStackObject` and a memcpy); stack arguments stored at their offsets from a value fixed in
SP (`مؤشر_مكدس_ذراع`); a kernel call's number in X8 and its arguments in X0..X5; results fixed in
X0, X1 and V0..V3, a 4-byte float out of S0 with `FMOV Wd, Sn` (`نقل_بعرض_ذراع`). The encoder emits
BL, BLR (an indirect target in its spill slot is loaded into X16 first) or SVC, and the frame
reserves the largest outgoing area at its bottom (`المنطقة_الصادرة_ذراع`, `allocated_code.sn`).

### Runtime primitives before selection

For x86-64 and ARM64 the driver lowers boxes, appends, reserves, extends and closure environments
to plain MSIR right before instruction
selection, as LLVM's PreISelIntrinsicLowering turns intrinsics into calls
(`اخفض_بدائيات_قبل_الاختيار_مسير`, `compiler/sultanc_msir_transform/src/lowering/pre_selection_intrinsic_lowering.sn`), so
no selected instruction hides a call:

- a box is a call of std's allocation function (MSIR's bound provider), a trap when it returns
  null, and a store of the value into the new storage;
- an append is the vector's fast path inline: its length and capacity loaded,
  a trap when the header is corrupt (length above capacity) or full to the last index, a branch on
  length == capacity to a cold block that calls the vector's growth function, then the element
  stored at data + length and the length stored one larger;
- the growth function, one per element size and called out of line (a cold call, as in the IR a
  front end emits for a growable array's growth), grows
  the capacity to the larger of twice it (at least the policy's minimum, `vector_memory_policy.sn`)
  and the length required, traps where the bytes would overflow, calls std's reallocation function,
  traps on null, and stores the new data pointer and capacity. An exact variant grows to the length
  required alone;
- a reserve (`reserve_exact`, and the one a vector literal starts with) adds the count to the length
  (a wrap traps) and, when that is above the capacity, calls the exact growth function in a cold
  block; zero-sized elements reserve nothing;
- an extend (`extend_from`) checks the source range (start + count must not wrap nor pass the
  source's length), reserves room for count more by the amortized rule, stores the length larger and
  calls the copy function from the source's data + start to the vector's data + length;
- the copy function, made once, copies a run of bytes that does not overlap as LLVM expands a
  `memcpy` of unknown size where no library call is at hand (LowerMemIntrinsics,
  `createMemCpyLoopUnknownSize`): a loop of 8-byte words over the bytes rounded down to 8, then a loop
  of single bytes over the rest;
- a closure construction with captures calls the allocation function for its environment (a trap on
  null), stores the header (the code pointer, one reference, the destructor) and each capture at its
  offset: after the 24-byte header, each aligned by the MSIR DataLayout, the size rounded to the
  largest alignment (as `خطط_بيئة_إغلاق_للاختيار` lays it out). A capture-free construction keeps
  its static environment's address.

The checks trap as the LLVM provider's lowering of the same primitives does; the blocks a lowering
adds follow the block it splits, its cold ones last. `رتب_كتل_فحص` (`runtime_checks.sn`) places a
split block's continuations in reverse postorder of the path they make, so each comes after the
blocks that branch to it: the block that takes the rest of the split block, made first, follows the
fast path that reaches it, and the path falls through, as LLVM's MachineBlockPlacement chains a block
after its likely predecessor. In the sieve benchmark the append loop lost the jump around it and the
jump back (403.9M instructions to 383.8M). Neither native backend has an instruction for
these primitives any more: a box, a closure environment with captures, a vector literal, an append,
a reserve or an extend that reaches selection is an error, as an intrinsic left for a target without
a lowering for it is in LLVM.

### Register allocation and vector length reads

When no register is free, the linear-scan allocator (`compiler/sultanc_codegen_ssa/src/register_allocation/register_allocator.sn`,
`خصص_السجلات_مع_انسكاب`) spills whichever of the new interval and the active, unfixed, unbound
intervals it could take over ends last (Poletto and Sarkar, TOPLAS 1999). A short-lived value
therefore does not go to the stack while a long-lived one holds the register.

An instruction fact carries early clobbers (`السجلات_المفسدة_المبكرة`,
`compiler/sultanc_codegen_ssa/src/register_allocation/allocation_contract.sn`) besides its clobbers: registers its sequence may
write before it has read its operands. A clobber only keeps out a value live across the
instruction; an early clobber also keeps out every value the instruction uses or defines
(`liveness.sn` adds both to the values' intervals). This is LLVM's `@earlyclobber`, and the
early-defined fixed temporary of allocators without a dedicated scratch register, where every
general register is allocatable and each instruction states the fixed registers and temporaries
it needs. On x86-64 that frees RAX, RCX and RDX for allocation. Every instruction whose encoding
uses them as scratch (division and multiplication fix RAX/RDX, shifts take CL, calls, copies,
atomics and appends stage values in them) early-clobbers all three; the rest may hold values in
them (`تعليمة_بلا_عمل_محجوز_إكس`, `allocation_constraints.sn`, checked against the encoder):
register moves, constants, add, subtract, the bitwise operations and wrapping multiply, integer
and float conversions, float operations and compares, integer compares, loads and stores of 1, 2,
4 or 8 bytes, address computations, global accesses and jumps. Two of those sequences changed so:
a two-address operation whose right operand is its destination saves it in R11 or R10, and edge
moves break cycles in R10 and carry slot-to-slot moves in R11. R10 and R11 stay reserved. Because
clobbers apply to a value's whole interval (this allocator does not split live ranges yet), a
value that any such sequence reads, or that lives across a call, never takes these three
registers; short-lived values between those instructions do.

A spilled value is split, then spilled around its uses (`خصص_السجلات_بانسكاب_حول_الاستخدامات`,
`register_allocator.sn`), on x86-64 and ARM64 alike. Its mentions at the instructions the backend
lowers through registers become pieces: one per block, cut after every call boundary, as LLVM's
greedy allocator isolates each block with uses (`tryBlockSplit`, SplitKit `splitSingleBlock`)
and its local split cuts at the gaps that hold a call's register mask (`tryLocalSplit`). A
piece is a value of its own: it starts with a reload before its first use (or with the
definition, stored to the slot after it), and its later uses read its register. Liveness treats
it as defined by that reload (`مسألة_تخصيص.مواضع_إعادة_التحميل`), and the allocator places it like
any value. A piece the allocator spills in turn is spilled around its uses, as LLVM's
InlineSpiller does (`spillAroundUses`): each mention becomes a register live at that instruction
only, which the allocator must place (it evicts spillable values for it and never spills it).
The spilled value stays in its slot, which edge moves and calls read directly; no piece has a
slot. A branch on a spilled value and a jump table's index read the piece live in their block, as
LLVM's local interval reaches the block's terminator (`ضم_استخدامات_مسكوب_تخصيص`; the lowering
finds that piece's register with `سجل_قطعة_عند`); with no piece there they read the slot. A register move (LLVM's COPY) of a spilled value joins the piece live in its
block, as SplitKit's local interval covers every use in the block; with no piece there, or once
its piece is spilled, the move reads or writes the slot itself, as LLVM folds such a COPY into
the load or the store (`foldMemoryOperand`). A piece only a move defines and nothing else in its
block reads is that move storing to the slot; one a move defines and later instructions read is
stored to the slot right after the move, on x86-64 and ARM64 alike. An instruction that reads
one spilled value twice loads it once. A value evicted for another first goes back to the queue, as LLVM's greedy allocator requeues
the live ranges it evicts: it takes another register free over all its segments if one is
(`أعد_مطرودا_مقاطع`), and is spilled only otherwise. Values evicted for these registers are split and spilled the same way in the
next round, until a round spills nothing new. Debug information keeps each original value's live
positions from before the renaming, with the slot as its location while spilled, and records each
reload as a write of its register. No spilled operand needs a register kept back for it, and no
function is allocated a second time with other registers: a constraint the allocator cannot meet
is an internal error, as in LLVM, where allocation fails only for impossible inline-assembly
constraints.

Before cutting a spilled value into one piece per block, the allocator splits it around loops
(`حلل_حلقات_مناطق_انسكاب`, `قطعة_منطقة_تخصيص`), as LLVM's greedy allocator splits a live range
around a region it keeps in a register (`tryRegionSplit`). A loop qualifies when it is natural
(found from its back edges), has one preheader as its only entry from outside, and contains no
call. In the innermost such loop around a mention, when the loop never writes the value (no
definition and no edge move into it there), every mention in the loop joins one piece. That piece
is reloaded once in the preheader, before the instructions that end it (its branches; from there
to the preheader's end the value's mentions read that piece too). Liveness treats the reload as
the piece's definition, so the piece is live into the loop's blocks and across its back edges.

A loop's piece is allocated after every other value (`مسألة_تخصيص.قطع_المناطق`). It takes a
register that no value holds anywhere over its segments. If there is none, the values meeting it
in one register give way when none of them is named where the piece is live: a value live through
the loop that only outer code reads is spilled, and the loop's value takes its register. This
follows LLVM, which keeps a split value in a register only where that register is free of
interference and evicts cheaper interference for a split product. A piece that finds no register
is spilled and cut per block, as its value was outside loops. LLVM's SpillPlacement weighs every
block by frequency to choose the region; here the region is always a whole loop, and its reload
always goes in the preheader.

In nbody the count went from 352.8M to 349.2M instructions. In matrix, where the alias analysis
keeps both data pointers live across the inner loop (above), each pointer's loop piece is reloaded
once before the inner loop, in a register that only outer-loop values held. The inner loop reads
no spill slot, and the program runs 160.7M instructions instead of 184.8M.

A local slot's address (an `alloca`, all of which are in the entry block) is a frame offset, not a
value: the x86-64 and AArch64 selectors materialize it right before each block's first reader of it
(LEA from the frame, ADD from SP), as they do a constant and as LLVM folds a static alloca's frame
index into each use (`جدول_مواضع_دالة_مسير`). No slot address lives in a register, or in a spill
slot, from the entry block on.

On x86-64 the slots of the frame, those of local values and those of spilled registers, are laid out
with the most accesses per byte nearest the stack pointer, because an offset under 128 takes one byte
of an instruction and any other takes four (`ابن_إطار_انسكاب_إكس`, as LLVM's
`X86FrameLowering::orderFrameObjects`).

The simplification then folds such an address into the memory operands that read it in the same
block, as LLVM's instruction selection matches an addressing mode (`X86DAGToDAGISel::matchAddress`,
AArch64's `SelectAddrModeIndexed`). A load, a store, a LEA or a block copy whose base holds a slot's address takes
the slot itself, the frame index (`%stack.N` in LLVM's machine code), which the x86-64 encoder or the
AArch64 allocated code (`تحميل_ذراع_موضع`, `تخزين_ذراع_موضع`) makes the stack pointer plus the slot's
offset once the frame is laid out, as LLVM's `eliminateFrameIndex` does. One whose base holds a LEA's
or an ADD's address takes its base, index and offset, and a copy of such a register holds the same
address (`اطو_عناوين_كتلة_إكس`, `اطو_عناوين_كتلة_ذراع`). A 64-bit wrapping add of a constant is such
an address too, its source plus the constant. On x86-64 an operand whose index holds `x + c` takes x
as its index and c times the scale as part of its displacement (`mov 0x10(%r13,%rsi,8)` for an
element at x + 2), as `matchAddress` folds an add under a scale. AArch64 has no base plus index plus
offset form, so an element at x + c becomes one base, the array plus x scaled (an ADD with a shifted
register, made before the first such element whose index dies there), plus c scaled: its accesses
take `[xB, #c * size]`, and the block's later elements of the same array at x + c' share xB, as
LLVM's DAG combining rewrites (shl (add x, c), k) as (add (shl x, k), c << k) and reassociates the
array in, leaving one base value and an immediate offset for `SelectAddrModeIndexed`. It folds only
while nothing redefines the register or the parts of its address, so a block parameter folds as
well. An address, a copy or a
parameter's capture (or an add of a constant whose flags nothing reads) that nothing then reads
goes, as LLVM erases a dead COPY, one from a live-in
argument register included (so a capture's register never takes another argument's register before
that one is captured). The frame still reserves the slot (AArch64: `المواضع_المطوية`), the debug
frame-address table still lists the slot's register, and a variable at the slot keeps the slot as
its location for its whole scope, as LLVM describes a variable declared at an alloca
(`dbg.declare`).

On x86-64, three more forms follow LLVM's:

- a store of a register every definition of which materializes one constant takes it as MOV r/m,
  imm (LLVM's `MOV8mi` to `MOV64mi32`; 8 bytes only for a sign-extended 32-bit immediate,
  `خزن_ثوابت_فورية_إكس`), and so does the selector's own constant store; above -O0 this runs again
  once slots and copies are gone;
- a zero extension from N bits of a value already zero-extended from at most N bits (a narrow load,
  another zero extension, or a copy of either, earlier in the block) is a copy, as LLVM folds
  `zext (load iK)` into one MOVZX (`أزل_توسيعات_صفرية_مكررة_إكس`), and a zero extension leaves the
  value as its MOVZX left it;
- the encoder writes a REX prefix only when it carries a bit or names SPL, BPL, SIL or DIL as a byte
  register, and zero-extends a narrow load into the 32-bit register (`movzbl`), as LLVM's encoder
  does.
- `append` forms the new element's address as one LEA, data + length × size, for an element of 1,
  2, 4 or 8 bytes: the length is below the capacity, whose bytes are allocated, so the product
  cannot overflow (an in-bounds `getelementptr`: no multiply, no check), and its vector and element
  prefer the first two integer argument registers, which the sequence reads them from.

Since a constant is materialized in each block that reads it, two consequences follow, both as in
LLVM:

- an edge that leaves a loop and passes a constant to the block after it (`let count = 0;` after a
  `while`, promoted to a block parameter) gets a block of its own, which only branches on with the
  same arguments, so the constant is materialized once on the way out and not on every iteration
  (`compiler/sultanc_msir_transform/src/utilities/break_critical_edges.sn`, after the longhand overflow
  checks, for the consumers that select natively; LLVM's PHI elimination splits such an edge
  itself, `SplitPHIEdges`);
- on x86-64 and AArch64 a constant materialization that nothing later in its block reads, before
  the register is defined again, goes (`احذف_ثوابت_ميتة_محليا_كتلة_إكس`,
  `احذف_ثوابت_ميتة_محليا_كتلة_ذراع`): its reader there took the constant as an immediate, or (a
  fused check's constant, moved into K) a second materialization of it comes first. A register
  qualifies only when every read of it, in every block, follows a definition in that block, so it
  is never live into a block.

Both native targets allocate with lifetime holes (`بالمقاطع`): two values whose live positions only
interleave may share a register, so a value read at the top of a loop and again in one arm leaves
its register free elsewhere.

Before the scan, copies are coalesced (`ادمج_مجالات_النقلات`, `register_allocator.sn`), as LLVM's
RegisterCoalescer does: the source and destination of a register move, a two-address operation's
left operand and its result, and an edge move's argument and block parameter become one value
when their segments meet only at instructions where one ends in an operand and the other starts
with the result that may take that operand's register. Ties go first, then the edge moves, then the
other copies, each kind heaviest first by the loop depth of its position. A value that is fixed to a register, already spilled, or part
of a constraint conflict is never merged. A group whose tie could not be joined is frozen. The
group is allocated as one value with the union of the members' segments, call crossings and
clobbers. Each member then takes the group's register, or is spilled with it. Its debug
information keeps its own segments, so every value still has one location for its whole life. The
test is `tests/*/language/optimization/shared_registers.sn`.
A division by a constant is a copy of its source into its destination as well: the sequence reads
the source before it writes the destination, its last instruction (on x86-64, a 64-bit signed
division reads the source directly instead of through a scratch copy). In collatz, joining the
loop's block parameters with their next values, and the division with its source, took the inner
loop from 1001.7M to 817.8M instructions; loop dropped from 402.8M to 362.7M.

The copies left after coalescing are guided by hints (`ابن_تلميحات_نقل_تخصيص`):

- a value defined by a move, or by an operation that reads its left operand only in its first
  instruction (x86-64 two-address forms; AArch64 add, subtract, wrapping multiply and the bitwise
  operations, register or immediate, `يقرأ_أولا_ذراع`), first tries its source's register, which
  that source may hold up to this very instruction;
- a value copied into a fixed register (a call's argument register, a return's) would rather be in
  that register, as LLVM hints a COPY's virtual register with the physical register it is copied
  to; the move reads the value before it writes the register, as LLVM's slot indexes put a use
  before a def, so the value may hold the register up to that move, both when it takes this hint
  and when it takes its own source's register;
- a block parameter tries its edge argument's register, and an edge argument that no move defines
  tries its parameter's register. A loop's next value (`i + 1`) then lands in the register of the
  value it replaces whenever their lives do not meet, and the back edge's move becomes a self-move,
  which emits nothing;
- a register a call would rather read an argument from is carried back along the moves that build
  that argument, so the value is computed in the argument register instead of being copied there;
- when that preferred register is held over the value's segments by one other value that is neither
  fixed nor bound, does not prefer it itself, costs no more and has every segment after the last
  pruning of the reservation lists, and, when it holds that register by its own move hint, breaks
  a copy that weighs less than the reads it saves (by the loop depth of their positions; a block
  without successors, a report's trap or a return, earns nothing), as LLVM's tryHintRecoloring
  recolors only when the frequency of broken copies goes down, that value moves to another register free over all its segments
  and the preferred one is taken (`أعد_تلوين_شاغل_مفضل_مقاطع`), as LLVM's greedy allocator evicts a
  cheaper interval from a hinted register and recolors it. A slot's address, rematerialized in every
  block that reads it, is one virtual register: without this the register it lost at the function's
  first copy was lost at every reader, and the sieve's append loop swapped its two arguments through
  a third register on every iteration.

A checked multiply, a division, a remainder and a shift read their operands again after writing
the destination on AArch64, so they take no hint. Which block follows which is MSIR's order, exits
last (block placement, above); within it, fall-through, inverted conditional
branches and jump threading belong to each encoder: `شفّر_فرع_مخطط_ذراع` on AArch64 and
`شفّر_فرع_مخطط_إكس` on x86-64, so a conditional branch whose edges carry no moves is never
followed by a jump to the block laid out next. Coalesced edge moves make more edges move-free. On
x86-64 a branch takes its 2-byte form where its target is within 127 bytes
(`x86_64/branch_relaxation.sn`: every branch starts short, and those out of reach grow until none
does).

Both encoders then align code (`compiler/sultanc_codegen_ssa/src/emit/code_alignment.sn`): a function starts
at the target's function alignment, and the first block of a loop starts at its loop alignment
after no-op padding when it is entered by falling through less often than by its branches. There are
no block frequencies, so an edge that enters a loop counts as the rare one and an edge inside it as
the frequent one. On x86-64 functions start at 16 and loops at 16 when that takes at most 10 bytes
of padding, else at 8, with multi-byte NOPs; ARM64 Linux functions start at 16 and loops at 32 with
at most 15 bytes of padding, and the function that has such a loop starts at 32; ARM64 macOS and
Windows align neither.

A bounds check loads the whole vector to take its length. When that load has no other use and the
length call follows it, the native selectors read the length through the place
(`تحميلات_للطول_فقط_مسير`, `compiler/sultanc_middle/src/msir/user.sn`) instead of copying the whole header to
the stack first.

### The float register classes

#### x86-64

The x86-64 allocation problem has two register classes
(`compiler/sultanc_codegen_native/src/x86_64/allocation_constraints.sn`): the general registers and the
float class, XMM0-XMM13 (physical registers 16..29; XMMn is 16 + n). `صنف_سجلات_عائمة_دالة_إكس`
puts a virtual register in the float class when a 32- or 64-bit float operation or a float register
of the ABI names it (arithmetic, a compare's operands, a conversion's float side, a parameter, a
call's argument or result, the returned value), or a register move or an edge move joins it to one
that is in the class, and every instruction that names it can take an XMM register. Besides those
operations these are register and edge moves, constants (XORPS for +0.0, a load from the constant
pool otherwise), 4- and 8-byte loads and stores, and spills. Any other use (an integer operation, an
address, a bitcast's integer side) keeps the value in the general registers, and a move between the
classes is one MOVQ or MOVD. The upper bits of a 32-bit float carry nothing.

XMM14 and XMM15 are the encoder's scratch, for an operand left in a general register. The sequences
that use XMM0..XMM5 themselves (16-byte copies, minimum, maximum, copysign) clobber them. Every call
clobbers the whole class: System V preserves no XMM register, and SultanC's internal convention may
change XMM6-XMM15 on Windows as well (a `@@c_abi` function there that calls a SultanC function saves
them, with aligned 16-byte moves). A float live across a call is therefore spilled around it. Only in a
`@@c_abi` function of Windows does a call of another C function keep RSI, RDI and XMM6-XMM15, as the C
convention there says (`نداء_سي_يحفظ_إكس`): such a function saves only the ones it writes itself.

The encoder takes either class wherever the class may appear (`ألحق_نقل_سجل_إكس`, the loads and
stores, `ألحق_حساب_عشري_إكس`): with the destination in an XMM register, ADDSD/SUBSD/MULSD/DIVSD
work in place (`d := a; d op= b`); a spilled float is reloaded into a spill scratch register, a
general one, which every such position also takes. DWARF numbers XMM0-XMM15 17..32 and CodeView
154..169.

#### ARM64

The ARM64 allocation problem has the same two classes
(`compiler/sultanc_codegen_native/src/arm64/allocation_constraints.sn`): the float class is V0-V7 and
V18-V28 (physical registers 32..39 and 50..60; Vn is 32 + n, a value being a 32-bit float in its S
view or a 64-bit one in its D view). AAPCS64 and Apple's arm64 ABI pass float arguments and results in
V0..V7 and preserve only the low halves of V8..V15, which no function uses; the encoder copies memory
through V16/V17 and stages float operations in V29..V31. Every call clobbers the class, and a float
live across a call is spilled around it, as on x86-64. `صنف_سجلات_عائمة_دالة_ذراع` marks the registers
the way x86-64 does, through the inference both targets share (`صنف_سجلات_عائمة_تخصيص`,
`compiler/sultanc_codegen_ssa/src/register_allocation/allocation_contract.sn`): a float operation
(arithmetic, FMADD, a compare's operands, a conversion's float side) and a float register of the ABI
prefer the class, register and edge moves join registers, and a register any of whose instructions
cannot take a V register stays general. One FMOV moves a value between the classes. DWARF
numbers V0-V31 64..95.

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
`حل_خطة_واجهة_دالة_خارجية_للهدف` in `compiler/sultanc_abi/src/queries/target_abi_resolution.sn` and used by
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
one place (`compiler/sultanc_codegen_llvm/src/lowering/abi_parts.sn`): float, double and iN parts, `[N x T]`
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
backends pass every indirect aggregate argument as the address of a copy in a frame slot of its
own, made right before the call (the AArch64 selector, the only native target whose C ABI passes
structures by address, as LLVM's `CreateStackObject` and memcpy), so a foreign callee may write it. x86-64 SysV passes large structures by value on the stack.

### Release and drop glue

Release (`release`) of an affine box lowers in every backend to an ordinary call of the std release
provider bound by MSIR (`مزودات_تخصيص_الذاكرة.التحرير`), shared through `نداء_تحرير_مكيف_للهدف` in
`compiler/sultanc_abi/src/queries/runtime_primitive_query_context.sn`. Releases of other owned values, that
is the drops MSIR lowering schedules and explicit `release`, never reach the backends as such. The
ownership-glue pass (`compiler/sultanc_msir_transform/src/lowering/ownership_glue.sn`) rewrites each into the type's drop
glue, whose storage releases are calls of the same provider. See [Safety Flow](safety-flow.md).

### LLVM aggregate copies

The LLVM provider emits fixed-size aggregate copies as `llvm.memcpy.inline`
(`ابن_نسخ_ذاكرة_ثابتة_إل_إل_في_إم`, `compiler/sultanc_codegen_llvm/src/lowering/values.sn`), because plain
`llvm.memcpy` becomes a call of libc `memcpy` above LLVM's inline threshold and SultanC executables
link no C library.

## The LLVM provider

`compiler/sultanc_codegen_llvm` lowers verified MSIR to LLVM IR through the LLVM C API and runs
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

A variable bound to the address of its own storage (a `*T` value, an alloca or a getelementptr of
the LLVM form, for a variable of T) is declared there (`#dbg_declare`), as an LLVM front end
declares a variable at its alloca; a variable of a pointer Type bound to a pointer is that value
(`سجل_قيمة_تصحيح_إل_إل_في_إم`). A value's record goes right after its definition (a phi's after
the phis of its block, an argument's first in its block), as an LLVM front end emits a `dbg.value`
right after the instruction it describes, so the variable has its value from its own line on; at
the end of the block it was missing at a breakpoint on the next line (`موضع_بعد_تعريف_تصحيح_إل_إل_في_إم`).
An inlined call's copy of a parameter is the callee's parameter itself
(`معامل_أصلي_تصحيح_إل_إل_في_إم`), as LLVM's inliner keeps the callee's `DILocalVariable` and tells
the instance apart by `inlinedAt`: a local of the caller's numbering would be no formal parameter of
the inlined call. A raw kernel call passes an address argument as `ptrtoint`, chosen
by the LLVM value's type: in the LLVM form a reference or a box is a `ptr` too.

A variable whose only value in the function is a function constant is recorded once, in the entry
block (a text constant is built there for it), as LLVM describes a variable with one constant
location by `DW_AT_const_value` (`ثوابت_تصحيح_وحيدة_إل_إل_في_إم`).

At O2 the loop idiom recognizer turns copy and fill loops into `llvm.memcpy` and `llvm.memset`,
which become calls of libc `memcpy` and `memset`, and SultanC executables link no C library. Before
the passes, every defined function gets the `"no-builtins"` attribute (`optimization.sn`,
`علّم_دوال_مستقلة_إل_إل_في_إم`), as a freestanding build requires. After them, each remaining
constant-length `llvm.memcpy` or `llvm.memset` is switched to its `.inline` form
(`ضمن_نسخ_مضمن_إل_إل_في_إم`), which the code generator always expands inline.

The provider reports the kind of output it emitted, object or assembly. An object request for a
target whose declared machine output is assembly (NVPTX, XCore) fails with
`llvm.object-output-unsupported`; assembly is never reported or written as an object. `--emit=asm` runs
the same code generator with LLVM's assembly printer, comments on except for XCore (`back/target.sn`).

## Compiler working memory

The compiler releases its working data as it goes (see "Storage reclamation" in
[Safety Flow](safety-flow.md)), but allocation volume is still CPU time and peak memory, so
per-function working data is sized and reused deliberately.

- MSIR verification (`compiler/sultanc_msir_transform/src/validate/verifier.sn`) owns one value-definition index for the whole
  program, rebuilt in place per function with a logical length (`فهرس_تعريفات_قيم_مسير.العدد`).
- The x86-64 allocation problem (`compiler/sultanc_codegen_native/src/x86_64/allocation_constraints.sn`)
  builds the target's caller-saved register list once per function. Every call fact shares that
  read-only list, and liveness copies clobbers into its own interval lists. The spill
  scratch-register list is likewise built once per function in `allocated_code.sn`. CFG edge
  de-duplication scans only the current block's edges.
- The linear-scan worklists (`compiler/sultanc_codegen_ssa/src/register_allocation/register_allocator.sn`, `جدول_تخصيص_خطي`) are
  compressed arrays (offset plus flat) filled by a stable counting sort, the layout LLVM's
  linear-scan allocators use for start-ordered interval lists. Iteration order is the order of the
  start positions.
- MSIR lowering keeps one locals table per function (`حالة_خفض_دالة.المحليات`,
  `compiler/sultanc_msir_build/src/functions/code_generation_module.sn`) with an undo log (`سجل_المحليات`), as a scoped
  symbol table does. A branch, a loop, a match arm or a pattern alternative marks the state
  (`علّم_حالة_خفض`) and returns to the mark when it ends (`ارجع_إلى_علامة_خفض`), and a scope exit
  removes its locals from the end (`اقصر_محليات_حالة_خفض`), so control flow costs the changes it makes
  and not the size of the table. When a single branch goes on after the others end, its changes are
  redone from the mark (`احفظ_فرعا_وارجع_خفض`, `أعد_فرعا_خفض`). A match expression, lowered after its
  statement, works on the one independent copy of the state (`لقطة_حالة_خفض`).

## Object emission

The object layer serializes already-selected machine code and data. It owns sections, symbols,
relocation encoding, object-format metadata, and Mach-O, ELF or WebAssembly serialization.
Architecture encoders emit relocation intent and the object writer maps that intent to the
format-specific relocation. For mutable globals, the shared native-output model provides
initialized bytes, alignment and the canonical global identity, and the Mach-O and ELF writers place
the data and create the required symbols without a second global model.

`--emit=asm` writes the same object as text (`compiler/sultanc_codegen_native/src/object/assembly/`). The encoders keep
the machine instructions next to the bytes they encode, `object_view.sn` reads the sections, symbols and
relocations of the finished object, and `text_writer.sn` prints both: instructions through
`x86_64/instruction_printer.sn` and `arm64/instruction_printer.sn`, data, frame, line and debug directives through
the other files of the folder. The x86-64 encoder gives a branch the size the target's assembler gives it, so the
assembled text has the object's code. The printers match every instruction form by name, so a new form does not
compile until it has its text.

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
`compiler/sultanc_codegen_native/src/wasm32/` replaces the selection, allocation and encoding stages with
one lowering. Every MSIR value owns a local: a scalar, or the i32 address of aggregate storage in a
shadow-stack frame. The CFG is structured over the dominator tree (`structured_control_flow.sn`): loop headers
become `loop` and merge nodes `block`, after Ramsey's "Beyond Relooper". A cycle entered at more
than one block is made reducible first, as LLVM's WebAssemblyFixIrreducibleControlFlow does: a
dispatch node with its own i32 label local becomes the cycle's single entry, every edge into one of
the entries sets the label and goes to the dispatch node, and the dispatch node branches on the label
to that entry. Calls follow the portable SultanC ABI plan from the target ABI owner.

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
`compiler/sultanc_codegen_native/src/object/wasm_object.sn` maps them to the tool-conventions relocations, symbols
and segments of a relocatable WebAssembly object, which SultanC's WebAssembly linker
(`compiler/sultanc_link/src/wasm/linker.sn`) links into the final module. Storage services are the std
allocation providers bound in MSIR, and the WASI `_start` passes the entry's status to the std
process-exit provider. No C runtime is involved, and the LLVM provider follows the same contracts.

Debug information follows the same owners as the other native paths. The selector records the source
origin of every MSIR instruction's byte range and the local of every MSIR value (`encoded_code.sn`).
`native_output.sn` turns them into the machine debug context: line ranges, and value locations as the
`محلي_ويب_أسمبلي` kind of `sultanc_codegen_ssa/src/debug/model.sn`, serialized as `DW_OP_WASM_location`. The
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
`R_WASM_TABLE_INDEX_REL_SLEB`. The WebAssembly linker (`sultanc_link/src/wasm/linker.sn`) owns everything else:
the `dylink.0` section, GOT entries, the imported memory, table and bases, runtime data fixups in
`__wasm_apply_data_relocs`, and exports. Shared-module inputs are read by
`sultanc_link/src/wasm/dynamic_ingest.sn`.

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
