# 56. 2.3 Explicit mutation

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.3 Explicit mutation.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | not-code | n/a |

**Result:** not a program.

Syntax table comparing Rust and Circle borrow operators at a call site; no program. The call-site marking of mutable borrows it describes is compared in 54, 55 and 57.

## Circle (from the proposal)

```cpp
// Rust:
f(&mut x);    // Pass by mutable borrow.
f(&x);        // Pass by shared borrow.

// C++:
f(^x);        // Pass by mutable borrow.
f(x);         // Pass by shared borrow.
f(^const x);  // Extra verbose -- call attention to it.

f(&x);        // Pass by mutable lvalue ref.
f(x);         // Pass by const lvalue ref.
f(&const x);  // Extra verbose -- call attention to it.
```
