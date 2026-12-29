[العربية](../../ar/book/appendix-03-diagnostics.md) | **English**

# C. Diagnostics

Every message the compiler writes has an identity of the form `SULTANC-AREA-NAME`, which never changes
between versions and is the same in both languages. Chapter 1 showed how to read a message.

`sultanc explain IDENTITY` prints the explanation of one identity, in the language chosen with `--lang`:

```console
$ sultanc --lang=en explain SULTANC-OWNERSHIP-USE-AFTER-MOVE
SULTANC-OWNERSHIP-USE-AFTER-MOVE

Value used after move. Find the move in the related spans.
```

`--diagnostic-format=json` writes each message as a JSON object, for editors and other tools, and
`--diagnostic-format=short` as one line. The table below lists every identity with its explanation, as
`sultanc explain` gives it, grouped by the part of the compiler that reports it.

## Reading characters

| Identity | Explanation |
| --- | --- |
| `SULTANC-LEX-INVALID-TOKEN` | The source contains characters that do not form a valid token. Remove or correct them. |
| `SULTANC-LEX-INVALID-UTF8` | The source file is not valid UTF-8. Save it with UTF-8 encoding. |

## Grammar

| Identity | Explanation |
| --- | --- |
| `SULTANC-PARSE-EXPRESSION` | An expression is written in a form the parser cannot read. Check operators, brackets and operand order. |
| `SULTANC-PARSE-INCOMPLETE-STATEMENT` | This statement does nothing. A statement must call a function or assign a value. |
| `SULTANC-PARSE-ITEM` | A top-level declaration is malformed. Check the keyword, name and body of the declaration. |
| `SULTANC-PARSE-KEYWORD-TYPO` | This word looks like a misspelled keyword. Use the suggested keyword spelling. |
| `SULTANC-PARSE-MISPLACED-SEMICOLON` | A semicolon is placed where the grammar does not allow one. Move it to the end of the statement. |
| `SULTANC-PARSE-MISSING-RETURN-TYPE` | Every function must declare its return type. Add the type after the parameter list. |
| `SULTANC-PARSE-PATTERN` | A pattern is written in a form the parser cannot read. Check the constructor name and its bindings. |
| `SULTANC-PARSE-SYNTAX` | The source does not follow SultanC grammar here. Fix the first syntax error; later ones often follow from it. |
| `SULTANC-PARSE-TYPE` | A type is written in a form the parser cannot read. Check the type name and its parameters. |

## Grammar

| Identity | Explanation |
| --- | --- |
| `SULTANC-ASM-UNSUPPORTED` | Inline assembly is the statement `asm!(...)` in an `unsafe` block, with the exclamation mark. Prefer `std.intrinsics` where it has what is needed (bit counts, byte swaps, rotates, a spin hint, fences, the cycle counter); longer code goes in a `.s` file whose object is linked in. See docs/en/reference/inline-assembly.md. |
| `SULTANC-ASM-SYNTAX` | An `asm!` is a statement: one or more texts, then operands (`name = in(reg) value`), `clobber_abi("C")` and `options(...)`, separated by commas. Every operand is used in the text as `{name}` or `{0}`, except one given a register by name. See docs/en/reference/inline-assembly.md. |
| `SULTANC-ASM-OPERAND` | The register, the class or the modifier of the operand is not one the target gives to `asm!`. The tables of docs/en/reference/inline-assembly.md list those of x86-64 and AArch64. |
| `SULTANC-ASM-TYPE` | An operand holds an integer, a float, a raw pointer or a vector of `std.simd` that its register class can carry. A `bool` or a `char` is converted to an integer first, a function is given by `c_function_address`, and other data by its address. |
| `SULTANC-ASM-TARGET` | Inline assembly is the text of one processor. Put the statement in a function that `@@cfg(target_arch = "...")` keeps for its processor, and write the others in SultanC. |
| `SULTANC-ASM-TEXT` | The line is not an instruction or a directive the assembler knows for this target, or not with these operands. The text is that of the GNU assembler: AT&T syntax on x86-64 (`movq %rax, %rbx` writes RBX), or Intel's with `intel_syntax`, the usual one on AArch64. |
| `SULTANC-ASM-SUBREGISTER` | A placeholder without a modifier names the whole register: `{x}` is `%rax` even for a value of 32 bits, whose upper half is not defined. Write the part with a modifier (`{x:e}` for 32 bits on x86-64, `{x:w}` on AArch64), or the whole one explicitly (`{x:r}`, `{x:x}`). @@allow(asm_sub_register) turns this warning off. |
| `SULTANC-SYNTAX-RENAMED-SPELLING` | This spelling was renamed and is no longer accepted. Write the new spelling the message names; the fix writes it for you. |
| `SULTANC-PARSE-FORMER-DECLARATION` | A record type is declared `struct Name { field: T, ... }` and an enum `enum Name { A of T, B, ... }`, with no `=` and no `;`. `type` declares an alias only (`type Name = T;`, `type Name = opaque;`). The fix rewrites the declaration. |

## Names

| Identity | Explanation |
| --- | --- |
| `SULTANC-NAME-CONSTRUCTOR-NOT-CALLED` | A constructor is called to make a value: with `()` when it has no payload (`Color.Red()`), with its arguments otherwise. |
| `SULTANC-NAME-BUILTIN-NOT-CALLED` | A built-in function such as `append` or `length` is only called with its arguments, as in `append(v, x)`: it cannot be stored, returned or assigned. |
| `SULTANC-NAME-DUPLICATE-DECLARATION` | The same name is declared twice in one scope. Rename or remove one declaration. |
| `SULTANC-NAME-PRIVATE` | This declaration is private here. Access it from an allowed scope. |
| `SULTANC-NAME-UNKNOWN` | Name is not visible here. Check spelling, scope and imports. |
| `SULTANC-NAME-RESERVED-TYPE-NAME` | The compiler owns the core trait names (Display, Debug, Eq, Ord, Add, Iterator, Copy, Clone, Send, Sync and others): no type, struct, enum or trait is declared with one. |
| `SULTANC-NAME-UNRESOLVED` | The name could not be bound to a declaration. Check that it is declared and imported. |

## Imports

| Identity | Explanation |
| --- | --- |
| `SULTANC-IMPORT-AMBIGUOUS` | Two imports provide the same name. Import only one, or use a qualified name. |
| `SULTANC-IMPORT-CYCLE` | A module imports itself, or packages import each other. Move shared code to a package both can import. |
| `SULTANC-IMPORT-ESCAPES-ROOT` | The import path leaves its library root. Import the module through its own root. |
| `SULTANC-IMPORT-INVALID-REFERENCE` | The import is written in a form that does not name a module. Check the import path. |
| `SULTANC-IMPORT-SELECTIVE-EXPORT-NOT-FOUND` | The module does not export the name you import. Check the name or the module. |

## Modules

