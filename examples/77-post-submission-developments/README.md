# 77. 3 Post-submission developments

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | not-code | n/a |

**Result:** not a program.

Pseudo-code showing how is_same<int^, int^> would be rewritten with invented lifetime placeholders (/#T0); not valid code.

## Original

```cpp
std::is_same<int^, int^>::value;

// Implicitly add placeholders to unbound binders in class template arguments.
// The above transforms to:
std::is_same<int^/_, int^_>::value; 

// During normalization, replace lifetime arguments with invented
// template lifetime parameters. 
// If the complete template was chosen (but it won't be), you'd get:
std::is_same<int^/#T0, int^/#T1>/_/_::value
```
