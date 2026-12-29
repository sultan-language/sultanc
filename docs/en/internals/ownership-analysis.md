[العربية](../../ar/internals/ownership-analysis.md) | **English**

# Ownership Analysis and Drop Elaboration

This page describes how SultanC decides ownership legality and destruction, and how the result
reaches every execution consumer as finalized MSIR. It is written for compiler contributors and
complements [Safety Flow](safety-flow.md), which describes the rules the analysis enforces, and
[Ownership and Destruction](../reference/ownership.md), which describes the language semantics.

One ownership analyzer operates on MSIR, in three parts over one shared dataflow engine
(`احسب_حالات_دخول_شبكة_مسير`, `compiler/sultanc_msir_transform/src/drop_elaboration.sn`):

- **Lifetime analysis** decides where each borrow ends: at the last use of the local that holds it,
  computed backward on MSIR ([Borrow regions](#borrow-regions)).
- **Ownership checking** decides the legality of moves, initialization, borrows (against the borrows
  live at each point) and escapes, for every function and every generic template, in a compilation and
  in a tooling request alike ([Legality](#legality)).
- **Destruction elaboration** turns the obligations into the destruction finalized MSIR performs, after
  the checking and on the same dataflow ([Drop elaboration](#drop-elaboration)); it is the one
  destruction mechanism.

The frontend checks no ownership rule; it states the analyzer's errors as diagnostics.

## The previous path

Before this change, ownership was decided and applied in three places:

1. **SSF in the frontend** (`compiler/frontend/ssf`) walked each function's syntax tree, tracked
   the state of every local (initialized, moved, released, possibly one of them after a merge),
   borrows and their holders, and rejected illegal programs. It also recorded ownership facts for
   lowering (`ownership_facts.sn`): the source position of every local-name use that moves the
   local out, and which locals are borrowed views.
2. **MSIR lowering** (`compiler/sultanc_msir_build/src/scope/cleanup.sn`) read those facts while it lowered each
   function and inserted destruction directly: a boolean drop flag place for every owner, stores
   that set and cleared the flags, and a conditional branch around every scope-exit destruction.
3. **Ownership glue** (`compiler/sultanc_msir_transform/src/lowering/ownership_glue.sn`) rewrote every release primitive
   into the drop glue of the value's type, inside lowering, before the program was first verified.

Destruction policy was therefore fixed while the source was lowered, from facts keyed by source
positions, and no verified MSIR ever existed before the flags did.

## The pipeline now

```text
source
  |
  v
parsing, names, types, patterns          (frontend)
  |
  v
memory classification of types           (frontend: owning, plain, borrowed)
  |
  v
lowering to initial MSIR                 (every local a place, ownership operations,
  |                                       no drop flags, the source of every use,
  |                                       borrowed views decided on the MSIR of their values;
  |                                       then each generic template, for the analysis only)
  |
  v
structural verification of initial MSIR  (تحقق_برنامج_مسير_أولي)
  |
  v
ownership legality analysis              (lifetimes: where each borrow ends, from liveness;
  |                                       moves, initialization, borrows, escapes, on the
  |                                       same dataflow)
  |
  v
drop elaboration                         (initialization dataflow on the CFG)
  |
  v
ownership glue                           (type-specific destruction and copies)
  |
  v
verification of finalized MSIR           (تحقق_برنامج_مسير: no ownership operation left)
  |
  v
verification, runtime checks, optimization, verification
  |
  v
Native (x86_64, ARM64, wasm32), LLVM, interpreter
```

The driver (`compiler/sultanc_interface/src/compiler_driver.sn`, `نفذ_سياق_تجميع`) owns the sequence. Lowering
returns initial MSIR; the driver verifies it, runs the ownership legality analysis
(`حلل_شرعية_ملكية_برنامج_مسير`, `compiler/sultanc_ssf/src/ownership_legality.sn`), which rejects the program
with its diagnostics if any use is illegal, then calls `أتمم_ملكية_مسير_مخفض`
(`compiler/sultanc_interface/src/msir/module_builder.sn`), which runs drop elaboration and then ownership glue, and
verifies the finalized program with the canonical verifier before any later pass reads it.
Initial MSIR and finalized MSIR are two stages of the same representation: the same program value,
the same places, values, blocks and block arguments. Nothing between the two verifications other
than drop elaboration and glue receives the program, and nothing after the second one can receive
an ownership operation.

## Who owns what

| Fact | Owner |
|---|---|
| Name resolution, type identity, type checking, pattern semantics | frontend |
| Ownership class of a type (owning, plain, counted, borrowed) | memory classification (`compiler/sultanc_trait_selection/src/memory`), cached per type for lowering and glue (`املأ_تصنيفات_ملكية_مسير`) |
| Plain generic type parameters | a `Copy` bound, recorded by the analysis of generic templates (`compiler/sultanc_interface/src/msir/template_legality.sn`) in lowering's copy of the memory facts (`قيد_معامل_نوع_عاديا`); an instantiation proves the bound at the call |
| Where each borrow ends | the lifetime analysis on initial MSIR (`compiler/sultanc_ssf/src/borrow_liveness.sn`), from the liveness of the local that holds it |
| Legality of moves, initialization, borrows, lifetimes, escapes | the ownership legality analysis on initial MSIR (`compiler/sultanc_ssf/src/ownership_legality.sn`), for functions, closures, compile-time blocks and generic templates |
| Which locals are borrowed views | lowering, from the MSIR that computes the value a local is given (`قيمة_مستعارة_عروض_خفض`, `compiler/sultanc_msir_build/src/scope/ownership_markers.sn`) |
| How an ownership error is stated | the frontend's diagnostics builder (`تشخيصات_خطأ_تدفق_سلامة_بالرموز`, `compiler/sultanc_interface/src/analysis/semantic_pipeline.sn`); the error type is `compiler/sultanc_middle/src/ownership_errors.sn` |
| The identity of a source local in MSIR | its place, which names the local's symbol (`مكان_محلي_مسير.المحلي`), declared by `تصريح` |
| What the language does with each owner (initialize, give up, scope exit) | lowering, as MSIR ownership operations (`compiler/sultanc_msir_build/src/scope/cleanup.sn`) |
| Where each owner holds a value, and the destruction that follows | drop elaboration (`compiler/sultanc_msir_transform/src/drop_elaboration.sn`) |
| How a value of a given type is destroyed or copied | ownership glue (`compiler/sultanc_msir_transform/src/lowering/ownership_glue.sn`) |
| That finalized MSIR holds no ownership operation | the canonical verifier (`compiler/sultanc_msir_transform/src/validate/verifier.sn`) |

## Source locals in initial MSIR

Every source local is an MSIR place: a `let` (the variables of a `for` header included), a
parameter, a match binding, a closure parameter and a closure capture. Lowering gives each one its
place where it is bound (`compiler/sultanc_msir_build/src/scope/cleanup.sn`, `ثبت_محلي_خفض`):

- **Identity.** The place instruction (`مكان_محلي_مسير`) names the local's symbol in `المحلي`, and
  the text form shows it (`place.local mutable symbol N`). The symbol is the local's identity, not
  a source span. A place lowering makes for itself (a temporary owner, a drop flag) names none.
- **Where the place is.** Every local's place is in the function's entry block (the prologue), as
  LLVM keeps every `alloca` there. Which places own is stated, not read from where they are: the
  frame's close drops the places an ownership operation other than a declaration names (an
  initialization, a move out, a destruction obligation). Each place is therefore allocated once
  per call and dominates every use. Code without a drop frame (a compile-time block) puts the
  place in the current block.
- **Declaration.** Where the declaration executes, lowering states `تصريح` (`local.declare`) on the
  place: from there the place holds no value. This is the explicit uninitialized state, and a loop
  that declares a local restates it on every iteration. Its debug location is the declaration's:
  the declared name for a `let` and a parameter, the enclosing statement for a match binding, a
  closure parameter and a capture.
- **Reads and writes.** A value the local is bound with (an argument, a matched part, a capture) is
  stored right after `تصريح`, and an owner is then initialized (`تهيئة`). Every read is a load of
  the place and every assignment a store. Lowering tracks neither a value nor an initialization
  state for a local: a read before any store is a load of a place that holds none, and lowering
  does not reject it. Branches, merges and loop heads pass no block argument for a local; they
  share its place.
- **Provenance.** The origin of `تصريح`'s debug location is the declaration's span. The name
  context maps the symbol to its declaration span (`نطاق_تصريح_رمز_عند`), which is the span a
  diagnostic reports as "declared here".
- **Debug data.** Every local's place is recorded with its symbol (`مكان_محلي_تصحيح_مسير`), and
  its slot is bound to its debug variable, an owner's too: its bytes stay there once its value
  moved away. At -O0 the slot is the variable's only location (`اجعل_الخانات_مواقع_المحليات_تصحيح_مسير`,
  `sultanc_msir_transform/src/utilities/promote_memory_to_register.sn`): a value an assignment also bound to the variable would go stale once the
  slot is written again or through a reference.
- **Code shape.** Above -O0, promotion (`compiler/sultanc_msir_transform/src/utilities/promote_memory_to_register.sn`) turns these places back
  into values: a scalar whatever its stores, any other Type when it is stored once before its loads.
  A member read projects a local's place only once the local lives in storage anyway: an owner, a
  local whose address or member was taken, or a local alive across control flow
  (`ربط_محلي_خفض.مخزن`). A local read only whole keeps the whole load that promotion replaces by
  its stored value. At -O0, where no pass runs, every local stays in its frame slot.

Lowering still rejects programs it cannot represent (`خطأ_خفض_مسير`, `compiler/sultanc_msir_build/src/expressions/value.sn`):
an unresolved Type or name binding, a missing semantic fact, an unsupported statement, expression
or external function, inconsistent external or allocator or panic-handler declarations, a
module constant that is not constant or traps, an opaque Type argument a generic instance
needs the layout of, an operator a Type does not define, and builder failures. None of them is
about initialization or moves: a program with a use before initialization or a use after a move
still lowers to initial MSIR. When a program cannot be lowered to run, its ownership is analyzed
on the analysis-only lowering ([Tooling](#tooling-and-programs-that-cannot-run)), and its ownership
errors, if any, are the ones reported.

The kernel-call memory proof of the verifier accepts a typed reference read from a source local's
place, as it accepts one from a parameter or a block parameter (`هل_مرجع_نطاق_نداء_موثوق`,
`compiler/sultanc_msir_transform/src/validate/verifier.sn`): a reference parameter now reaches a call through its place.

## Ownership in initial MSIR

Initial MSIR keeps the distinctions destruction needs in the canonical model, extended by one
operation (`compiler/sultanc_middle/src/msir/instructions.sn`, `ملكية_مكان_مسير`):

- **Owner storage** is an ordinary function-local place (`مكان_محلي`). Every owner — a local, a
  parameter, a match binding or a temporary that owns its value — has one, allocated in the
  function's entry block. There is no second storage identity and no separate ownership
  representation.
- **Ownership operations** name a function-local place and define no value. The first names any
  source local's place, the others an owner place:
  - `تصريح` (printed `local.declare`): the local's declaration (above).
  - `تهيئة` (printed `owner.initialize`): the place now holds a value its owner must destroy. It
    follows the store that initialized or assigned it.
  - `تسليم` (`owner.give_up`): the value left the owner. Drop elaboration derives it for every
    read that moves the value out (below); lowering states it only where it takes a value apart
    itself: a closure capture, a match arm that moves parts of the scrutinee out, and
    `return local.field`.
  - `إسقاط` (`owner.drop`): a potential destruction obligation. Lowering states one at every scope
    exit (block end, `break`, `continue`), before every assignment (for the old value), in each block of the
    function's drop chain for its owner (the blocks a return goes through, sharing one per owner), and in
    the function's exit block for every owner. A merge into the chain or the exit, from which only
    obligations and the return follow, is not a merge conflict: no use reads its state.
- **Reads and writes** of storage are the existing loads and stores. **Copies** that keep the
  source owner are explicit: the copy primitive, rewritten into clone glue, and the retain of a
  counted value (a function value or an aggregate of plain members and function values).
- **References** are the existing place-to-reference operation; **field and index projections**
  are the existing field and index places. **Arguments, returns and captures** are calls, the
  return terminator (through the drop chain and the exit block, which hold the obligations) and closure
  constructions.
- **Values without an owner place** (a temporary no local owns, the old value of an assigned
  field, a discarded call result) are destroyed unconditionally where lowering knows their last
  use; they are not obligations.

The structural verifier checks that an ownership operation names a function-local place it is
dominated by and defines no value (`ملكية_على_غير_موضع_محلي`), and that finalized MSIR holds none
(`ملكية_بعد_التفصيل`).

## Drop elaboration

`فصل_إسقاط_برنامج_مسير` processes each function independently.

1. **Owners.** Every place named by an ownership operation other than `تصريح` is an owner,
   numbered in first-seen order. `تصريح` changes no state here (an owner's scope exit already
   left it holding none) and, like every ownership operation, leaves no instruction; a function
   without owners only loses its declarations.
1. **Moves derived from MSIR.** A read of an owner is a load of its place. The read moves the
   value out when the loaded value reaches a use that takes ownership: a store (but not one into
   the place of a source local that is no owner: a borrowed view initialized from the value leaves
   it to its owner), an argument of a
   call of a SultanC function, an external function or a function value (parameters own their
   values), a member of an aggregate, a vector, a tagged value or a box, a closure capture, a
   block argument, a returned value, or the owning argument of the three primitives that consume
   one (release, the appended element of append, leak). A retype of an owned sequence and a payload
   read out of an owned box pass the question back to their source, and a derived value that owns
   nothing (a vector viewed as a slice, a plain payload) takes nothing. Any other use reads the
   value in place. Each move becomes `تسليم` right after its load, unless no use in the load's
   own block takes the value: then the move happens at each use that does, on the paths that
   reach one. A match arm that binds the whole scrutinee takes it where the arm is entered, so the
   arms that do not bind it leave it to its owner, which destroys it
   (`tests/*/language/ownership/match_scrutinee_moves.sn`). An exchange of two places
   (`بدّل`) moves nothing: lowering states `تهيئة` for both owners after it.
1. **Owners split into their members** (`قسم_مالكين_منقولين_جزئيا_تفصيل`). An owner whose
   members are moved out (a moving load of a place reached from the owner's place through
   members only; an assignment's old value, released right after its load, is not one) becomes
   several owners: the members on the moved paths are split down to the
   moved ones, and each leaf (a moved member or a sibling of one) is an owner of its own, with
   its place emitted right after the owner's place is defined, in declaration order. Every
   ownership operation of the owner is repeated on its leaves, and the owner itself keeps only
   its initializations: it stays an owner, so a value stored into it still moves there, and it
   has no obligation left. A moving load of a leaf is rewritten to load the leaf's place, so its move is a
   `تسليم` of that leaf; a moving load of a member above the leaves, or of the whole owner,
   gives up the leaves under it. An assignment into a member (the old value is loaded and
   released, then the new one stored) releases the leaves under it through `إسقاط` and states
   `تهيئة` for them after the store. The dataflow below then tracks each leaf, and every leaf
   gets its own flag where it needs one.
   An enum a moved path leaves through a constructor's payload (the payload place operation
   `مكان_حمولة_مسير`, a path step `إسقاط_حمولة_مسار_مسير`) splits by constructor: its parts are the
   payloads of each constructor moved out of, and it stays an owner of its own, so every
   operation on it stays and is repeated on those payloads, except an initialization: they hold
   nothing until a move tells which constructor the enum holds. The first move out of a
   constructor's payloads in a block gives up the enum and initializes each owning payload of that
   constructor (`ألحق_تحرير_حمولات_تفصيل`); the move itself is then the `تسليم` of its payload.
   At the scope's end the enum is destroyed whole if no move gave it up, and otherwise each payload
   still held is, each through its flag where only some paths moved
   (`tests/*/language/destructors/match_payload_moves.sn`).
2. **Initialization dataflow.** For each owner and each block entry the pass computes one of four
   states: unreached, holds no value, holds a value, holds a value on some paths only. The entry
   block starts with every owner holding no value. `تهيئة` sets "holds a value"; `تسليم` and
   `إسقاط` set "holds no value". A join takes the least state above both inputs, so "holds a value"
   joined with "holds no value" is "on some paths only". A worklist re-processes a block whenever
   its entry state changes. The lattice has height three, so loops converge: a back edge that
   carries "moved" into a loop head that was entered with "holds a value" changes the head once,
   to "on some paths only", and no further.
3. **Flags only where needed.** An owner needs a run-time flag only if one of its obligations is
   reached in the "on some paths only" state. Its flag is a boolean place allocated at the start
   of the entry block and initialized false.
4. **Rewriting.** Each block is rebuilt with the state reaching its entry:
   - an obligation reached holding a value becomes an unconditional load and release;
   - an obligation reached holding no value is dead and removed;
   - an obligation reached on some paths only becomes `if flag { flag = false; release(load place) }`,
     which splits the block; the original terminator ends the last part;
   - for flagged owners, `تهيئة` stores true and `تسليم` stores false; for the others they leave
     no instruction;
   - instructions in unreachable blocks lose their ownership operations.

Every replacement keeps the debug location of the operation it replaces. A value is released only
where the dataflow says its owner holds it, and the state becomes "holds no value" at the release,
so a moved or released value is never destroyed, and no value is destroyed twice. A partially
moved local is destroyed member by member, through the split above. A match arm whose
scrutinee is an owner local, and whose owning bindings are all reached through record fields,
tuple elements and constructor payloads (the last only while the value keeps an owning part the
arm does not bind, `بقية_مالكة_خفض`), loads each bound member from the local's place
(`مسارات_روابط_حقول_خفض`, `حمل_عضو_مميز_خفض`, `compiler/sultanc_msir_build/src/scope/cleanup.sn`) and records
each load as a read of the local with the binding's span, so drop elaboration moves just those
members out: the local is partially moved and the split above destroys the rest where its scope
ends. Any other arm that moves parts out of an owned scrutinee (a temporary, a binding under an
alternative or a sequence) gives up the scrutinee (`تسليم`), and lowering makes
each part no binding takes an owner of the arm with no name, declared before the arm's bindings
(`ملك_أجزاء_غير_مربوطة_خفض`, `compiler/sultanc_msir_build/src/scope/cleanup.sn`): it is destroyed where the arm
ends, after the bindings, in the order a temporary would be. A match over an owner local each of
whose arms reads it by members alone (`مسارات_قراءة_نمط_خفض`) records the scrutinee's own read as
an inspection (`صنف_استخدام_فحص_مسير`), which the legality analysis does not check, and reads each
member an arm tests (an enum's tag, which reads the enum whole, or a literal) or copies where the
match begins (`اقرأ_مميزا_بالأعضاء_خفض`, `compiler/sultanc_msir_build/src/statements/statement.sn`); the members the
arms move are read where they move. So a second match on a partially moved local is legal while
its arms read none of the moved members (`tests/*/language/destructors/match_after_member_move.sn`).

### Moves out of a box

Moving the payload out of a box an owner holds (`append(items, *boxed)`, `take(*boxed)`, or
`take(**outer)` for a box held in a box) moves the box: its owner gives it up. The box's own cell
must still be released, without destroying the payload, which now belongs elsewhere. Right after
each such payload load, the derivation emits the release primitive on a reference to the box's
payload place. A reference owns nothing, so ownership glue leaves that release as it is: it is the
raw storage release the backends and the interpreter adapt, the same one a box's drop glue ends
with after destroying the payload. No second destruction mechanism exists. The release happens
exactly where the move happens, so only on the paths that move (a conditional move, a loop
iteration, a branch that returns); on the other paths the owner still holds the box and destroys it
whole, payload included. A payload read without a move (`length(*boxed)`), and a borrowed view
initialized from it (`let seen: string = *boxed;`), move nothing: the store into the view's place
is not a move, and the owner destroys the box at its scope exit
(`tests/*/language/ownership/box_payload_moves.sn`).

A member of the payload moved out alone (`take((*b).first)`) is a partial move of the box's owner
through the payload: both analyses walk a payload place whose box is loaded from an owner place
on to that place, with the payload step (`إسقاط_فك_مسار_مسير`, metadata.sn) in the path. The
legality analysis reads a box loaded only to reach members of its payload as those members
(`مكان_أعضاء_صندوق_شرعية`), so `(*b).second` stays usable while `b` and `(*b).first` are not.
Drop elaboration splits the owner as it splits a record, since a box always holds its payload:
its parts are the payload's members and the box's cell, a part whose place is the payload place,
and each has a state of its own from the store that gives the box its value. A move out of one
member, in any branch or loop, changes that member's state alone, and a move of the box or of its
whole payload changes them all. Destroying the cell releases it alone, through the same release on
a reference to the payload place, after the members. A part place in a payload reads the box, so
it is made again in each block that uses it, and after every instruction that may store another
box in its owner (`جدد_أماكن_صندوقية_تفصيل`); the places made for one part name one owner. Only one box
is passed this way: a member of a box held in another box's payload would be read through memory
the outer box may no longer hold, so it stays a move out of borrowed storage
(`tests/*/language/destructors/box_member_moves.sn`, `box_member_moves_in_branches.sn`,
`diagnostics/e2e/box_member_move_uses.sn`).

## Legality

The ownership legality analysis (`compiler/sultanc_ssf/src/ownership_legality.sn`,
`حلل_شرعية_ملكية_برنامج_مسير`) decides the legality of moves and initialization on verified initial
MSIR, before drop elaboration, for every function declared without type parameters, with its
closures and compile-time blocks, and for every generic template ([Generic templates](#generic-templates)).
It reports, for each function, the first use the language rejects:

- a read of a local that holds no value on some path (`SULTANC-FLOW-USE-BEFORE-INITIALIZATION`),
  that was moved out on some path (`SULTANC-OWNERSHIP-USE-AFTER-MOVE`) or released
  (`SULTANC-OWNERSHIP-RESOURCE-RELEASED`, also for a second release);
- a move of an owned value out of borrowed storage: a borrowed view, a dereference, a member reached
  through one, a module value (`SULTANC-OWNERSHIP-MOVE-OUT-OF-REFERENCE`, also for releasing what the
  function does not own);
- a move of one element out of an owned local (`SULTANC-OWNERSHIP-PARTIAL-MOVE`), or of a member
  from under a value whose type implements `Drop` (`SULTANC-DROP-MOVE-OUT`);
- a second assignment to a local declared without `mutable` (`SULTANC-MUTABILITY-WRITE-TO-IMMUTABLE`).

**One dataflow.** The state of a local at every block entry is the fixed point of drop elaboration's
initialization dataflow (`احسب_حالات_دخول_شبكة_مسير`, shared by both passes, which differ only in
the lattice and in what each block sets). The legality lattice (`ادمج_حالة_شرعية_مسير`) distinguishes
holding no value, holding one, moved out, released, and each of the first, third and fourth on some
paths only; a moved-out state also remembers where the value moved. A declaration (`تصريح`) leaves
the place holding none, a store gives it a value, and a load whose value moves out leaves it moved:
which loads move is drop elaboration's derivation (`احسب_استهلاك_قيم_دالة_مسير`), with only a move
the source states passing back from a box payload to the box. A move whose use is in a later block
than the load (a match arm binding the whole scrutinee) happens there, on that path only. Only owners
and the locals some declaration of which is not given its value right there are followed; every
other local holds a value wherever it is read.

**Members moved out.** A member moved out of a tracked local is tracked as a local of its own
(`اجمع_نقولا_جزئية_شرعية`): its parent and its path of members (`آباء_الخانات`,
`مسارات_الخانات`), with every place value of that path mapped to it. A read or a move of a place
(`تحقق_قراءة_مسار_شرعية`) checks the local, the place, and every moved member the place overlaps:
one it is part of, and one under it. A write checks only the members it is part of, and a store
gives a value again to the members under the stored place (`ألحق_أعضاء_مخزنة_شرعية`). A moved
member is reported at its whole place ("value moved here"). A path that lies under a value whose
type implements `Drop` is not tracked: a move along it is `SULTANC-DROP-MOVE-OUT`
(`خطأ_عضو_ذي_إسقاط_شرعية`).

**Provenance.** Lowering records the source of every use it emits
(`برنامج_مسير.مصادر_الاستخدامات`, `استخدام_مصدري_مسير`): the instruction (block and position), the
symbol the place is rooted at, the name as written and the whole expression. Reads of names,
members, elements and dereferences and borrows of them are recorded where the expression is
lowered (`خفض_تعبير_إلى_مسير`, `خفض_مكان_إلى_مسير`); a capture at its closure; the give-ups lowering
states itself (a match that moves its scrutinee, an owned closure capture) with where the value
moves; the store of an assignment to a local declared without `mutable`; and the
declaration of every local that owns its value, also in code without drop elaboration. Each
function also records the source function it was lowered from (`دوال_المصدر`). Only recorded
instructions are uses: a load lowering adds for itself (the old value an assignment destroys) is
not one. The analysis reads these facts before any
pass changes a block, and clears them. A declaration span comes from the symbol
(`نطاق_تصريح_رمز_عند`), so every diagnostic is the one the frontend states, built by the same
function (`تشخيصات_خطأ_تدفق_سلامة_بالرموز`).

**Order.** A statement's operands are evaluated left to right, and so are the instructions that
compute them: each instruction's reads are checked against the state the instructions before it
left, and its moves, releases, captures and assignments are applied before the next one's reads.
A read after a move earlier in the same statement is therefore a use after the move:
`consume(x) + length(x)` is rejected (`SULTANC-OWNERSHIP-USE-AFTER-MOVE`), `length(x) + consume(x)`
is accepted (`tests/*/diagnostics/safety/use_after_move_same_statement.sn`,
`tests/*/language/ownership/move_after_read_same_statement.sn`). Blocks are walked in reverse
postorder, and a loop's body first with the states before it repeats, then with those of the fixed
point, so the first error is the one the source meets first. A closure's body and a compile-time
block are checked where they are constructed or called.

**Borrows.** The same walk decides borrows, lifetimes and escapes. Lowering records, where each
statement ends, what it does to borrows in the order the source states it
(`compiler/sultanc_msir_build/src/scope/ownership_markers.sn`, `برنامج_مسير.أحداث_الاستعارة`, `حدث_استعارة_مسير`):
a write to a local's storage or through a reference, a change in place (append, pop, truncate,
swap, an assignment to a member), a value passed on by value, the borrows an operation holds
(`صنف_استعارة_مؤقتة_مسير`: each starts where its operand is evaluated, an exclusive one where the call
runs, is checked against what is held, and ends after the call's own effects), the holders an
operation has as operands (`صنف_استعارة_إبقاء_مسير`: a start and an end), the values stored through
references (`صنف_استعارة_إيداع_مسير`, below), the reservation of a place an argument the call borrows exclusively names, from
that argument to the call (`صنف_استعارة_حجز_مسير`, a start and an end), the origins an assignment or a binding gives a local (as
terms: a local's own origins, a borrow of a local, a read through a reference, a parameter's own,
what the places a local's borrows point into hold;
a borrow kept as taken, by `&x` or a capture by reference, points into the local and into what
it points into, while one passed to a call stands for what the call may return, the local's
origins when it has some; a call's value takes them only from the arguments the callee's signature
links to its result: its lifetime summary (`ملخص_فترات_حياة`, `compiler/sultanc_parse/src/parser/lifetime_elision.sn`,
by Symbol in `سياق_دوال_خفض.ملخصات_الفترات`) leaves out a parameter none of whose lifetimes the result
has, unless it names a type parameter the result names and the argument's referent carries a borrow; an
expression whose Type carries no borrow, a nested call that returns an owned value among them, has no
origins (`قيمة_بلا_استعارة_خفض`); a call whose value carries a borrow in function values alone takes from a
reference argument only what the value behind it holds (`يستعير_بدوال_فقط_خفض`, `ألحق_حدود_خلف_حجة_خفض`), and a
result with a lifetime other than the argument reference's own leaves that reference's borrow out
(`ملخص_فترات_حياة.بلا_غلاف`, which an impl's method also takes from its trait's: `سجل_ملخصات_تنفيذات_استعارة_خفض`); a parameter left out has its own origin recorded with flag 8, and a value that leaves the function
borrowing from it is `SULTANC-LIFETIME-TOO-SHORT`, `compiler/sultanc_msir_dataflow/src/borrow_flow.sn` `المنفصلة`).
A borrow of a place reached through a shared reference has the origins of that reference and none of the place's
(`ألحق_حدود_عبر_مشترك_خفض`), as does the borrow a call argument takes of one (`هل_مكان_عبر_مشترك_خفض`). A reference
parameter whose referent carries a borrow has its own lifetime as an origin of its own (kind 7, `أغلفة_ثابتة`; flags 16,
32 and 64 of its declaration, `أعلام_غلاف_معامل_خفض`): a value read through it leaves that origin out (flag 512), a
value a call wrapped keeps it whatever it is read through (flag 2048, kind 10), and it is checked where a value leaves
the function against `بلا_غلاف`, and where one is stored behind a parameter against the whole-parameter masks of
`لخص_إيداعات_دالة`. The other events state
a borrowed view, a value that leaves the function (a `return`, a closure's body, a store into a
module value) and a capture. A value given to a part of a local (a member or element assigned,
`append` to a vector) is a partial assignment (`صنف_استعارة_إسناد_مسير` with bit 64): the local, when
its Type carries a borrow and the place crosses no dereference, keeps its origins and borrows and
gains the value's. Lowering ends no borrow where a scope ends: where a borrow ends is the lifetime
analysis's ([Borrow regions](#borrow-regions)); the one scope event it records
(`صنف_استعارة_نهاية_نطاق_مسير`) changes no state and only marks where a borrowed local that no
instruction destroys goes out of scope. An event names a place, not only a local: its local and a
path (`المسار`) of projections, each a member's declaration index, any element
(`إسقاط_عنصر_مسار_مسير`) or a dereference (`إسقاط_فك_مسار_مسير`); an origin term that borrows a
place carries the path too. Two paths overlap (`مساران_متداخلان_مسير`) unless they name different
members where they first differ: an element overlaps every element. A reservation is recorded only
where the place's address may change while the later arguments run (a place of an owned local, an
element, a slice or a box's payload: `عنوان_متغير_مكان_استعارة_خفض`); a place reached through a
reference by members alone keeps its address. When a statement holds a branch, each operand of a call,
of an aggregate and of an operator is held from where it is evaluated until the operation runs, so what
a branch in a later operand does meets it (`ابدأ_احتجاز_معاملات_خفض`; the operands become temporaries
in order, `rustc_mir_build/src/builder/expr/into.rs:476`, at 20ddd01716a8). Lowering names only what the source says; it reads the Memory facts of a Type and the kind of a Symbol's
declaration for that, and it finds the body's borrowed views itself before lowering it (a local
declared without `mutable` first given an owning value from borrowed storage, a match binding of an
owning Type taken from a borrowed scrutinee). The borrow state of the locals
(`compiler/sultanc_msir_dataflow/src/borrow_flow.sn`) holds, for each local an event names, where a write ended it (or
an exclusive reference moved out), whether it is a borrowed view, its origins as an ordered list
(joined as the source joins them: the first edge's list, then what only the next one holds), and,
for every owner place (a local and a path some event names), the borrow each holder holds on it
(shared or exclusive), and how many calls being evaluated borrow or reserve it, shared and exclusive
(a reservation borrows it shared). A use of a place is checked against every owner place that
overlaps it, and a write ends only the borrows of overlapping places. It
is followed by the shared dataflow (a third lattice of `احسب_حالات_دخول_شبكة_مسير`, whose summary
for a block is its events, the ending events of the lifetime analysis included) and checked in the
walk against the borrows live at each point: a read finds a value a write ended (a use after move)
or an exclusive borrow (a conflict); a value passed on that does not move (a copy) is such a read; a
change, a move, a release or an assignment finds a borrow; a write of a reserved place, or through a
reserved reference, finds the reservation; a new borrow conflicts with one held, a conflict naming
the kind of the borrow held. A conflict also states the use, what it does (`فعل_تعارض_استعارة_مسير`)
and where; the holder of the borrow it meets; where that borrow was taken (each origin term carries
the span of the `&x` or closure that takes it, `حد_أصل_مسير.النطاق`, found from the holder's nearest
assignment, `نطاق_استعارة_حامل`, or for a call's own borrow from its argument, `نطاق_استعارة_نداء`);
and the holder's later read that keeps the borrow live, which the legality walk adds
(`أكمل_تعارض_استعارة_شرعية`). A value leaving the function has a local among its origins
(`SULTANC-BORROW-REFERENCE-ESCAPE`). Origins outlive the borrows: a reference whose own borrow ended
still names, when it leaves the function, every local its value points into. A join of a local that
holds no value on one edge and was moved out or released on another, or moved out on one and
released on another, or borrowed exclusively on one and shared on another by holders live where the
edges join, is rejected. Borrowed exclusively by a different holder on each edge, it stays borrowed by
both.

A value taken through a reference (`&mutable (*r).f`) is given the origins of `r` with the read through
it (`أضف_أصول_مراجع_القراءة_استعارة`): it lives no longer than what `r` was given, and keeps that
borrowed on its own (`rustc_borrowck/src/type_check/mod.rs:2358`, `add_reborrow_constraint`, at
20ddd01716a8). So giving `r` another value is no use of what it referred to: the borrows taken through
its last value stay with their holders, and are none of its new one's
(`rustc_borrowck/src/places_conflict.rs:219` and `src/dataflow.rs:420`). A shared reference copied out
through `r` has the origins of what holds it, and nothing of `r`; a borrow of a member whose Type holds
no reference has the place alone. A value stored behind a parameter stays borrowed to the function's end
(`رمز_حامل_معاملات_استعارة`, a holder no use ends).

## Borrow regions

A borrow lasts while the local that holds it (a holder: a local an assignment gives a value that
carries a borrow, or a borrowed view) may still be used, not to the end of the holder's block. The
lifetime analysis (`compiler/sultanc_ssf/src/borrow_liveness.sn`, `أضف_نهايات_حياة_استعارات_مسير`) runs on
initial MSIR for every function with a holder, after the borrow events are decoded and before the
legality walk, and adds one event where each holder's borrows end.

**Uses.** The uses of a holder are computed from its place, not from the source:

- every instruction and terminator that reads a value derived from the place: a load, a reference or a
  projection of it, any instruction whose operand is derived (a call's result is derived from its
  arguments), and a temporary lowering stores one into once (a place that names no symbol). A value
  that reaches a join (a block parameter, a temporary stored more than once, such as what a `return`
  passes to the exit block) is derived on one incoming path only: its uses are not the holder's (they
  would keep the borrow alive through every other `return`), and it is followed only to the source
  locals it is stored into; the edge or the store that takes it there is the holder's last use;
- the uses of another source local a derived value is stored into, when that local holds borrows or
  its Type may hold a reference (a reference, a slice, a type parameter, or a member, element or
  payload that may): a copy, or a value a call returns from its argument, carries the borrow on;
- the uses of every local that reads through the holder: a borrowed view behind it, or a local whose
  origins may hold a read through it (`&*r`, `&(*r).f`, `&(*r)[i]`); the borrow a reborrow depends on
  stays while the reborrow is alive (`قراء_عبر_حوامل_حياة` follows the origins every event may give,
  whatever the path). A shared reference loaded from what the holder refers to is a copy, and its uses are
  none of the holder's (`نسخ_مرجع_مشترك_حياة`);
- the destruction obligation of a holder (`إسقاط` of its place) when an impl of `Drop` in its Type is
  given a value that may hold a reference (`إسقاط_قد_يقرأ_مرجعا_حياة`): that `drop` may read through it.
  The destruction of any other holder ends its borrows and is no use of them.

A store of a whole value into the holder's place and its declaration (`تصريح`) end its liveness.

**A holder with two places.** A guard's binding has two places with one symbol: the guard's view of
the scrutinee's part and the arm's owner of it. The view holds the borrows, so the analysis follows
the place that owns nothing; the owner's is taken only for a local with no other place (every
place being in the entry block, their order there cannot tell them apart).

**Match bindings.** A match's bindings are declared with the origins of the scrutinee, through a
stand-in (`سجل_مميز_استعارة_خفض`); a binding holds nothing itself. When the scrutinee is a place, the
local it is read from holds the borrows, and every binding derived from it keeps that local live.
A temporary scrutinee that carries a borrow and owns no storage (a pair of writable views a call
returns, a tuple of references, a constructor around a reference) is kept in a place of its own
under the stand-in, as a `let` keeps its value: the stand-in is assigned the scrutinee's origins and
holds its borrows (`سجل_حامل_مميز_استعارة_خفض`), and every binding of every arm, however deeply nested
in a tuple, record or constructor pattern, is derived from that place, so the borrows last while any
binding lives (`tests/*/diagnostics/e2e/match_bindings_keep_borrow.sn`). A binding such an arm makes a
borrowed view starts no borrow of its own. Under `match &mutable v` a named rest is assigned its
origins the same way and holds the exclusive borrow of `v` while it lives (shared when another
binding of the arm is a borrowed view of `v`).

**Arm values.** The value of an arm of a match expression leaves the arm with the origins it has there
(`سجل_خروج_ذراع_استعارة_خفض`, event `صنف_استعارة_خروج_ذراع_مسير`), which names the locals and temporaries whose
scopes end with the arm. A value that borrows one of them, itself or through what it reaches, is
`SULTANC-BORROW-REFERENCE-ESCAPE` at the value.

**Fixed point.** Liveness is a backward fixed point of the shared engine: its core
(`احسب_حالات_شبكة_على_خلفاء_مسير`) takes the graph as lists of successors and a set of start
blocks, so the analysis passes the predecessors, starts every block dead, and uses the lattice
`شبكة_تهيئة_مسير.حياة` (a join is live when either side is). A block's summary is, for each holder, its
first point in the block: a use (live where the block is entered) or a whole value given (dead). Loops
converge like any other dataflow: a reference read in the next iteration is live across the back edge.

**Where borrows end.** Each block is walked backward from the state at its end. A holder's borrows end
(an event of kind `صنف_انتهاء_حوامل_استعارة_مسير`, applied after the events lowering recorded at the
same position, so a statement's own events still find the borrows its last uses held):

- right after its last use, where it is not live afterwards;
- where a block is entered on which it is dead while a predecessor ends with it live (it is used on
  another successor of that predecessor);
- right after an event that gives it borrows where it is dead (a borrow nothing uses);
- right after its destruction.

A join ignores the borrows of a holder that is dead where the block is entered
(`وصف_استعارات_مسير.حية_الدخول`), so two branches whose holders die before the join merge. Everything
the legality walk checks then reads the borrow state as before: conflicts, writes and moves of
borrowed places, views a write ends, and exclusive references that move.

**Operands.** An operand that is a local is last read on MSIR by the call, while the call's own events
are recorded after its result is stored: a holder whose last use is there would end before the call's
effects are checked. Lowering therefore records which locals an operation keeps
(`صنف_استعارة_إبقاء_مسير`, a start where the operand is evaluated and an end after the operation), and
the liveness analysis names in each such event the holders, among the local and those it reads
through, that are dead there (`ثبت_إبقاء_حوامل_حياة`): the walk holds again what they held, to the end
of the outermost operation. A live holder needs nothing.

**Stores through references.** `*m := v`, `(*m).r := v`, an append to `*m`, and a call that may store
one argument behind another give v's origins to every local `m` may point into, and to every local
that may point into one of those, as a part of its own (`أودع_قيمة_استعارة`). What a call may store
comes from the callee's signature (`لخص_إيداعات_دالة`,
`compiler/sultanc_parse/src/parser/lifetime_elision.sn`): the parameters whose types name a lifetime or
a type parameter that a writable parameter's referent names too. Inside the function the same summary
is the permission: a value with another parameter's own origin stored behind a parameter the summary
does not relate to it is `إيداع_بفترة_حياة_قصيرة`, and a borrow of a local stored there escapes.

Three more facts are deposit events (`صنف_استعارة_إيداع_مسير`, flags in `compiler/sultanc_middle/src/msir/metadata.sn`).
A local whose Type reaches mutable storage through a shared reference and carries a borrow
(`يحتوي_تخزينا_مشتركا`, `compiler/sultanc_trait_selection/src/memory/memory_classification.sn`) is in one group with
every local that shares an origin with it (`مجموعات_تخزين_مشترك`), and what is stored behind one is held by the group.
The arguments of `'static` parameters are recorded with the call (`سجل_حجج_ساكنة_استعارة_خفض`) and may have no origin
but another `'static` parameter. A function named as a value whose summary its type cannot say is rejected where it is
named (`سجل_دالة_قيمة_استعارة_خفض`). An impl's method is compared with its trait's in the Type pass
(`فترات_طريقة_مطابقة`, `compiler/sultanc_typeck/src/semantic_pipeline.sn`).

**A borrow may not outlive its owner.** Lowering records the destruction obligation of every owner
where its scope ends (the end of its block, a `break` or `continue` that leaves it, the end of a match
arm or of a loop's initializer) as a use of kind `صنف_استخدام_إتلاف_نطاق_مسير`, with the end of that
scope as its span; the obligation before an assignment is no such use. Where the walk meets one while a
holder still holds a borrow of the owner (it is live there), it looks forward on the control flow for a
read the source states of the holder, or of a place that carries its borrow on, before the holder is
given a whole value or declared again (`استخدام_لاحق_حامل_شرعية`). Such a read rejects the function
(`مرجع_بعد_إتلاف`, stated as `SULTANC-BORROW-REFERENCE-ESCAPE`: the primary span is the end of the
owner's scope, the owner's declaration and the later read are related spans). A holder kept alive only by
its own destruction (an owning holder destroyed right after the owner in the same scope) reads nothing,
unless an impl of `Drop` is given the reference (`أماكن_إتلاف_قارئ`): then that destruction is the later
use, with its own label (`tests/*/language/ownership/reject_drop_outlives_borrowed.sn`). A plain value copied out through a reference before the owner's scope ends borrows nothing
(`tests/*/diagnostics/e2e/borrow_outlives_owner_in_order.sn`,
`tests/*/language/ownership/borrow_within_owner_scope.sn`). A move or an assignment of a borrowed owner
is a conflict, as before.

A local that owns no storage (an `int`, a record of numbers, a fixed tuple; or any local in code
without drop elaboration) has no destruction, but its storage ends with its scope all the same. At
each of the same scope ends (`أسقط_محليات_من_خفض`), where no instruction destroyed the local, lowering
records a borrow event of kind `صنف_استعارة_نهاية_نطاق_مسير` with that end as its span
(`سجل_نهاية_نطاق_استعارة_خفض`): only for a local an earlier event of the function borrows (a borrow
term names it), and not for a borrowed view or a reference something reads through, since a borrow of
what those reach is no borrow of their own storage. It adds no instruction and no destruction. The
walk checks it, where it applies (before the instruction it is recorded at), exactly as a destruction
(`خطأ_نهاية_مستعار_شرعية`, shared by both): a holder still holding a borrow of the local that reads it
later rejects the function with the same diagnostic. A reference whose last read is inside the scope, a
reference to a parameter or to a local of an enclosing block, and a value copied out are accepted as
before; a reference stored into a member or element of a longer-lived local, or appended to a vector of
references, is held by that local (a partial assignment) and checked the same way
(`tests/*/diagnostics/e2e/borrow_outlives_plain_value_in_order.sn`,
`tests/*/language/ownership/borrow_within_plain_scope.sn`).

A `return` leaves every scope through the shared drop chain (`اختم_بإرجاع_مع_إسقاط_خفض`), after which
the source reads nothing; only a destruction further along the chain can. So the chain states scope ends
only below an owner whose destruction may read a reference (`قد_يقرأ_إتلاف_مالك_خفض`): the destruction
of an owner is recorded as above, and the end of any other local is an event at the start of the chain
block that destroys the owner declared before it (`سجل_نهايات_سلسلة_خفض`), with the `return` as its
span. The function-wide exit block states none: it repeats the obligations for drop elaboration.

**Effect.** Programs where a borrow's last use precedes a conflicting access are accepted
(`tests/*/language/ownership/borrow_early_end.sn`, `tests/*/language/ownership/borrow_drop_paths.sn`).
A program that stays invalid is reported exactly as before: the conflict is still found where the
access is, with the same diagnostic (`tests/*/diagnostics/e2e/borrow_regions_in_order.sn` covers a
reference read in the next iteration, a reborrow, a vector of references read later, a
reference read after a join, and an escape through a copy).

**Borrowed views.** A local declared without `mutable` whose first value, of a type that needs
releasing, is read from borrowed storage is a view of that storage, not an owner; so is a match
binding of such a type taken from a borrowed scrutinee. Whether storage is borrowed is decided on
the MSIR that computes the value, as lowering emits it (`قيمة_مستعارة_عروض_خفض`): the load of a
place reached through a reference or a box anywhere on the way to its root (members and elements,
as projected places or extracted parts, lead to their root), or rooted at another view; for a
scrutinee also a member or an element, and an immutable module value. Lowering places every such
local as an owner at its declaration; the store that makes it a view moves its place to the end of
the prologue and removes the owner's declaration use (`اجعل_المحلي_عرضا_خفض`), before anything
reads it. Closure bodies and a `for`'s own locals have no views.

**Order of the errors.** The driver states one error per rejected function, in the order of the
modules and their declarations (`رتب_دوال_الوحدات_مسير`), generic templates among them
(`رتب_أخطاء_ملكية_مسير`). A compilation whose frontend gathered
errors (declarations it set aside) is rejected with those first, then the ownership errors of what
remains: the frontend runs the analysis-only lowering for them through the analyzer the driver
registers with it (`سجل_محلل_ملكية_أدوات`). Warnings are shown only when the program is accepted.

## Generic templates

A generic template is checked before substitution: an instance with a plain type argument accepts
what the template rejects, and a template nobody instantiates is checked too
(`compiler/sultanc_interface/src/msir/template_legality.sn`, `حلل_قوالب_دوال_للخفض`). After the program is lowered, each
template is lowered once more for the analysis only: each type parameter is itself, an owning type
for ownership glue's classification unless a `Copy` bound makes it plain; every call to a generic
function with a type parameter among its arguments is bound to a declaration of that function
without a body, and a call of a trait's method that has no default body to its signature in the
trait, declared the same way (`أعلن_طريقة_سمة_قالب`); the template's debug data and source origins stay in a scratch record. The
analysis checks it as any function (`حلل_شرعية_دوال_من_مسير`) and its functions are emptied.

A type parameter a `Copy` bound covers is plain before the template is lowered: its memory facts and
its cached ownership class become plain (a type built from it keeps its class, as its memory facts
do). A template whose first error copies a value of a type parameter with no bound out of borrowed
storage is rejected with that error as `SULTANC-DERIVE-MISSING` (`نسخ_معامل_بلا_قيد`, reason
`derive.inferred-plain-bound`), whose fix writes `T: Copy`; a call never needs checking against the
template's body, as the bound is proved at the call. Nothing of this lowering stays: the program's tables and the
type registry are restored (`أعد_سجل_أنواع_إلى_عدد`), so the types registered later keep their
identities and generated code does not change.

## Tooling and programs that cannot run

A tooling request runs the same analysis. Its program is lowered for the analysis only
(`اخفض_وحدات_دلالية_إلى_مسير` with `للتحليل`): every function that lowers, a function a partial
program cannot lower left out, a conversion lowering cannot represent kept as its operand, and no
instance, initializer, entry binding or panic handler made; then its generic templates. The
frontend's result is left as it was, its type registry included
(`حلل_ملكية_واجهة_للأدوات_مسير`, `compiler/sultanc_interface/src/msir/module_builder.sn`). The errors join the
request's diagnostics, before the tests' own, and the uses of a local's name whose value the
analysis moves out (`اجمع_نقول_أسماء_شرعية`) are the result's moved names
(`الأسماء_المنقولة`, read by `compiler/sultanc_ide/src/tooling_queries.sn`). Every function the
analysis-only lowering leaves out (a declaration or body a partial program cannot lower, a generic
template it cannot lower, every function when the program cannot be lowered at all) is recorded
(`نقول_أسماء_مسير.المتروكة`, `ملكية_أدوات_مسير.المتروكة`), and the Frontend's result carries whether the
analysis ran and those functions (`ملكية_محللة`, `دوال_ملكية_متروكة`): `ملكية_دالة_محققة_واجهة` tells
tooling whether a function's ownership was checked. No diagnostic is made for a function left out, and
nothing about it is claimed checked.

An incremental tooling session (`compiler/sultanc_ide/src/incremental_analysis.sn`) does not analyse every
module on every request. A function's legality reads its own body (and, for a closure, its enclosing
function's, in the same module) and the signatures it calls, never another module's bodies; so the
analysis can be given the modules it covers (`حلل_ملكية_وحدات_مختارة_للأدوات_مسير`): only their bodies
and templates are lowered and their errors, left-out functions and moved names stated. A request that continues a kept state analyses the kept state's modules once per kept
state (`ملكية_مخبأة_واجهة`, keyed by the state's number and module count: its modules keep their Symbol
and source IDs in every copy, and none imports a later module) and its own modules every time
(`حلل_ملكية_مرحلية_واجهة`). A request that keeps its final state for edits of one module's bodies
(early cutoff, [Compiler Architecture](compiler-architecture.md)) keeps the analysis of every module with
it; a later edit of one module's bodies alone takes from it every fact of the other modules (a moved
name, a left-out function and a diagnostic each belong to the module they are in) and analyses that
module only. An edit that changes the body of a generic function, or of one with compile-time
parameters, is analysed in full stages instead. The result is that of analysing every module.

The frontend does not import MSIR. It holds one registered analyzer (`سجل_محلل_ملكية_أدوات`):
the driver registers it before a compilation, and `compiler/sultanc_ide/src/ownership_tooling.sn` registers
it with a definition-time decorator in every program that loads it, as `tooling_queries.sn` does.
The same analysis-only lowering states the ownership errors of a compilation whose frontend
gathered errors, and of a program whose lowering to run fails (`مرفوض_للملكية`): its ownership
errors, if it has any, are reported instead of the lowering failure.

## Ownership glue

Glue is unchanged and remains the only provider of type-specific destruction and copying. It now
runs on elaborated MSIR: every release primitive on an owning value, whether elaboration emitted
it or the program called `حرر`, becomes a call of the value type's drop glue, and every explicit
copy a call of its clone glue. Closure constructions receive their environment destructors there.

The drop glue of a tagged Type whose constructor holds a box of the same Type (an expression's left
operand, a list's tail) does not call itself for that box. It drops the constructor's other payloads,
reads the boxed value out, releases the box and runs its dispatch again on that value
(`compiler/sultanc_msir_transform/src/lowering/ownership_glue.sn`, `حمولة_ذاتية_أولى_للغراء`). Destroying a chain of a
million links therefore needs no stack per link. The first such box is the one looped on; any other
box of the same Type is still destroyed by a call.

## Execution consumers

The runtime-check pass, the optimization pipeline, the Native backends, LLVM and the interpreter all
receive the program only after the verification of finalized MSIR. Compile-time evaluation runs in the
type checker, before lowering, and never sees MSIR.
None of them knows ownership operations: each fails closed on one (the selectors' unsupported
operation, LLVM's unsupported MSIR operation, the interpreter's internal failure), and the verifier
guarantees none reaches them. No backend and not the interpreter checks borrows or decides
destruction.

## Removed mechanisms

- Drop flags, flag stores and conditional destruction emitted during lowering
  (`اكتب_راية_في_كتلة`, `أصدر_إسقاطا_مشروطا_في_كتلة`, the flag field of lowering's local
  bindings, the boolean Type of the drop frame).
- The prologue layout of slot and flag pairs that closing a drop frame had to parse.
- Ownership glue inside lowering, before any verification: it now runs after drop elaboration on
  verified initial MSIR.
- Locals as values in lowering's state: a local kept as an SSA value until control flow moved it
  into a place (`ثبّت_أماكن_محليات_قبل_تفرع_التحكم` emitted the place and a store), block
  parameters for locals at branch merges, match merges, loop heads, loop steps and `continue`, and
  the lowering failure on a read of a local with no value (`محلي_غير_مهيأ` and its reason
  `msir-lowering.uninitialized-local`).
- The frontend's safety flow analysis (SSF, `compiler/frontend/ssf`): its traversal of each
  function's syntax tree, its per-function state of locals and borrows, its merges of control flow
  (`control_flow_merge.sn`), the ownership facts it recorded for lowering and tooling
  (`ownership_facts.sn`: moves, borrowed views, constant module values), its inference of plain
  bounds, and the machinery that deferred its errors to the analysis, ranked them and fell back to
  its own statement of them (`ملكية_مؤجلة_تدفق`, `ملكية_معلقة_واجهة`, the merge of the driver's
  `ownership_diagnostics.sn`). Its internal error kinds and their seven reasons are gone, so the
  registry holds 915 message keys.
- Finding borrowed views in the body's syntax before lowering it (`احسب_عروض_كتلة_خفض`).
- Lexical borrow regions: the borrow event lowering recorded where the locals holding borrows left
  their scope (`سجل_نهاية_نطاق_استعارة_خفض`, kind `صنف_استعارة_نطاق_مسير`), which ended every borrow
  at the end of its holder's block. Borrows now end where their holders die
  ([Borrow regions](#borrow-regions)).
