[العربية](../../ar/reference/ownership.md) | **English**

# Ownership and Destruction

SultanC gives every owning value a single owner and releases it automatically when the owner goes out of scope.
This page specifies the ownership rule that the compiler enforces, explicit copying with `clone`,
automatic destruction and its allocator, the vector primitives built on it, closure environments, and the limits
that remain. It is for programmers who need the exact rules and for contributors working on the safety analysis
and MSIR lowering.

## Owning and plain types

Memory classification (`compiler/sultanc_trait_selection/src/memory`) marks a type as owning (`يتطلب_تحريرا`) when it holds text, a
vector, a box, or an aggregate member that does. Every other type is plain, and reading a plain value copies it.
Numbers, characters and booleans are plain, and so are records made only of plain members. A `string`, a `vector`
and any record that contains one are owning.

`Copy` ([Traits](traits.md#copy-and-clone)) sorts the types that own no memory again
(`نوع_منسوخ_بلا_نسخ`, `compiler/sultanc_typeck/src/expressions/implicit_copies.sn`): a `Copy` type is copied by a read, and a
struct or an enum that is neither `Copy` nor owning is **move-only**: it is moved like an
owning value ([Copy and move](#copy-and-move)) and destroyed with no code. Whether a type has drop glue is decided by
memory classification alone, as before.

## The ownership rule

The ownership legality analysis on MSIR (`compiler/sultanc_ssf/src/ownership_legality.sn`) enforces single ownership of owning values. Using an owning value moves it, and the old name cannot be used again. A function that takes its
parameter by value consumes the argument; a function that takes `&T` or `&mutable T` only
borrows it. Operands are evaluated left to right, and a move takes effect where its operand is
evaluated: a later operand of the same statement cannot use the moved value
(`consume(x) + length(x)` is rejected with `SULTANC-OWNERSHIP-USE-AFTER-MOVE`), while an earlier one
can (`length(x) + consume(x)`).

```sultan
import std.io.stdio.println;
import std.string.number;

struct Account { owner: string, balance: int }

def deposit(account: &mutable Account, amount: int): unit {
    (*account).balance := (*account).balance + amount;
}

def close(account: Account): string {
    return clone(&account.owner);
}

def main(): int {
    let account: mutable Account = { owner: "Layla", balance: 100 };
    deposit(&mutable account, 50);
    println(int_to_text(account.balance));
    println(close(account));
    return 0;
}
```

After `close(account)` the value has moved, and a later use of `account` is `SULTANC-OWNERSHIP-USE-AFTER-MOVE`. The
diagnostic points at the original owner and at the move.

The rule has these parts:

- **No moves out of borrowed storage** (`SULTANC-OWNERSHIP-MOVE-OUT-OF-REFERENCE`). A use that would move an owning
  value out of borrowed storage is rejected. That covers a dereference `*r`, a projection through a reference such
  as `(*r).f` or `(*r)[i]`, and a borrowed view.
- **Borrowed views are not moves.** An immutable `let x: T = *r;` (or a projection through `r`), and a pattern
  binding whose scrutinee is borrowed storage, read the borrowed storage in place. A view is never destroyed and
  cannot be moved.
- **Match arms that borrow** ([The `match` statement](../book/ch06-02-match.md)). A guard (`| p if c ->`) reads the
  pattern's bindings as views of the scrutinee; nothing moves out of it until the arm is chosen, where the bindings
  are bound again by the arm's rules. An arm whose pattern would hold one owned storage twice (an `as` name of an
  owning value around an owning part) or binds owning elements of a vector borrows its scrutinee: all its bindings
  of owning types are views, and the scrutinee keeps its value. An or-pattern's alternatives bind the same names,
  and the matched alternative's unbound owned parts are destroyed when its arm moves parts out. A `rest name` of a
  vector or slice pattern is a read-only slice of the scrutinee's own elements, of any element type, and owns nothing. It
  borrows the scrutinee as a slice given a vector place does: a shared borrow of the local the scrutinee is rooted at
  (or a read through the reference it is reached through), and the scrutinee's own origins for a slice. That local
  cannot be moved or changed while the rest is live, and a value given the rest's origins and read after the local is
  destroyed is `SULTANC-BORROW-REFERENCE-ESCAPE`. A temporary scrutinee is owned by the arm until it ends, and the
  rest then cannot outlive the arm.
- **Slices and writable views** ([Type system](type-system.md#slices)). `v[a..b]` borrows the place v as `&v`
  does, and is read-only. `&mutable v[a..b]`, and `&mutable v` where a `mutable [] T` is expected, is a writable
  view that borrows v as `&mutable v` does: while it is live, v is not read, written or viewed another way, and no
  view outlives v. The elements of a read-only view are never written, wherever the view is held: `c.rest[0] := 1`
  with `rest: [] int` is `SULTANC-MUTABILITY-WRITE-TO-IMMUTABLE` even when c is `&mutable`, as is `&mutable c.rest[..]`.
- **Slices of text** ([Type system](type-system.md#text-slices-and-str)). `&s[a..b]` is a `&str` that borrows the place s
  as `&s` does: while it is live, s is not moved, assigned or changed (`SULTANC-BORROW-CONFLICT`), and it does not
  outlive s (`SULTANC-BORROW-REFERENCE-ESCAPE`), so a slice of a local text is not returned while a slice of a text
  the function was given is. A slice of text is always read-only. It owns nothing: `copy_text(w)` or `clone(w)` makes
  an owned `string` of it.
- **A view ends when the storage it reads is written.** The writes are an assignment through its reference;
  `append`, `swap`, `pop` or `truncate` through it; and passing the reference, or an exclusive reference local, as a
  `&mutable` argument. Using a view after it ends is reported as use after move
  (`SULTANC-OWNERSHIP-USE-AFTER-MOVE`): the borrow ends at the conflicting write.
  A reference a call returns reads through each reference local passed to that call directly, so the same writes
  through that local conflict with it: after `let item = first(source)`, passing `source` as `&mutable` again or
  appending through it while `item` is read later is `SULTANC-BORROW-CONFLICT` (tests `diagnostics/safety/reborrow_returned_reference*.sn`,
  `language/ownership/returned_reference_regions.sn`).
- **Boxes.** Moving an owning value out of an owned box consumes the box; moving a member of its payload out moves
  that member only ([Partial moves](#partial-moves)). Reading a plain value through a box or a reference never
  moves.
- **Borrows conflict.** A write borrow cannot coexist with another live borrow of the same value
  (`SULTANC-BORROW-CONFLICT`). A borrow is live from where it is taken to the last use of what holds it
  ([Borrow regions](#borrow-regions)). A shared borrow allows reads, and passing a `Copy` value by value
  is a read; it forbids writes, moves, releases and exclusive borrows. The diagnostic says which kind of
  borrow is held.
- **Partial moves.** A member of a struct can be moved out on its own: `take(p.first)` leaves `p.second`
  usable ([Partial moves](#partial-moves)). An element cannot: moving `parts[1]` out of an owned
  `vector string` is `SULTANC-OWNERSHIP-PARTIAL-MOVE`. The primary span is the element that is moved, and the
  declaration of the aggregate is a related span ("declared here").
- **No use before initialization.** Reading a local declared without a value (`let x: int;`) on a path that has not
  assigned it is `SULTANC-FLOW-USE-BEFORE-INITIALIZATION`, marked at the read, with the declaration as the related
  span ("declared here").

### Borrow regions

A borrow is held by the local it is stored in (a reference, a value holding references, a slice view or a
borrowed view) and lasts while that local may still be used: from where the borrow is taken to the last use of the
holder on every path that follows, not to the end of the holder's block. Once a reference is last used, the value it
borrows may be assigned, read, moved, borrowed exclusively, appended to or popped in the same block:

```sultan
def main(): int {
    let value: mutable int = 1;
    let reader: &int = &value;
    let seen: int = *reader;
    value := 2;               // accepted: `reader` is not used again
    return seen + value;
}
```

What counts as a use of the holder:

- every read of it, and of anything computed from it, up to where that is stored in another local or returned;
- the uses of a local it is copied into, or that carries its value on (a call result built from it, a reborrow
  `&*r`, a member `&(*r).f` or a view behind it): the original borrow stays while what derives from it is alive;
- across a loop's back edge, a read in the next iteration: a reference read at the top of a loop keeps its borrow
  over the rest of the previous iteration;
- the operation it is an operand of, to its end: in `f(r, &mutable p)`, `r` holds what it borrows until `f` returns,
  and so does a borrow the value of an argument carries (`f(pick(&mutable p), &p)` is `SULTANC-BORROW-CONFLICT`);
- the uses of a name `match &p with | q -> ...` binds, which holds the borrow of `p`;
- the destruction of a value whose type, or a member of it, implements `Drop` and may hold a reference: its `drop` may
  read through it, and so may the destruction of a closure that owns such a value. Destroying any other holder (a
  vector of references, a closure that only borrows, a record with a reference) reads nothing and keeps no borrow.

Giving a reference another value (`at := &mutable (*at).next[0]`, or `at := other`) uses nothing of what it
referred to: a borrow taken through it before stays with whatever holds it, and the original owner stays borrowed
while that is used. A shared reference copied out of a record through another reference (`(*r).text`) is no use of
`r`; it lives as long as its own lifetime says (tests `language/ownership/reborrow_past_reassignment.sn`,
`reject_write_under_reborrow.sn`, `shared_reference_read_out.sn`).

A borrow may not outlive the value it borrows. Every local ends where its scope ends (an owner is destroyed
there; a plain value such as an `int`, a record of plain members or a fixed tuple is not destroyed, but its
storage is no longer valid), so a reference to it, or to one of its members or elements, that is still read
afterwards (a reference declared outside the local's block, set inside it and read after it, or read again in the
next iteration of a loop before it is set) escapes its valid scope (`SULTANC-BORROW-REFERENCE-ESCAPE`, marked
where the local's scope ends: the block's closing `}`, the end of a match arm, or the `break` or `continue` that
leaves a loop body; the local is the related "original owner" and the later read the "invalid use"):

```sultan
def leak(c: bool): int {
    let outer: int = 1;
    let r: mutable &int = &outer;
    if (c) {
        let inner: int = 42;
        r := &inner;
    };                        // rejected: `inner` ends here and `r` is read below
    return *r;
}
```

The same holds for a reference stored into a member or element of a local that outlives the borrowed one
(`holder.r := &inner`, `refs[0] := &inner`) or appended to a vector of references (`append(refs, &inner)`): the
local the reference is stored into holds the borrow until its last use. A destruction that counts as a use (above)
is one here too: locals are destroyed in reverse order, so a value whose `drop` may read a reference must be
declared after what it borrows, or it is destroyed after it and the program is rejected. Copying a plain value out through the
reference before that point is fine, and so is a reference to a parameter or to a local of an enclosing block.

A borrow used on one branch only leaves the value free on the other branch. Giving the holder a new value, or
declaring it again in the next iteration, ends its old borrows. A value that leaves the function (a `return`, a
store into a module value, a closure's result) is still checked against every local it borrows, wherever the borrow
started (`SULTANC-BORROW-REFERENCE-ESCAPE`). The compiler decides these regions on MSIR
([Ownership analysis](../internals/ownership-analysis.md#borrow-regions)); a program they accept is the same program
on every backend and the interpreter.

### Borrows of places

A borrow is of a place: a local, a member of a place (`p.left`), an element of one (`v[i]`), or what a
reference or a box points to (`*r`). A use of a place meets only the borrows of places that overlap it,
and two places overlap unless they name different members of one value where they first differ. So
`&mutable p.left` and `&mutable p.right` may be held together, `p.right` may be read or written while
`p.left` is borrowed exclusively, and the same holds for members reached through a reference
(`&mutable (*r).left` beside `(*r).right`):

```sultan
struct Pair { left: int, right: int }

def main(): int {
    let p: mutable Pair = { left: 2, right: 3 };
    let a: &mutable int = &mutable p.left;
    p.right := 4;             // accepted: `p.right` does not overlap `p.left`
    *a := *a + p.right;
    return p.left;
}
```

Elements are not told apart, since two indices may be equal: `&mutable v[0]` and `&v[1]` overlap. A value
overlaps each of its parts, so borrowing the whole of `p` while `p.left` is borrowed exclusively, or
appending to `p.items` while `&p.items[0]` is held, is `SULTANC-BORROW-CONFLICT`. The borrows one call takes
are checked against each other the same way: `two(&mutable p.left, &mutable p.right)` is accepted,
`two(&mutable p.left, &mutable p.left)` is not. A move of a member is a move of that place only
([Partial moves](#partial-moves)). `tests/{ar,en}/language/ownership/disjoint_place_borrows.sn` and
`diagnostics/safety/overlapping_place_borrows.sn` cover it.

What a pointer points to is a place whatever expression gives the pointer: a name, a call, a method or a
cast. `(*f(p)).a`, `(*x.items())[i]`, `(*x.items()).first()` and `*(p as *mutable T)` read, are borrowed and
are assigned as `(*r).a` is, and `*f(p) := v` writes through the reference `f` returns. Parentheses go around
the dereference when a member, an element or a call follows it, and around a cast that is dereferenced. The
rules are those of the pointer: writing needs a `&mutable` or `*mutable` pointer, and reaching a place through a
raw pointer needs `unsafe`. In an assignment the value is evaluated first, then the place.

A borrow of such a place holds everything the pointer borrows. After
`let r: &mutable int = &mutable (*pick(&mutable p)).a;` the local `p` is borrowed while `r` is used, and the same
holds for `&mutable pick(&mutable p).a`, which leaves the dereference out: using `p` meanwhile is
`SULTANC-BORROW-CONFLICT`, and returning `r` from the function that owns `p` is
`SULTANC-BORROW-REFERENCE-ESCAPE`. `tests/{ar,en}/language/surface/dereferenced_places.sn`,
`language/ownership/reject_dereferenced_call_borrow.sn`, `reject_call_member_borrow.sn`,
`reject_dereferenced_call_escape.sn` and `language/safety/reject_cast_pointer_write.sn` cover it.

What a shared reference points to can only be read, whoever holds the reference, so a borrow taken through one
(`&w.tree.names[0]` with `tree: &'a tree`) is a borrow of nothing on the way to it: it lives as long as `'a`, and
`w` may be assigned, changed or passed as `&mutable` while it is used. What `tree` itself borrows stays borrowed. A
place reached through `&mutable` references alone is still a borrow of the first of them.
`tests/{ar,en}/language/ownership/borrow_through_shared_reference.sn` and `reject_owner_behind_shared_reference.sn`
cover it.

### Partial moves

A move out of a member of a struct moves that member only. The other members stay usable, and the member can
be assigned again:

```
let p: mutable pair = make();
take(p.first);              // p.first is moved
let n: int = p.second.id;   // accepted
p.first := make_item();     // p.first holds a value again
take_pair(p);               // accepted: every member holds a value
```

- **Uses.** While a member is moved, using it or anything under it is `SULTANC-OWNERSHIP-USE-AFTER-MOVE`, and
  so is using the whole value: moving it, borrowing it, passing it. A member moved on some paths only counts as
  moved. The "value moved here" span is the member that was moved. Assigning the member, or the whole value,
  makes it usable again.
- **Destruction.** At the end of its scope only the members that still hold a value are destroyed, in
  declaration order; a member moved on some paths only is destroyed through its own drop flag. Assigning a
  member that is moved does not destroy anything.
- **Where it is allowed.** A member of a local or a parameter the function owns, through any depth of members
  (`n.inner.b`). Not out of a value whose type implements `Drop`, at any depth (`SULTANC-DROP-MOVE-OUT`,
  [Destructors](#destructors)), not out of a reference (`SULTANC-OWNERSHIP-MOVE-OUT-OF-REFERENCE`), and not an
  element of a vector (`SULTANC-OWNERSHIP-PARTIAL-MOVE`).
- **Enum payloads.** A `match` arm over a local enum that binds some payloads of a constructor by move moves those
  payloads only. The constructor's other payloads stay in the local and are destroyed where its scope ends, after
  the arm's bindings; an enum no arm moved out of is destroyed whole there. Afterward the enum is partially moved:
  moving it, and matching on it again (which reads its tag), are `SULTANC-OWNERSHIP-USE-AFTER-MOVE`.
- **Matching again.** A `match` over a local reads only the members its arms test (an enum's tag, a literal), copy
  or move. A second match on a local a member of which moved out is accepted while its arms read none of the moved
  members; one whose arms bind the whole value, or that tests the tag of the local itself, reads all of it.
- **Box payloads.** A member of the payload of a box a local owns, or a member of the local holds, moves out alone
  (`take((*b).first)`): the box is then partially moved, the payload's other members stay usable and can be
  assigned again (`(*b).first := …`), and moving, passing or reading the box whole is
  `SULTANC-OWNERSHIP-USE-AFTER-MOVE`. Where the box's scope ends the members that still hold a value are destroyed,
  in declaration order, and then the box's cell is released. A member of a box held in another box's payload
  (`(*(*bb)).first`) does not move out alone (`SULTANC-OWNERSHIP-MOVE-OUT-OF-REFERENCE`).

`tests/{ar,en}/language/destructors/partial_moves.sn`, `diagnostics/e2e/partial_move_uses.sn` and
`language/destructors/reject_drop_move_out_member.sn` cover it; `language/ownership/plain_member_moves.sn` and
`diagnostics/e2e/plain_member_move_uses.sn` cover members that own no memory; `language/destructors/match_payload_moves.sn`,
`language/destructors/match_after_member_move.sn`, `diagnostics/e2e/payload_move_uses.sn` and
`diagnostics/e2e/match_after_member_move.sn` cover enum payloads and matching again;
`language/destructors/box_member_moves.sn`, `language/destructors/box_member_moves_in_branches.sn`,
`diagnostics/e2e/box_member_move_uses.sn` and
`diagnostics/e2e/box_in_box_member_move.sn` cover box payloads.

### Lifetimes

A lifetime names how long a borrow lasts. A reference type may name its lifetime (`&'a T`, `&'a mutable T`). A
function declares its lifetime parameters first in its `<...>` list (`def first<'a, 'b, T>(...)`), and a method
in its own list; `'static` needs no declaration. A lifetime is a quote and a name, in both languages
(`'a`, `'حياة`). Naming one no list declares is `SULTANC-LIFETIME-UNDECLARED`.

A reference that names no lifetime has an elided one (`'_` writes one out). The elision rules give each elided
lifetime of the result one of the parameters':

- each elided lifetime in the parameters is a lifetime of its own;
- when the parameters have exactly one lifetime, elided or not, every elided lifetime of the result is that one
  (`def same(x: &int): &int`);
- when the first parameter is `self` (`هذا`) of a reference type, every elided lifetime of the result is that
  reference's (`def get(self: &Self, key: &int): &int`);
- otherwise an elided lifetime in the result is `SULTANC-LIFETIME-MISSING`: name it.

A view (`[] T`) is a borrow whose lifetime is always elided: in the result it takes the receiver's lifetime, or the
parameters' one lifetime, by the same rules (`def rest(self: &Self): [] u8`). With neither, nothing can be written on
it, and every parameter stays linked to the result.

In `&'a dyn Trait` the object has the reference's own lifetime `'a`, and an elided one names nothing else. A function
that takes `value: &dyn Show` can neither store it in another parameter nor return it from a method whose receiver is a
reference (`SULTANC-LIFETIME-TOO-SHORT`): name the lifetime on both.

The lifetimes say which arguments a call's result borrows from. A parameter none of whose lifetimes is the
result's lends it nothing, so that argument may go out of scope while the result is still used:

```
def first<'a, 'b>(x: &'a int, y: &'b int): &'a int { return x; }

let r: mutable &int = &a;
if (a == 1) {
    let b: int = 2;
    r := first(&a, &b);   // r borrows a only
};
return *r;                // accepted
```

The lifetimes also say what a call may store. Where a parameter is a reference to storage that holds references, an
argument whose lifetime that storage names may be kept there, so the storage holds its borrow after the call:

```
def put<'a>(list: &mutable vector &'a int, item: &'a int): unit { append(*list, item); }

put(&mutable list, &a);
a := 2;                   // SULTANC-BORROW-CONFLICT while list is still read
```

The same holds for a type parameter both name (`def put(self: &mutable Self, item: T)` on a `bag<&int>`). When the
signature relates no two lifetimes, the caller's storage keeps nothing, and the function may not store the argument
there (`SULTANC-LIFETIME-TOO-SHORT`), nor a borrow of its own locals (`SULTANC-BORROW-REFERENCE-ESCAPE`).
`tests/{ar,en}/language/ownership/borrow_operand_ends.sn`, `reject_call_result_beside_shared.sn`,
`reject_match_binding_borrow.sn`, `reject_operand_holder_borrow.sn`, `reject_append_moved_reference.sn`,
`reject_drop_reads_borrow.sn`, `reject_drop_outlives_borrowed.sn`, `reject_closure_drop_reads_borrow.sn`, `reject_store_behind_reference.sn`, `reject_store_unrelated_lifetime.sn` and
`reject_store_local_behind_parameter.sn` cover it.

An append stores as an assignment does, wherever it is written: in a closure's body or a `match` arm too.

Some storage is written through a shared reference: a lock, a cell that is set once, a channel, and whatever an `arc`
shares. A borrow stored there outlives that storage, and every local that may reach the same storage holds it:

```
let one: arc<once_lock<&u64>> = arc_new(once_lock_new());
let two: arc<once_lock<&u64>> = arc_clone(&one);
if (true) {
    let inner: u64 = 41;
    let _set: bool = once_lock_set(arc_get(&two), &inner);   // SULTANC-BORROW-REFERENCE-ESCAPE: `one` holds it
};
```

A parameter that borrows for `'static` (`text: &'static str`) takes a borrow of what lives to the end of the program: a
literal, a module-level value, another `'static` parameter. A borrow of a local is `SULTANC-BORROW-REFERENCE-ESCAPE` there,
and one of another parameter `SULTANC-LIFETIME-TOO-SHORT`. The function may return the parameter as `&'static`, store it and pass it on.
`tests/{ar,en}/language/ownership/reject_store_through_shared_cell.sn`, `reject_store_through_channel.sn`,
`store_through_shared_unrelated.sn`, `static_parameter.sn`, `reject_static_parameter_argument.sn` and
`reject_static_parameter_passed_on.sn`, and `tests/{ar,en}/language/closures/reject_append_through_parameter.sn` cover it.

The function itself may not return what it borrows through such a parameter (`return y;` above is
`SULTANC-LIFETIME-TOO-SHORT`). A reference parameter to a value that holds references has two kinds of lifetime, its
own and those behind it, and the function is held to each:

```
struct work<'a> { tree: &'a tree, count: int }

def names<'a, 'b>(w: &'b work<'a>): &'a tree { return w.tree; }   // accepted
def total<'a, 'b>(w: &'b work<'a>): &'a int { return &w.count; }  // SULTANC-LIFETIME-TOO-SHORT
```

`tree` is copied out and lives as long as `'a`; `count` is stored in `w` itself, which the caller lends for `'b`.
An exclusive reference read out through another (`h.at` with `at: &'a mutable int` and `h: &'b mutable holder<'a>`) is
a reborrow and lives as long as `'b`. A store is held to the same: `v.at := &v.own` needs
`self: &'a mutable Self` on a `view<'a>`, and a call of such a function keeps its argument borrowed. `tests/{ar,en}/language/ownership/reject_result_outlives_reference.sn`,
`reject_exclusive_read_out.sn`, `reject_store_reference_too_short.sn`, `reject_store_into_itself.sn`,
`reject_store_into_itself_by_name.sn` and `store_into_itself_same_lifetime.sn` cover it.

A parameter that names a type parameter the result names (`y: &'b T` with a result
`&'a T`) may still lend the result the borrows its referent holds, and does when the argument's referent carries
one. A result that names a struct or an enum without lifetime arguments, `Self`, a function type or a `dyn` type may
hold borrows no lifetime names, and keeps what every argument holds; of those, `Self`, a function type and a type
parameter never hold the borrow a `&` parameter itself is, so `def again(self: &Self): Self` returns a value that may
outlive the one it was called on. A function value's type (`fn(&T): &U`) keeps its
lifetimes to itself, so a function whose signature relates the lifetimes of two parameters, or a parameter's to what it
refers to, or asks for `'static`, is called by its name and is not a value (`SULTANC-LIFETIME-TOO-SHORT`): a caller of
the value would not know. `tests/{ar,en}/language/closures/reject_function_value_linked_lifetimes.sn`,
`reject_function_value_store_into_itself.sn` and `function_value_lifetimes.sn` cover it.

A struct or an enum that holds references declares their lifetimes in its own `<...>` list, before its type
parameters, and every reference in a field or a payload names one of them or `'static` (`SULTANC-LIFETIME-UNDECLARED`
for another name, `SULTANC-LIFETIME-MISSING` for an elided one). A type written with lifetime arguments (`view<'a>`) has those
lifetimes, in a signature as a reference's own are. An impl declares lifetimes in its `<...>` list too, and its
methods may name them; a parameter that names `Self` in such an impl lends the result the impl's lifetimes when the
result names one of them:

```
struct view<'a> { at: &'a int }
impl<'a> view<'a> {
    def get(self: &Self): &'a int { return self.at; }   // outlives the view
}
def make<'a>(x: &'a int, y: &int): view<'a> { ... }    // borrows x, never y
```

Elision applies to signatures only. A reference with an elided lifetime in a field of a type that declares none
(`struct holder { item: &int }`), or in the type a `type` alias names, is `SULTANC-LIFETIME-MISSING` as well: the type
declares the lifetime (`struct holder<'a> { item: &'a int }`). std's `source_location<'a>` and `fmt_arg<'a>` do. So is
a field that names a type with lifetime parameters without giving them (`struct outer { v: view }`; write
`struct outer<'a> { v: view<'a> }`). A signature may leave them out: one that names such a type without lifetime
arguments (`view`, not `view<'a>`) keeps every argument's borrows.

`tests/{ar,en}/language/ownership/lifetimes.sn`, `struct_lifetimes.sn` and `results_outlive_receiver.sn`, and `diagnostics/e2e/lifetime_missing.sn`,
`lifetime_undeclared.sn`, `lifetime_too_short.sn`, `lifetime_call_both.sn`, `lifetime_struct_undeclared.sn`,
`lifetime_struct_missing.sn`, `lifetime_field_elided.sn`, `lifetime_field_path_elided.sn` and `lifetime_struct_escape.sn` cover it.

### Generic templates and `Copy` bounds

A generic template is checked before substitution, with every type parameter treated as owning. A type parameter
bounded by `Copy` is plain: `def first<T: Copy>(items: &vector T): T` copies its element, and every instantiation
proves `T: Copy` (`SULTANC-BOUND-NOT-SATISFIED` at the argument otherwise:
`` `string` does not implement `Copy`, which `btree_map_keys` requires of `م` ``). A template that copies a value of
a type parameter out of borrowed storage without that bound is rejected at the copy:

- with no bound on the parameter, `SULTANC-DERIVE-MISSING` (reason `derive.inferred-plain-bound`), with a
  machine-applicable fix that writes `T: Copy` (`ق: نسخ` in an Arabic source,
  `compiler/sultanc_interface/src/msir/template_legality.sn`);
- with other bounds, `SULTANC-OWNERSHIP-MOVE-OUT-OF-REFERENCE`, fixed by adding `Copy` to them or by `clone`.

std's lookups that copy values state the bound: `map_get` takes `V: Copy` and `btree_map_keys` `K: Copy`. For keys
that own memory std has variants that copy each value: `btree_map_keys_cloned` (`مفاتيح_خريطة_شجرة_بي_منسوخة`)
returns a copy of each key in order, and `map_keys_cloned_with` (`مفاتيح_الخريطة_بناسخ`) copies each key with the
function it is given (`copy_text` for text keys).

## Copies

`clone(&x)` is a compiler primitive (`هوية_بدائي_مترجم.استنساخ`). Its result is an independent deep
copy of the referenced type (`فئة_ناتج_بدائي.قيمة_المرجع`). Expression lowering emits the primitive, and
`اخفض_غراء_الملكية_مسير` (`compiler/sultanc_msir_transform/src/lowering/ownership_glue.sn`) rewrites it into per-type clone glue:
ordinary MSIR functions generated once per concrete type. Native, LLVM and the
interpreter run the same glue.

| Type | Clone glue |
|---|---|
| Vector | a new empty vector, then an append of a copy of each element |
| Text | the same as a byte vector, then ownership transfer to text |
| Record or tuple | copy each member and reassemble |
| Enum, option or result | dispatch on the tag and copy the payloads into the same constructor |
| Box | a new box holding a copy of the payload |
| Plain type | the load alone |

Compiler and std sources are first compiled by the Stage0 seed, which has no copy primitive (see
[Constraints on compiler sources](#constraints-on-compiler-sources)). They make independent copies with ordinary
per-type functions, deep and identical in every stage:

- `انسخ_بايتات`, `انسخ_نص`, `انسخ_اختيار_نص` and `انسخ_اختيار_بايتات` (`library/alloc/src/string/from_bytes.sn`) for bytes
  and text;
- one `انسخ_مملوكا_<Type>` function per named owning type, placed beside the type, for example
  `انسخ_مملوكا_نوع_مقنن` in `compiler/sultanc_middle/src/types/type_model.sn`;
- `انسخ_مملوكا_متجه_<Type>` for vectors of a named type;
- a few private structural helpers (`انسخ_مملوكا__…`) where a type has no named owner.

Where the ownership rule rejects a site, the fix follows the intent of the code:

- Read-only access borrows. Registry queries match the registry slot in place, and JSON stringification takes
  references.
- Copy-modify-write-back updates in place. The ownership analysis's state operations, the diagnostic collection, MSIR renumbering and the
  JSON parser work this way.
- Taking ownership out of a slot swaps an empty value in with `swap`. The HTTP client connection, TLS stream state
  and secrets, CSV fields, PKCS#12 results, monomorphization views and MSIR terminators work this way.
- Destructuring patterns transfer owned parts, as in `| result.ok({ bytes: bytes, … })`.
- A genuinely independent value is copied with its per-type function. Branch snapshots of flow and lowering state,
  values returned by public std query APIs, and generic instantiation work this way.

### Clone

`clone(&x)` is `clone<T: Clone>(value: &T): T` ([Traits](traits.md#copy-and-clone)). For a built-in type the
compiler implements `Clone` for, the call keeps the primitive and its glue. For a struct or an enum that
implements `Clone`, derived or written, the type checker records the call (`موضع_ضمني` of kind 4,
`compiler/sultanc_middle/src/types/expression_types.sn`) and the frontend binds its callee to `Clone.clone`
(`compiler/sultanc_typeck/src/expressions/implicit_places.sn`), so the call is a call of the impl's function; `x.clone()` is
the same call. A call of the trait's method whose `Self` is a built-in type is lowered to the primitive
(`رمز_استنساخ_مدمج_للخفض`, `compiler/sultanc_msir_build/src/expressions/expression.sn`). The glue of a vector, a tuple, an option or a
box copies each element by its structure; it calls no element's written `clone`.

### Copy and move

A read of a place copies the value when its type is `Copy` and moves any other value: a read that takes the value
(a `let` initializer, the right of `:=`, an argument, a returned value, a member of a literal or a payload). A
move-only value (a struct or an enum that owns no memory and is not `Copy`) is then checked as an owning one is:

- used again after the move, it is `SULTANC-OWNERSHIP-USE-AFTER-MOVE` at the use, with the move ("value moved
  here") and the local's declaration as related spans; a read inside a loop that the local is declared outside of
  is the use of the next iteration, at that read. Only a use on a path from the move counts: the other arm of an
  `if` or a `match`, the code after a `return` the move is in or that ends its block, and the rest of the loop a
  `break` leaves are other paths (`tests/en/language/ownership/move_on_separate_paths.sn`);
- moved out of a place nothing can be moved out of (an element, a value through a reference, a module value), it
  is `SULTANC-OWNERSHIP-MOVE-OUT-OF-REFERENCE` at the read.

Each carries a help that names the derive that would make the read a copy, with a fix that adds
`@@derive(Copy, Clone)` to the type and to each member type it needs (maybe incorrect: a move may be what was
meant; clone the value before it moves to keep both). A local is reported once.

`clone(&x)` of a type without `Clone`, and a template that copies a type parameter out of borrowed storage, are
the error `SULTANC-DERIVE-MISSING`, once per type and function, with a fix:

| Reason | Where | Fix |
|---|---|---|
| `derive.implicit-clone` | `clone(&x)` of a struct or an enum without `Clone`, or of a type parameter without bounds | `@@derive(Clone)`, or the bound `T: Clone` |
| `derive.inferred-plain-bound` | a template that copies a value of a type parameter out of borrowed storage | the bound `T: Copy` |

A read in place does not copy: under `&` or `&mutable`, as the base of a field, an element or a slice, as an
operand of a comparison, as a match's scrutinee. The fix inserts the derive line before each declaration, in the
language of its source (`@@اشتق(نسخ، استنساخ)` in an Arabic one); it is machine-applicable when every declaration
it names is the program's own and its members' structure gives the trait. `SULTANC-BOUND-NOT-SATISFIED` for `Copy`
or `Clone` of a struct or an enum of the program carries the same fix. The check covers every package: the
program's, its dependencies, the standard library and the compiler's own sources.

## Destruction

One target-neutral MSIR implementation (`compiler/sultanc_msir_build/src/scope/cleanup.sn`, `compiler/sultanc_msir_transform/src/drop_elaboration.sn`,
`ownership_glue.sn`) is consumed uniformly by the Native backends (x86_64, ARM64, wasm32), by LLVM and by the
interpreter. All three receive the same finalized MSIR, with the same `تحرير` primitive rewritten into the same
per-type drop-glue MSIR functions; none has its own notion of when to destroy a value. The stages are described
for compiler contributors in [Ownership Analysis](../internals/ownership-analysis.md).

1. **Moves and views.** The ownership legality analysis on MSIR decides which uses are legal. Which reads of an owner move its value out is derived on
   MSIR by drop elaboration, from the uses of each load of the owner's place (a call argument, a store, a return,
   an aggregate member and the other uses that take ownership; [Ownership Analysis](../internals/ownership-analysis.md)).
   Lowering decides which locals are borrowed views, on the MSIR that reads the value each is given
   (`قيمة_مستعارة_عروض_خفض`, `compiler/sultanc_msir_build/src/scope/ownership_markers.sn`), and makes no owner of them. A `match` arm that binds an
   owning value by move out of an owned, non-reference scrutinee moves that part out of it. When the scrutinee is
   a local and the arm binds only members of its records and tuples and payloads of its constructors, the arm
   moves exactly those members: the local is partially moved, its other members (and the constructor's other
   payloads) can still be used, and they are destroyed where the local's scope ends. An arm that binds every
   owning payload of a constructor takes the whole local, which then holds nothing. Otherwise (a temporary, a
   binding under an alternative or a sequence) the arm takes the whole scrutinee, so a local cannot be read again
   afterward, and the parts no binding takes belong to the arm: they are destroyed where the arm ends, after its
   bindings, on every path out of it (`tests/*/language/destructors/match_rest_drop_order.sn`).
2. **A drop frame per function** (`cleanup.sn`). Lowering gives every function a prologue block that allocates a
   place for each owner local in declaration order, and states each owner's ownership on that place in initial
   MSIR: its initialization on declaration, parameter binding or match-arm binding, its give-up on a recorded move,
   an explicit release or a closure capture, and a destruction obligation where it leaves scope. Every `return`,
   explicit or by falling off the end, routes through the function's drop chain: one block per owner, holding
   its obligation and continuing to the owner declared before it in scope, then to the exit block and the real
   return. A return enters the chain at the innermost owner in scope, so owners are destroyed in reverse
   declaration order, and returns share the chain: a function's size grows with its returns plus its owners,
   not with their product. A loop `break` or `continue` likewise states the
   obligations of the locals going out of scope before branching.
   **Drop elaboration** (`drop_elaboration.sn`) then resolves the obligations of verified initial MSIR from an
   initialization dataflow over the control-flow graph: an owner that holds its value on every path reaching an
   obligation is destroyed unconditionally, one that holds none there leaves nothing, and only one that holds it on
   some paths gets a boolean drop flag. A destruction is the `تحرير` primitive, rewritten into the type's glue.
3. **Drop glue** (`ownership_glue.sn`, mirroring clone glue). One `(T) -> ()` MSIR function exists per owning type.
   A struct or enum that implements `Drop` runs its `drop` first ([Destructors](#destructors)). Aggregates drop their owning members. Tagged values dispatch on the tag and drop the payload. Vectors drop their
   elements and then release the buffer. Text transfers its buffer to a byte vector and reuses the vector's drop
   body. Boxes drop the payload and then release the box cell. All release calls go through the canonical allocator
   provider (`مزودات_تخصيص_الذاكرة.التحرير`), which adapts a reference argument (a vector or text buffer's first
   element) the way it adapts a box payload.
4. **The allocator** (`library/std/src/sys/alloc/alloc.sn`) reuses what destruction frees. Small blocks, up to 4 KiB, are
   reused per size. Large blocks are split to fit a request and merged with free large neighbors when released, and a
   released block that reaches the top of the heap lowers it. On native targets the interior pages of free large
   blocks, and the committed pages well above the top, are returned to the operating system. A block at the top grows
   in place, and a block followed by a free large block grows into it. Releasing an address inside the heap that is
   not a live block (a double release, an interior pointer) traps. An address outside the heap, such as static
   storage holding a text literal passed as an owned value, is ignored.

A loop that allocates and drops an owning record 10^5 times, discarding the result each iteration, holds a flat
resident set of about 300 KB regardless of the iteration count: heap blocks are released and reused rather than
accumulated. This holds with and without an explicit `release` beside the automatic drop, which does not double-free.

The ownership analysis's per-function facts (`compiler/sultanc_ssf/src/ownership_legality.sn`) are flat vectors indexed by
value and slot, each built once per function, because under single ownership two aliasing owners would be a double free.

### Memory use of the compiler

Destruction keeps the compiler's own working set small. Peak resident memory for a self-compile of
`compiler/sultanc/src/main.sn` on x86_64-linux (Native-only, `--emit=exe`, measured with `/usr/bin/time -f %M`):

| Compiler | Built by | Peak RSS |
|---|---|---|
| Stage1 | the C Stage0 (`bootstrap/**`) | 0.92 GB |
| Stage2 | Stage1 | 0.78 GB |

Stage0 elaborates drops as well (`bootstrap/src/llvm/llvm_aggregates.c`, `llvm_values.c`, `llvm_patterns.c`): it
destroys owned locals at scope exits, arm-local values and temporary match scrutinees. Stage1 therefore releases its
own working data, and its peak stays within about 15% of Stage2's.

## Destructors

A struct or an enum can implement `Drop` (`إسقاط`), core's trait with one method,
`drop(self: &mutable Self): unit`. Its `drop` runs once for each value of the type, where the value is destroyed:

```
struct handle { id: int }
impl Drop for handle {
    def drop(self: &mutable Self): unit { println("closed"); }
}
```

- **When it runs.** Wherever the value is destroyed: its owner leaving scope (in reverse declaration order), a
  `return`, `break` or `continue` that leaves the scope, an assignment that replaces the value, `release(x)`, the
  end of the statement for a temporary, and the destruction of whatever holds it (a member, a payload, a vector
  element, a box, a `box dyn`). A value that was moved out is not destroyed where it was moved from; one moved on
  some paths only is destroyed through its drop flag.
- **Order.** The type's `drop` runs first, with the whole value, then its members are destroyed in declaration
  order (a payload for an enum), each running its own `drop` if its type has one.
- **One implementation.** The drop glue of the type (`ownership_glue.sn`) calls the impl's `drop` for every
  instance a program destroys (monomorphization requests it as it requests a vtable's methods), so the interpreter
  and every backend run the same MSIR.

The checks:

| Code | Rejected |
|---|---|
| `SULTANC-DROP-EXPLICIT-CALL` | calling `drop` by name, as a method or through a path: it would run twice. `release(x)` destroys `x` early |
| `SULTANC-DROP-MOVE-OUT` | moving a member or payload out of a value whose type implements `Drop`, or out of a member of one: a match binding, a returned member, a member passed by value, a member of a temporary. Borrowing the member, copying a `Copy` member, `_` and a match on a reference are accepted |
| `SULTANC-COPY-WITH-DROP` | `Copy` for a type that implements `Drop` |
| `SULTANC-IMPL-DROP-TARGET` | an impl of `Drop` for anything but a struct or an enum, for some instances of a generic type only (`holder<int>`), or with bounds |

Tests: `tests/*/language/destructors/`.

## Vector primitives

### Pop and truncate

`pop(v)` and `truncate(v, n)` are compiler primitives.

- **pop** moves the last element out and returns it as `option.some`. An empty vector gives
  `option.none`. The element is moved, not copied: the vector stops owning it and the caller owns it, so nothing
  is dropped.
- **truncate** keeps the first `n` elements (`n: uint`) and drops the others, first to last,
  through their drop glue. An `n` at or past the length changes nothing.

```sultan
def main(): int {
    let v: mutable vector string = ["a", "b", "c"];
    let last: option string = pop(v);
    truncate(v, 1);
    return length(v) + capacity(v);
}
```

Like `append`, both write their first argument, which must be a mutable place: a local, a field, `*r` through a
`&mutable`, or an element. The type checker rejects any other with `SULTANC-TYPE-MISMATCH`. The ownership analysis checks the write as it
checks an append: it conflicts with a live borrow of the vector (`SULTANC-BORROW-CONFLICT`) and ends a view read
through the same reference, so a later use is `SULTANC-OWNERSHIP-USE-AFTER-MOVE`. The result of pop is a fresh owned
value.

**Lowering** (`اخفض_إزالة_أو_اقتطاع_مسير`, `compiler/sultanc_msir_build/src/expressions/expression.sn`) emits ordinary MSIR on the vector's
place. Pop loads the header, reads the length, branches, reads the last element by index extraction and builds the
option in a join block. Truncate loops from `n` to the length, emitting the release primitive on each owning element,
which the ownership-glue pass turns into the element type's drop glue, so text, nested vectors, records, boxes and
closure references are each destroyed exactly once. One internal primitive, `ضبط_طول_متجه`, stores the new length: x86_64 and arm64
store a register into the header's length word, wasm32 an `i32.store`, LLVM a store at the pointer-sized length
width (32-bit targets included), and the interpreter shortens its buffer, copying a static literal's buffer first as
append does.

**An emptied vector keeps its buffer**. Truncate, pop to empty and
`clear_vector` store the new length, zero included, and keep the capacity, so the next appends reuse
the buffer. Drop glue releases a vector's buffer when its capacity is above zero, not when its length is; a vector
that never allocated has capacity zero. A loop that fills and empties vectors of text, nested vectors and closures
10^5 times leaves the allocator's live bytes unchanged (`tests/*/language/surface/vector_pop_rss_flat.sn`).

**At compile time**, the type checker's evaluation runs the same operations on values of its own
([Compile-time evaluation](comptime.md)). It allows primitives that change a value the evaluation owns (append, pop,
truncate), so `comptime` code can build, pop and truncate vectors. Observable effects, such as machine memory and the
host environment, stay prohibited.

The C Stage0 lowers the same primitives on its vector header (`bootstrap/src/llvm/llvm_builtins.c`), so the compiler
and the std modules it imports may use them. `std.num` pops its digits, and `std.vec` builds
its retain, deduplication, remove, swap-remove, insert and clear operations on them.

### Capacity

The vector header is three pointer-sized words: data, length and capacity (`compiler/sultanc_abi/src/layout/layout_resolution.sn`).
The layout is the same in x86_64, arm64, wasm32 (32-bit words) and LLVM (pointer-sized on 32-bit targets too).
Capacity is how many elements the buffer holds before an append reallocates it. A vector literal and every append
grow it by one policy (`compiler/sultanc_runtime/src/policies/vector_memory_policy.sn`: minimum 1, doubling), so a literal of 3 elements
has capacity 4 in every backend.

- `capacity(v)` reads the header's capacity word as an `int`, as `length` reads the length.
- `reserve_exact(v, n)` makes room for `n` more elements. When
  `length + n` exceeds the capacity, the buffer is reallocated to exactly that many elements through the same
  allocation service and overflow traps as append's growth: x86_64 and arm64 lower it before instruction selection
  to a call of the exact growth function (`docs/en/internals/msir-and-codegen.md`, "Runtime primitives before
  selection"), and wasm32 and LLVM use the same guarded realloc. It writes its first argument, a mutable place, as
  append does, and the ownership analysis checks it as a write.
- `std.vec` builds on them: `with_capacity`,
  `reserve` (when it grows, it doubles the capacity, from 1 when there is none, until the elements fit: the
  capacities appends reach, so repeated reserves stay amortized and a vector reserved up front gets the buffer its
  appends would have grown to, in one reallocation) and `shrink_to_fit` (the elements move in order into a buffer of
  exactly their count, and an empty vector releases its buffer).

The interpreter keeps the same capacity in each buffer (`مخزن_مفسر.السعة`): the growth policy's capacity when a
buffer is made from elements, grown by append, raised by reserve and kept by truncate. `capacity` therefore answers
as it does in an executable. Element 0 of an emptied buffer names the buffer's start, which drop glue releases.
`library/alloctests/tests/*/vec/capacity.sn` compares native and interpreter results, and
`vector_capacity_rss_flat.sn` checks that 10^5 rounds of `with_capacity`, `reserve`, `truncate(0)` and reuse, and of
pop to empty and `shrink_to_fit`, leave the allocator's live bytes unchanged.

## Closure environments

A closure value is the address of a heap environment. The frontend classifies function types as plain, so the
environment is reference counted instead of uniquely owned; an `Fn` value is also `Copy`
([The call traits](traits.md#the-call-traits)). Its retain and release
are expressed through the same MSIR ownership glue as every other owned value.

**Layout** (`خطط_بيئة_إغلاق_للاختيار`, `compiler/sultanc_abi/src/queries/selection_query_context.sn`, shared by x86_64, arm64,
wasm32 and LLVM). A 24-byte header of three 8-byte slots holds the code pointer, the reference count and the
destructor's code pointer, followed by the aligned captured values. A construction (`بناء_إغلاق`) sets the count to
one and stores the destructor. Every function value is an environment, a named function used as a value included.

**Ownership in MSIR.** `يملك_تخزينا_للغراء` counts a function type as owning one reference, so owners of function
values, and of aggregates and vectors holding them, are dropped like any other owner. A type that holds closure
references and nothing else (`هل_نوع_معدود_عادي_مسير`: a function type, or an aggregate of plain members and
function values) is plain for the frontend, so no read of it moves it. Lowering therefore keeps one reference per
owner (`cleanup.sn`, "Counted values"):

- Every place that takes ownership receives its own reference. These places are a store into a local or place, an
  argument (parameters own their value), a return, an aggregate member or constructor payload, an appended element,
  a closure capture, and a counted match binding. A fresh value (a call result, a closure construction, a moving read)
  is transferred, and any other read is copied with the `احتفاظ_بقيمة` primitive
  (`خفض_تعبير_مملوكا_إلى_مسير`, `احتفظ_بقراءة_معدودة_خفض`).
- A fresh callee (`make()(x)`) is dropped after the call.

**Glue** (`ownership_glue.sn`). `احتفاظ_بقيمة` becomes the type's copy glue, and the copy glue of a function type
counts one more reference (`زيادة_مراجع_إغلاق`). The drop glue of a function type is:

```text
if (closure-release(f)) { closure-destructor(f)(); release(f) }
```

`إنقاص_مراجع_إغلاق` counts one fewer reference and answers whether none is left. `مدمر_بيئة_إغلاق` points the
environment's code slot at its destructor and answers the environment as a `() -> ()` closure, so the ordinary
indirect call runs the destructor with that environment. The destructor of a closure-created function `F` is a glue
function with `F`'s capture types and no parameters: its capture extractions read the dying environment, and it
drops the owned captures (closure values a closure captured). Environments that own nothing share one empty
destructor. The glue pass assigns a destructor to every construction (`بناء_إغلاق_مسير.المدمر`) before any backend
sees the program. These three primitives are the only backend work. Each native backend, LLVM and wasm lowers them in
a few instructions on the header. The interpreter runs the LLVM provider's lowering of the same three primitives
on the header in the process's memory (`compiler/sultanc_interpreter/src/code/assembler.sn`).

**Closure bodies.** A closure body is checked and lowered as its own function body. The ownership analysis checks it where it is constructed, as its own function with the parent's
locals it captures (`compiler/sultanc_ssf/src/ownership_legality.sn`). Its parameters are owned locals, its captures (plain values the
environment holds) are initialized locals, and the body's value is returned. A body that uses a moved parameter is
therefore rejected (`SULTANC-OWNERSHIP-USE-AFTER-MOVE`), and the moves it makes are recorded. Lowering gives the body
the same drop frame as a function (`اخفض_إغلاق_إلى_مسير`, `compiler/sultanc_msir_build/src/expressions/expression.sn`): the parameters it
does not consume, function values included, are dropped when it returns, and captures are not, because the
environment's destructor owns them. `tests/*/language/surface/closure_drop_rss_flat.sn` keeps the allocator's live
bytes flat over 10^5 rounds.

### Capture modes

The Type pass decides how a closure takes each local it captures, once its body is typed
(`compiler/sultanc_typeck/src/expressions/closure_captures.sn`). It records how the body uses the local:

| Use | Examples |
|---|---|
| read | its value copied, the place read or borrowed `&` |
| changed | assigned, borrowed `&mutable`, changed by `append`, `pop`, `truncate`, `reserve`, `extend` or `swap`, or an `FnMut` closure it holds called |
| moved | a value whose Type is not `Copy` taken whole, or an `FnOnce` closure it holds called |
| changed through | written through `*r`, or passed on (a reborrow), `r` a `&mutable T` it holds |

The mode is decided per local, from all its uses. A capture by reference then borrows only the places the
body uses (`مسار_سلسلة_حقول_التقاط`): a body that uses `p.a` and `p.c.d`, chains of record fields, borrows
those two places, so `p.b` may be read, changed or moved while the closure may still be called
(`tests/*/language/closures/disjoint_place_captures.sn`). A use of `p` itself, of a place reached through a
reference or a box, or a closure nested in the body that captures `p`, borrows all of `p`. A capture by
value takes the whole local. The mode follows:

| The local | Taken | The environment holds |
|---|---|---|
| moved | by value | the value |
| changed | by unique reference | `&mutable T` to the local |
| of a `Copy` Type, or a `&mutable T` only changed through | by value | the value |
| any other | by shared reference | `&T` to the local |

A closure given a scope handle (`fn(s: &mutable thread_scope): …`) takes a local of a `Copy` Type by shared
reference too when the body borrows it with `&`: a thread of the scope may use the reference after the call
(`tests/*/stdlib/thread/is_finished.sn`).

`move fn` (`انقل دالة`), or a closure literal where a function type with `Detached` is expected, takes every
capture by value. A capture taken by value that the body changes is held in a box (`box T`): each call
changes the closure's own copy, which keeps its value until the next call. One the body moves is held as
`box option T`: the call takes the value out and leaves none, which is sound because an `FnOnce` closure is
called once. A body that changes a capture whose variable is not `mutable` is
`SULTANC-MUTABILITY-WRITE-TO-IMMUTABLE`, whether the capture is taken by value or by reference. The
closure's kind is `FnOnce` when it moves a capture, `FnMut` when it changes one or changes through one, and `Fn`
otherwise.

The expected type is known only where the closure is checked against it. A closure passed to a generic function
whose type parameters are inferred from the closure itself is checked before that, so it takes its captures by the
table above. If one is then taken by reference where a `Detached` function value is expected, the closure would
borrow a local of the enclosing function, and that is `SULTANC-THREAD-BORROW-CAPTURE` at the capture; write
`move fn` to take it by value.

**Calls by kind.** Calling an `FnOnce` value moves it (a call through a type parameter bounded only by
`FnOnce` too), so a later use is `SULTANC-OWNERSHIP-USE-AFTER-MOVE`. Calling an `FnMut` value changes it:
the callee must be a `mutable` place or be reached through `&mutable`, else the call is
`SULTANC-MUTABILITY-WRITE-TO-IMMUTABLE`. A closure whose kind is greater than the one a function type or
a call-trait bound expects is `SULTANC-BOUND-CLOSURE-KIND`, which names the capture and the use that made
it so.

Lowering stores a by-reference capture as a reference to the local's place (`مكان_إلى_مرجع`), and the body
reaches the local through it (`مرجع_إلى_مكان`), so a change in the body changes the local itself. The local stays
in memory while the closure lives.

**Borrow checking.** The closure borrows each place it uses of a local it takes by reference as `&p.a` or
`&mutable p.a` written where it is constructed does, and holds what its by-value captures hold
(`compiler/sultanc_msir_build/src/scope/ownership_markers.sn`). Those borrows last until the closure's last use: its drop at the
end of the scope does not count (`compiler/sultanc_ssf/src/borrow_liveness.sn`). So while the closure may still be called, a
local it borrows shared is not changed, and one it borrows uniquely is not used at all
(`SULTANC-BORROW-CONFLICT`). A function type without `Detached` may carry borrows: a closure that borrows a local
and leaves the local's function (returned, stored where the local does not reach) is
`SULTANC-BORROW-CLOSURE-ESCAPE`, whose help suggests `move`. A reference parameter is such a local too: a
closure that captures `target: &mutable int` by reference and is returned is rejected. A closure that takes everything by value but holds a
borrow through what it captured (a vector of references) is `SULTANC-BORROW-REFERENCE-ESCAPE`. The lifetimes of a
closure's parameters are chosen at each call, so the closure may not store through a `&mutable` parameter a borrow
of what it captured (`SULTANC-BORROW-REFERENCE-ESCAPE`) nor what another parameter holds
(`SULTANC-LIFETIME-TOO-SHORT`; `tests/*/language/closures/reject_store_*_through_parameter.sn`). A scope handle is
the exception: its threads may borrow what the closure captured by reference
([Concurrency](concurrency.md#scoped-threads)). A function type in a signature names no borrow of a parameter. A call whose value carries borrows only in function values holds what
its by-value arguments hold and what the closures behind its reference arguments hold, never a reference argument's
own borrow. So a copy of a closure (or of a struct that has one, such as `arc`) taken through a reference may
outlive the value it was taken from, and may not outlive what the closure borrows
(`SULTANC-BORROW-REFERENCE-ESCAPE`). Such a function may not return a closure that took a reference parameter:
`def make(s: &string): fn(): int { return move fn(): int -> length(*s) as int; }` is `SULTANC-LIFETIME-TOO-SHORT`. A
result that names a reference (`arc<&'a int>`, `&'a fn(): int`) borrows as its lifetimes say.
`tests/{ar,en}/language/closures/closure_values_through_references.sn`, `reject_closure_copied_past_borrow.sn`,
`reject_return_closure_holding_parameter.sn`, `reject_shared_reference_outlives_block.sn` and
`tests/{ar,en}/language/ownership/reject_move_under_returned_reference.sn` cover it.

**Classification cost.** Lowering asks whether a type owns storage, with and without closures, at every store,
argument and drop. The registry caches the answer per TypeID (`تصنيفات_ملكية_مسير`, filled once before function
bodies are lowered by `املأ_تصنيفات_ملكية_مسير`, `ownership_glue.sn`) instead of walking the type's structure on
every question.

## Temporaries

A call result is a temporary that no local owns, and so is a vector literal used as an expression (`[a, b][i]`,
`length([a, b])`; see [Type system](type-system.md#vector-literal-expressions)). Field, tuple, index and call
suffixes apply to it (`make().name`, `make().inner.n`, `words()[1]`, `make().callback(3)`, `adder(1)(2)`), and
lowering destroys temporaries by these rules (`هل_أصل_مؤقت_للخفض`, `أسقط_بقية_مؤقت_خفض`,
`compiler/sultanc_msir_build/src/scope/cleanup.sn`):

- An owning member read from a temporary is moved out, and the temporary's other owning members are destroyed right
  after the read: nothing can name the temporary after it.
- A plain member is copied, and the whole temporary is destroyed.
- An element of a temporary vector is copied (a vector does not let an element move out), and the
  vector is destroyed.
- A member of a temporary is itself fresh: a counted one (a closure) is transferred rather than retained, and a
  fresh callee is dropped after the call. Match scrutinees, the reader primitives (`length`, `clone`) and slice views
  treat it as they treat the call results.
- The value of a match expression is a temporary of the same kind: the owned value of the arm that matched
  ([Type system](type-system.md#match-expressions)).
- An operand is moved when it is computed. When a later operand of the same call, constructor or literal leaves
  (`return`, `break` or `continue` in an arm), the operands computed before it are destroyed on that path, and none of
  them can be used again (`compiler/sultanc_msir_build/src/scope/pending_operands.sn`,
  `tests/*/language/destructors/early_exit_in_operand.sn`).

`tests/*/language/surface/temporary_members.sn` (native and interpreter agree) and `temporary_members_rss_flat.sn`
(live bytes flat over 10^5 rounds) cover them.

### Borrowing a temporary

`&` of a constant (`&5`, `&"total"`, `&-1`, `&(2 * 3)` as an argument) borrows static data, which no scope ends: a local,
a vector, a match arm and a returned `&'static` reference may all keep it. An expression whose evaluation traps is not
a constant.

`&` of any other value that has no place (a vector or record literal, a call result) creates a temporary that lives
to the end of the enclosing statement, in every expression position: a call argument whatever the call returns
(`larger(&make(), &20)`), the receiver of a method (`a.view().first()`), a constructor argument
(`[fmt_arg.text(&name())]` passed to `format`), a record field, an element. A member borrowed from such a value
(`&make().name`) borrows the whole temporary. In a match arm that is a value, the temporary lives to the end of the
arm, and in the sequence of a loop (`for x in &make()`) to the end of the loop
(`tests/{ar,en}/language/surface/temporary_borrow_positions.sn`). The language has no `&mutable` of a temporary.

A borrow of a temporary is followed as a borrow of a local is. Reading a value that carries it after the temporary is
destroyed is `SULTANC-BORROW-REFERENCE-ESCAPE`, with the reason that a temporary is destroyed at the end of its
statement and the help to bind it with `let`: a reference kept in a local (`let r: &int = larger(&make(), &20);`, then a
read of `r`), one stored through a parameter (`put(&mutable list, &make())`, then a read of `list`), one returned
(`return larger(&make(), &20);`), and one an arm gives as the value of its match. A value whose type holds no reference
carries no borrow, so `let n: int = *larger(&make(), &20);` is accepted; so is a closure in the result, as in
`arc_clone(&make())` ([Capture modes](#capture-modes)).

A constant becomes a constant global (`مكان_ثابت_معنون_خفض`,
`compiler/sultanc_msir_build/src/expressions/expression.sn`). MSIR lowering stores any other value in a slot of its own,
a local with a synthetic Symbol (`اخفض_قيمة_إلى_مكان_معنون_مسير`,
`compiler/sultanc_msir_build/src/expressions/expression.sn`). Where its statement ends an owner is destroyed and any
other value has its scope end recorded (`أسقط_مؤقتات_عبارة_خفض`, `compiler/sultanc_msir_build/src/scope/cleanup.sn`), so
the ownership analysis checks it as it checks a named local.
`tests/{ar,en}/language/surface/literal_address_temporaries.sn`, `temporary_address_arguments.sn`,
`temporary_borrow_chains.sn`, `constant_address_static.sn`, `returned_text_static.sn`, `reject_temporary_address_escape.sn`,
`reject_temporary_address_stored.sn`, `reject_arm_value_borrows_arm.sn` and `reject_arm_value_borrows_temporary.sn`
cover it.

A vector literal or call result assigned to a slice after the slice's declaration (`s := [...]`, `s := f()`, only a
`mutable [] T` can be reassigned) is a temporary of the assignment statement: the slice views it, and its owner is
destroyed where the statement ends. Reading the slice after that is a borrow read after its owner is destroyed,
`SULTANC-BORROW-REFERENCE-ESCAPE` with the reason that a temporary is destroyed at the end of its statement and the
help to bind it with `let` (a declaration's temporary lives to the end of its block). A slice that is not read
again frees the buffer at once. Lowering registers the owner with its synthetic Symbol on its place
(`سجل_مالكا_مؤقتا_لعبارة_خفض`, `compiler/sultanc_msir_build/src/scope/cleanup.sn`), records the slice's borrow of it with the
statement's events, and destroys it after them (`أسقط_مؤقتات_عبارة_خفض`), so the ownership analysis checks it
as it checks a named owner. `tests/{ar,en}/diagnostics/safety/slice_assigned_literal_read_after.sn`,
`slice_assigned_call_read_after.sn` and `library/alloctests/tests/{ar,en}/slice/assignment_frees.sn` cover it.

## Implicit dereference and borrow

### Field access through a reference

For a reference `r: &T` or `r: &mutable T` to a record, `r.f` means `(*r).f`. A reference to a
reference (`&&T`) is dereferenced once per level. The ownership rules are those of `(*r).f`: reading a plain field
copies it; moving an owning field out of a shared reference is `SULTANC-OWNERSHIP-MOVE-OUT-OF-REFERENCE`;
`r.f := v` and `&mutable r.f` need every reference on the way to be `&mutable`, otherwise they are
`SULTANC-MUTABILITY-WRITE-TO-IMMUTABLE`. A borrow `&r.f` borrows the referent, not the local `r`, so a function may return
`&p.name` for a parameter `p: &Person`.

The Type pass types `r.f` with the rule and records the base expression (`موضع_ضمني`,
`compiler/sultanc_middle/src/types/expression_types.sn`). Before the later phases read the body, the frontend rebuilds it with
the dereferences written out and types it again (`compiler/sultanc_typeck/src/expressions/implicit_places.sn`), so patterns, MSIR
lowering and the ownership analysis see `(*r).f` and nothing else changes. `tests/{ar,en}/language/ownership/reference_field_access.sn`
and `reject_reference_field_move.sn` cover it.

### Text arguments for `&string` parameters

`print`, `println`, `eprint` and `eprintln` take `&string`, so they borrow their arguments. At a call, an
argument of type `string` (a place, a literal or any other text value) passed to a parameter of type `&string` is
borrowed for the call, as if written `&arg`, so `let t: string = "x"; println(t); println(t);` prints twice and
`t` stays usable. `println(&t)` and `println("x")` work as well. The rule is for text only: a value of any other
type passed to a reference parameter still needs `&` (`SULTANC-CALL-ARGUMENT-TYPE-MISMATCH` with the help to borrow
it). A literal or call result is borrowed as `&"x"` does (see the temporaries rule in
[Type system](type-system.md)).

The Type pass accepts the argument by typing it as `string` and records it; the frontend writes the `&` out with the
dereferences above. The C Stage0 seed has no such rule, so std and the compiler sources pass `&text` explicitly.
`tests/{ar,en}/language/ownership/text_argument_borrow.sn` and `reject_implicit_borrow_other_types.sn` cover it.

### Method receivers and reborrows

A dot call `c.area()` passes its receiver as the method's first parameter takes it
([Traits](traits.md#dot-calls)): `&c` for `self: &Self`, `&mutable c` (or the reborrow `&mutable *r`
through a `&mutable` reference) for `self: &mutable Self`, `c` or `*r` for `self: Self`. The Type pass
records each such call (`موضع_ضمني` of kind 3) and the frontend writes the receiver out with the
dereferences above, so the ownership analysis checks the written call. The receiver's borrow, like every
reference argument's, starts once the arguments are evaluated: `c.add(c.get())` with
`add(&mutable Self)` reads `c` for `get` first, then borrows it for `add`, and is accepted.

The place such an argument names is evaluated where the argument is, before the arguments after it, so
it is **reserved** while they are evaluated. A reservation is a shared borrow of the place
([Borrows of places](#borrows-of-places)): a later argument may read it, or change a place that does not
overlap it, (`b.add(b.count())`, `append(v, length(v))`, `push(&mutable v, len(&v))`,
`bump(&mutable x, x)`), but changing, moving, releasing or borrowing it exclusively is
`SULTANC-BORROW-CONFLICT`: `b.add(b.grow())`, `v[0].add(grow(&mutable v))`,
`add(&mutable v[0], grow(&mutable v))` and `add(&mutable v[0], eat(v))` are rejected, as growing or
moving `v` would leave the element's address dangling. The reserving arguments are `&mutable p` (a
method's receiver is written so) and the place a primitive writes (`append`'s vector, both places of
`swap`), and only where the place's address could change while the later arguments run: a place
of a local the function owns, an element, a slice or a box's payload. A place reached through a
reference by members alone (`&mutable (*r).f`), and a reference local passed on (`r`, `&mutable *r`),
reserve nothing: they hand over storage of the referent, which no later argument can replace or move.
So `f(r, g(r))` with `r: &mutable T` and both parameters `&mutable T` is accepted: `g` may change the
referent's contents through its own reborrow, which ends before `f` is called, but not its address, so
`f` receives a valid reference and sees the contents as `g` left them. `&mutable (*r)[i]` reserves the
element behind `r`, since its address depends on the vector's buffer. A later argument whose match arm
changes the place (`add(&mutable v[0], match k with | _ -> { append(v, 2); 5 })`) is checked the same
way. A `&mutable T` reference passed as an argument to a function's `&mutable T` parameter is reborrowed for the
call by the ownership analysis: the borrow derives from r, starts where the call is made and ends with it,
so r stays usable afterwards.
`tests/{ar,en}/language/methods/dot_calls.sn`, `mutable_reference_reborrow.sn`,
`receiver_borrowed_after_arguments.sn`, `language/ownership/reserved_argument_reads.sn` and
`diagnostics/safety/reserved_argument_changed.sn` cover it.

## Type registry access

The registry owns every `نوع_مقنن`. Readers resolve an identity with `معرف_نوع_موجود_عند` or `معرف_نوع_أساس_عند`,
then match `(*سجل).الأنواع[id]` in place. Named-type structure is reached through a plain handle,
`موضع_تعريف_بنية`, which is a template slot or an instance slot, and `حقيقة_بنية_عند` reads facts from the borrowed
definition. Generic instantiation (`ضمن_مثيلات_نوع_داخل`, `حل_نوع_مسمى_بحجج`) mutates the registry, so it works on
copies of the template and arguments it needs.

## Constraints on compiler sources

These constraints are **lifted**. They held while the C Stage0 (`bootstrap/**`) compiled `compiler/**` and the
std modules it imports. Stage0 is now frozen and compiles only the compiler of the commit `bootstrap/FROZEN` pins
([Bootstrap](../internals/bootstrap.md), "Roots and policy"), so compiler and std sources may use any feature the
committed seed's compiler has. The list stays as the record of Stage0's language, which `// مرحلة0: نعم` tests
still check, and as the reason the existing sources look the way they do. The constraints, with the reasons,
were:

- **No copy primitive, no type reflection, no traits.** Copies are hand-written functions.
- **No reference returns.** Stage0 rejects any function that returns a reference
  (`SULTANC-BORROW-REFERENCE-ESCAPE`), even one derived from a parameter, including inside an option. Accessors
  therefore return identities or handles, and callers borrow the slot. References cannot be stored in record
  literals or assigned to mutable locals.
- **Patterns.** Nested constructor patterns count as exhaustive one level deep (`result.ok(option.none)` beside
  `result.ok(option.some(x))`), and deeper nesting needs a wildcard arm. Alternatives may not bind names.
- **Not in Stage0's language:** closures (`fn(…) -> …` literals), `comptime`, annotations (`@…`), tuples,
  slices (`[] T`), selective imports (`from … import`), import aliases, `main` returning a result, and reading a field
  of a temporary record more than one member deep when it owns memory.
- **Syntax.** `(**x)` does not parse, so write `(*(*x))`. `swap(*r, x)` must be written `swap((*r), x)`.

Stage0 also compiles what the self-hosted frontend added after it was written, with the same semantics: `?`;
`panic` ending its path; module constants and module variables (`let` at the top level, folded at compile time;
their static data keeps capacity 0); `break`, `continue` and `for`; any expression in a vector literal and
after `box`; literal, range and alternative patterns at any depth; float literals, float arithmetic and the float
casts (`llvm.fpto[su]i.sat`); the wrapping intrinsics; `capacity`, `reserve_exact`, `pop`, `truncate`; `release`; members,
elements and calls of call results and calls through function-valued fields; keyword segments in import paths
(`std.num.f64`); `>>>`; the std package's Arabic names (`المكتبة.أخطاء.فشل`); and Unicode separators.
Unreachable match arms are accepted, and the self-hosted compiler warns about them.

## Limitations

- **Closures.** A capture by value takes the whole local: a closure that moves `p.a` out takes all of `p`.

## See also

- [Type system](type-system.md)
- [Safety model](../internals/safety-flow.md)
- [MSIR and code generation](../internals/msir-and-codegen.md)
- [Bootstrap](../internals/bootstrap.md)
- [The SultanC Book](../book/ch00-00-introduction.md)