| Identity | Explanation |
| --- | --- |
| `SULTANC-MODULE-INVALID-LOGICAL-PATH` | The logical module path is not valid. Use dot-separated module names. |
| `SULTANC-MODULE-LIBRARY-ROOT-UNREGISTERED` | The import uses a library root that is not registered. Add the root to the package or library path. |
| `SULTANC-MODULE-NOT-FOUND` | Module not found under registered roots. Check the import path. |
| `SULTANC-MODULE-OUTSIDE-ROOT-FILE` | Spellings of a folder's children are declared in the folder's root file, FOLDER/FOLDER.sn, or in a package's root file, SOURCE_ROOT/PACKAGE.sn. Move the declaration there. |
| `SULTANC-MODULE-PUBLIC-PATH-CONFLICT` | Two modules claim the same public path. Rename one of them. |
| `SULTANC-MODULE-REEXPORT-CYCLE` | Each re-export leads to another module path; following them reached a path already followed, so the import names no module. Make one re-export in the chain name the module's own library. |
| `SULTANC-MODULE-REEXPORT-SHADOWS` | A re-export adds a child to a folder; the folder already has its own module of that name. Remove the re-export or the folder's own child. |
| `SULTANC-MODULE-REEXPORT-UNAVAILABLE` | A re-export names a module of a visible library beneath the declaring one (std sees alloc and core; alloc sees core). This target is missing or not visible. |
| `SULTANC-MODULE-SOURCE-CONFLICT` | Two source files are given for the same module. Keep only one. |
| `SULTANC-MODULE-SOURCE-UNREADABLE` | The module file exists but could not be read. Check its permissions and encoding. |
| `SULTANC-MODULE-SPELLING-NO-CHILD` | A `module` declaration gives spellings to a child of its folder, named as it is on disk: a NAME.sn file or a NAME folder next to the root file. Correct the name or remove the declaration. |
| `SULTANC-MODULE-SPELLING-RESERVED` | A module spelling is written in import paths, where a reserved word of the language cannot stand. Choose a spelling that is not a reserved word. |
| `SULTANC-MODULE-SPELLING-SHARED` | An import names a child of a folder by its name or by one of its spellings, so a spelling names one child only, and no other child's name. Give each child its own spellings. |

## Packages

| Identity | Explanation |
| --- | --- |
| `SULTANC-PACKAGE-DEPENDENCY-MAP-INVALID` | No longer emitted by sultanc; Supax reports manifest and dependency errors. |
| `SULTANC-PACKAGE-GIT-DEPENDENCY-UNRESOLVED` | No longer emitted by sultanc; Supax reports manifest and dependency errors. |
| `SULTANC-PACKAGE-GRAPH-INVALID` | The package graph given with --package-graph cannot be used. Supax writes it: run `supax check` or `supax build`. |
| `SULTANC-PACKAGE-MANIFEST-INVALID` | No longer emitted by sultanc; Supax reports manifest and dependency errors. |

## Types

| Identity | Explanation |
| --- | --- |
| `SULTANC-TYPE-ADDRESS-OF-NON-LVALUE` | Taking an address requires addressable storage. |
| `SULTANC-TYPE-ANNOTATIONS-NEEDED` | A call gives each bounded type parameter a type from its arguments or the expected type. When neither does, write it: f<int>(). |
| `SULTANC-TYPE-DEREFERENCE-NON-POINTER` | Dereference requires a pointer or reference value. |
| `SULTANC-TYPE-DUPLICATE-RECORD-FIELD` | A record initializer repeats a field. |
| `SULTANC-TYPE-INFINITE-RECURSION` | Recursive type has no finite layout. Introduce pointer indirection. |
| `SULTANC-TYPE-INVALID-DEFINITION` | This type definition breaks a rule for type declarations. Check its fields and constructors. |
| `SULTANC-TYPE-MISMATCH` | Types disagree. Compare expected and actual types in the diagnostic. |
| `SULTANC-TYPE-MATCH-WITHOUT-VALUE` | A match used as an expression takes its value from the arm that matches, so at least one arm ends with a value: `\| p -> value` or `\| p -> { statements; value }`. |
| `SULTANC-TYPE-MISSING-RECORD-FIELD` | A record initializer is missing a required field. |
| `SULTANC-TYPE-OPAQUE-BY-VALUE` | An opaque type has no fields, size or alignment, so no value of it can be stored, passed, returned or held in a container. Only a raw pointer to it holds a value. |
| `SULTANC-TYPE-OPAQUE-DEREFERENCE` | The memory behind a pointer to an opaque type has no type the program can read or write, even inside unsafe. |
| `SULTANC-TYPE-OPAQUE-FIELD-ACCESS` | An opaque type declares no fields; its contents are known only to the code that defines it. |
| `SULTANC-TYPE-OPAQUE-POINTER-ARITHMETIC` | Indexing `p[i]` steps the pointer by the element size, and an opaque type has none. |
| `SULTANC-TYPE-OPAQUE-TYPE-ARGUMENT` | The instantiated generic uses its type parameter by value (a copy, a dereference, size_of or align_of, a local or a container), and an opaque type has no value, size or alignment. |
| `SULTANC-TYPE-RETURN-MISMATCH` | The returned value has a different type than the function declares. |
| `SULTANC-TYPE-UNKNOWN-RECORD-FIELD` | The record type has no field with this name. Check the field name. |
| `SULTANC-TYPE-UNRESOLVED` | This type name does not refer to a known type. Check its spelling and imports. |

## Traits and impls

See [Traits and implementations](../reference/traits.md).

