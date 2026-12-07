# Claim program 05-wrong-annotation

Backs a row of [Claims in Why Safety Profiles Failed](../../README.md#claims-in-why-safety-profiles-failed); paper section 4 Lifetime parameters don't cause soundness bugs.

The annotation names y but the body returns x: compile error, not undefined behavior.

## -fsafe-cxx version (rejects)

```cpp
// Paper 4: the annotation says the result comes from y, the body returns x.
const int &f(const int &x, const int &y [[clang::lifetimebound]]) { return x; }
```

Compiler output:

```text
ours.cpp:2:26: error: parameter in intra-TU function should be marked [[clang::lifetimebound]] [-Werror,-Wlifetime-safety-intra-tu-suggestions]
    2 | const int &f(const int &x, const int &y [[clang::lifetimebound]]) { return x; }
      |              ~~~~~~~~~~~~^
      |                           [[clang::lifetimebound]]
ours.cpp:2:76: note: param returned here
    2 | const int &f(const int &x, const int &y [[clang::lifetimebound]]) { return x; }
      |                                                                            ^
ours.cpp:2:12: note: or make the function static (or put it in an anonymous namespace); Safe C++ then takes what its result borrows from its body
    2 | const int &f(const int &x, const int &y [[clang::lifetimebound]]) { return x; }
      |            ^
1 error generated.
```
