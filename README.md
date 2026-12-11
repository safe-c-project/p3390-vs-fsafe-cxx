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
| Approach | extends C++ with new types and semantics | checks a subset of the C++ you already write (any standard from C++11 to C++23), rejects the rest |
| Borrows | new reference type `T^`, exclusive when mutable | plain `T&`, plus invalidation, overlap and thread rules |
| Lifetimes | lifetime parameters in the syntax | elided or inferred; attributes only where needed:<br>• `[[clang::lifetimebound]]` on a parameter: the result borrows from this argument<br>• `[[clang::lifetimes(return = x)]]` on a function: the result borrows from `x` only<br>• `[[gsl::Owner]]` on a class (the whole type, not a field): it is a container like `std::vector`. A reference or iterator you get from it points into it, and a non-const call on it ends those<br>• `[[gsl::Pointer]]` on a class: it is a handle like `std::string_view`. A variable of this type is checked like a `T&` into whatever it was made from<br>• `[[clang::lifetime_params(a, b)]]` on a view class: names the lifetimes of what it borrows<br>• `[[clang::lifetime(a)]]` on a field: which of those lifetimes this field borrows with |
| Unsafe code | mark each function `safe`; `unsafe` blocks and type qualifier | nothing to mark: every function in a `-fsafe-cxx` file is checked; `__unsafe` on a function or block opts out |
| Also adds | relocation, `choice`/`match`, a new standard library (std2) | no new language features: the standard ones fill these roles (`std::variant` + `std::visit` for choice types, `std::expected` and `std::optional` for results, `std::move` for relocation). A few small `safe::` headers add what std lacks (`safe::join` for scoped threads, `safe::synchronized`) |
| Meaning of accepted code | new semantics (for example `T^`, no implicit mutation); needs Circle | same as ISO C++: it only refuses programs, so what it accepts builds with any compiler |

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

## Safety

119 programs that both P3390 and -fsafe-cxx can express: 53 with a memory error and 66 safe.

- **What counts as a memory error:** Circle rejects it or stops it at run time (for the Profiles paper, Baxter says so). Also counted: bugs in legacy code that Circle leaves unchecked. Not counted: safe code Circle refuses for other reasons, such as a call not marked unsafe.
- **Stock compilers** get the -fsafe-cxx version, which is plain C++23, with -std=c++23 -Wall -Wextra. Only warnings from a memory-safety group (such as -Wdangling or -Wreturn-stack-address) count. They are not run, so their run-time column is empty.
- **Profiles** has no complete implementation, so clang's and GCC's lifetime warnings stand in for it.

| Checker | Memory errors caught at compile time | Caught at run time | Missed | Safe programs accepted | Safe programs rejected |
|---|---|---|---|---|---|
| Standard C++ (Apple clang 21) | 2 of 53 (4%) | not run | 51 of 53 (96%) | 66 of 66 (100%) | 0 of 66 (0%) |
| Standard C++ (GCC 16) | 4 of 53 (8%) | not run | 49 of 53 (92%) | 63 of 66 (95%) | 3 of 66 (5%) |
| Profiles stand-in: LLVM clang 23 lifetime warnings | 9 of 53 (17%) | not run | 44 of 53 (83%) | 65 of 66 (98%) | 1 of 66 (2%) |
| Profiles stand-in: GCC 16 dangling warnings | 4 of 53 (8%) | not run | 49 of 53 (92%) | 63 of 66 (95%) | 3 of 66 (5%) |
| Profiles (per the paper; only the examples where it says what Profiles does) | 1 of 3 (33%) | not run | 2 of 3 (67%) | 0 of 6 (0%) | 6 of 6 (100%) |
| Circle (its verdict decides which programs are memory errors) | 40 of 53 (75%) | 10 of 53 (19%) | 3 of 53 (6%) | 64 of 66 (97%) | 2 of 66 (3%) |
| **-fsafe-cxx** | 45 of 53 (85%) | 8 of 53 (15%) | 0 of 53 (0%) | 49 of 66 (74%) | 17 of 66 (26%) |

Circle's 3 missed are all legacy C++ ([22](examples/22-use-after-free), [29](examples/29-initializer-lists), [30](examples/30-initializer-lists)), which Circle compiles unchecked by design, as Rust does not check `unsafe` code. In its `safe` code, Circle misses none. -fsafe-cxx checks the whole file, so it rejects them.

## The P3390 proposal