| Identity | Explanation |
| --- | --- |
| `SULTANC-BOUND-ASSOCIATED-MISMATCH` | A bound such as I: Iterator<Item = int> fixes an associated type: the type given for I defines it as that type. |
| `SULTANC-BOUND-CLOSURE-KIND` | A closure changes what it captures (FnMut) or moves it out (FnOnce) only where a function type or call bound of that kind is expected: an Fn may be called through a shared view, any number of times, and an FnMut through a unique one. |
| `SULTANC-BOUND-MISSING` | A body calls a trait method for a type parameter through its bounds. Add the bound that provides it: def f<T: Shape>(x: &T). |
| `SULTANC-BOUND-NOT-SATISFIED` | A trait's method is called for a type that implements the trait. Add the impl or call another function. |
| `SULTANC-BOUND-OVERFLOW` | Proving the bound went through 64 impls without ending, as when an impl requires the bound of a larger type. Simplify the bounds of the impls. |
| `SULTANC-BOUND-UNDECLARED-OPERATION` | No longer reported: an operator on a type parameter without the bound that provides it is SULTANC-BOUND-MISSING. |
| `SULTANC-BOUND-UNKNOWN-TRAIT` | A bound names a trait: T: Shape. Check the name's spelling and that the trait is declared or imported. |
| `SULTANC-BOUND-UNSIZED-VALUE` | A type parameter written ?Sized may stand for a type with no size, so its values are used only behind a reference or a box: &T, box T. |
| `SULTANC-COPY-FIELD-NOT-COPY` | A read copies a Copy value, so every field and payload of a Copy type is Copy. Derive or implement Copy for the member's type, or leave Copy out. |
| `SULTANC-COPY-WITH-DROP` | A copy of a value that owns memory would share that memory. Implement Clone instead and call clone(&x) for an independent value. |
| `SULTANC-DERIVE-DEFAULT-VARIANT` | A derived Default on an enum returns one variant, so exactly one variant must be marked @@default, and that variant must have no fields. A record derives Default from the default of each field. |
| `SULTANC-DERIVE-MEMBER-NOT-IMPLEMENTED` | A derived impl reads each member through the trait, so every field and payload implements it. Derive or implement it for the member's type. |
| `SULTANC-DERIVE-MISSING` | A read copies only a Copy type and moves any other; == of an enum needs Eq and a clone needs Clone. Derive Copy and Clone where copies are meant, Eq where enums are compared, or borrow. |
| `SULTANC-DERIVE-REQUIRES` | A derived trait may need another: Copy needs Clone. List both, @@derive(Copy, Clone), or implement the other one. |
| `SULTANC-DERIVE-TARGET` | @@derive generates impls from a declaration's fields or constructors, which only a struct or an enum has. |
| `SULTANC-DERIVE-UNKNOWN` | @@derive implements a trait from a type's members. It derives Eq, PartialEq, Ord, PartialOrd, Copy, Clone, Debug, Default and Hash. |
| `SULTANC-DROP-EXPLICIT-CALL` | A destructor runs once, where its value is destroyed. Calling drop by name would run it twice. Call release(x) to destroy x early. |
| `SULTANC-DROP-MOVE-OUT` | A type that implements Drop gives its whole value to its destructor, so no member or payload moves out of it. Borrow the member, clone it, or swap a new value into it. |
| `SULTANC-DYN-ASSOCIATED-TYPE-UNSPECIFIED` | A dyn type fixes every associated type of its trait and of its supertraits: dyn Source<Item = int>. |
| `SULTANC-DYN-BY-VALUE` | A dyn value has no size known when the program is compiled. Hold it behind a reference or a box: &dyn Shape, box dyn Shape. |
| `SULTANC-DYN-NOT-AUTO-TRAIT` | After its trait a dyn type names only auto traits, which a type holds through its structure: dyn Job + Send. |
| `SULTANC-DYN-NOT-IMPLEMENTED` | &x becomes a &dyn Shape only when the type of x implements Shape, with the associated types the dyn type gives. Add the impl. |
| `SULTANC-DYN-NOT-OBJECT-SAFE` | A dyn type calls methods through a table: each takes &self or &mutable self, names Self nowhere else and has no type parameters. Mark any other one where Self: Sized. |
| `SULTANC-DYN-SIZED-METHOD` | A method marked where Self: Sized is not in the table of a dyn type. Call it on a value of a type with a size. |
| `SULTANC-IMPL-AUTO-TRAIT` | Send, Sync and Detached hold through a type's members. Where they do not, unsafe impl adds one: its author vouches for what the type's raw pointers reach. |
| `SULTANC-IMPL-DUPLICATE` | A type implements a trait once, so each call of the trait's methods selects one function. |
| `SULTANC-IMPL-DROP-TARGET` | A destructor runs for every value of its type. Implement Drop for the struct or enum itself, with its own type parameters as the arguments and no bounds. |
| `SULTANC-IMPL-MISSING-METHOD` | An impl of a trait defines every method the trait gives no default body. |
| `SULTANC-IMPL-MISSING-TYPE` | An impl of a trait defines each associated type the trait declares, once: type Output = vec2;. |
| `SULTANC-IMPL-NAME-CONFLICT` | A type's fields, constructors and methods have distinct names. Rename the method. |
| `SULTANC-IMPL-ORPHAN` | An impl of a trait another package declares names a type this package declares. Wrap the other package's type in a struct of this package. |
| `SULTANC-IMPL-ORPHAN-INHERENT` | impl TYPE declares methods of a type in the package that declares the type; a built-in type's are the standard library's. Wrap the type in a struct of this package. |
| `SULTANC-IMPL-ORPHAN-UNCOVERED` | In an impl of another package's trait, a type parameter before the first local type may appear only inside another type, as in vector T, not alone or behind &. |
| `SULTANC-IMPL-OVERLAP` | Two impls of one trait may not apply to the same type, or a call would have two functions to choose from. Make their types differ or remove one. |
| `SULTANC-IMPL-SIGNATURE-MISMATCH` | A method of an impl has the parameters and result its trait declares, with Self as the impl's type, and asks no more of its lifetimes. |
| `SULTANC-IMPL-SUPERTRAIT-MISSING` | trait Ord: Eq means that an impl of Ord for a type needs an impl of Eq for the same type. Add the impl of the supertrait. |
| `SULTANC-IMPL-TYPE-BOUND` | A trait's associated type may carry bounds (type IntoIter: Iterator). Each impl's definition of it implements those traits. |
| `SULTANC-IMPL-UNKNOWN-METHOD` | An impl of a trait defines only the trait's methods. Put other methods in an impl of the type itself. |
| `SULTANC-IMPL-UNSAFE-MISMATCH` | An unsafe trait states a promise the compiler cannot check, and each of its impls is written unsafe impl. An impl of any other trait is written without unsafe. |
| `SULTANC-IMPL-UNUSED-PARAMETER` | Each type parameter of an impl appears in the trait's arguments or the type, so every use of the impl gives it a type. Use it there or remove it. |
| `SULTANC-IMPL-VISIBILITY` | A trait's methods and the methods of its impls are visible where the trait is. Remove public. |
| `SULTANC-METHOD-AMBIGUOUS` | Two traits in scope that the type implements give it a method of this name. Name the trait in the call: Shape.name(&c). |
| `SULTANC-METHOD-NOT-CALLED` | A method is not a value of x. Call it, x.area(), or name the function through its trait or type: Shape.area. |
| `SULTANC-METHOD-RECEIVER-MOVE` | A method with the receiver self: Self takes the value, which cannot be moved out of a reference. Call it on a value, or clone it first. |
| `SULTANC-METHOD-UNKNOWN` | x.f() calls a field of x that holds a function, a method of the type of x, or a method of a trait in scope that the type implements. Check the name, or import the trait. |
| `SULTANC-NAME-NOT-A-TRAIT` | In impl TRAIT for TYPE the first name is a trait. Write impl TYPE for the type's own methods. |
| `SULTANC-TRAIT-ARGUMENT-COUNT` | A trait reference gives at most one type argument per parameter of the trait, and one for each parameter without a default; the defaults fill in the rest. |
| `SULTANC-TRAIT-AUTO-RESERVED` | Only core declares auto traits: Send, Sync and Detached, which the compiler proves from a type's structure. Declare an ordinary trait instead. |
| `SULTANC-TRAIT-DEFAULT-ORDER` | A trait's type parameters without a default come first, so a reference that leaves its last arguments out takes their defaults: trait Plus<Rhs = Self>. |
| `SULTANC-TRAIT-DUPLICATE-MEMBER` | Each method name is declared once in a trait. Remove or rename the second declaration. |
| `SULTANC-TRAIT-INVALID-RECEIVER` | A method's receiver self is its first parameter, of type Self, &Self or &mutable Self. |
| `SULTANC-TRAIT-NOT-A-TYPE` | A trait names methods a type implements; it has no values. Write the type that implements it. |
| `SULTANC-TRAIT-SUPERTRAIT-CYCLE` | The supertraits of a trait may not lead back to it: with trait A: B and trait B: A no impl of either can come first. |
| `SULTANC-TRAIT-UNKNOWN-ASSOCIATED-TYPE` | Self.X names an associated type its trait declares (type X;). An impl of the trait defines those only, and an impl of a type itself defines none. |

## Calls

