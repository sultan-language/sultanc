[العربية](../../ar/reference/modules-and-imports.md) | **English**

# Modules and Imports

This page specifies how SultanC finds, names and connects source modules: the import forms, how an import path
resolves to a file, how package manifests contribute root names, and the diagnostics for each failure. It is
for programmers who split a program across files and for contributors working on module loading.

## Modules

Every `.sn` file is a module. A module is identified by a canonical key, the pair (root, normalized logical path).
The root is the package or library tree the file belongs to, and the logical path is the dotted name of the file
below that root, without the `.sn` extension. The file `shapes/area.sn` in a package has the logical path
`shapes.area`. Identity never depends on the filesystem path used to reach the file, on the spelling of the root,
or on the import form: every import of one file produces the same module key, the same declarations and the same
symbols. Module loading owns only this canonical identity; it does not infer identity from file names, which
belong to the source locator.

A declaration is visible to other modules only when it is marked `public`. Anything else is private to its
module, and a use from outside is `SULTANC-NAME-PRIVATE`.

```sultan
public struct Rectangle { width: int, height: int }

public def area(shape: &Rectangle): int {
    return (*shape).width * (*shape).height;
}

def helper(): int { return 0; }
```

Only `Rectangle` and `area` are visible to an importer of this file.

## Import forms

`import` is spelled `استورد` in Arabic, and `from … import` is `من … استورد`. Either spelling may appear in any
file, whatever language the rest of the file is written in.

### Quoted relative import

```sultan
import "geometry.sn";
```

A quoted path names a file relative to the logical directory of the importing module. It stays inside the same
root: a path that climbs out of the root (`../x.sn`) is rejected, and so is an absolute path.

### Named import

```sultan
import std.string.number;
import util.shapes.area;
```

