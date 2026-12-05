# Sean Baxter's Safe C++ work, example by example, under -fsafe-cxx

Every code example in Sean Baxter's Safe C++ proposal
([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html),
[current draft at safecpp.org](https://safecpp.org/draft.html)) next to the same program for
[-fsafe-cxx](https://github.com/safe-c-project/safe-c), with what each compiler does with it. Two more sources get the same treatment: every example in his
[Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html), which argues that existing C++ cannot be
checked, and the std2 test suite ([cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test)),
whose must-fail tests are attacks on the safety model.

Names, since they overlap: **Circle** is Sean Baxter's C++ compiler ([circle-lang.org](https://www.circle-lang.org/)).
**Safe C++** is his proposal for a memory-safe C++, implemented in Circle. It adds new syntax: borrows (`T^`), lifetime
parameters, `safe` functions, relocation, `choice` types and a new standard library (std2). P3390 was reviewed by the
committee's safety study group in November 2024, which prioritized Profiles
([poll: 19 Profiles, 11 both, 6 neutral, 9 Safe C++](https://github.com/cplusplus/papers/issues/2045#issuecomment-2491764145)).

**-fsafe-cxx** takes the other route: no new syntax. It accepts a subset of plain C++23 that it can check, and rejects
the rest. So each Circle example here is rewritten as plain C++ with the same safety property, and where -fsafe-cxx has
no way to say what Circle says (separate lifetimes inside one struct, explicit lifetime parameters, `choice`/`match`), the
example shows the closest plain C++ and the error you get.

Each folder under `examples/` has `circle.cxx` (the original, unchanged), `ours.cpp` (the -fsafe-cxx version), a diff,
both verdicts and the real compiler output.
