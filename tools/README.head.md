# P3390 compared with -fsafe-cxx

Every code example from the Safe C++ proposal (P3390) and from Baxter's *Why Safety Profiles Failed*, and every
must-fail std2 test, next to an `-fsafe-cxx` version, with what each compiler does with it.

> **Names.** "Safe C++" means Sean Baxter and Christian Mazakas's proposal,
> [P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html) ([safecpp.org](https://safecpp.org/)),
> which came first and owns the name. This page calls it **P3390**. It is implemented in **Circle**, Baxter's
> compiler ([circle-lang.org](https://www.circle-lang.org/)), so the verdict columns say "Circle".
> **`-fsafe-cxx`** is the C++ mode of the [Safe C](https://github.com/safe-c-project/safe-c) compiler: a separate
> project with a different design, not affiliated with P3390 or its authors.

## The two approaches

| | P3390 (Circle) | `-fsafe-cxx` |
|---|---|---|
| Approach | extends C++ with new types and semantics | checks a subset of plain C++23, rejects the rest |
| Borrows | new reference type `T^`, exclusive when mutable | plain `T&`, plus invalidation, overlap and thread rules |
| Lifetimes | lifetime parameters in the syntax | elided or inferred; attributes where needed: `[[clang::lifetimebound]]`, `[[gsl::Owner]]`, `[[gsl::Pointer]]`, `[[clang::lifetime_params(a, b)]]`, `[[clang::lifetime(a)]]`, `[[clang::lifetimes(return = a)]]` |
| Unsafe code | `safe` functions, `unsafe` blocks and type qualifier | `__unsafe` on a function or block |
| Also adds | relocation, `choice`/`match`, a new standard library (std2) | nothing; where these are needed, the closest C++ and its error are shown |

- How lifetimes, elision and aliasing work in -fsafe-cxx, with checked examples: [LIFETIMES.md](LIFETIMES.md).
- What -fsafe-cxx is built from (upstream Clang, libc++, its own rules), as a diagram: [PARTS.md](PARTS.md).

## Sources

- **P3390 examples**: every code example in the proposal
  ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html),
  [current draft](https://safecpp.org/draft.html)).
- **Profiles paper examples**: every example in Baxter's
  [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html), which argues that existing C++ cannot be
  checked. Its arguments are also answered one by one in [Claims](#claims-in-why-safety-profiles-failed).
- **std2 tests**: the must-fail tests of the std2 library
  ([cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test)), which are attacks on the
  safety model.

Each folder has `circle.cxx` (the original), `ours.cpp` (the `-fsafe-cxx` version with the same safety property), a
diff, both verdicts and the real compiler output.
