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

## Results

| | The Safe C++ proposal | Why Safety Profiles Failed | The std2 test suite | **Total** |
|---|---|---|---|---|
| **Memory errors -fsafe-cxx accepts** | 0 | 1 | 0 | 1 |
| **Safe programs -fsafe-cxx rejects** | 7 | 9 | 10 | 26 |
| Same verdict | 30 | 21 | 25 | 76 |
| Stricter (compile error where Circle traps, or a bug in code Circle leaves unchecked) | 4 | 0 | 3 | 7 |
| Weaker but safe (traps where Circle rejects, or an unmarked call) | 0 | 1 | 2 | 3 |
| No -fsafe-cxx form (closest C++ and its error shown) | 31 | 0 | 18 | 49 |
| Not compared (not a program, or plain C++ already rejects it) | 6 | 1 | 4 | 11 |
| **Total** | **78** | **33** | **62** | **173** |

Memory error accepted, [10a](profiles/10a-inferring-safeness): Opaque user sort(it, it) with its body in an unchecked TU, called with vec1.begin(), vec2.end(); accepted. ASan link fails (no libclang_rt.asan_osx_dynamic.dylib in the snapshot); a plain run with 1000-int vectors sorts a 2024-element range spanning both heap blocks and exits 0 (var/m10b.cpp).

## What -fsafe-cxx cannot express

- [04](examples/04-type-safety): A sum type whose payload can be read only through an exhaustive match, so reading the wrong state is a compile error rather than a run-time trap.
- [10](examples/10-safe-specifier): A function type that says whether its target is checked.
- [11](examples/11-safe-specifier): Telling checked and unchecked functions apart by type.
- [12](examples/12-safe-specifier): Refusing to convert a pointer to an unchecked function into a pointer type that promises a checked one.
- [13](examples/13-safe-specifier): Asking at compile time whether a call is checked, so a template can require a checked callable.
- [15](examples/15-unsafe-block): A marker at each call to an unchecked function, so every such call is visible where it is made.
- [17](examples/17-the-unsafe-type-qualifier): An unsafe qualifier on a template argument that marks, at the point of use, which type's unchecked operations are allowed.
- [18](examples/18-the-unsafe-type-qualifier): Refusing a direct call to an unsafe constructor from checked code when no unsafe token covers it.
- [19](examples/19-the-unsafe-type-qualifier): An unsafe qualifier that flows through a template so its body may call the type's unchecked operations.
- [28](examples/28-iterator-invalidation): A container that owns raw storage, written in checked code with unsafe internals.
- [32](examples/32-initializer-lists): A type that both borrows storage (with a lifetime) and owns the elements in it.
- [39](examples/39-lifetime-parameters): A function type whose borrow parameters carry lifetimes, so the function can be called through a pointer.
- [41](examples/41-lifetime-parameters): An outlives-constraint between two parameter lifetimes.
- [42](examples/42-lifetime-parameters): An outlives-constraint between two parameter lifetimes of a template.
- [46](examples/46-destructors-and-phantom-data): Phantom data that tells the drop check what a container's destructor may touch.
- [48](examples/48-lifetime-canonicalization): Function types that differ by their lifetime parameters and outlives-constraints.
- [52](examples/52-lifetimes-and-templates): Telling a type trait whether a borrow type carries a bound lifetime.
- [53](examples/53-lifetime-normalization): Outlives-constraints on type parameters, such as requiring that a type argument holds no borrow of the stack.
- [60](examples/60-relocation-object-model): Relocation, a move that ends the source object, with errors when the source is not an owned place.
- [62](examples/62-choice-types): Named alternatives with no conversion to or from an integer, which is what makes exhaustive matching possible.
- [63](examples/63-choice-types): Sum types whose payload can be read only through an exhaustive match.
- [64](examples/64-pattern-matching): Pattern matching with compile-time exhaustiveness checking.
- [65](examples/65-pattern-matching): A concise pattern test over named alternatives, checked against the choice's declared alternatives.
- [66](examples/66-interior-mutability): Interior mutability: changing an object through a const borrow, as the base for cell, ref_cell and mutex.
- [67](examples/67-interior-mutability): A guard object that lends out the data for exactly as long as the lock is held. A generic mutex<T> does work, but it hands the data to a callback instead (see example T1).
- [69](examples/69-send-and-sync): A per-type marker that keeps a type from being sent to another thread.
- [70](examples/70-send-and-sync): Thread-safety properties that a type declares and that follow from its template arguments.
- [71](examples/71-send-and-sync): Single-threaded interior mutability, marked so it cannot be shared across threads.
- [72](examples/72-send-and-sync): Thread-safety properties of a wrapper that follow from its element type.
- [73](examples/73-send-and-sync): A library-declared send and outlives-static requirement; ours is built into the checker for std::jthread only.
- [74](examples/74-expression-outlives-constraint): A constraint that relates a variadic factory's result lifetimes to the arguments it forwards.
- [broken/ref_cell](std2-tests/broken-ref-cell): rc<ref_cell<string>> borrow; no std analog.
- [compile-fail/cell_box_uaf](std2-tests/compile-fail-cell-box-uaf): Two objects point at each other through cell<optional<S^>> and drop order makes one dangle. Needs cell (interior mutability) and lifetime parameters; no std analog.
- [compile-fail/cell1](std2-tests/compile-fail-cell1): cell explicit-ctor test; std has no cell.
- [compile-fail/cell2](std2-tests/compile-fail-cell2): cell::get requires a copyable T; std has no cell.
- [compile-fail/cell3](std2-tests/compile-fail-cell3): cell::get requires a copyable T; std has no cell.
- [compile-fail/manually_drop1](std2-tests/compile-fail-manually-drop1): manually_drop explicit-ctor test; std has no manually_drop.
- [compile-fail/mutex2](std2-tests/compile-fail-mutex2): Expected error is "cannot convert const int^ to int^": a mutable borrow through a non-mut guard. std::mutex guards no data and C++ has no mut; no analog.
- [compile-fail/rc1](std2-tests/compile-fail-rc1): rc explicit-ctor test; rc (non-atomic) has no std analog.
- [compile-fail/ref_cell1](std2-tests/compile-fail-ref-cell1): ref_cell explicit-ctor test; std has no ref_cell.
- [compile-fail/ref_cell2](std2-tests/compile-fail-ref-cell2): Shared and mutable borrow through a ref_cell guard; std has no ref_cell.
- [compile-fail/thread1](std2-tests/compile-fail-thread1): Passes a type marked not-send to a thread; C++ has no send trait.
- [compile-fail/thread2](std2-tests/compile-fail-thread2): Thread entry point is a non-safe function; we have no safe/unsafe function colouring.
- [compile-fail/thread3](std2-tests/compile-fail-thread3): Not-send callable as a thread entry; C++ has no send trait.
- [compile-fail/unsafe_cell1](std2-tests/compile-fail-unsafe-cell1): unsafe_cell explicit-ctor test; std has no unsafe_cell.
- [match_test](std2-tests/match-test): Pattern matching and a choice type (cow) with lifetime parameters; C++ has no choice/match.
- [rc_test](std2-tests/rc-test): rc and rc<ref_cell>; no std analog for rc or ref_cell.
- [ref_cell_test](std2-tests/ref-cell-test): cell and ref_cell; no std analog.
- [sync](std2-tests/sync): static_asserts on send/sync traits; C++ has none.