| Identity | Explanation |
| --- | --- |
| `SULTANC-CALL-ALIAS-CONFLICT` | A parameter's names and aliases name it in a call; two parameters cannot share one. Rename the alias. |
| `SULTANC-CALL-ARGUMENT-COUNT-MISMATCH` | The call passes a different number of arguments than the function declares. |
| `SULTANC-CALL-ARGUMENT-TYPE-MISMATCH` | An argument has a different type than its parameter. Convert it or pass a value of the right type. |
| `SULTANC-CALL-DEFAULT-GENERIC` | A default has one type at every call. Give the parameter a concrete type or drop the default. |
| `SULTANC-CALL-DEFAULT-IN-IMPL` | An impl's method takes the trait method's names and defaults: declare the default on the trait. |
| `SULTANC-CALL-DEFAULT-NOT-CONSTANT` | A default is a literal, a negated number, a named constant, a constructor of constants, the null pointer or []. |
| `SULTANC-CALL-DUPLICATE-ARGUMENT` | Each parameter takes one argument: by position or by name, not both, and no name twice. |
| `SULTANC-CALL-MISSING-ARGUMENT` | A parameter without a default takes an argument at every call, by position or by name. |
| `SULTANC-CALL-NAMED-ARGUMENT-ORDER` | Arguments are evaluated as written: positional ones first, then named ones in their parameters' order, leaving out any with a default: f(a: 1, c: 3), not f(c: 3, a: 1). |
| `SULTANC-CALL-NAMED-ON-FUNCTION-VALUE` | Names and defaults belong to a declaration. Call the function by its name, or pass every argument by position. |
| `SULTANC-CALL-NOT-CALLABLE` | Only functions can be called. This expression is not a function. |
| `SULTANC-CALL-POSITIONAL-AFTER-NAMED` | Positional arguments come first, in parameter order; named ones follow, in their parameters' order: f(1, b: 2), not f(a: 1, 2). |
| `SULTANC-CALL-UNKNOWN-ARGUMENT-NAME` | A named argument is a parameter's name or alias, a colon and the value: connect(&h, port: 8080). Check the spelling against the declaration. |

## Patterns

| Identity | Explanation |
| --- | --- |
| `SULTANC-PATTERN-ALTERNATIVE-BINDINGS` | Every alternative of an or-pattern must bind the same names. Bind the name in each alternative, or match it with `_`. |
| `SULTANC-PATTERN-ALTERNATIVE-TYPES` | A name that every alternative of an or-pattern binds must have one type in all of them. |
| `SULTANC-PATTERN-INVALID` | This pattern cannot match the value's type. Use a pattern of that type. |
| `SULTANC-PATTERN-NON-EXHAUSTIVE` | Pattern match misses possible values. Cover the missing cases. |
| `SULTANC-PATTERN-PAYLOAD-COUNT-MISMATCH` | The pattern binds a different number of payloads than the constructor has. |
| `SULTANC-PATTERN-UNREACHABLE` | An earlier pattern already covers this one, so it never runs. Remove or reorder it. |
| `SULTANC-PARSE-LET-PATTERN` | `let (a, b): T = e;` gives each name its element for the rest of the block. Its pattern holds only names, `_` and nested tuples, in a block's statements; to test a value against other patterns, use `match`. |
| `SULTANC-TYPE-LET-TUPLE-SHAPE` | A tuple `let` writes the Type of what it takes apart: a tuple with one element for each name or `_`, and a tuple for each nested pattern: `let (a, (b, _)): (int, (string, bool)) = e;`. |
| `SULTANC-MUTABILITY-LET-TUPLE-MUTABLE` | In a tuple `let` only a writable view `mutable [] T` is written `mutable`. To change a value taken out, copy it into its own `let name: mutable T = name;`. |
| `SULTANC-TYPE-PRELUDE-CONSTRUCTOR-UNTYPED` | `none`, `ok(x)` and `err(e)` take their option or result type from where they stand: a declared type, a parameter, a returned value. Here nothing gives one; name the value first: `let found: option int = none;`. |
| `SULTANC-TYPE-TEXT-SLICE` | A slice of text is a `&string` that views the bytes of a text from a up to b, b excluded, with no copy: `&s[a..b]`, `&s[a..=b]` (b included), `&s[a..]`, `&s[..b]` or `&s[..]`. It is read-only: writing into it could cut a character in two, so `&mutable s[a..b]` is not allowed. Without `&`, `s[a..b]` of text is not a value. |

## Control flow

| Identity | Explanation |
| --- | --- |
| `SULTANC-FLOW-LOOP-CONTROL-OUTSIDE-LOOP` | Leaving or continuing a loop is only possible inside a while or for loop of the same function. |
| `SULTANC-FLOW-MISSING-RETURN` | Some path through the function ends without returning a value. Add the missing return. |
| `SULTANC-FLOW-MATCH-ARM-WITHOUT-VALUE` | An arm of a match expression without a final value must not finish: on every path its block returns, leaves or continues a loop, or panics. Give the arm a final expression without `;`, or end it so. |
| `SULTANC-MUTABILITY-VIEW-WITHOUT-MUTABLE` | A `mutable [] T` writes into the vector it views, so only `&mutable` makes one: `&mutable v` or `&mutable v[a..b]`. A vector or slice given without it is a read-only view. |
| `SULTANC-PARSE-IF-WITHOUT-ELSE` | An `if` that gives a value needs an `else`: without one there is no value when the condition is false. Add `else` with the value for that case, or write the `if` as a statement. |
| `SULTANC-TYPE-IF-WITHOUT-VALUE` | An `if` used as a value takes its value from the branch that runs, so at least one branch ends with a value: `if (c) a else { statements; b }`. |
| `SULTANC-FLOW-IF-BRANCH-WITHOUT-VALUE` | A branch of an `if` used as a value without a final value must not finish: on every path it returns, leaves or continues a loop, or panics. Give the branch a final expression without `;`, or end it so. |
| `SULTANC-FLOW-USE-BEFORE-INITIALIZATION` | The variable is read before it has a value. Assign it on every path before use. |

## Mutability

| Identity | Explanation |
| --- | --- |
| `SULTANC-MUTABILITY-WRITE-TO-IMMUTABLE` | Cannot assign to immutable storage. |

## Ownership

| Identity | Explanation |
| --- | --- |
| `SULTANC-OWNERSHIP-MOVE-OUT-OF-REFERENCE` | Owned value moved out of a reference. Borrow it with & or copy it with clone(&value). |
| `SULTANC-OWNERSHIP-PARTIAL-MOVE` | An element, or a member of one, cannot be moved out of an owned vector on its own. Move the whole vector, clone the element, or take it out with a vector primitive. A member of a struct can be moved out. |
| `SULTANC-OWNERSHIP-RESOURCE-RELEASED` | The resource is used after it was released. Use it before the release, or do not release it yet. |
| `SULTANC-OWNERSHIP-USE-AFTER-MOVE` | Value used after move. Find the move in the related spans. |
| `SULTANC-OWNERSHIP-MERGE-CONFLICT` | A local holds a value on one path and none, moved, released or borrowed differently on another, and the paths join. Give it the same state on every path before the join. |

## Borrowing

