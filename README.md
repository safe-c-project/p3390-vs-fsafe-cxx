# The Safe C++ proposal, example by example, under -fsafe-cxx

Every code example in Sean Baxter's Safe C++ proposal
([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html),
[current draft at safecpp.org](https://safecpp.org/draft.html)) next to the same program for
[-fsafe-cxx](https://github.com/safe-c-project/safe-c), with what each compiler does with it.

Names, since they overlap: **Circle** is Sean Baxter's C++ compiler ([circle-lang.org](https://www.circle-lang.org/)).
**Safe C++** is his proposal for a memory-safe C++, implemented in Circle. It adds new syntax: borrows (`T^`), lifetime
parameters, `safe` functions, relocation, `choice` types and a new standard library (std2). P3390 was reviewed by the
committee's safety study group in November 2024, which prioritized Profiles
([poll: 19 Profiles, 11 both, 6 neutral, 9 Safe C++](https://github.com/cplusplus/papers/issues/2045#issuecomment-2491764145)).

**-fsafe-cxx** takes the other route: no new syntax. It accepts a subset of plain C++23 that it can check, and rejects
the rest. So each Circle example here is rewritten as plain C++ with the same safety property, and where -fsafe-cxx has
no way to say what Circle says (a borrow stored in a struct, explicit lifetime parameters, `choice`/`match`), the
example shows the closest plain C++ and the error you get.

Each folder under `examples/` has `circle.cxx` (the original, unchanged), `ours.cpp` (the -fsafe-cxx version), a diff,
both verdicts and the real compiler output.

## Results

| Result | Examples |
|---|---|
| same verdict as Circle | 22 |
| we reject safe code | 4 |
| we reject at compile time what Circle stops at run time | 1 |
| we reject a bug Circle compiles unchecked (legacy code) | 2 |
| **Total** | **29** |

Memory errors -fsafe-cxx accepts: **0**.

## What -fsafe-cxx cannot express


## Every example

| # | Section | Circle | -fsafe-cxx | Result |
|---|---|---|---|---|
| [01](examples/01-a-safe-program) | 1.3 A safe program | rejects | rejects | same verdict as Circle |
| [02](examples/02-lifetime-safety) | 1.5.1 Lifetime safety | rejects | rejects | same verdict as Circle |
| [03](examples/03-type-safety) | 1.5.2 Type safety | rejects | rejects | same verdict as Circle |
| [05](examples/05-type-safety) | 1.5.2 Type safety | accepts | accepts | same verdict as Circle |
| [06](examples/06-thread-safety) | 1.5.3 Thread safety | accepts | rejects | we reject safe code |
| [07](examples/07-runtime-checks) | 1.5.4 Runtime checks | panics | rejects | we reject at compile time what Circle stops at run time |
| [08](examples/08-runtime-checks) | 1.5.4 Runtime checks | panics | traps | same verdict as Circle |
| [14](examples/14-unsafe-block) | 2.1.2 unsafe-block | accepts | accepts | same verdict as Circle |
| [16](examples/16-the-unsafe-type-qualifier) | 2.1.3 The unsafe type qualifier | accepts | accepts | same verdict as Circle |
| [22](examples/22-use-after-free) | 2.2.1 Use-after-free | accepts | rejects | we reject a bug Circle compiles unchecked (legacy code) |
| [23](examples/23-use-after-free) | 2.2.1 Use-after-free | rejects | rejects | same verdict as Circle |
| [25](examples/25-iterator-invalidation) | 2.2.2 Iterator invalidation | rejects | rejects | same verdict as Circle |
| [29](examples/29-initializer-lists) | 2.2.3 Initializer lists | accepts | rejects | we reject a bug Circle compiles unchecked (legacy code) |
| [31](examples/31-initializer-lists) | 2.2.3 Initializer lists | rejects | rejects | same verdict as Circle |
| [33](examples/33-scope-and-liveness) | 2.2.4 Scope and liveness | accepts | accepts | same verdict as Circle |
| [34](examples/34-scope-and-liveness) | 2.2.4 Scope and liveness | rejects | rejects | same verdict as Circle |
| [36](examples/36-lifetime-error-reporting) | 2.2.6 Lifetime error reporting | rejects | rejects | same verdict as Circle |
| [37](examples/37-lifetime-constraints-on-called-functions) | 2.2.7 Lifetime constraints on called functions | rejects | rejects | same verdict as Circle |
| [43](examples/43-lifetime-parameters) | 2.2.8 Lifetime parameters | accepts | accepts | same verdict as Circle |
| [45](examples/45-destructors-and-phantom-data) | 2.2.9 Destructors and phantom data | accepts | rejects | we reject safe code |
| [47](examples/47-destructors-and-phantom-data) | 2.2.9 Destructors and phantom data | rejects | rejects | same verdict as Circle |
| [54](examples/54-explicit-mutation) | 2.3 Explicit mutation | accepts | accepts | same verdict as Circle |
| [55](examples/55-explicit-mutation) | 2.3 Explicit mutation | accepts | rejects | we reject safe code |
| [57](examples/57-the-mutable-context) | 2.3.1 The mutable context | accepts | accepts | same verdict as Circle |
| [58](examples/58-the-mutable-context) | 2.3.1 The mutable context | accepts | accepts | same verdict as Circle |
| [59](examples/59-relocation-object-model) | 2.4 Relocation object model | accepts | accepts | same verdict as Circle |
| [61](examples/61-tuples-arrays-and-slices) | 2.4.1 Tuples, arrays and slices | accepts | accepts | same verdict as Circle |
| [68](examples/68-interior-mutability) | 2.6 Interior mutability | accepts | accepts | same verdict as Circle |
| [76](examples/76-relocation-out-of-references) | 2.8.4 Relocation out of references | rejects | rejects | we reject safe code |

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