## The Safe C++ proposal

| # | Section | Circle | -fsafe-cxx | Result |
|---|---|---|---|---|
| [01](examples/01-a-safe-program) | 1.3 A safe program | rejects | rejects | same verdict |
| [02](examples/02-lifetime-safety) | 1.5.1 Lifetime safety | rejects | rejects | same verdict |
| [03](examples/03-type-safety) | 1.5.2 Type safety | rejects | rejects | same verdict |
| [04](examples/04-type-safety) | 1.5.2 Type safety | declaration | rejects | no -fsafe-cxx form |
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
| [26](examples/26-iterator-invalidation) | 2.2.2 Iterator invalidation | declaration | rejects | expressed differently, we reject safe code |
| [27](examples/27-iterator-invalidation) | 2.2.2 Iterator invalidation | declaration | accepts | expressed differently, same verdict |
| [28](examples/28-iterator-invalidation) | 2.2.2 Iterator invalidation | declaration | rejects | no -fsafe-cxx form |
| [29](examples/29-initializer-lists) | 2.2.3 Initializer lists | accepts | rejects | we reject a bug Circle compiles unchecked (legacy code) |
| [30](examples/30-initializer-lists) | 2.2.3 Initializer lists | accepts | rejects | we reject a bug Circle compiles unchecked (legacy code) |
| [31](examples/31-initializer-lists) | 2.2.3 Initializer lists | rejects | rejects | same verdict |
| [32](examples/32-initializer-lists) | 2.2.3 Initializer lists | declaration | rejects | no -fsafe-cxx form |
| [33](examples/33-scope-and-liveness) | 2.2.4 Scope and liveness | accepts | accepts | same verdict |
| [34](examples/34-scope-and-liveness) | 2.2.4 Scope and liveness | rejects | rejects | same verdict |
| [35](examples/35-systems-of-constraints) | 2.2.5 Systems of constraints | not-code | n/a | not a program |
| [36](examples/36-lifetime-error-reporting) | 2.2.6 Lifetime error reporting | rejects | rejects | same verdict |
| [37](examples/37-lifetime-constraints-on-called-functions) | 2.2.7 Lifetime constraints on called functions | rejects | rejects | same verdict |
| [38](examples/38-lifetime-constraints-on-called-functions) | 2.2.7 Lifetime constraints on called functions | not-code | n/a | not a program |
| [39](examples/39-lifetime-parameters) | 2.2.8 Lifetime parameters | declaration | rejects | no -fsafe-cxx form |
| [40](examples/40-lifetime-parameters) | 2.2.8 Lifetime parameters | declaration | accepts | expressed differently, same verdict |
| [41](examples/41-lifetime-parameters) | 2.2.8 Lifetime parameters | declaration | accepts | no -fsafe-cxx form |
| [42](examples/42-lifetime-parameters) | 2.2.8 Lifetime parameters | declaration | accepts | no -fsafe-cxx form |
| [43](examples/43-lifetime-parameters) | 2.2.8 Lifetime parameters | accepts | accepts | same verdict |
| [44](examples/44-lifetime-parameters) | 2.2.8 Lifetime parameters | not-code | n/a | not a program |
| [45](examples/45-destructors-and-phantom-data) | 2.2.9 Destructors and phantom data | accepts | rejects | we reject safe code |
| [46](examples/46-destructors-and-phantom-data) | 2.2.9 Destructors and phantom data | declaration | rejects | no -fsafe-cxx form |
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
| [63](examples/63-choice-types) | 2.5 Choice types | declaration | rejects | no -fsafe-cxx form |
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
| [04a](profiles/04a-inferring-lifetimes) | 2.2 Inferring lifetimes | accepts | rejects | we reject safe code |
| [04b](profiles/04b-inferring-lifetimes) | 2.2 Inferring lifetimes | accepts | accepts | same verdict |
| [04c](profiles/04c-inferring-lifetimes) | 2.2 Inferring lifetimes | accepts | rejects | we reject safe code |
| [05a](profiles/05a-inferring-lifetimes) | 2.2 Inferring lifetimes | accepts | rejects | we reject safe code |
| [05b](profiles/05b-inferring-lifetimes) | 2.2 Inferring lifetimes | rejects | rejects | same verdict |
| [05c](profiles/05c-inferring-lifetimes) | 2.2 Inferring lifetimes | accepts | rejects | we reject safe code |
| [06](profiles/06-inferring-lifetimes) | 2.2 Inferring lifetimes | accepts | rejects | we reject safe code |
| [07](profiles/07-inferring-safeness) | 2.3 Inferring safeness | rejects | rejects | same verdict |
| [08](profiles/08-inferring-safeness) | 2.3 Inferring safeness | n/a | n/a | not a program |
| [09a](profiles/09a-inferring-safeness) | 2.3 Inferring safeness | accepts | accepts | same verdict |
| [09b](profiles/09b-inferring-safeness) | 2.3 Inferring safeness | rejects | rejects | same verdict |
| [10a](profiles/10a-inferring-safeness) | 2.3 Inferring safeness | rejects | accepts | we accept a memory error |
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
| [broken/optional_take_if](std2-tests/broken-optional-take-if) | broken | accepts | rejects | we reject safe code |
| [broken/optional_take_if2](std2-tests/broken-optional-take-if2) | broken | accepts | rejects | we reject safe code |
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
| [compile-fail/panic/optional2](std2-tests/compile-fail-panic-optional2) | compile-fail/panic | traps | rejects | we reject at compile time what Circle stops at run time |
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
| [optional_test](std2-tests/optional-test) | run | accepts | rejects | we reject safe code |
| [ptr1](std2-tests/ptr1) | run | accepts | accepts | same verdict |
| [ptr2](std2-tests/ptr2) | run | accepts | rejects | we reject safe code |
| [rc_test](std2-tests/rc-test) | run | accepts | n/a | no -fsafe-cxx form |
| [ref_cell_test](std2-tests/ref-cell-test) | run | accepts | n/a | no -fsafe-cxx form |
| [source_location_test](std2-tests/source-location-test) | run | accepts | rejects | we reject safe code |
| [string_test](std2-tests/string-test) | run | accepts | rejects | we reject safe code |
| [string_view_test](std2-tests/string-view-test) | run | accepts | rejects | we reject safe code |
| [sync](std2-tests/sync) | run | accepts | n/a | no -fsafe-cxx form |
| [thread_test](std2-tests/thread-test) | run | accepts | rejects | we reject safe code |
| [tuple_test](std2-tests/tuple-test) | run | accepts | accepts | same verdict |
| [vector_test](std2-tests/vector-test) | run | accepts | rejects | we reject safe code |

## Run it

Build or download [-fsafe-cxx](https://github.com/safe-c-project/safe-c), then:

```
CXX=/path/to/clang++ bun tools/gen.ts --check
```

This compiles every example and fails if any verdict differs from the one recorded in its `meta.json`. Without
`--check` it regenerates the pages from the compiler's real output.

## License

The `circle.cxx` files are code examples from the Safe C++ proposal by Sean Baxter and the C++ Alliance
([cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp)), under the Boost Software License 1.0. Everything
else is under the same license.
