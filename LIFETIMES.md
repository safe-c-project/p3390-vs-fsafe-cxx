# Lifetimes in -fsafe-cxx

Every borrow is checked against what it borrows from. Most lifetimes are never written, as in Rust with lifetime
elision, and the ones that must be written use attributes on plain C++. This page shows how both work, what they
give up compared with Rust and P3390, and how aliasing is handled without an exclusivity rule.

Every example here is in [lifetimes/](lifetimes), and `CXX=/path/to/clang++ bun tools/lifetimes.ts` checks that each
line marked `// ERROR` is refused and that nothing else is.

> The line "No lifetime annotations" in the Safe C README is about **Safe C**, the C language mode. Safe C++ has
> lifetime attributes, described in [part 2](#2-written-lifetimes-for-types-that-store-borrows).

## Contents

1. [Default rules: borrows are second class](#1-default-rules-borrows-are-second-class)
2. [Written lifetimes, for types that store borrows](#2-written-lifetimes-for-types-that-store-borrows)
3. [Aliasing and exclusivity](#3-aliasing-and-exclusivity)
4. [Next to Rust and P3390](#4-next-to-rust-and-p3390)
5. [What is not supported](#5-what-is-not-supported)

## 1. Default rules: borrows are second class

This is the default, and until December 5, 2026 it was the whole model, apart from view classes with a single
lifetime (`[[gsl::Pointer]]`, part 2). A **borrow** is a reference, a raw pointer, a
`std::string_view`, a `std::span`, an iterator, or an object of a view class. With no annotations, a borrow may live
only in:

- a local variable,
- a parameter,
- a function's result.

It may not be stored in a field, a global, a `std::function` or a container of a class that has not declared its
lifetimes ([07](lifetimes/07-no-borrow-fields.cpp)). Because borrows stay on the stack, every borrow's lifetime is a
region of one function body, and the checker can follow it with no lifetime names at all.

The engine is Clang's lifetime safety analysis (Google), a dataflow analysis over *loans* (where a borrow was taken)
and *origins* (the variables that may hold it). Upstream it warns when it can prove a bug. `-fsafe-cxx` runs it in a
strict mode: a borrow it cannot prove safe is an error.

### Elision: what a result borrows from

A function's signature says what its result may borrow from, so a caller is checked using the signature alone and
never the body. With no annotation:

| Function | Its result borrows from | Rust equivalent |
|---|---|---|
| A method | the object (`*this`) only | `fn f(&self) -> &T` |
| A free function with parameters of the result's type (`const T&` result, `const T&` parameters; an iterator from iterators) | those parameters | `fn f<'a>(a: &'a T, b: &'a T) -> &'a T` |
| Any other free function | every parameter that can hold a borrow | one lifetime shared by all inputs |
| A lambda, or a callable object's `operator()` | its parameters (and a lambda's captures) | |

```cpp
std::string_view name() const;                  // method: borrows *this
std::string_view n = Person("bob").name();       // error: temporary object does not live long enough
```
([01](lifetimes/01-method-elision.cpp), [02](lifetimes/02-free-elision.cpp))

### The body is checked against the signature

A function may return only a borrow its contract names. A method returning one of its parameters is refused, since
elision says a method's result borrows `*this` only ([03](lifetimes/03-body-checked.cpp)):

```cpp
const std::string& pick(const std::string& fallback) const {
  return path.empty() ? fallback : path;  // error: fallback is not a source of the result
}
```

That is what makes the default sound: a caller relies on the contract, and the body cannot break it.

### Contracts inferred from the body

When the body returns fewer sources than elision assumes, the checker uses the narrower set. This is sound for any
function, because callers that assumed the wider set are still correct. `lookup(m, key)` returning `m.at(key)` then
borrows `m` only, so a temporary key is fine.

When the body returns a source elision leaves out, the wider contract is used only if no caller can have assumed the
elided one: the function is `static` (or in an anonymous namespace), first declared at its definition, not
recursive, and not a template. Otherwise it is an error, with a note suggesting `static`
([04](lifetimes/04-inferred-contract.cpp)).

### Invalidation: when a borrow ends

A borrow into an owner ends when anything may change that owner: `push_back`, `erase`, assignment, or any call that
takes the owner by non-const reference. Using the borrow after that is an error ([05](lifetimes/05-invalidation.cpp)):

```cpp
const int& first = v[0];  // error: 'first' points into 'v', which a later call may move or free before 'first' is used
grow(v);
return first;
```

Loans are tracked by path (`v`, `v.field`, `*v`, to a fixed depth), so changing one field does not end a borrow of
another. Moves are tracked too: a moved-from local cannot be used until it is assigned again.

## 2. Written lifetimes, for types that store borrows

A view class (`[[gsl::Pointer]]`) may store borrows that all have one lifetime. Since December 5, 2026, any class may
store borrows with several lifetimes if it declares them. They are plain C++ attributes that other compilers ignore.

**Where each attribute comes from.** The engine and some attributes are upstream Clang. The attributes for lifetime
parameters are implemented only in `-fsafe-cxx`: no LLVM release or pull request has them.

| Attribute | Status upstream | Where it is from |
|---|---|---|
| `[[clang::lifetimebound]]` | in Clang | [Clang attribute docs](https://clang.llvm.org/docs/AttributeReference.html#lifetimebound) |
| `[[gsl::Owner]]`, `[[gsl::Pointer]]` | in Clang | from the C++ Core Guidelines lifetime profile; [Clang attribute docs](https://clang.llvm.org/docs/AttributeReference.html#owner) |
| The analysis these run on | in Clang, warnings only | [RFC: intra-procedural lifetime analysis](https://discourse.llvm.org/t/rfc-intra-procedural-lifetime-analysis-in-clang/86291), [docs](https://clang.llvm.org/docs/LifetimeSafety.html) |
| Field-sensitive loans, container interior paths | open pull requests | [llvm#207520](https://github.com/llvm/llvm-project/pull/207520), [llvm#207523](https://github.com/llvm/llvm-project/pull/207523) |
| `places` and `invalidates` contracts | open pull request (prototype) | [llvm#236200](https://github.com/llvm/llvm-project/pull/236200); not used here |
| `lifetime_params`, `lifetime`, `lifetimes` | not in Clang | implemented here. The spelling follows a strawman Utkarsh Saxena (Google) showed in a 2026 talk on Clang's lifetime analysis; it has no RFC yet. An earlier, different design: [RFC: Lifetime annotations for C++](https://discourse.llvm.org/t/rfc-lifetime-annotations-for-c/61377) (2022) |

Using upstream's proposed spelling means code written for `-fsafe-cxx` needs no rewrite if upstream adopts it.


| Attribute | Meaning | Rust |
|---|---|---|
| `[[gsl::Pointer]]` on a class | a view class with one lifetime: everything it holds borrows from one place | `struct Cursor<'a>` |
| `[[clang::lifetime_params(a, b)]]` on a class | a class with named lifetimes | `struct Entry<'a, 'b>` |
| `[[clang::lifetime(a)]]` on a field | this field borrows with lifetime `a` | `k: &'a str` |
| `[[clang::lifetimes(a = x, b = y)]]` on a function or constructor | the result's lifetime `a` comes from argument `x`, `b` from `y` | `fn make<'a, 'b>(x: &'a str, y: &'b str) -> Entry<'a, 'b>` |
| `[[clang::lifetimes(return = x)]]` | the result borrows from `x` only | `fn f<'a>(x: &'a T, y: &T) -> &'a T` |
| `[[clang::lifetimebound]]` on a parameter or `this` | the result borrows from this parameter (upstream Clang) | |
| `[[gsl::Owner]]` on a class | an owning container: borrows into it end when it changes | `Vec<T>` |

```cpp
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  [[clang::lifetimes(key = a, val = b)]]
  Entry(std::string_view a, std::string_view b) : k(a), v(b) {}
};
```

Each lifetime is tracked on its own: when the source of `val` dies, `e.v` is an error and `e.k` is not
([09](lifetimes/09-lifetime-params.cpp)). The same rules as part 1 apply:

- **Stores are checked.** A field marked `lifetime(a)` can be set only from something bound to `a`. Changing what a
  view object borrows after construction is refused; build a new one.
- **Bodies are checked against contracts.** A function whose body returns a borrow its `lifetimes` does not name is
  refused ([10](lifetimes/10-return-contract.cpp)). Only `__unsafe` functions and files built without `-fsafe-cxx` are
  trusted to keep their contracts.
- **Calls use only the contract.** Checking stays one function at a time.

**Containers of views.** `std::vector`, `std::optional`, `std::array`, `std::deque` and `std::span` may hold views and
classes with lifetimes. The container is treated as one value that borrows everything any element borrows, so it may
not outlive any of them ([11](lifetimes/11-container-of-views.cpp)). Several lifetime parameters of an element are
joined into one.

**Libraries.** A header can be annotated in place, or from an API notes file next to it, without editing the header.
The standard library's annotations ship that way (`safecxx-std.apinotes`).

## 3. Aliasing and exclusivity

Rust makes `&mut` exclusive. In safe code that rule does two jobs: no borrow into an object survives a change that
could free or move what it points to, and no data is written by one thread while another reads it. `-fsafe-cxx` does
both jobs with narrower rules, and allows aliasing that does neither ([12](lifetimes/12-aliasing.cpp)):

| What exclusivity prevents | How -fsafe-cxx prevents it |
|---|---|
| A borrow into a container used after the container grows or is freed | invalidation (part 1), followed through aliases: with `a` and `b` both referring to `v`, `b.push_back` ends a borrow taken through `a` |
| A callee whose two parameters are secretly the same object | the overlap rule: two arguments to one call may not overlap if either can be written. `f(vec[0], vec)` and `callee(v, v)` are refused, so a callee may assume its mutable parameters are distinct |
| A borrow of a variant's alternative used after the variant changes | assignment ends interior borrows |
| Data races | borrows do not cross threads: thread arguments must own their data (a Send-like rule); shared state is `shared_ptr<const T>`, an atomic, or a monitor class whose every method takes its lock |

Two mutable references to one `int` are allowed: writing through both cannot free or move memory, and within one
thread it is not undefined behavior. C++ compilers do not assume references are unaliased (there is no `noalias` on
`T&`), so nothing is miscompiled either.

What this gives up compared with Rust: the overlap rule and invalidation are conservative. Any non-const call on an
owner ends borrows into it, even if the call would not reallocate. The cost is false positives, never accepted bugs.

## 4. Next to Rust and P3390

| | Rust | P3390 (Circle) | -fsafe-cxx |
|---|---|---|---|
| Borrow types | `&T`, `&mut T` | `T^`, `const T^` (new) | `T&`, `T*`, views, iterators (existing) |
| Mutable borrows exclusive | yes | yes | no: invalidation + overlap rule (part 3) |
| Elision | yes | yes | yes (part 1) |
| Lifetime parameters on types | `struct S<'a>` | `struct S/(a)` | `[[clang::lifetime_params(a)]]` |
| Lifetime parameters on functions | `fn f<'a>` | `f/(a)` | `[[clang::lifetimes(return = x)]]` |
| Bodies checked against contracts | yes | yes | yes |
| Outlives constraints `'a: 'b` | yes | yes | no (part 5) |
| Borrows in generic containers | any `T` | any `T` | `vector`, `optional`, `array`, `deque`, `span` of views |
| Unchecked code | `unsafe` | `unsafe` | `__unsafe` function or block, trusted class, files built without the flag |

For every example in P3390, Why Safety Profiles Failed and the std2 tests, side by side with its `-fsafe-cxx`
version and both compilers' output, see the [main page](README.md#safety).

## 5. What is not supported

These are refused, not accepted unchecked:

- **Outlives constraints** (`where 'a: 'b`, `T: 'static`). Binding two lifetimes to one argument covers most uses.
  P3390 examples [41](examples/41-lifetime-parameters), [42](examples/42-lifetime-parameters),
  [53](examples/53-lifetime-normalization), [74](examples/74-expression-outlives-constraint).
- **Lifetimes on function types**: a pointer to a function whose result borrows ([39](examples/39-lifetime-parameters)).
- **Maps and sets of views, and containers of containers of views.**
- **Generic classes with lifetimes**: a class template over any `T` that may be a borrow
  ([49](examples/49-lifetimes-and-templates) is ported with its fields fixed to `string_view`).
- **A user-written cell or ref_cell** (interior mutability): `std::mutex` monitor classes cover shared state; anything
  else needs `__unsafe`.

The core borrow rules (paths, invalidation, exclusivity at calls, scope) are modeled in Lean
([safe-c-lean/SafeCxx](https://github.com/safe-c-project/safe-c/tree/main/safe-c-lean/SafeCxx)); the model found one
hole the tests missed, since closed. That clang implements the model is tested (blind attack rounds, a generator of
about 4,800 library-API programs, ports), not proved.