| # | Section | Circle | -fsafe-cxx | Result |
|---|---|---|---|---|
| [01](examples/01-a-safe-program) | 1.3 A safe program | rejects | rejects | same verdict |
| [02](examples/02-lifetime-safety) | 1.5.1 Lifetime safety | rejects | rejects | same verdict |
| [03](examples/03-type-safety) | 1.5.2 Type safety | rejects | rejects | same verdict |
| [04](examples/04-type-safety) | 1.5.2 Type safety | declaration | accepts | expressed differently, same verdict |
| [05](examples/05-type-safety) | 1.5.2 Type safety | accepts | accepts | same verdict |
| [06](examples/06-thread-safety) | 1.5.3 Thread safety | accepts | rejects | we reject safe code |
| [07](examples/07-runtime-checks) | 1.5.4 Runtime checks | panics | rejects | we reject at compile time what Circle stops at run time |
| [08](examples/08-runtime-checks) | 1.5.4 Runtime checks | panics | traps | same verdict |
| [09](examples/09-runtime-checks) | 1.5.4 Runtime checks | declaration | accepts | expressed differently, same verdict |
| [10](examples/10-safe-specifier) | 2.1.1 safe-specifier | declaration | accepts | no -fsafe-cxx form |
| [11](examples/11-safe-specifier) | 2.1.1 safe-specifier | declaration | accepts | no -fsafe-cxx form |
| [12](examples/12-safe-specifier) | 2.1.1 safe-specifier | declaration | accepts | no -fsafe-cxx form |
| [13](examples/13-safe-specifier) | 2.1.1 safe-specifier | rejects | accepts | no -fsafe-cxx form |
| [14](examples/14-unsafe-block) | 2.1.2 unsafe-block | accepts | accepts | same verdict |
| [15](examples/15-unsafe-block) | 2.1.2 unsafe-block | accepts | accepts | no -fsafe-cxx form |
| [16](examples/16-the-unsafe-type-qualifier) | 2.1.3 The unsafe type qualifier | accepts | accepts | same verdict |
| [17](examples/17-the-unsafe-type-qualifier) | 2.1.3 The unsafe type qualifier | accepts | accepts | no -fsafe-cxx form |
| [18](examples/18-the-unsafe-type-qualifier) | 2.1.3 The unsafe type qualifier | rejects | accepts | no -fsafe-cxx form |
| [19](examples/19-the-unsafe-type-qualifier) | 2.1.3 The unsafe type qualifier | accepts | accepts | no -fsafe-cxx form |
| [20](examples/20-unsafe-subscripts) | 2.1.4 unsafe subscripts | accepts | accepts | expressed differently, same verdict |
| [21](examples/21-unsafe-subscripts) | 2.1.4 unsafe subscripts | declaration | accepts | expressed differently, same verdict |
| [22](examples/22-use-after-free) | 2.2.1 Use-after-free | accepts | rejects | we reject a bug Circle compiles unchecked (legacy code) |
| [23](examples/23-use-after-free) | 2.2.1 Use-after-free | rejects | rejects | same verdict |
| [24](examples/24-use-after-free) | 2.2.1 Use-after-free | declaration | rejects | expressed differently, we reject safe code |
| [25](examples/25-iterator-invalidation) | 2.2.2 Iterator invalidation | rejects | rejects | same verdict |
| [26](examples/26-iterator-invalidation) | 2.2.2 Iterator invalidation | declaration | accepts | expressed differently, same verdict |
| [27](examples/27-iterator-invalidation) | 2.2.2 Iterator invalidation | declaration | accepts | expressed differently, same verdict |
| [28](examples/28-iterator-invalidation) | 2.2.2 Iterator invalidation | declaration | accepts | expressed differently, same verdict |
| [29](examples/29-initializer-lists) | 2.2.3 Initializer lists | accepts | rejects | we reject a bug Circle compiles unchecked (legacy code) |
| [30](examples/30-initializer-lists) | 2.2.3 Initializer lists | accepts | rejects | we reject a bug Circle compiles unchecked (legacy code) |
| [31](examples/31-initializer-lists) | 2.2.3 Initializer lists | rejects | rejects | same verdict |
| [32](examples/32-initializer-lists) | 2.2.3 Initializer lists | declaration | accepts | expressed differently, same verdict |
| [33](examples/33-scope-and-liveness) | 2.2.4 Scope and liveness | accepts | accepts | same verdict |
| [34](examples/34-scope-and-liveness) | 2.2.4 Scope and liveness | rejects | rejects | same verdict |
| [35](examples/35-systems-of-constraints) | 2.2.5 Systems of constraints | not-code | n/a | not a program |
| [36](examples/36-lifetime-error-reporting) | 2.2.6 Lifetime error reporting | rejects | rejects | same verdict |
| [37](examples/37-lifetime-constraints-on-called-functions) | 2.2.7 Lifetime constraints on called functions | rejects | rejects | same verdict |
| [38](examples/38-lifetime-constraints-on-called-functions) | 2.2.7 Lifetime constraints on called functions | not-code | n/a | not a program |
| [39](examples/39-lifetime-parameters) | 2.2.8 Lifetime parameters | declaration | accepts | expressed differently, same verdict |
| [40](examples/40-lifetime-parameters) | 2.2.8 Lifetime parameters | declaration | accepts | expressed differently, same verdict |
| [41](examples/41-lifetime-parameters) | 2.2.8 Lifetime parameters | declaration | accepts | no -fsafe-cxx form |
| [42](examples/42-lifetime-parameters) | 2.2.8 Lifetime parameters | declaration | accepts | no -fsafe-cxx form |
| [43](examples/43-lifetime-parameters) | 2.2.8 Lifetime parameters | accepts | accepts | same verdict |
| [44](examples/44-lifetime-parameters) | 2.2.8 Lifetime parameters | not-code | n/a | not a program |
| [45](examples/45-destructors-and-phantom-data) | 2.2.9 Destructors and phantom data | accepts | accepts | same verdict |
| [46](examples/46-destructors-and-phantom-data) | 2.2.9 Destructors and phantom data | declaration | accepts | expressed differently, same verdict |
| [47](examples/47-destructors-and-phantom-data) | 2.2.9 Destructors and phantom data | rejects | rejects | same verdict |
| [48](examples/48-lifetime-canonicalization) | 2.2.10 Lifetime canonicalization | accepts | accepts | no -fsafe-cxx form |
| [49](examples/49-lifetimes-and-templates) | 2.2.11 Lifetimes and templates | declaration | accepts | expressed differently, same verdict |
| [50](examples/50-lifetimes-and-templates) | 2.2.11 Lifetimes and templates | not-code | n/a | not a program |
| [51](examples/51-lifetimes-and-templates) | 2.2.11 Lifetimes and templates | declaration | accepts | expressed differently, same verdict |
| [52](examples/52-lifetimes-and-templates) | 2.2.11 Lifetimes and templates | not-code | rejects | no -fsafe-cxx form |
| [53](examples/53-lifetime-normalization) | 2.2.12 Lifetime normalization | declaration | rejects | no -fsafe-cxx form |
| [54](examples/54-explicit-mutation) | 2.3 Explicit mutation | accepts | accepts | same verdict |
| [55](examples/55-explicit-mutation) | 2.3 Explicit mutation | accepts | rejects | we reject safe code |
| [56](examples/56-explicit-mutation) | 2.3 Explicit mutation | not-code | n/a | not a program |
| [57](examples/57-the-mutable-context) | 2.3.1 The mutable context | accepts | accepts | same verdict |
| [58](examples/58-the-mutable-context) | 2.3.1 The mutable context | accepts | accepts | same verdict |
| [59](examples/59-relocation-object-model) | 2.4 Relocation object model | accepts | accepts | same verdict |
| [60](examples/60-relocation-object-model) | 2.4 Relocation object model | rejects | rejects | no -fsafe-cxx form |
| [61](examples/61-tuples-arrays-and-slices) | 2.4.1 Tuples, arrays and slices | accepts | accepts | same verdict |
| [62](examples/62-choice-types) | 2.5 Choice types | accepts | accepts | no -fsafe-cxx form |
| [63](examples/63-choice-types) | 2.5 Choice types | declaration | accepts | expressed differently, same verdict |
| [64](examples/64-pattern-matching) | 2.5.1 Pattern matching | accepts | accepts | no -fsafe-cxx form |
| [65](examples/65-pattern-matching) | 2.5.1 Pattern matching | accepts | accepts | no -fsafe-cxx form |
| [66](examples/66-interior-mutability) | 2.6 Interior mutability | declaration | rejects | no -fsafe-cxx form |
| [67](examples/67-interior-mutability) | 2.6 Interior mutability | declaration | rejects | no -fsafe-cxx form |
| [68](examples/68-interior-mutability) | 2.6 Interior mutability | accepts | accepts | same verdict |
| [69](examples/69-send-and-sync) | 2.7 send and sync | declaration | rejects | no -fsafe-cxx form |
| [70](examples/70-send-and-sync) | 2.7 send and sync | declaration | accepts | no -fsafe-cxx form |
| [71](examples/71-send-and-sync) | 2.7 send and sync | declaration | rejects | no -fsafe-cxx form |
| [72](examples/72-send-and-sync) | 2.7 send and sync | declaration | accepts | no -fsafe-cxx form |
| [73](examples/73-send-and-sync) | 2.7 send and sync | declaration | accepts | no -fsafe-cxx form |
| [74](examples/74-expression-outlives-constraint) | 2.8.1 expression-outlives-constraint | not-code | accepts | no -fsafe-cxx form |
| [75](examples/75-non-static-member-functions-with-lifetim) | 2.8.3 Non-static member functions with lifetimes | declaration | rejects | expressed differently, we reject safe code |
| [76](examples/76-relocation-out-of-references) | 2.8.4 Relocation out of references | rejects | rejects | we reject safe code |
| [77](examples/77-post-submission-developments) | 3 Post-submission developments | not-code | n/a | not a program |
| [T1](examples/T1-fearless-concurrency-tweet) | Fearless concurrency (Sean Baxter on X, 12 April 2024) | accepts | accepts | expressed differently, same verdict |

## Why Safety Profiles Failed

