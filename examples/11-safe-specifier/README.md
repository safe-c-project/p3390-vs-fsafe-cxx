# 11. 2.1.1 safe-specifier

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.1.1 safe-specifier.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | accepts |

**Result:** no -fsafe-cxx form.

In Circle, function types that differ only in `safe` compare different. Our closest program shows the opposite: a checked function and an __unsafe one have the same type, and the static_assert that says so is accepted.

**What Circle can say that -fsafe-cxx cannot:** Telling checked and unchecked functions apart by type.

## Circle (from the proposal)

```cpp
// `safe` is part of the function type.
static_assert(F1 != F2);
static_assert(F3 != F4);
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 11: types that differ only in their safe-specifier compare different.
// Closest C++: __unsafe is not part of the type, so a checked and an unchecked function have the same type.
#include <type_traits>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

void checked(int) {}
__unsafe void unchecked(int) {}

static_assert(std::is_same_v<decltype(checked), decltype(unchecked)>);

int main() {}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,3 +1,14 @@
-// `safe` is part of the function type.
-static_assert(F1 != F2);
-static_assert(F3 != F4);
\ No newline at end of file
+// Circle 11: types that differ only in their safe-specifier compare different.
+// Closest C++: __unsafe is not part of the type, so a checked and an unchecked function have the same type.
+#include <type_traits>
+
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
+
+void checked(int) {}
+__unsafe void unchecked(int) {}
+
+static_assert(std::is_same_v<decltype(checked), decltype(unchecked)>);
+
+int main() {}
```