| Identity | Explanation |
| --- | --- |
| `SULTANC-BORROW-CONFLICT` | A borrow conflicts with another active borrow of the same value. End one borrow first. |
| `SULTANC-BORROW-REFERENCE-ESCAPE` | A reference outlives the value it points to. Return or store the value instead. |
| `SULTANC-BORROW-CLOSURE-ESCAPE` | A closure that borrows a local outlives it. Write `move` before `fn` so the closure takes its captures by value. |
| `SULTANC-LIFETIME-MISSING` | A reference in the result needs a lifetime the elision rules cannot give: name it, and give it to the parameter it borrows from. A reference in a field of a struct or an enum names a lifetime the type declares, or `'static`. |
| `SULTANC-LIFETIME-UNDECLARED` | A lifetime a type names is declared first in the `<...>` list of the function, the impl, or the struct or enum it is in, or is `'static`. |
| `SULTANC-LIFETIME-TOO-SHORT` | The function returns, or stores behind a parameter, a borrow that lives no longer than a parameter lifetime the signature does not relate to it; or a `'static` parameter is given a shorter borrow, or a function that relates two lifetimes is used as a value. |

## Ownership tracking

| Identity | Explanation |
| --- | --- |
| `SULTANC-TRACK-CALLER-EXPLICIT-LOCATION` | A call of a `@@track_caller` function passes every argument but the last: the compiler passes the place of the call there (inside another marked function, the location that function received). |
| `SULTANC-TRACK-CALLER-SIGNATURE` | A `@@track_caller` function has a body, no type or compile-time parameters, and ends with a std.panic.location `source_location` parameter that each call fills with its place. |

## Memory safety

| Identity | Explanation |
| --- | --- |
| `SULTANC-SAFETY-INDEX-OUT-OF-BOUNDS` | The index is outside the bounds of the collection. Check the index against the length. |
| `SULTANC-SAFETY-MUTABLE-GLOBAL` | Any thread may reach a writable module variable through any call. Access it inside unsafe, saying why it is single-threaded, or make it an atomic. |
| `SULTANC-SAFETY-UNSAFE-OPERATION` | This operation is only allowed inside an explicit unsafe scope. |

## Threads

| Identity | Explanation |
| --- | --- |
| `SULTANC-THREAD-BORROW-CAPTURE` | A thread may outlive the frame that spawned it, so its closure must be Detached: it captures no reference or view. Move owned values in, or share an Arc. |
| `SULTANC-THREAD-CAPTURE-NON-ATOMIC-SHARED` | No longer reported: a writable module variable used outside unsafe is SULTANC-SAFETY-MUTABLE-GLOBAL. |
| `SULTANC-THREAD-CAPTURE-RAW-POINTER` | No longer reported: a spawned closure that captures a raw pointer is SULTANC-THREAD-NOT-SEND. |
| `SULTANC-THREAD-CAPTURE-REFERENCE` | No longer reported: a spawned closure that captures a borrow is SULTANC-THREAD-BORROW-CAPTURE. |
| `SULTANC-THREAD-LOCAL-INVALID` | `@@thread_local` marks only a module-level let with a type and an initializer, not external, and with no other annotation: a key when it is not mutable, a thread-local variable when it is. |
| `SULTANC-THREAD-NOT-SEND` | A value moved to another thread must be Send, and a closure is when all it captures is. A raw pointer is not: wrap it in a type with unsafe impl Send. |
| `SULTANC-THREAD-NOT-SYNC` | A shared reference used from several threads needs a Sync referent. A type with raw pointers is not Sync unless its author writes unsafe impl Sync. |
| `SULTANC-THREAD-SCOPE-ESCAPE` | A thread_scope and its scoped_handle values live only inside the scope call, which joins every thread spawned in it before it returns. |
| `SULTANC-FOR-NOT-ITERABLE` | for x in e iterates e through IntoIterator, and an iterator iterates itself. Implement one of them for the type, or iterate a vector or a range. |
| `SULTANC-FOR-TEXT-DIRECT` | Text holds bytes and characters, so a loop names which it takes: for b in s.bytes() { ... } or for c in s.chars() { ... }. |
| `SULTANC-PARSE-FOR-PATTERN` | A for pattern binds each item: a name, _ or a tuple of them. Test the item in the body with a match. |
| `SULTANC-FOR-PATTERN-THROUGH-REFERENCE` | A tuple pattern takes apart a tuple, not a reference to one. Bind the item to a name and read its fields through it. |
| `SULTANC-TYPE-RANGE-BOUNDS` | Both ends of a range have one type. Convert one of them with as. |
| `SULTANC-TYPE-OPERATOR-AMBIGUOUS-LITERAL` | Impls of the operator's trait take more than one number type here. Give the literal its type: 2.0 as f64. |
| `SULTANC-TYPE-INDEX-NOT-WRITABLE` | v[k] := x and &mutable v[k] write through IndexMutable. Implement it for the type, or only read the element. |
| `SULTANC-TYPE-ORDER-PARTIAL` | A PartialOrd type may hold unordered values, as a float NaN is. Ord needs a total order: compare with partial_cmp, or order by an integer key. |
| `SULTANC-TYPE-SIMD-SHAPE` | A SIMD type `simd<T, N>` names N lanes of a number type T that fill 128 bits (`simd<f32, 4>`, `simd<u8, 16>`, `simd<f64, 2>`), and needs std.simd imported, where its operations are. |

## Compile-time evaluation

| Identity | Explanation |
| --- | --- |
| `SULTANC-COMPTIME-ARGUMENT-COUNT-MISMATCH` | Pass exactly one value for each compile-time parameter of the function. |
| `SULTANC-COMPTIME-EVALUATION-FAILED` | Compile-time code failed or trapped while running. Fix the failing operation it reports. |
| `SULTANC-COMPTIME-FAILED` | Compile-time code rejected its input. Correct the issue described by the diagnostic. |
| `SULTANC-COMPTIME-LAYOUT-UNAVAILABLE` | Size and alignment queries need a type whose layout is already fixed for the target. |
| `SULTANC-COMPTIME-LIMIT-EXCEEDED` | Compile-time code ran too long, recursed too deeply or specialized too often. Simplify it. |
| `SULTANC-COMPTIME-NON-CONSTANT` | This expression requires runtime evaluation, not compile-time computation. |
| `SULTANC-COMPTIME-PROHIBITED-EFFECT` | Compile-time code may not do I/O or other outside effects. Move that work to runtime. |
| `SULTANC-COMPTIME-RESULT-NOT-CONSTANT` | Compile-time code must return a self-contained constant of the expected type. |
| `SULTANC-COMPTIME-UNSUPPORTED-OPERATION` | Only SultanC functions and supported operations can run at compile time. Move this to runtime. |

## Macros

| Identity | Explanation |
| --- | --- |
| `SULTANC-MACRO-DEFINITION` | Each capture in a rule's pattern is `$name: kind` with a known fragment kind, and each repetition `$( ... )` ends with `*`, `+` or `?`. The expansion may only name the pattern's captures, inside as many repetitions as the pattern puts them in, and it may not declare imports. |
| `SULTANC-MACRO-FRAGMENT` | A capture `$name: kind` takes one whole fragment of its kind. The tokens the call passes here do not parse as that kind. |
| `SULTANC-MACRO-NO-RULE` | A macro call is matched against the macro's rules in order, and the first rule that matches is expanded. The error points at the token where the closest rule stopped matching and names what it expected there. |
| `SULTANC-MACRO-RECURSION-LIMIT` | Expansions nest at most 128 levels deep, so a macro that always calls itself again stops here. Give the recursion a rule that ends it. |