| # | Section | Baxter's verdict | -fsafe-cxx | Result |
|---|---|---|---|---|
| [01a](profiles/01a-inferring-aliasing) | 2.1 Inferring aliasing | rejects | rejects | same verdict |
| [01b](profiles/01b-inferring-aliasing) | 2.1 Inferring aliasing | accepts | accepts | same verdict |
| [01c](profiles/01c-inferring-aliasing) | 2.1 Inferring aliasing | accepts | accepts | same verdict |
| [02a](profiles/02a-inferring-aliasing) | 2.1 Inferring aliasing | rejects | rejects | same verdict |
| [02b](profiles/02b-inferring-aliasing) | 2.1 Inferring aliasing | accepts | rejects | we reject safe code |
| [02c](profiles/02c-inferring-aliasing) | 2.1 Inferring aliasing | rejects | rejects | same verdict |
| [02d](profiles/02d-inferring-aliasing) | 2.1 Inferring aliasing | accepts | rejects | we reject safe code |
| [03](profiles/03-inferring-aliasing) | 2.1 Inferring aliasing | rejects | rejects | same verdict |
| [04a](profiles/04a-inferring-lifetimes) | 2.2 Inferring lifetimes | accepts | accepts | expressed differently, same verdict |
| [04b](profiles/04b-inferring-lifetimes) | 2.2 Inferring lifetimes | accepts | accepts | same verdict |
| [04c](profiles/04c-inferring-lifetimes) | 2.2 Inferring lifetimes | accepts | rejects | we reject safe code |
| [05a](profiles/05a-inferring-lifetimes) | 2.2 Inferring lifetimes | accepts | accepts | expressed differently, same verdict |
| [05b](profiles/05b-inferring-lifetimes) | 2.2 Inferring lifetimes | rejects | rejects | same verdict |
| [05c](profiles/05c-inferring-lifetimes) | 2.2 Inferring lifetimes | accepts | rejects | we reject safe code |
| [06](profiles/06-inferring-lifetimes) | 2.2 Inferring lifetimes | accepts | accepts | expressed differently, same verdict |
| [07](profiles/07-inferring-safeness) | 2.3 Inferring safeness | rejects | rejects | same verdict |
| [08](profiles/08-inferring-safeness) | 2.3 Inferring safeness | n/a | n/a | not a program |
| [09a](profiles/09a-inferring-safeness) | 2.3 Inferring safeness | accepts | accepts | same verdict |
| [09b](profiles/09b-inferring-safeness) | 2.3 Inferring safeness | rejects | rejects | same verdict |
| [10a](profiles/10a-inferring-safeness) | 2.3 Inferring safeness | rejects | rejects | same verdict |
| [10b](profiles/10b-inferring-safeness) | 2.3 Inferring safeness | n/a | accepts | we accept a call Circle wants marked unsafe (no memory error) |
| [11](profiles/11-inferring-safeness) | 2.3 Inferring safeness | rejects | rejects | same verdict |
| [12a](profiles/12a-c-is-too-irregular-for-profiles) | 5 C++ is too irregular for Profiles | accepts | accepts | same verdict |
| [12b](profiles/12b-c-is-too-irregular-for-profiles) | 5 C++ is too irregular for Profiles | rejects | rejects | same verdict |
| [13a](profiles/13a-c-is-too-irregular-for-profiles) | 5 C++ is too irregular for Profiles | accepts | rejects | we reject safe code |
| [13b](profiles/13b-c-is-too-irregular-for-profiles) | 5 C++ is too irregular for Profiles | rejects | rejects | same verdict |
| [13c](profiles/13c-c-is-too-irregular-for-profiles) | 5 C++ is too irregular for Profiles | accepts | rejects | we reject safe code |
| [14](profiles/14-c-is-too-irregular-for-profiles) | 5 C++ is too irregular for Profiles | accepts | accepts | same verdict |
| [15](profiles/15-c-cannot-enforce-exclusivity) | 5.1 C++ cannot enforce exclusivity | accepts | accepts | same verdict |
| [16a](profiles/16a-c-cannot-enforce-exclusivity) | 5.1 C++ cannot enforce exclusivity | accepts | accepts | same verdict |
| [16b](profiles/16b-c-cannot-enforce-exclusivity) | 5.1 C++ cannot enforce exclusivity | rejects | rejects | same verdict |
| [17](profiles/17-c-cannot-enforce-exclusivity) | 5.1 C++ cannot enforce exclusivity | n/a | accepts | expressed differently, same verdict |
| [18](profiles/18-c-cannot-enforce-exclusivity) | 5.1 C++ cannot enforce exclusivity | n/a | accepts | expressed differently, same verdict |

## The std2 test suite

