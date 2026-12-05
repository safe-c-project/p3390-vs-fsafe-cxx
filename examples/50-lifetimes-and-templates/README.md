# 50. 2.2.11 Lifetimes and templates

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.11 Lifetimes and templates.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | not-code | n/a |

**Result:** not a program.

Illustration of the specialization the compiler invents (Pair/(T0.0.0, T1.0.0)); not valid code in either language.

## Circle (from the proposal)

```cpp
template<>
struct Pair/(T0.0.0, T1.0.0)<string_view/T0.0.0, string_view/T1.0.0> {
  string_view/T0.0.0 first;
  string_view/T1.0.0 second;
};
```