## Annotations

| Identity | Explanation |
| --- | --- |
| `SULTANC-ANNOTATION-UNSUPPORTED` | This declaration attribute is not supported by the current annotation processor. |
| `SULTANC-ANNOTATION-INVALID` | @@must_use applies to functions and record or enum types, with an optional string message. @@deprecated applies to functions, types and module values, with an optional string note or since: and note: strings. @@inline, @@inline(always), @@inline(never) and @@cold apply to functions only. Each is written once per declaration. @@repr applies to records and enums: C, transparent (a record with at most one field that takes room, or an enum with one constructor whose payloads are so), packed or packed(N) (records), one of u8 to u64 or i8 to i64 (an enum whose variants fit), and align(N) with N a power of two up to 2^29; transparent goes alone, and align and packed do not go together. On a struct field or an enum constructor only @@deprecated applies, and @@default on the one constructor without fields that an enum deriving Default starts from. @@allow(deprecated, unused_must_use, unused_variables, dead_code, unused_imports, unused_mut, unused_assignments, unused, unknown_lints) turns those warnings off over a declaration, a trait or impl block or a method in one, an import, a statement, or an expression in a list, a call or a struct literal field; no other attribute goes on a statement or an expression, and none goes before a binary expression. |
| `SULTANC-PACKED-FIELD-REFERENCE` | A record with repr(packed) or repr(packed(N)) lays its fields out with no padding, so a field may sit at an address its type does not allow. Taking a reference to such a field is an error when the field may need more alignment than the packing gives. Copy the field into a local and take the local's reference, or read and write the field by value. |
| `SULTANC-UNUSED-MUST-USE` | A function or type marked @@must_use returns a value the caller is expected to use. Use the result, or bind it to a name if it is not needed. |
| `SULTANC-UNKNOWN-LINT` | An @@allow names lints to turn off: deprecated, unused_must_use, unused_variables, dead_code, unused_imports, unused_mut, unused_assignments, the group unused, asm_sub_register and unknown_lints. A name that is none of these turns nothing off, and the other names in the list still apply. Check its spelling, or remove it. @@allow(unknown_lints) turns this warning off. |
| `SULTANC-UNUSED-VARIABLE` | A local, a pattern binding, a for variable or a parameter of a function or closure with a body is never used. Remove it, or start its name with _ to keep it on purpose. @@allow(unused_variables) turns this warning off. |
| `SULTANC-DEAD-CODE` | A private function, type, trait or module value is never used by anything reachable from the program's entry, its public items, its impl blocks or its functions with attributes. Remove it, or start its name with _. @@allow(dead_code) turns this warning off. |
| `SULTANC-UNUSED-IMPORT` | No name of the module resolves through an import, or a used selective import selects a name nothing uses. Remove it, or give it the @@cfg of the one target that uses it. @@allow(unused_imports) before the import turns this warning off. |
| `SULTANC-UNUSED-MUT` | A local or a parameter declared mutable is never written: no assignment after the one that initializes it, no &mutable borrow, no method, index or operator that borrows it &mutable, no primitive that changes it and no FnMut call of it. Remove mutable. @@allow(unused_mut) turns this warning off. |
| `SULTANC-UNUSED-ASSIGNMENT` | A value assigned to a local, by its initializer or by :=, is overwritten or dropped on every path before anything reads it. Remove the assignment, or declare the local without a value when every path assigns it. @@allow(unused_assignments) on the declaration or the function turns this warning off. |
| `SULTANC-DEPRECATED` | The item is marked @@deprecated: it may be removed or changed later. The note, when given, names what to use instead. |

## Conditional compilation

| Identity | Explanation |
| --- | --- |
| `SULTANC-CFG-PREDICATE` | A predicate with arguments is all(...), any(...) or not(...). An option is a name, or a name = "value". |
| `SULTANC-CFG-MALFORMED` | A predicate is a name, name = "value", true, false, all(...), any(...) or not(one predicate). cfg takes one predicate; cfg_attr takes a predicate and then attributes. |
| `SULTANC-CFG-REMOVAL` | A false cfg removes a statement, an item, a member, a match arm, or an element of a vector, tuple or call. A parenthesized expression is one value: put the cfg on the statement or element that holds it. |
| `SULTANC-CFG-UNEXPECTED` | The name or value is not one the target, the command line (--cfg) or --check-cfg declares, so the predicate is false. Check its spelling, or declare it with --check-cfg. |
| `SULTANC-CFG-SELECT-NONE` | A cfg_select! is the body of its first arm whose predicate holds. Add an arm for this configuration, or a last `_ -> { ... }` arm for every other one. |

## The entry point

| Identity | Explanation |
| --- | --- |
| `SULTANC-ENTRYPOINT-INVALID-SIGNATURE` | Entry-point signature is invalid. Check parameters and return type. |
| `SULTANC-ENTRYPOINT-NOT-FOUND` | No valid entry point. Declare the required entry function. |

## Format strings

| Identity | Explanation |
| --- | --- |
| `SULTANC-FORMAT-STRING` | A literal format string is checked against its arguments at compile time. Correct the placeholder or the arguments. |
| `SULTANC-GPU-KERNEL` | A graphics card runs a `@@gpu_kernel` function on many threads: no result, no type parameters, and only numbers, `bool`, `char`, raw pointers and `[] T` slices as parameters. Nothing calls it. Build it with --target. |

## Format strings

| Identity | Explanation |
| --- | --- |
| `SULTANC-FMT-UNFORMATTED` | `sultanc fmt --check` found a source file whose layout differs from the canonical one. Run `sultanc fmt` on it; formatting changes only whitespace. |
| `SULTANC-DOC-BROKEN-LINK` | A `///` or `//!` comment links to a name, as in `[Name]`, that is no declaration the module sees and no member of one (`Type.member`). Correct it, import its module, or write `\[` for a plain bracket. |

## External declarations

| Identity | Explanation |
| --- | --- |
| `SULTANC-EXTERN-SYMBOL-CONFLICT` | Every external declaration of one linker symbol must declare the same parameter and result types, and external data one type. Keep one extern for the symbol and reach other shapes through ordinary functions. |

## Module variables

| Identity | Explanation |
| --- | --- |
| `SULTANC-GLOBAL-ALLOCATOR-INVALID` | Mark all three or none: `@@global_alloc` (size: W): W, `@@global_realloc` (address: W, size: W): W, `@@global_dealloc` (address: W): unit, W the pointer-width unsigned integer. |

## C imports