| # | Section | Circle | -fsafe-cxx | Result |
|---|---|---|---|---|
| [box_test](std2-tests/box-test) | run | accepts | accepts | same verdict |
| [broken/box_variadic_make](std2-tests/broken-box-variadic-make) | broken | rejects | rejects | same verdict |
| [broken/optional_take_if](std2-tests/broken-optional-take-if) | broken | accepts | accepts | same verdict |
| [broken/optional_take_if2](std2-tests/broken-optional-take-if2) | broken | accepts | accepts | same verdict |
| [broken/rc_segfault](std2-tests/broken-rc-segfault) | broken | accepts | rejects | we reject safe code |
| [broken/ref_cell](std2-tests/broken-ref-cell) | broken | accepts | n/a | no -fsafe-cxx form |
| [broken/self_reference](std2-tests/broken-self-reference) | broken | rejects | rejects | same verdict |
| [compile-fail/arc1](std2-tests/compile-fail-arc1) | compile-fail | rejects | rejects | plain C++ already rejects it |
| [compile-fail/array1](std2-tests/compile-fail-array1) | compile-fail | rejects | rejects | same verdict |
| [compile-fail/box_incomplete](std2-tests/compile-fail-box-incomplete) | compile-fail | rejects | rejects | plain C++ already rejects it |
| [compile-fail/box_thread](std2-tests/compile-fail-box-thread) | compile-fail | rejects | rejects | same verdict |
| [compile-fail/box1](std2-tests/compile-fail-box1) | compile-fail | rejects | rejects | plain C++ already rejects it |
| [compile-fail/cell_box_uaf](std2-tests/compile-fail-cell-box-uaf) | compile-fail | rejects | n/a | no -fsafe-cxx form |
| [compile-fail/cell1](std2-tests/compile-fail-cell1) | compile-fail | rejects | n/a | no -fsafe-cxx form |
| [compile-fail/cell2](std2-tests/compile-fail-cell2) | compile-fail | rejects | n/a | no -fsafe-cxx form |
| [compile-fail/cell3](std2-tests/compile-fail-cell3) | compile-fail | rejects | n/a | no -fsafe-cxx form |
| [compile-fail/manually_drop1](std2-tests/compile-fail-manually-drop1) | compile-fail | rejects | n/a | no -fsafe-cxx form |
| [compile-fail/mutex1](std2-tests/compile-fail-mutex1) | compile-fail | rejects | rejects | same verdict |
| [compile-fail/mutex2](std2-tests/compile-fail-mutex2) | compile-fail | rejects | n/a | no -fsafe-cxx form |
| [compile-fail/mutex3](std2-tests/compile-fail-mutex3) | compile-fail | rejects | rejects | plain C++ already rejects it |
| [compile-fail/panic/divide_overflow](std2-tests/compile-fail-panic-divide-overflow) | compile-fail/panic | traps | traps | same verdict |
| [compile-fail/panic/divide_zero](std2-tests/compile-fail-panic-divide-zero) | compile-fail/panic | traps | traps | same verdict |
| [compile-fail/panic/optional1](std2-tests/compile-fail-panic-optional1) | compile-fail/panic | traps | traps | same verdict |
| [compile-fail/panic/optional2](std2-tests/compile-fail-panic-optional2) | compile-fail/panic | traps | traps | same verdict |
| [compile-fail/panic/optional3](std2-tests/compile-fail-panic-optional3) | compile-fail/panic | traps | rejects | we reject at compile time what Circle stops at run time |
| [compile-fail/panic/subscript_array](std2-tests/compile-fail-panic-subscript-array) | compile-fail/panic | traps | rejects | we reject at compile time what Circle stops at run time |
| [compile-fail/panic/subscript_slice](std2-tests/compile-fail-panic-subscript-slice) | compile-fail/panic | traps | traps | same verdict |
| [compile-fail/panic/vector1](std2-tests/compile-fail-panic-vector1) | compile-fail/panic | traps | traps | same verdict |
| [compile-fail/rc1](std2-tests/compile-fail-rc1) | compile-fail | rejects | n/a | no -fsafe-cxx form |
| [compile-fail/ref_cell1](std2-tests/compile-fail-ref-cell1) | compile-fail | rejects | n/a | no -fsafe-cxx form |
| [compile-fail/ref_cell2](std2-tests/compile-fail-ref-cell2) | compile-fail | rejects | n/a | no -fsafe-cxx form |
| [compile-fail/string_view1](std2-tests/compile-fail-string-view1) | compile-fail | rejects | rejects | same verdict |
| [compile-fail/thread1](std2-tests/compile-fail-thread1) | compile-fail | rejects | n/a | no -fsafe-cxx form |
| [compile-fail/thread2](std2-tests/compile-fail-thread2) | compile-fail | rejects | n/a | no -fsafe-cxx form |
| [compile-fail/thread3](std2-tests/compile-fail-thread3) | compile-fail | rejects | n/a | no -fsafe-cxx form |
| [compile-fail/thread4](std2-tests/compile-fail-thread4) | compile-fail | rejects | rejects | same verdict |
| [compile-fail/throw1](std2-tests/compile-fail-throw1) | compile-fail | rejects | rejects | same verdict |
| [compile-fail/unsafe/asm](std2-tests/compile-fail-unsafe-asm) | compile-fail/unsafe | rejects | rejects | same verdict |
| [compile-fail/unsafe_cell1](std2-tests/compile-fail-unsafe-cell1) | compile-fail | rejects | n/a | no -fsafe-cxx form |
| [compile-fail/unsafe/global_mutable](std2-tests/compile-fail-unsafe-global-mutable) | compile-fail/unsafe | rejects | rejects | same verdict |
| [compile-fail/unsafe/object_mutable](std2-tests/compile-fail-unsafe-object-mutable) | compile-fail/unsafe | rejects | rejects | same verdict |
| [compile-fail/unsafe/pointer_dereference](std2-tests/compile-fail-unsafe-pointer-dereference) | compile-fail/unsafe | rejects | traps | we stop at run time what Circle rejects at compile time |
| [compile-fail/unsafe/pointer_difference](std2-tests/compile-fail-unsafe-pointer-difference) | compile-fail/unsafe | rejects | rejects | same verdict |
| [compile-fail/unsafe/pointer_offset](std2-tests/compile-fail-unsafe-pointer-offset) | compile-fail/unsafe | rejects | rejects | same verdict |
| [compile-fail/unsafe/pointer_unsafe](std2-tests/compile-fail-unsafe-pointer-unsafe) | compile-fail/unsafe | rejects | rejects | same verdict |
| [compile-fail/unsafe/union](std2-tests/compile-fail-unsafe-union) | compile-fail/unsafe | rejects | rejects | same verdict |
| [compile-fail/unsafe/unsafe_function](std2-tests/compile-fail-unsafe-unsafe-function) | compile-fail/unsafe | rejects | accepts | we accept a call Circle wants marked unsafe (no memory error) |
| [compile-fail/vector1](std2-tests/compile-fail-vector1) | compile-fail | rejects | rejects | same verdict |
| [compile-fail/vector2](std2-tests/compile-fail-vector2) | compile-fail | rejects | rejects | same verdict |
| [match_test](std2-tests/match-test) | run | accepts | n/a | no -fsafe-cxx form |
| [optional_test](std2-tests/optional-test) | run | accepts | accepts | same verdict |
| [ptr1](std2-tests/ptr1) | run | accepts | accepts | same verdict |
| [ptr2](std2-tests/ptr2) | run | accepts | rejects | we reject safe code |
| [rc_test](std2-tests/rc-test) | run | accepts | n/a | no -fsafe-cxx form |
| [ref_cell_test](std2-tests/ref-cell-test) | run | accepts | n/a | no -fsafe-cxx form |
| [source_location_test](std2-tests/source-location-test) | run | accepts | accepts | same verdict |
| [string_test](std2-tests/string-test) | run | accepts | rejects | we reject safe code |
| [string_view_test](std2-tests/string-view-test) | run | accepts | rejects | we reject safe code |
| [sync](std2-tests/sync) | run | accepts | n/a | no -fsafe-cxx form |
| [thread_test](std2-tests/thread-test) | run | accepts | rejects | we reject safe code |
| [tuple_test](std2-tests/tuple-test) | run | accepts | accepts | same verdict |
| [vector_test](std2-tests/vector-test) | run | accepts | rejects | we reject safe code |

## Expressiveness

43 of 173 examples use a Circle feature with no -fsafe-cxx form; each folder shows the closest C++ and the error it gets.

What these amount to, by group:

| Group | Examples | What is really lost |
|---|---|---|
| Circle's own library unit tests | cell, ref_cell, rc, manually_drop, unsafe_cell tests | Nothing about safety: they test std2's API (an explicit constructor, a copyable `T`), which no other language has either. |
| `safe` as part of a function's type | 10-19, thread2 | Mostly syntax. -fsafe-cxx checks per file and per function, and its link check stops a checked file from calling an unchecked body. Lost: overloading a template on "checked callable". |
| Choice types and `match` | 62, 64, 65, match-test | Syntax. `std::variant` with `std::visit` checks exhaustiveness over alternatives ([64](examples/64-pattern-matching)); value and range patterns become `if`s. |
| Relocation | 60 | Syntax. Use after move is checked. |
| Interior mutability | 66, 67, 71, ref_cell tests | Partly real: monitor classes and `_Guarded_by` cover shared state, but a user-written `ref_cell` needs `__unsafe`. |
| Send and sync traits that follow template arguments | 69-73, thread1, thread3, sync | Real for library authors: std types are marked through API notes; user templates cannot yet inherit the marks. |
| Outlives constraints | 41, 42, 48, 52, 53, 74 | Real for library authors: lifetime parameters exist, `'a: 'b` does not. |

None of these lets unsafe code compile: a design -fsafe-cxx cannot express is refused, or written in a small `__unsafe` function that is checked by hand. The real gaps limit what a library author can write; application code in the ports (RE2, yaml-cpp) did not need them.

One line each:

- [10](examples/10-safe-specifier) (2.1.1 safe-specifier): A function type that says whether its target is checked.
- [11](examples/11-safe-specifier) (2.1.1 safe-specifier): Telling checked and unchecked functions apart by type.
- [12](examples/12-safe-specifier) (2.1.1 safe-specifier): Refusing to convert a pointer to an unchecked function into a pointer type that promises a checked one.
- [13](examples/13-safe-specifier) (2.1.1 safe-specifier): Asking at compile time whether a call is checked, so a template can require a checked callable.
- [15](examples/15-unsafe-block) (2.1.2 unsafe-block): A marker at each call to an unchecked function, so every such call is visible where it is made.
- [17](examples/17-the-unsafe-type-qualifier) (2.1.3 The unsafe type qualifier): An unsafe qualifier on a template argument that marks, at the point of use, which type's unchecked operations are allowed.
- [18](examples/18-the-unsafe-type-qualifier) (2.1.3 The unsafe type qualifier): Refusing a direct call to an unsafe constructor from checked code when no unsafe token covers it.
- [19](examples/19-the-unsafe-type-qualifier) (2.1.3 The unsafe type qualifier): An unsafe qualifier that flows through a template so its body may call the type's unchecked operations.
- [41](examples/41-lifetime-parameters) (2.2.8 Lifetime parameters): An outlives-constraint between two parameter lifetimes.
- [42](examples/42-lifetime-parameters) (2.2.8 Lifetime parameters): An outlives-constraint between two parameter lifetimes of a template.
- [48](examples/48-lifetime-canonicalization) (2.2.10 Lifetime canonicalization): Function types that differ by their lifetime parameters and outlives-constraints.
- [52](examples/52-lifetimes-and-templates) (2.2.11 Lifetimes and templates): Telling a type trait whether a borrow type carries a bound lifetime.
- [53](examples/53-lifetime-normalization) (2.2.12 Lifetime normalization): Outlives-constraints on type parameters, such as requiring that a type argument holds no borrow of the stack.
- [60](examples/60-relocation-object-model) (2.4 Relocation object model): Relocation, a move that ends the source object, with errors when the source is not an owned place.
- [62](examples/62-choice-types) (2.5 Choice types): Named alternatives with no conversion to or from an integer, which is what makes exhaustive matching possible.
- [64](examples/64-pattern-matching) (2.5.1 Pattern matching): match syntax: value, range and or-patterns, and exhaustiveness checking of values within an alternative.
- [65](examples/65-pattern-matching) (2.5.1 Pattern matching): A concise pattern test over named alternatives, checked against the choice's declared alternatives.
- [66](examples/66-interior-mutability) (2.6 Interior mutability): Interior mutability: changing an object through a const borrow, as the base for cell, ref_cell and mutex.
- [67](examples/67-interior-mutability) (2.6 Interior mutability): A guard object that lends out the data for exactly as long as the lock is held. A generic mutex<T> does work, but it hands the data to a callback instead (see example T1).
- [69](examples/69-send-and-sync) (2.7 send and sync): A per-type marker that keeps a type from being sent to another thread.
- [70](examples/70-send-and-sync) (2.7 send and sync): Thread-safety properties that a type declares and that follow from its template arguments.
- [71](examples/71-send-and-sync) (2.7 send and sync): Single-threaded interior mutability, marked so it cannot be shared across threads.
- [72](examples/72-send-and-sync) (2.7 send and sync): Thread-safety properties of a wrapper that follow from its element type.
- [73](examples/73-send-and-sync) (2.7 send and sync): A library-declared send and outlives-static requirement; ours is built into the checker for std::jthread only.
- [74](examples/74-expression-outlives-constraint) (2.8.1 expression-outlives-constraint): A constraint that relates a variadic factory's result lifetimes to the arguments it forwards.
- [broken/ref_cell](std2-tests/broken-ref-cell) (broken): rc<ref_cell<string>> borrow; no std analog.
- [compile-fail/cell_box_uaf](std2-tests/compile-fail-cell-box-uaf) (compile-fail): Two objects point at each other through cell<optional<S^>> and drop order makes one dangle. Needs cell (interior mutability) and lifetime parameters; no std analog.
- [compile-fail/cell1](std2-tests/compile-fail-cell1) (compile-fail): cell explicit-ctor test; std has no cell.
- [compile-fail/cell2](std2-tests/compile-fail-cell2) (compile-fail): cell::get requires a copyable T; std has no cell.
- [compile-fail/cell3](std2-tests/compile-fail-cell3) (compile-fail): cell::get requires a copyable T; std has no cell.
- [compile-fail/manually_drop1](std2-tests/compile-fail-manually-drop1) (compile-fail): manually_drop explicit-ctor test; std has no manually_drop.
- [compile-fail/mutex2](std2-tests/compile-fail-mutex2) (compile-fail): Expected error is "cannot convert const int^ to int^": a mutable borrow through a non-mut guard. std::mutex guards no data and C++ has no mut; no analog.
- [compile-fail/rc1](std2-tests/compile-fail-rc1) (compile-fail): rc explicit-ctor test; rc (non-atomic) has no std analog.
- [compile-fail/ref_cell1](std2-tests/compile-fail-ref-cell1) (compile-fail): ref_cell explicit-ctor test; std has no ref_cell.
- [compile-fail/ref_cell2](std2-tests/compile-fail-ref-cell2) (compile-fail): Shared and mutable borrow through a ref_cell guard; std has no ref_cell.
- [compile-fail/thread1](std2-tests/compile-fail-thread1) (compile-fail): Passes a type marked not-send to a thread; C++ has no send trait.
- [compile-fail/thread2](std2-tests/compile-fail-thread2) (compile-fail): Thread entry point is a non-safe function; we have no safe/unsafe function colouring.
- [compile-fail/thread3](std2-tests/compile-fail-thread3) (compile-fail): Not-send callable as a thread entry; C++ has no send trait.
- [compile-fail/unsafe_cell1](std2-tests/compile-fail-unsafe-cell1) (compile-fail): unsafe_cell explicit-ctor test; std has no unsafe_cell.
- [match_test](std2-tests/match-test) (run): Pattern matching and a choice type (cow) with lifetime parameters; C++ has no choice/match.
- [rc_test](std2-tests/rc-test) (run): rc and rc<ref_cell>; no std analog for rc or ref_cell.
- [ref_cell_test](std2-tests/ref-cell-test) (run): cell and ref_cell; no std analog.
- [sync](std2-tests/sync) (run): static_asserts on send/sync traits; C++ has none.

Expressed, with something lost (8):

- [04](examples/04-type-safety) (1.5.2 Type safety): A sum type whose payload can be read only through an exhaustive match, so reading the wrong state is a compile error rather than a run-time trap.
- [27](examples/27-iterator-invalidation) (2.2.2 Iterator invalidation): An iterator that stores raw pointers; ours stores the span and an index, with a bounds check on each step.
- [28](examples/28-iterator-invalidation) (2.2.2 Iterator invalidation): Relocation: push_back moves the element in, and the moved-from argument lives on until its scope ends.
- [32](examples/32-initializer-lists) (2.2.3 Initializer lists): Ownership of the unconsumed elements: the backing store still owns and destroys them, and taken elements are moved, not relocated.
- [39](examples/39-lifetime-parameters) (2.2.8 Lifetime parameters): A function type whose borrow parameters carry lifetimes, so the function can be called through a pointer.
- [46](examples/46-destructors-and-phantom-data) (2.2.9 Destructors and phantom data): Phantom data and a drop check: a container of borrows whose destructor does not touch them.
- [49](examples/49-lifetimes-and-templates) (2.2.11 Lifetimes and templates): A generic aggregate: Pair<T0, T1> over any types; ours fixes the fields to string_view and binds each lifetime in a constructor.
- [63](examples/63-choice-types) (2.5 Choice types): Sum types whose payload can be read only through an exhaustive match.

## Claims summary

| | Count | Share |
|---|---|---|
| **Claims in Why Safety Profiles Failed that -fsafe-cxx answers** (handled, or handled differently) | 19 of 26 | **73%** |
| Claims answered in part | 6 of 26 | 23% |
| Claims not answered | 1 of 26 | 4% |

```mermaid
%%{init: {"theme": "base", "themeVariables": {"pie1": "#2e9e5b", "pie2": "#3b82c4", "pie3": "#d9a400", "pie4": "#d1495b", "pieSectionTextColor": "#ffffff", "pieTitleTextColor": "#888888", "pieLegendTextColor": "#888888", "pieStrokeColor": "#ffffff"}}}%%
pie showData title 26 claims in Why Safety Profiles Failed
    "Handled" : 10
    "Handled differently" : 9
    "Partly handled" : 6
    "Gap" : 1
```