A named import is a dotted path of at least two components that ends at a module. The first component decides the
root. When it is a registered root spelling (the standard library, the importing package, a dependency, or any of
their declared names; see [Roots](#roots)), the rest of the path is resolved under that root. When it is not, the
complete path is resolved under the importer's own project root. A path is never retried relative to the importing
module's directory, and a lookup that failed under a registered root is never retried against the project tree.
A path of a single component names a dependency's root module: `import json;` and `from json import parse;` both
reach the module that the package's `[lib]` file, or its package-graph `entry`, makes its root, under any of the
package's root spellings. Any other single component is an invalid reference (`SULTANC-IMPORT-INVALID-REFERENCE`).

A path that ends at a folder names the folder's root file, the file inside it that has the folder's own name:
`import app.shapes;` reads `shapes/shapes.sn` when no `shapes.sn` stands beside the folder.

Importing a module brings every public name it declares into scope, unqualified. Importing the same module twice
is harmless. If two imported modules declare the same public name and the program uses it, the use is ambiguous
(`SULTANC-IMPORT-AMBIGUOUS`); give the imports aliases or select the names you need.

### Selective import

```sultan
from std.string.number import int_to_text;
from std.str import contains;
from std.io.stdio.println import println;
```

A selective import names a directory and lists the declarations to bring in; only the listed names enter scope.
Name resolution searches the public declarations of the modules in that directory. A listed name that does not
exist or is not public is `SULTANC-NAME-UNKNOWN`, and a name declared in more than one module of the directory is
`SULTANC-IMPORT-AMBIGUOUS`. Module loading only selects the directory and its canonical identity; deciding whether a
name exists, is public or is ambiguous belongs to name resolution. The same form works on directories of the
project as on those of the library.

The path may also name one module file (`from std.sync.nonpoison.mutex import mutex;`): the names are then that module's.
It is read as `import` reads a path, re-exports included, so `from std.sync.atomic import atomic_u32;` reaches the
module std re-exports from core.

An entry may rename what it brings in with `as` (`مثل`):

```sultan
from std.io.stdio.print import print;
from std.io.stdio.println import println as say;
from std.error.failure import Error as Problem, error_new as problem;
```

`name as local` binds the declaration `name` under `local` only; `name` itself does not enter scope, so two
declarations of one name from different modules can be used side by side. The rename works for every kind of
declaration, types included (`Problem` above is a type). The name before `as` is checked as any listed name is
(`SULTANC-NAME-UNKNOWN`, `SULTANC-IMPORT-AMBIGUOUS`); the local name is only a binding and creates no new symbol.
The parser records the local name beside each listed name (`compiler/sultanc_ast/src/unit.sn`), the module graph
carries it on the import edge (`اسم_استيراد_انتقائي.المحلية`, `compiler/sultanc_middle/src/names/modules.sn`), and name
resolution matches an occurrence against the local name and looks up the selected one
(`compiler/sultanc_resolve/src/name_resolution.sn`). Tests: `tests/{ar,en}/compiler/semantic/selective_imports/rename.sn`,
`reject_renamed_original.sn` and `reject_rename_unknown.sn`.

### Aliased import

```sultan
import std.string.number as numbers;
import std.io.stdio.println;

def main(): int {
    println(numbers.int_to_text(42));
    return 0;
}
```

`as` changes only the local binding. The names of the module are reachable through the alias as a
qualifier (`numbers.int_to_text`), and are no longer in scope unqualified. The alias never creates a new module,
symbol or source identity. The alias works on quoted and named imports alike, which is how two modules that declare
the same name are used together.

A qualified name also names a type in a type position: `failure.Error` in `let e: failure.Error = …;`, behind a
reference (`&failure.Error`), as a vector element or a return type. Name binding resolves `alias.T` as it resolves
`alias.f` in an expression, with the type namespace, and type resolution reads it as the named type `T`
(`compiler/sultanc_resolve/src/semantic_pipeline.sn`, `اربط_إسقاط_نوع`; `compiler/sultanc_typeck/src/type_resolution.sn`).
Tests: `tests/{ar,en}/compiler/semantic/import_alias/type_position.sn` and `reject_type_unknown.sn`.

### Passing an import on

A public import gives the modules that import this one the names it brings in, as if they were declared here:

```sultan ignore
public import app.shapes.circle;
public from app.shapes.square import Square, square_new as new_square;
```

`public import` passes on every public name of the module, macros and the module's own public imports included.
The selective form passes on the listed names, each under its local name. A program that imports this module still
reaches the original declarations, so a type imported by two ways is one type. A name the module declares itself
hides a passed-on name; two passed-on declarations of one name are ambiguous when the name is used
(`SULTANC-IMPORT-AMBIGUOUS`). A public import takes no alias, and it is not an unused import when the module itself
does not use it. This is how a folder's root file offers what the files of the folder declare.

### Which name a use finds

A name is looked up among the module's own declarations, then among its imports, then among the functions the
compiler provides (such as `length`, `append` and `release`). So a module may
declare or import a function with one of those names, and its uses there mean that function.

### Modules that import each other

The modules of one package may import each other, directly or through others: every declaration is registered before
any name is looked up, so neither file has to come first. A module that imports itself, and packages that import each
other, are a cycle (`SULTANC-IMPORT-CYCLE`).

### Re-exporting a name

A public `alias` whose target comes from an import gives the imported declaration a name in this module, and the
modules that import this one see it:

```sultan ignore
import "geometry.c";

public alias area = rect_area;
public alias rect_area = rect_area;
```

The target is written unqualified, or through the import's own alias (`shapes.rect_area` after
`import "geometry.c" as shapes;`). It is the module's own declaration when it has one of that name; otherwise the
name an import brings in, which two imports must not both do (`SULTANC-IMPORT-AMBIGUOUS`). The alias may be the
imported name itself, as in the second line. It names the same function, type or constant, never a copy. A name a
module re-exports is not the target of another module's re-export: name the declaring module there.

### C headers and sources

```sultan
import "zlib.h" link "z";
import "geometry.c";
```

A quoted path ending in `.h` imports a C header, and one ending in `.c` imports a C source file, which is also
compiled into the program. SultanC's own C frontend reads it for the target being compiled; no C compiler is
needed. Its declarations become a SultanC module ([Calling C](../book/ch18-00-calling-c.md),
[Jisr](../internals/jisr.md)).

A **link clause** names the libraries the import needs: `link` (Arabic `اربط`) after the path, or after its
alias, then one or more text literals separated by commas. Each one names a library as `-l` does: `"z"` is
`libz` (`z.lib` on Windows). Every program that imports the file links those libraries after its own code and
the `-l` libraries, each library once, and `sultanc run` loads them. They are searched for as `-l` names are:
in the `-L` directories, then the target's library directories. A library that none of them holds is
`SULTANC-LINK-LIBRARY-NOT-FOUND`, reported at the clause. `link` is a word only in this position: it is not
reserved, and it stays usable as a name.

The macros and include folders a C library is built with go in a C file named `jisr.h` in its folder. It is read
before every C file imported from that folder or one below it, up to the folder with `Supax.toml`:

```c
#define USE_THREADS 1
#pragma jisr include "include"
```

The nearest `jisr.h` applies, and the paths of `#pragma jisr include` are relative to it
([Jisr](../internals/jisr.md#the-settings-of-a-c-library-jisrh)).

## Roots

A root is a package: a tree of modules under one name. The first component of an import path names it.

| Root | Arabic | What it is |
|---|---|---|
| `std` | `المكتبة` | the standard library |
| `alloc` | `التخصيص` | the part of it that needs a heap and no operating system |
| `core` | `الأساس` | the part of it that needs neither |
| `proc_macro` | `المولدات` | the syntax interface of generators |
| `test` | `الاختبار` | the test harness |

`std` passes on what `alloc` and `core` declare, at the same path, so most programs import only `std`
([The layers of the standard library](std-layers.md)).

Every module of a package has its path below the package's `src` folder: `library/std/src/fs/metadata.sn` is
`std.fs.metadata`. A folder's own module is the file of its name inside it: `std.fs` is
`library/std/src/fs/fs.sn`. That file names the folder's modules, each with its spellings in other languages:

```sultan ignore
module metadata { ar: بيانات_وصفية };
```

`std.fs.metadata` and `المكتبة.ملفات.بيانات_وصفية` are then one module. Any package gives its modules spellings the
same way.

A package contributes its own roots: its `name`, every spelling in its `[package.names]` table, and, for a
dependency, the key under which the importer lists it. The project can therefore import itself by name
(`import app.helper;`), and a dependency by the name it was given.

## Package manifests

A package is a directory with a manifest named `Supax.toml`. The name is matched exactly, including case, against
the directory entry, so a file called `supax.toml` is not a manifest. (The repository root carries a lowercase
`supax.toml` with build settings; it is not read as a package manifest.) When compiling a source file, the driver
looks for the manifest in the file's directory and then in each parent directory, and uses the first it finds. All
source files named in one invocation must belong to the same package. Without a manifest, the project root is the
working directory.

```toml
[package]
name = "app"
version = "0.1.0"

[package.names]
ar = "تطبيق"

[imports-alias]
shapes = { en = "shapes", ar = "أشكال" }

[dependencies]
util = { path = "../util" }

[lib]
path = "src"
```

| Table | Content |
|---|---|
| `[package]` | `name` is required. `version`, `authors`, `description`, `homepage`, `repository`, `readme`, `keywords` and `license` are optional descriptive fields, and `metadata` is kept as data. `edition`, `sultanc-version` and `build` are recognized but unsupported. |
| `[package.names]` | Maps a language tag to a spelling of the package's root name, so one package is importable under several names. A spelling must be a valid root name. |
| `[imports-alias]` | Maps a directory of the package to per-language spellings. Each key is a canonical path and each value a table from language tag to spelling. |
| `[dependencies]` | Each entry has the form `name = { path = "relative/dir" }`. The path is relative to the manifest and names a directory with its own `Supax.toml`. No other field is accepted. |
| `[dev-dependencies]` | Must be empty. |
| `[lib]` | `path` locates the package's source root, relative to the manifest. When it names a directory, modules resolve beneath it. When it names a file, that file is the package's root module, and each of the package's root spellings names it. Without `[lib]`, the manifest directory is the root. |

Any other top-level table is rejected, as is an unknown field inside `[package]` or `[lib]`. A package that is
used as a dependency must declare a `[lib]` table ("path dependency does not declare an importable [lib]
target"). Dependency cycles are rejected ("package dependency cycle detected"). Both are reported under
`SULTANC-PACKAGE-MANIFEST-INVALID`. A dependency sees the standard library under the same spellings as the
project, so std is importable everywhere.

With this manifest, the module `src/shapes/area.sn` of the package is imported as `app.shapes.area`,
`تطبيق.shapes.area` or, using the directory alias, `تطبيق.أشكال.area`. If `../util` declares `name = "util"` and
`[lib] path = "src"`, its module `src/shapes/area.sn` is imported as `util.shapes.area`.

## Diagnostics

| Identity | Meaning |
|---|---|
| `SULTANC-MODULE-NOT-FOUND` | No source exists for the selected root and path. |
| `SULTANC-MODULE-INVALID-LOGICAL-PATH` | A component of a source path is not a valid module name. |
| `SULTANC-IMPORT-INVALID-REFERENCE` | The import has the wrong shape, such as a single-component path that names no package's root module. |
| `SULTANC-IMPORT-CYCLE` | A module imports itself, or packages import each other. |
| `SULTANC-IMPORT-AMBIGUOUS` | Two imports provide the same name, or a selective import matches several modules. |
| `SULTANC-NAME-UNKNOWN` | A selected name does not exist in the imported scope. |
| `SULTANC-NAME-PRIVATE` | The name exists but is not `public`. |
| `SULTANC-PACKAGE-MANIFEST-INVALID` | A manifest is missing, unreadable, malformed or contains an unsupported key. |

A missing project module and a missing module under a registered library root both fail as an absent source for the
root that was already selected.

## Explicit module sources

`--module-source=<module>=<file>` changes only where the source of an existing module is read from. The dotted
`<module>` is resolved from the root module exactly as a named import, so every import of that module keeps the
same canonical key; the file becomes the explicit source location of that key in the logical environment, which the
source locator consults before deriving a path. The trusted standard-library root, direct inputs, unknown modules
and repeated bindings are rejected. Builds use it to select compiler-build capabilities (see
[Compiler-build capabilities](../internals/compiler-architecture.md#backend-providers-and-compiler-build-capabilities)).

## Limitations

- A qualified type name takes no type arguments: `alias.Stack<int>` is not accepted. Import a generic type with a
  selective import (renamed if needed) to apply arguments to it.

## See also

- [The `sultanc` command](command-line.md)
- [The SultanC Book](../book/ch00-00-introduction.md)
- [Compiler architecture](../internals/compiler-architecture.md)
- [Arabic terminology](arabic-terminology.md)
