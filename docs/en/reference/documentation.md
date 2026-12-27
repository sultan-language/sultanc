[العربية](../../ar/reference/documentation.md) | **English**

# Documentation Comments and `sultanc doc`

`sultanc doc` writes the documentation of a package as HTML pages, from its declarations and the comments above
them. This page says which comments are documentation, what they may contain, how the command is used and what it
writes. It is for programmers who document their code and for those who work on the generator
(`compiler/sultanc_doc/`).

## Which comments document what

| Comment | Meaning |
|---|---|
| `/// text` | documents the declaration, struct field, enum constructor or trait function after it |
| `//! text` | at the top of a file, before its first declaration or import, documents the module |
| `// text` | documents the declaration directly below it when no `///` does |
| `//// text` | never documentation: four slashes or more are a divider |

```sultan ignore
//! Shapes and their areas.

/// A circle.
///
/// Its area is [Circle.area].
@@derive(Clone)
public struct Circle {
    /// From the centre to the edge.
    radius: int
}

// The area of a square.
public def square_area(side: int): int { return side * side; }
```

- The lines of one comment are read together. `///` lines above a declaration belong to it even with annotations
  or blank lines between them.
- An ordinary `//` comment counts only when it stands directly above the declaration, or above its annotations,
  without a blank line. With a `///` above the same declaration, the `//` lines are left out.
- A comment after code on the same line is about that code and documents nothing.
- The first paragraph is the **summary**: lists and search results show it alone.

An editor shows the same comment for a name: the rule is in one place,
`compiler/sultanc_lexer/src/documentation.sn`.

## What a comment may contain

A comment is text with a few marks:

| Written | Shown as |
|---|---|
| lines, with a blank line between paragraphs | paragraphs |
| `# Title`, `## Title`, … | headings, below the headings of the page |
| `- item`, `* item`, `1. item` | lists; an indented list is inside the item above it |
| `> text` | a quotation |
| lines of `\| a \| b \|` with `\|---\|---\|` below the first | a table |
| `---` on its own line | a rule |
| ```` ``` ```` around lines, or lines indented by four spaces | code |
| `**text**`, `*text*` | strong text, emphasis |
| `` `code` `` | code in a line |
| `<https://…>`, or a text in brackets with an address after it | a link |
| `\*` | the character itself |

Code without a language after the ```` ``` ```` is SultanC and is coloured as such; ```` ```text ```` is plain text.
There is no HTML in a comment: `<b>` is shown as it is written. A link leads to an address (`http`, `https`,
`mailto`, `ftp`, `file`, `gopher` or `nntp`), a relative path, which has a `/` in it, or a name; any other
address stays text:

```text
[the book](https://example.org/book) and [the figure](./figure.png)
```

### Links to declarations

A name in brackets, alone or after a text, links to the declaration it names:

```text
A [Circle] is a [Shape]; see also [its area](Circle.area).
```

The name is one of:

- a name the module sees: its own, one it imports, in either spelling;
- `Type.member`, a method, field, constructor or associated type, and `Self` for the type itself;
- a module by its path, `std.fs.read_file`, and a declaration of it, `std.fs.read_file.read_file`.

A code span that holds only such a name, `` `Circle` ``, is a link too, unless it is a parameter of the function.
A link in a `///` or `//!` comment that names nothing is the warning `SULTANC-DOC-BROKEN-LINK`, and its text is
shown without a link. A link to a declaration that has no page, a private one or one of a package that is not in
the output folder, is text as well.

## The command

```sh
sultanc doc src/                     # the pages of the sources in src/, into doc/
sultanc doc src/ -o build/doc        # into another folder
sultanc توثيق src/                   # the same command in Arabic
sultanc --package-graph=graph.toml doc
```

It checks the sources as `sultanc check` does, and writes nothing when they have an error; the warnings about the
code are left to `check`. Then it writes the
pages of every package a given source belongs to. Without a path it documents the root package of
`--package-graph`. A file outside every package of the graph is in a package named after its folder.

| Option | Effect |
|---|---|
| `-o DIR` | The output folder (default `doc`). |
| `--document-private-items` | Also the declarations that are not public. They are marked. |
| `--package-version=TEXT` | The version the package's page and the list of packages show. |
| `--target=TRIPLE` | Document what the package declares for this target (`@@cfg`); the host otherwise. |
| `--lang=ar\|en` | The language the pages open in. A button on every page changes it. |

The exit status is 0 when the pages are written, warnings included; 1 for an error in the sources; 2 for a wrong
command line; 3 when the target is not supported, or a file cannot be read or written.

Runs with the same output folder add up: `index.html` lists every package in the folder, the search finds the
declarations of all of them, and a package links to those that were there when it was written. Document a package
after the packages it uses.

## The pages

| Path | Page |
|---|---|
| `index.html` | the packages |
| `NAME/index.html` | a package: its root module |
| `NAME/all.html` | every declaration of the package |
| `NAME/module/index.html` | a module: its re-exports, modules and declarations by kind |
| `NAME/module/KIND.DECLARATION.html` | one declaration; KIND is `fn`, `struct`, `enum`, `trait`, `type`, `constant`, `macro` or `opaque` |
| `src.files/NAME/…` | the sources, with a number to link to on each line |

The page of a type has its fields or constructors, its methods, the traits it implements and those it derives. The
page of a trait has its associated types, its required and provided functions and the types that implement it.
`@@deprecated` and `@@must_use` are shown with their texts.

Each page holds both languages. In English, keywords and types are written in English and each name in its English
spelling, when it has one (`public alias`, `alias` in the declaration, `module name { ar: … }`); in Arabic the
other way round, and declarations run from right to left. The text of a comment is in the language it was written
in. The search box, which `/` reaches, finds a name by either spelling, by a part of it, and with a small mistake
in it; it takes `أ`, `إ`, `آ` and `ا` for one letter, and likewise `ة` and `ه`, `ى` and `ي`.

The pages need no server and no network: they open from the file system.

## Limits

- Two declarations of a module whose names differ only in letter case share a file where the file system does not
  tell the two apart.
- A declaration a macro writes has a page and no comment.
- A link follows the names of the module that is compiled, so what `@@cfg` leaves out for the target has no page.

## Implementation

| File | Job |
|---|---|
| `compiler/sultanc_lexer/src/documentation.sn` | which comment documents a declaration |
| `compiler/sultanc_doc/src/command.sn` | the packages and sources, and the order pages are written in |
| `compiler/sultanc_doc/src/collect.sn`, `model.sn` | the modules, items, members and names, from the frontend's result |
| `compiler/sultanc_doc/src/signature.sn` | a declaration in either language, with links |
| `compiler/sultanc_doc/src/markdown.sn`, `links.sn` | the text of a comment and the names in it |
| `compiler/sultanc_doc/src/pages.sn`, `source_pages.sn`, `search_index.sn`, `assets.sn` | the pages, the sources, the search, the style and the script |

Tests: `tests/{ar,en}/compiler/documentation/` and `tests/runner/suites/cli.sn`.

## See also

- [Comments](../book/ch03-04-comments.md)
- [The `sultanc` command](command-line.md)
- [Modules and imports](modules-and-imports.md)
