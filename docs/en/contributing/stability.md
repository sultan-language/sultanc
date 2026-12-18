[العربية](../../ar/contributing/stability.md) | **English**

# Stability and the Road to 1.0

SultanC is at version `0.1.2` (`Supax.toml`). Before 1.0 nothing is promised to stay the same, but changes
follow the rules on this page, so a program written today can be moved forward with known work. This page
says what is considered stable now, how breaking changes are made, what editions will be, and what has to
be done before 1.0.

## What 0.x means

Versions follow the `MAJOR.MINOR.PATCH` scheme of [Releases](releases.md). While `MAJOR` is `0`:

- a **minor** release (`0.1` to `0.2`) may change the language, the standard library or the command line
  in ways that break programs;
- a **patch** release (`0.1.2` to `0.1.3`) fixes bugs and adds things, and does not break a program that
  was correct under the previous patch release, except to close a soundness hole (see below).

From 1.0 on, no release of the same major version breaks a correct program, apart from the exceptions
below.

## Stability levels today

| Area | Level | Meaning |
|---|---|---|
| The core language: declarations, statements, expressions, patterns, types, ownership and borrowing ([reference](../reference/type-system.md)) | settling | changes only with a migration note in the changelog and, where possible, a diagnostic that names the new form |
| The Arabic and English keyword pairs (`tools/generate/registry/token_registry.def`) | settling | a keyword is not renamed without a period in which both spellings are accepted |
| Diagnostic codes (`SULTANC-…`) | settling | a code keeps its meaning; new codes may be added; the message text may change at any time |
| The standard library (`library/`) | unstable | names, signatures and module paths may change in a minor release; each change is listed in the changelog |
| The command line ([reference](../reference/command-line.md)) | settling | flags are not removed without a release in which they warn |
| MSIR text, `--emit` output, object layout of the compiler's internal data | internal | no promise; may change in any release |
| The interpreter, the LLVM provider and the Native backends | implementation | must agree on every accepted program; their internals are not an interface |

"Settling" means the design is not expected to change, but no 1.0 guarantee applies yet.

## How a breaking change is made

1. The change is described in the pull request with the reason, the programs it breaks and how to fix
   them.
2. Where the compiler can recognize the old form, it reports a diagnostic that names the new one, for at
   least one minor release before the old form is removed.
3. The change is listed in `CHANGELOG.md` under a "Breaking" heading, in English and Arabic.
4. Tests for the old behavior are updated in the same commit, in both `tests/en` and `tests/ar`.

### Exceptions, before and after 1.0

- **Soundness.** A program that the ownership or borrow checks accept but that can read freed memory,
  race on data or break a type's invariant may be rejected by a later release, including a patch release.
- **Compiler bugs.** A program that only compiled because of a compiler bug may stop compiling.
- **Unspecified behavior.** Behavior the reference does not specify (the order of map iteration, the exact
  text of a diagnostic, the size of a padding byte) may change.
- **New names.** Adding a public name to a std module can conflict with a program's own name imported with
  a whole-module import. Such a conflict is not counted as a breaking change.

## Editions

An edition will be a named set of language rules that a package opts into, so that a later edition can
change the language (reserve a word, change a default) without breaking packages written for an earlier
one. Packages of different editions must link together.

Today there are no editions. The compiler reads no `edition` setting and accepts every program under the
one current language; the package manifest's `edition` key is recognized but unsupported
([Modules and imports](../reference/modules-and-imports.md)). The first edition is planned for 1.0, and
until then the 0.x rules above apply. When editions exist:

- every edition stays supported by every later compiler;
- a change that would break existing code goes into a new edition, not into the current one;
- the standard library is shared by all editions;
- moving a package to a new edition is described in a migration guide, with automatic rewriting by
  `sultanc fmt` where the change is mechanical.

## Steps to 1.0

1. **Language completeness.** User-defined destructors and closures that can borrow or own text and vectors
   ([ROADMAP.md](../../../ROADMAP.md)).
2. **Specification.** Every rule the checks enforce is written down in `docs/*/reference/`, and every
   section has tests in both languages.
3. **Standard library review.** Each std module's names and signatures are reviewed once, in both
   spellings, and the modules that stay unstable are marked as such.
4. **Editions.** The `edition` key is supported by the compiler and Supax, and the first edition is named.
5. **Tooling.** `sultanc doc` generates API documentation, and the diagnostic codes are listed in full.
6. **Release qualification.** Every host in [Releases](releases.md) is built and tested in CI, including
   the hosts that are built but not yet run.
7. **Security.** A process for reports ([SECURITY.md](../../../SECURITY.md)) and an external review of
   `std.tls` and `std.crypto`.

When these are done, the release that completes them is 1.0, and the guarantees above apply from then on.

## See also

- [Releases](releases.md)
- [Contributor guide](README.md)
- [Documentation index](../index.md)
