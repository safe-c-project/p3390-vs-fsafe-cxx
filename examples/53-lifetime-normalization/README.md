# 53. 2.2.12 Lifetime normalization

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.12 Lifetime normalization.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | rejects |

**Result:** no -fsafe-cxx form.

func/(where T1:static, T2:T3) constrains the lifetimes inside its type arguments, and normalization rebuilds the constraint per specialization. The closest C++ template has no such constraint; &func<...> is refused only by our ban on taking addresses (it applies to functions too), and the same pointer formed without & is accepted.

**What Circle can say that -fsafe-cxx cannot:** Outlives-constraints on type parameters, such as requiring that a type argument holds no borrow of the stack.

## Circle (from the proposal)

```cpp
template<typename T1, typename T2, typename T3>
void func/(where T1:static, T2:T3)(T1 x, T2 y, T3 Z);

&func<int^, const string_view^, double>;
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 53: func/(where T1:static, T2:T3) constrains the lifetimes inside type arguments.
// We have no outlives-constraints on type parameters; the closest declaration drops them.
#include <string_view>

template <typename T1, typename T2, typename T3> void func(T1 x, T2 y, T3 z);

int main() { auto fp = &func<int &, const std::string_view &, double>; }
```

Compiler output:

```text
ours.cpp:7:24: error: taking the address of an object is not allowed in Safe C++; use a reference
    7 | int main() { auto fp = &func<int &, const std::string_view &, double>; }
      |                        ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,4 +1,7 @@
-template<typename T1, typename T2, typename T3>
-void func/(where T1:static, T2:T3)(T1 x, T2 y, T3 Z);
+// Circle 53: func/(where T1:static, T2:T3) constrains the lifetimes inside type arguments.
+// We have no outlives-constraints on type parameters; the closest declaration drops them.
+#include <string_view>
 
-&func<int^, const string_view^, double>;
\ No newline at end of file
+template <typename T1, typename T2, typename T3> void func(T1 x, T2 y, T3 z);
+
+int main() { auto fp = &func<int &, const std::string_view &, double>; }
```