Details: [results by source](#results), [claims](#claims-in-why-safety-profiles-failed).

## Results

Each example is compiled by both Circle and -fsafe-cxx, and lands in exactly one row.

| | P3390 examples | Profiles paper examples | std2 tests | **Total** |
|---|---|---|---|---|
| **Both give the same verdict** | 38 | 25 | 30 | 93 (54%) |
| -fsafe-cxx is stricter: a compile error where Circle stops at run time, or a bug in legacy code Circle does not check | 4 | 0 | 2 | 6 (3%) |
| -fsafe-cxx is weaker but still safe: it stops at run time where Circle gives a compile error, or allows a call Circle wants marked unsafe | 0 | 1 | 2 | 3 (2%) |
| **-fsafe-cxx rejects a safe program** (the cost of no new syntax) | 5 | 6 | 6 | 17 (10%) |
| **-fsafe-cxx accepts a memory error** | 0 | 0 | 0 | 0 (0%) |
| Cannot be written for -fsafe-cxx (the closest C++ and its error are shown) | 25 | 0 | 18 | 43 (25%) |
| Not compared (not a complete program, or plain C++ already rejects it) | 6 | 1 | 4 | 11 (6%) |
| **Total** | **78** | **33** | **62** | **173** |

## Safe programs -fsafe-cxx refuses, and what to write instead

-fsafe-cxx rejects 17 safe programs (the row above). 15 of them are complete programs, and every one has a rewrite in plain C++ that -fsafe-cxx accepts and that prints the same output and exits with the same code. The other 2 ([24](examples/24-use-after-free), [75](examples/75-non-static-member-functions-with-lifetim)) are Circle declarations with no program to run, so there is nothing to rewrite. Circle instead needs every program written in new syntax and against a new standard library.

| Example | Why -fsafe-cxx refuses it | The rewrite and what changed | Does safe Rust refuse the same shape? |
|---|---|---|---|
| [examples/06-thread-safety](examples/06-thread-safety) | a monitor field that is not private is not allowed in Safe C++ | [ours-monitor.cpp](examples/06-thread-safety/ours-monitor.cpp): the shared struct becomes a monitor class: private mutex and string, one locked method that appends and prints. | accepts |
| [examples/55-explicit-mutation](examples/55-explicit-mutation) | a global standard stream is not allowed in Safe C++ | [ours-nocout.cpp](examples/55-explicit-mutation/ours-nocout.cpp): std::puts replaces std::cout, since a global standard stream is refused. | n/a |
| [examples/76-relocation-out-of-references](examples/76-relocation-out-of-references) | a swap, iter_swap or iter_move of our own is not allowed in Safe C++ | [ours-renamed.cpp](examples/76-relocation-out-of-references/ours-renamed.cpp): the user-written swap is renamed swap_vals, because only the name swap is refused (the library calls it with an object and itself). | refuses |
| [profiles/02b-inferring-aliasing](profiles/02b-inferring-aliasing) | an iterator range whose ends may come from different containers is not allowed in Safe C++ | [ours-rewrite.cpp](profiles/02b-inferring-aliasing/ours-rewrite.cpp): f1 takes the whole vector instead of an iterator pair, so both ends of the sort range come from one container, which the range rule accepts. | refuses |
| [profiles/02d-inferring-aliasing](profiles/02d-inferring-aliasing) | an argument that overlaps a mutable reference argument is not allowed in Safe C++ | [ours-rewrite.cpp](profiles/02d-inferring-aliasing/ours-rewrite.cpp): vec1[2] is copied into a local before the call, so no argument overlaps the mutable vector reference. | refuses |
| [profiles/04c-inferring-lifetimes](profiles/04c-inferring-lifetimes) | a mutable global or static variable is not allowed in Safe C++ | [ours-rewrite.cpp](profiles/04c-inferring-lifetimes/ours-rewrite.cpp): the map is a parameter of f6 instead of a mutable function-local static, and f6 is static so its result is inferred from its body; there is no main in either file, so the rewrite is only compiled. | refuses |
| [profiles/05c-inferring-lifetimes](profiles/05c-inferring-lifetimes) | a mutable global or static variable is not allowed in Safe C++ | [ours-rewrite.cpp](profiles/05c-inferring-lifetimes/ours-rewrite.cpp): the map is a local of main passed to f6 instead of a mutable function-local static, and f6 is static so its result is inferred from its body (it borrows from the map, not the temporary key). | refuses |
| [profiles/13a-c-is-too-irregular-for-profiles](profiles/13a-c-is-too-irregular-for-profiles) | using a map, set, list or deque iterator directly is not allowed in Safe C++ | [ours-rewrite.cpp](profiles/13a-c-is-too-irregular-for-profiles/ours-rewrite.cpp): m.contains(1) and m.at(1) replace find() and the iterator, so no map iterator is used. | accepts |
| [profiles/13c-c-is-too-irregular-for-profiles](profiles/13c-c-is-too-irregular-for-profiles) | an argument that overlaps a mutable reference argument is not allowed in Safe C++ | [ours-rewrite.cpp](profiles/13c-c-is-too-irregular-for-profiles/ours-rewrite.cpp): the key is copied out of the map before the call, so no argument overlaps the mutable map reference. | n/a |
| [std2-tests/broken-rc-segfault](std2-tests/broken-rc-segfault) | std::reference_wrapper is not allowed in Safe C++ | [ours-rewrite.cpp](std2-tests/broken-rc-segfault/ours-rewrite.cpp): the shared holder owns a copy of the int instead of a std::reference_wrapper to the local; the program has the same output but no longer holds a borrow past the local's scope, so it stops testing drop_only. | accepts |
| [std2-tests/ptr2](std2-tests/ptr2) | a mutable global or static variable is not allowed in Safe C++ | [ours-rewrite.cpp](std2-tests/ptr2/ours-rewrite.cpp): the namespace-scope function pointer is const, so it is not a mutable global. | refuses |
| [std2-tests/string-test](std2-tests/string-test) | building a view from iterators or an initializer_list is not allowed in Safe C++ | [ours-rewrite.cpp](std2-tests/string-test/ours-rewrite.cpp): the one string built from a span's iterator pair is filled by a range-for loop over the span and compared with std::ranges::equal. | accepts |
| [std2-tests/string-view-test](std2-tests/string-view-test) | a raw pointer from data(), begin() or end() is not allowed in Safe C++ | [ours-rewrite.cpp](std2-tests/string-view-test/ours-rewrite.cpp): each view is taken of a std::string holding the same characters instead of built from an iterator pair, and the data() pointer identity checks become size and content checks (identity of the pointers is no longer tested). | accepts |
| [std2-tests/thread-test](std2-tests/thread-test) | detaching a thread is not allowed in Safe C++ | [ours-rewrite.cpp](std2-tests/thread-test/ours-rewrite.cpp): no detach() (the jthread joins at scope end); nothing else changes | accepts |
| [std2-tests/vector-test](std2-tests/vector-test) | a view class field that refers to a view is not allowed in Safe C++ | [ours-rewrite.cpp](std2-tests/vector-test/ours-rewrite.cpp): the vector of borrows of borrows holds IntRef copies instead of a class that refers to an IntRef, so no view class refers to a view. | accepts |

The Profiles paper says Profiles reject "a correct usage of f1" and "a sound call to f3", get `f6` wrong, and get most map member functions wrong (claims B4, B5 and B10 below). -fsafe-cxx refuses those programs too: `f1` ([02b](profiles/02b-inferring-aliasing)), `f3` ([02d](profiles/02d-inferring-aliasing)), `f6` ([04c](profiles/04c-inferring-lifetimes), [05c](profiles/05c-inferring-lifetimes)), and the map calls `m.find(1)` then `it->second` ([13a](profiles/13a-c-is-too-irregular-for-profiles)) and `m.insert_or_assign(m.at(1), 5)` ([13c](profiles/13c-c-is-too-irregular-for-profiles)). Each has an accepted rewrite ([02b](profiles/02b-inferring-aliasing/ours-rewrite.cpp), [02d](profiles/02d-inferring-aliasing/ours-rewrite.cpp), [04c](profiles/04c-inferring-lifetimes/ours-rewrite.cpp), [05c](profiles/05c-inferring-lifetimes/ours-rewrite.cpp), [13a](profiles/13a-c-is-too-irregular-for-profiles/ours-rewrite.cpp), [13c](profiles/13c-c-is-too-irregular-for-profiles/ours-rewrite.cpp)): `f1` takes the vector instead of two iterators, `f3` is given a copy of `vec1[2]`, `f6` takes the map as a parameter, and the map calls use `contains` and `at` or a copied key. The cost is a local rewrite in plain C++: no new syntax, no annotations, no new library.

## Claims in Why Safety Profiles Failed

One row per claim in the paper, not per code example: (a) what it says a memory-safe C++ needs, (b) what it says Profiles
get wrong. Evidence links to a paper example above, a program under [profiles-claims](profiles-claims) (each with the
compiler's real output, checked by `gen.ts --check`), or a must-fail test in the
[safe-c spike suite](https://github.com/safe-c-project/safe-c/blob/main/clang/utils/safe-cxx/spike/bad). Thread safety, interior mutability and choice types are
requirements of the proposal, not claims of this paper; see the proposal table above.

### (a) What the paper says a safe C++ needs

| # | Claim (section) | What -fsafe-cxx does | Evidence | Verdict |
|---|---|---|---|---|
| A1 | "a new reference type that upholds the 'mutation XOR aliasing' rule as a program-wide invariant" (2.1, 6) | No new type: references, views and iterators are tracked to their owner; a borrow into a container ends when it changes; two arguments of one call may not overlap if either is written | [03](profiles/03-inferring-aliasing), [16b](profiles/16b-c-cannot-enforce-exclusivity), [b08-alias-args](https://github.com/safe-c-project/safe-c/blob/main/clang/utils/safe-cxx/spike/bad/b08-alias-args.cpp) | handled differently (existing reference types, checked by the compiler) |
| A2 | "lifetime parameters to indicate constraint relationships between function parameters and return references" (2.2, 6) | Inferred from the body inside a file; on a declaration whose body is elsewhere, `[[clang::lifetimebound]]` or `[[clang::lifetimes(return = x)]]`; classes take lifetime parameters (`[[clang::lifetime_params(a, b)]]`), bound by constructors and named by results ([32](examples/32-initializer-lists)) | [06](profiles/06-inferring-lifetimes), [C06](profiles-claims/06-caller-outlives-argument), [C07](profiles-claims/07-declaration-return), [C11](profiles-claims/11-span-element-hole) | partial (no lifetimes on function types or outlives-constraints, [39](examples/39-lifetime-parameters), [41](examples/41-lifetime-parameters); an element read through a `std::span` or iterator parameter over views borrows what the element views, [C11](profiles-claims/11-span-element-hole), a hole fixed in safe-c #95) |
| A3 | "a safe-specifier on functions to establish the absence of soundness preconditions and an unsafe-block to call unsafe operations" (2.3, 6); `[[suppress(profile)]]` "doesn't address the other side of the call" (2.3) | Every function in a -fsafe-cxx file is checked, with no specifier. `__unsafe` turns off checks of one function's body; its signature stays checked for callers | [10b](profiles/10b-inferring-safeness), [b57-unsafe-caller-checked](https://github.com/safe-c-project/safe-c/blob/main/clang/utils/safe-cxx/spike/bad/b57-unsafe-caller-checked.cpp), [15](examples/15-unsafe-block) | partial (no marker at a call to an `__unsafe` or unchecked function, so its preconditions are not shown to the caller: the same caller-side gap the paper finds in `[[suppress]]`) |
| A4 | vector::operator[]: "How is the compiler told to permit the raw pointer subscript ...? ... enter an unsafe-block" (2.3) | Raw-pointer fields and pointer subscripts are refused. Write with `std::vector`, or put the raw code in an `__unsafe` function or a `[[gsl::Owner]]` container library included as a system header | [07](profiles/07-inferring-safeness) | handled differently (an `__unsafe` function or a trusted library, not a block; trusted classes inside checked code, `class __unsafe C`, are an unmerged draft with known holes: not verified) |
| A5 | sort: "The first and last iterators must point at elements from the same container" (2.3) | A std algorithm takes only `X.begin(), X.end()` or a whole range | [C01](profiles-claims/01-sort-mixed-containers), [09a](profiles/09a-inferring-safeness), [11](profiles/11-inferring-safeness) | handled |
| A6 | sort: "first must not indicate an element that appears after last" (2.3) | Same rule | [C02](profiles-claims/02-sort-reversed) | handled |
| A7 | sort: "first and last may not be dangling iterators" (2.3) | An iterator into a container ends when the container may change | [C03](profiles-claims/03-sort-dangling) | handled |
| A8 | "There's no realistic static analysis technology to verify that a call to sort meets its preconditions" (2.3) | Calls are limited to forms it can verify; a user template is checked from its body, so its call sites get the same pairing rule | [C04](profiles-claims/04-template-checked-from-body), [10a](profiles/10a-inferring-safeness), [iter-pair01-user-sort](https://github.com/safe-c-project/safe-c/blob/main/clang/utils/safe-cxx/spike/bad/iter-pair01-user-sort.cpp) | handled differently (by restricting call forms; a template that forwards an iterator pair to `std::sort` is refused even for a correct call, [C04](profiles-claims/04-template-checked-from-body)) |
| A9 | "If you put the wrong lifetime annotation on a parameter, your program becomes ill-formed, not undefined" (4) | An annotation that does not match the body is a compile error | [C05](profiles-claims/05-wrong-annotation), [b39-explicit-lb-wrong-param](https://github.com/safe-c-project/safe-c/blob/main/clang/utils/safe-cxx/spike/bad/b39-explicit-lb-wrong-param.cpp) | handled (an `__unsafe` body's annotation is trusted, as Circle trusts unsafe code) |
| A10 | "The returned reference depends on y, but it's used after y goes out of scope. The compiler rejects the program" (4) | Refused | [C06](profiles-claims/06-caller-outlives-argument), [05b](profiles/05b-inferring-lifetimes) | handled |
| A11 | "Lifetime constraints are a transitive property. They must be upheld by both caller and callee as viral annotations" (3, 6) | The callee's contract is inferred inside a file and checked against any annotation; every call is checked against it. Across files the contract is `[[clang::lifetimebound]]` on the declaration; without it the result borrows every argument | [C07](profiles-claims/07-declaration-return), [06](profiles/06-inferring-lifetimes) | handled differently (annotations only on declarations whose body is elsewhere; unannotated, they default to the Profiles convention and refuse safe calls, [C07](profiles-claims/07-declaration-return)) |
| A12 | "a reference returned from a member function is typically constrained only by the *this/self parameter"; deviations "require annotation" (5, 6) | std library contracts are built into the checker; a method of your own `[[gsl::Owner]]` container borrows the object; other functions are inferred | [14](profiles/14-c-is-too-irregular-for-profiles), [12a](profiles/12a-c-is-too-irregular-for-profiles) | handled |
| A13 | "We have to change the language default, establishing no implicit mutation" (5.1, 6); "C++ overload resolution has created a knot that cannot be untangled" (5.1) | No language change: the checker judges the parameter type a result binds to, not the overload chosen, so `f1(vec[0], vec[1])` with const references is accepted | [15](profiles/15-c-cannot-enforce-exclusivity), [16b](profiles/16b-c-cannot-enforce-exclusivity), [17](profiles/17-c-cannot-enforce-exclusivity) | handled differently (no `mut`; two `int&` into one vector are refused even for distinct elements, as in Circle) |
| A14 | "the Rust iterator ... keeps both the data pointer and length in the same struct" (5) | libc++ bounded iterators carry their range and stop the program when stepped out of it; `std::span`; whole-container ranges | [C10](profiles-claims/10-bounded-iterator) | handled differently (a run-time trap, not a compile error) |
| A15 | "Rust often chooses object relocation to pass parameters by value" (5) | `std::move`; a moved-from local may not be used until assigned | [C09](profiles-claims/09-use-after-move), [60](examples/60-relocation-object-model) | handled differently (no relocation: the moved-from object lives on and is destroyed) |
| A16 | "representations of all Rust constructs that can appear in function declarations (such as Rust enums, borrows and lifetimes, ZSTs, traits, etc)" (7, for Rust interop) | `std::variant`; no choice types, pattern matching or Rust interop | [62](examples/62-choice-types), [64](examples/64-pattern-matching) | gap (an interop goal, not a safety rule) |

### (b) What the paper says Profiles get wrong

| # | Claim (section) | What -fsafe-cxx does | Evidence | Verdict |
|---|---|---|---|---|
| B1 | Profiles' premise: "Zero annotation is required by default, because existing C++ source code already contains sufficient information" (1, 2); "Legacy C++ errs on the side of mutability, making it too unconstrained to test for soundness" (5.1) | No annotations inside a file, but code that cannot be checked is refused and must be rewritten. Ports: json11 4.3% of lines changed, argparse 25%, 4 `__unsafe` functions each | [safe-cxx.md, Evidence so far](https://github.com/safe-c-project/safe-c/blob/main/safe-c-docs/safe-cxx.md#evidence-so-far) | handled differently (zero annotations, not zero changes; port figures from that page, not rerun here) |
| B2 | "The compiler cannot infer a function's aliasing requirements from its declaration or even from its definition" (2.1) | From a definition it can: the body is checked. From a declaration it treats two iterators of one type as a range, adjacent or not; other preconditions (this iterator points into that container) are trusted | [01a](profiles/01a-inferring-aliasing), [C08](profiles-claims/08-declaration-range-roles), [10a](profiles/10a-inferring-safeness) | partial (a callee whose body is not compiled with -fsafe-cxx is trusted beyond iterator pairs, [C08](profiles-claims/08-declaration-range-roles)) |
| B3 | Profiles "permits the incorrect call to f1 to compile" (2.1) | Refused | [01a](profiles/01a-inferring-aliasing), [03](profiles/03-inferring-aliasing) | handled |
| B4 | Profiles reject "a correct usage of f1" and "a sound call to f3" (2.1) | Same: f1's iterator-pair body is refused, and `f3(vec1, vec1[2])` hits the overlap rule | [02b](profiles/02b-inferring-aliasing), [02d](profiles/02d-inferring-aliasing); accepted rewrites: [02b](profiles/02b-inferring-aliasing/ours-rewrite.cpp), [02d](profiles/02d-inferring-aliasing/ours-rewrite.cpp) | partial (we reject the same safe programs) |
| B5 | "The lifetime of a returned reference is constrained by the lifetimes of all of its arguments ... bad for ... std::map<T>::operator[]"; f4 and f6 rejected (2.2, 5) | Contracts of defined functions are inferred from the body; `m[key]` with a temporary key is accepted | [04a](profiles/04a-inferring-lifetimes), [05a](profiles/05a-inferring-lifetimes), [06](profiles/06-inferring-lifetimes), [14](profiles/14-c-is-too-irregular-for-profiles), [04c](profiles/04c-inferring-lifetimes); accepted rewrites: [04c](profiles/04c-inferring-lifetimes/ours-rewrite.cpp), [05c](profiles/05c-inferring-lifetimes/ours-rewrite.cpp) | handled (f6 is still refused, for its mutable static, a race rule, [04c](profiles/04c-inferring-lifetimes)) |
| B6 | "Since the compiler has no information about function parameter lifetimes, it can't accurately flag out-of-contract function calls" (2.2) | The out-of-contract call is refused | [05b](profiles/05b-inferring-lifetimes) | handled |
| B7 | "A C++ compiler can infer nothing about safeness from a function declaration" (2.3) | It does not infer it: a function is checked where its body is compiled with -fsafe-cxx and trusted elsewhere | [10b](profiles/10b-inferring-safeness), [C08](profiles-claims/08-declaration-range-roles) | partial (see A3: no call-site marker for unchecked callees) |
| B8 | The Profiles implementation lets the out-of-contract sort through: "a heap double-free and then segfaults" (2.3) | Refused | [11](profiles/11-inferring-safeness) | handled |
| B9 | "The functions in <algorithm> mostly involve iterators which are inherently unsafe"; annotations would exceed "1 annotation per 1,000 lines" (5) | Library contracts live in the compiler; iterator algorithms take `X.begin(), X.end()` or a whole range; the cost is rewrites, not annotations | [12a](profiles/12a-c-is-too-irregular-for-profiles), [13a](profiles/13a-c-is-too-irregular-for-profiles), [C04](profiles-claims/04-template-checked-from-body) | handled differently (stepping a map iterator by hand is refused, a style cost, [13a](profiles/13a-c-is-too-irregular-for-profiles)) |
| B10 | Map APIs: "The conservative aliasing rules gets most member functions wrong" (5) | `m[key]` is right; `m.insert_or_assign(m.at(1), 5)` is refused by the overlap rule | [14](profiles/14-c-is-too-irregular-for-profiles), [13c](profiles/13c-c-is-too-irregular-for-profiles); accepted rewrite: [13c](profiles/13c-c-is-too-irregular-for-profiles/ours-rewrite.cpp) | partial (safe self-referencing map calls refused) |

Known gaps from this table: no call-site marker or precondition for `__unsafe` and unchecked callees (A3, B7); a declaration-only callee is trusted beyond iterator pairs ([C08](profiles-claims/08-declaration-range-roles)); trusted classes (`class __unsafe C`) are an unmerged draft with known holes; no lifetime parameters on function types, no relocation, no choice types.

## Run it

Build or download [-fsafe-cxx](https://github.com/safe-c-project/safe-c), then:

```
CXX=/path/to/clang++ bun tools/gen.ts --check
```

This compiles every example and fails if any verdict differs from the one recorded in its `meta.json`. Without
`--check` it regenerates the pages from the compiler's real output. The stock compilers in the safety table are
`STOCK_CLANG` (default `/usr/bin/clang++`), `LIFETIME_CLANG` (default `/opt/homebrew/opt/llvm/bin/clang++`) and `GXX`
(default `g++-16`); a missing one is skipped and its recorded results are kept.

## License

The `circle.cxx` files are code examples from the Safe C++ proposal (P3390) by Sean Baxter and the C++ Alliance
([cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp)), under the Boost Software License 1.0. Everything
else is under the same license.
