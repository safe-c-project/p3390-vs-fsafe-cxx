# 10. 2.1.1 safe-specifier

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.1.1 safe-specifier.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | accepts |

**Result:** no -fsafe-cxx form.

Circle makes `safe` part of a function type, like noexcept. We have no safe-specifier: every function in a -fsafe-cxx file is checked and __unsafe marks a declaration, not a type, so F2 and F4 can only be written as F1 and F3.

**What Circle can say that -fsafe-cxx cannot:** A function type that says whether its target is checked.

## Circle (from the proposal)

```cpp
// `safe` is part of the function type.
using F1 = void(int);
using F2 = void(int) safe;
using F3 = void(int) noexcept;
using F4 = void(int) noexcept safe;
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 10: `safe` as part of a function type. We have no safe-specifier: every function in a
// -fsafe-cxx file is checked, and __unsafe applies to a function declaration, not to a type.
using F1 = void(int);
using F2 = void(int); // no way to write "void(int) safe"
using F3 = void(int) noexcept;
using F4 = void(int) noexcept; // no way to write "void(int) noexcept safe"

int main() {}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,5 +1,8 @@
-// `safe` is part of the function type.
+// Circle 10: `safe` as part of a function type. We have no safe-specifier: every function in a
+// -fsafe-cxx file is checked, and __unsafe applies to a function declaration, not to a type.
 using F1 = void(int);
-using F2 = void(int) safe;
+using F2 = void(int); // no way to write "void(int) safe"
 using F3 = void(int) noexcept;
-using F4 = void(int) noexcept safe;
\ No newline at end of file
+using F4 = void(int) noexcept; // no way to write "void(int) noexcept safe"
+
+int main() {}
```