| Identity | Explanation |
| --- | --- |
| `SULTANC-C-ABI-MISUSE` | A `@@c_abi` function has a body, no type or compile-time parameters, and only scalar, raw-pointer or C struct parameters and result. C calls it at `c_function_address(f)`, or by the name `@@export_name` gives it; it is no function value. |
| `SULTANC-C-ARGUMENT-COUNT` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-COMPILER-FAILED` | With SULTANC_C_COMPILER=cc, the system C compiler compiles imported .c files, and it reported an error for this one (its own messages come first). Fix the C source, or unset SULTANC_C_COMPILER so Jisr compiles it. |
| `SULTANC-C-COMPILER-HOST-ONLY` | With SULTANC_C_COMPILER=cc, imported .c files are compiled by the system C compiler, which builds for the host only. Unset SULTANC_C_COMPILER so Jisr compiles the C for any target, or build for the host. |
| `SULTANC-C-CONFLICTING-TYPES` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-DUPLICATE-CASE` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-DUPLICATE-MACRO-PARAMETER` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-ERROR-DIRECTIVE` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-FUNCTION-BODY-UNTRANSLATED` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INCLUDE-DEPTH` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INCLUDE-NOT-FOUND` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INCOMPATIBLE-TYPES` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INCOMPLETE-MEMBER` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-BIT-FIELD` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-CONDITION` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-DIRECTIVE` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-FLEXIBLE-ARRAY` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-IDENTIFIER-CHARACTER` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-INCLUDE` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-INITIALIZER` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-JUMP` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-MACRO-NAME` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-MACRO-PARAMETERS` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-NUMBER` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-OPERANDS` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-PASTE` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-PRAGMA-OPERATOR` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-PREPROCESSOR` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-STRINGIZE` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-INVALID-UTF8` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-MACRO-ARGUMENT-COUNT` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-MACRO-NOT-CONSTANT` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-MACRO-UNTERMINATED-CALL` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-MISSING-TYPE` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-NAME-CONFLICT` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-NAME-CONFLICT-SKIPPED` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-NEGATIVE-ARRAY-SIZE` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-NO-MEMBER` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-NO-SYSTEM-HEADERS` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-NOT-ASSIGNABLE` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-NOT-CALLABLE` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-NOT-CONSTANT` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-READ-HEADER-UNTRANSLATED` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-REDEFINITION` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-SECTION-MISMATCH` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-STATIC-ASSERT` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-SYNTAX` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-TAG-KIND-MISMATCH` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-TARGET-FEATURE` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-TARGET-WARNING` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-UNAVAILABLE` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-UNDECLARED` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-UNDEFINED-LABEL` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-UNKNOWN-TYPE-NAME` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-UNMATCHED-CONDITIONAL` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-UNPROTOTYPED` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-UNSUPPORTED` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-UNSUPPORTED-LABEL` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-UNSUPPORTED-TYPE` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-UNSUPPORTED-VARIABLE` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-UNSUPPORTED-VARIADIC` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-UNTERMINATED-COMMENT` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-UNTERMINATED-CONDITIONAL` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-VARIADIC-CALL` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |
| `SULTANC-C-WARNING-DIRECTIVE` | Jisr, the C frontend, found a problem in the imported C file or a header it includes, at the C line and column. Fix the C source, or the include directories ($SULTANC_C_INCLUDE). |

## Tests

| Identity | Explanation |
| --- | --- |
| `SULTANC-TEST-FILE-NOT-IN-PROGRAM` | `--tests-in` keeps the tests declared in the given source files; this file is not a source of the program. Name the entry file or a file it imports. |
| `SULTANC-TEST-NOT-A-FUNCTION` | `@@test` marks an ordinary function with a body: not a type, a module value, a generic or compile-time function, or an external one. Move it to a function the test can call. |
| `SULTANC-TEST-NOT-FOUND` | `--test` runs exactly the tests named, in any spelling of their names; this name is no test of the root package. Run `sultanc test --list` for the names. |
| `SULTANC-TEST-PARAMETERS` | A test runs by itself, with nothing to pass it: `@@test` marks a function without parameters. Make the inputs local values of the test, or call a helper that takes them. |
| `SULTANC-TEST-RESULT-TYPE` | A test returns nothing, or `result int, Error` (std.error.failure), whose error the run reports as the test's failure. Change the result type to one of these. |

## Targets

| Identity | Explanation |
| --- | --- |
| `SULTANC-TARGET-ABI-UNAVAILABLE` | The target has no calling convention for this code. Pick a target that defines one. |
| `SULTANC-TARGET-FEATURE-UNSUPPORTED` | The chosen target lacks a feature this program needs. Pick another target or avoid the feature. |
| `SULTANC-TARGET-HOST-UNAVAILABLE` | The compiler cannot target the machine it runs on. Pass a target explicitly with --target. |
| `SULTANC-TARGET-RUNTIME-PROVIDER-MISSING` | The target runtime lacks a service this program uses. Pick a target that provides it. |
| `SULTANC-TARGET-UNKNOWN` | The requested target is not registered. Run sultanc targets to list supported targets. |

## Backends

| Identity | Explanation |
| --- | --- |
| `SULTANC-BACKEND-RANGE-EXCEEDED` | A jump, offset or constant is too far or too large for the machine instruction. Split large functions. |
| `SULTANC-BACKEND-UNAVAILABLE` | Selected backend cannot emit this target. Check LLVM target support or use a supported backend. |
| `SULTANC-BACKEND-UNSUPPORTED-CONSTRUCT` | This backend cannot compile this construct yet. Try the other backend or rewrite the code. |

## Object files

| Identity | Explanation |
| --- | --- |
| `SULTANC-OBJECT-FORMAT-LIMIT-EXCEEDED` | The output is larger than its file format allows. Reduce code or data size, or split the program. |
| `SULTANC-OBJECT-FORMAT-UNSUPPORTED` | Object files of this format cannot be written for this target. Pick a supported target or backend. |
| `SULTANC-OBJECT-RELOCATION-UNSUPPORTED` | The output needs a relocation its object format cannot express. Try another backend or target. |

## Linking

| Identity | Explanation |
| --- | --- |
| `SULTANC-LINK-DUPLICATE-SYMBOL` | Two inputs define the same symbol. Remove one definition or make one private. |
| `SULTANC-LINK-ENTRY-SYMBOL-MISSING` | The output lacks the start symbol the target needs (such as `_start`); usually a startup object or runtime library is missing. |
| `SULTANC-LINK-EXTERNAL-SYMBOL-UNSUPPORTED` | The linker cannot bind this external symbol for the target. Provide it from a supported library. |
| `SULTANC-LINK-INPUT-UNSUPPORTED` | A link input is no object, archive, library or linker script the target's linker reads; a .tbd stub is read only for macOS and iOS. Remove it, or pass a library built for the target. |
| `SULTANC-LINK-LIBC-NOT-FOUND` | A C import links the C library on Linux, FreeBSD and Android. No library directory holds it, so the link goes on without it; C code that needs it then fails as an undefined symbol. Add the package of its C library (c_linux, c_freebsd), or its directory with -L. |
| `SULTANC-LINK-LIBRARY-NOT-FOUND` | A -l library was not found in the -L directories or the target's standard library directories. Add its directory with -L, or pass the library file itself. |
| `SULTANC-LINK-LLVM-LIBRARY-MISSING` | The output target needs its own libLLVM shared library. Supply a compatible target library. |
| `SULTANC-LINK-LLVM-SYMBOL-UNRESOLVED` | The selected libLLVM does not provide the required LLVM C API symbol. |
| `SULTANC-LINK-OUTPUT-UNSUPPORTED` | The linker cannot produce this output for the target. Choose another output kind or target. |
| `SULTANC-LINK-SYMBOL-TYPE-MISMATCH` | A symbol is defined as one kind, such as data, and used as another, such as a function. Make both agree. |
| `SULTANC-LINK-UNDEFINED-SYMBOL` | A used symbol is defined in no linked input. Link the library that defines it. |

## The command line

