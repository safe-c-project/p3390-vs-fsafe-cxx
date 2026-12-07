# Safe C++ (P3390) compared with -fsafe-cxx

A detailed comparison of Sean Baxter's Safe C++ proposal with [-fsafe-cxx](https://github.com/safe-c-project/safe-c):
every example is shown next to its -fsafe-cxx version, with what each compiler does with it.

Three sources are covered:

- **P3390 examples**: every code example in the Safe C++ proposal
  ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html),
  [current draft](https://safecpp.org/draft.html)).
- **Profiles paper examples**: every example in Baxter's
  [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html), which argues that existing C++ cannot be
  checked. Its arguments are also answered one by one in [Claims](#claims-in-why-safety-profiles-failed).
- **std2 tests**: the must-fail tests of the std2 library
  ([cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test)), which are attacks on the
  safety model.

**Circle** is Baxter's C++ compiler ([circle-lang.org](https://www.circle-lang.org/)); **Safe C++** is his proposal,
implemented in Circle. It adds new syntax: borrows (`T^`), lifetime parameters, `safe` functions, relocation, `choice`
types and a new standard library (std2).

**-fsafe-cxx** adds no syntax. It accepts the subset of plain C++23 it can check and rejects the rest. Each Circle example
is rewritten as plain C++ with the same safety property. Where plain C++ cannot say what Circle says (separate lifetimes
inside one struct, explicit lifetime parameters, `choice`/`match`), the example shows the closest C++ and the error you get.

Each folder has `circle.cxx` (the original), `ours.cpp` (the -fsafe-cxx version), a diff, both verdicts and the real
compiler output.