| Identity | Explanation |
| --- | --- |
| `SULTANC-CLI-CONFLICTING-MODES` | Two options request different compiler modes. Keep only one of them. |
| `SULTANC-CLI-ENV-VALUE-INVALID` | The compiler reads some settings from environment variables: SULTANC_COMPTIME_BUDGET is a positive decimal count of compile-time instructions, `_` separators allowed. Fix or unset the variable. |
| `SULTANC-CLI-INVALID-DIAGNOSTIC-COLOR` | The color policy must be auto, always or never. |
| `SULTANC-CLI-INVALID-DIAGNOSTIC-FORMAT` | The diagnostic format must be human, short or json. |
| `SULTANC-CLI-INVALID-DIAGNOSTIC-LANGUAGE` | The diagnostic language must be auto, ar or en. |
| `SULTANC-CLI-INVALID-INVOCATION` | The command line is not a valid compiler invocation. Run sultanc help to see the accepted form. |
| `SULTANC-CLI-MISSING-OPTION-VALUE` | This option needs a value. Write it after the option or after an equals sign. |
| `SULTANC-CLI-MISSING-SOURCE` | No source file was given. Pass the path of the main source file. |
| `SULTANC-CLI-MULTIPLE-PRIMARY-SOURCES` | Only one main source file is allowed. Remove the extra source path. |
| `SULTANC-CLI-UNEXPECTED-ARGUMENT` | This command does not take another argument here. Remove it or pass it with its option. |
| `SULTANC-CLI-UNKNOWN-DIAGNOSTIC-CODE` | No diagnostic has this code. Check the code printed in the error header. |
| `SULTANC-CLI-UNKNOWN-INPUT-TYPE` | The compiler does not know this input file type. Check the file extension. |
| `SULTANC-CLI-UNKNOWN-OPTION` | The compiler does not recognize this option. Check its spelling or run sultanc help. |

## Files the compiler reads

| Identity | Explanation |
| --- | --- |
| `SULTANC-IO-INPUT-NOT-FOUND` | An input file does not exist at the given path. Check the path. |
| `SULTANC-IO-OUTPUT-WRITE-FAILED` | The output file could not be written. Check the path, permissions and free disk space. |

## Machine-readable output

| Identity | Explanation |
| --- | --- |

## The standard library

| Identity | Explanation |
| --- | --- |
| `SULTANC-STD-NOT-FOUND` | The compiler looks for a library directory holding std/ in $SULTANC_STD, in ./library and next to itself, and found none. |

## The host system

| Identity | Explanation |
| --- | --- |
| `SULTANC-HOST-OUT-OF-MEMORY` | The compiler ran out of memory. Free memory or compile a smaller program. |

## Compiler memory

| Identity | Explanation |
| --- | --- |
| `SULTANC-MEMORY-INVALID-TYPE-CLASSIFICATION` | The compiler cannot decide how this type is stored and released. Check how the type owns its parts. |

## `sultanc run`

| Identity | Explanation |
| --- | --- |
| `SULTANC-RUN-LIBRARY-LOAD-FAILED` | `run` loads each -l library with the system's dynamic loader before the program starts; this one failed for the reason shown. Check that it is a shared library for this platform and that its dependencies are found. |
| `SULTANC-RUN-LIBRARY-NO-INSTALL-NAME` | On macOS a `.tbd` stub names the install name a dynamic library is loaded from. This stub names none, so there is nothing to load. Pass the `.dylib` itself. |
| `SULTANC-RUN-LIBRARY-STATIC-ONLY` | An interpreter cannot load a static archive: `run` and `interpret` load -l libraries into the running program. Build an executable, which links the archive, or provide the shared library. |
| `SULTANC-RUN-NEEDS-PROCESS` | This compiler runs under WASI, where it can neither build nor start a process. `run` interprets the program in place, std's WASI imports included, but imported C files, -l libraries and C functions the interpreter cannot call run only in an executable. Run the program with a native sultanc, or build it and run the executable yourself. |

## The interpreter

| Identity | Explanation |
| --- | --- |
| `SULTANC-INTERPRETER-INDEX-OUT-OF-BOUNDS` | The running program used an index outside the bounds of a collection. |
| `SULTANC-INTERPRETER-INVALID-RUNTIME-STATE` | The running program read or wrote storage in a state that does not allow it. |
| `SULTANC-INTERPRETER-INVALID-UTF8` | The running program produced text that is not valid UTF-8. |
| `SULTANC-INTERPRETER-RUNTIME-FAILURE` | The program failed while being interpreted. The reported reason names the failed operation. |
| `SULTANC-INTERPRETER-TRAP` | The program reached a trap and stopped. Check the condition that leads to it. |
| `SULTANC-INTERPRETER-UNSUPPORTED-EXTERNAL-CALL` | The interpreter cannot call this external function. Build a native executable to run it. |
| `SULTANC-INTERPRETER-UNSUPPORTED-MACHINE-PRIMITIVE` | The interpreter cannot run this machine-level operation. Build a native executable to run it. |

## A running program

| Identity | Explanation |
| --- | --- |
| `SULTANC-RUNTIME-PROGRAM-ERROR` | The program entry returned an error. Its description follows: the message, its notes and its causes. The exit status is 1. |
| `SULTANC-RUNTIME-PROGRAM-STOPPED` | The program called the stop primitive (panic) or an assertion failed. Owned values are not dropped. The exit status is 1. |

A failed runtime check stops the program through the same path, under `SULTANC-RUNTIME-PROGRAM-STOPPED`.
The line under the headline names the kind and the place: `integer overflow at main.sn:6:22`,
`index 10 out of range for length 3 at main.sn:5:12`, `division by zero at main.sn:5:12`
([chapter 9](ch09-01-unrecoverable-errors.md)).

## A running program

| Identity | Explanation |
| --- | --- |
| `SULTANC-PANIC-HANDLER-INVALID` | A program has at most one `@@panic_handler` besides std's. It takes what panicked (`&PanicInfo`) and never returns: every path ends in `exit`, `panic` or an endless loop. |

## Internal compiler errors

An identity starting with `SULTANC-ICE-` means the compiler itself failed. It is never your mistake: please report it, with the program that caused it.

| Identity | Explanation |
| --- | --- |
| `SULTANC-ICE-COMPILER-FAILURE` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-CONTEXT` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-INTERPRETER-CORRUPT-MEMORY` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-INTERPRETER-PRIMITIVE-ARGUMENT` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-INTERPRETER-PRIMITIVE-ARGUMENT-COUNT` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-INTERPRETER-UNEXPECTED-VALUE-KIND` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-LEXER-FAILURE` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-LOWERING-MISSING-CONSTRUCTOR` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-LOWERING-MISSING-FUNCTION-FACT` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-LOWERING-MISSING-NAME-BINDING` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-LOWERING-MISSING-TYPE-FACT` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-LOWERING-UNSUPPORTED-EXPRESSION` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-LOWERING-UNSUPPORTED-STATEMENT` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-MISSING-SEMANTIC-FACT` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-MODULE-GRAPH-REJECTED` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-MODULE-IMPORT-NOT-LOADED` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-MSIR-INVALID` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-PARSER-FAILURE` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-PARSER-NO-RESULT` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
| `SULTANC-ICE-TYPE-UNSUPPORTED-EXPRESSION` | Internal compiler failure. This is a compiler bug; please report it with the diagnostic code. |
