# 12. 2.1.1 safe-specifier

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.1.1 safe-specifier.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | accepts |

**Result:** no -fsafe-cxx form.

Circle lets a function pointer conversion drop `safe` but never add it. Only the noexcept half of the asserts can be written in C++; a pointer to an __unsafe function converts to the same pointer type as a checked one and is called from checked code without complaint.

**What Circle can say that -fsafe-cxx cannot:** Refusing to convert a pointer to an unchecked function into a pointer type that promises a checked one.

## Circle (from the proposal)

```cpp
// You can strip off `safe` in function pointers.
static_assert(std::is_convertible_v<F2*, F1*>);
static_assert(std::is_convertible_v<F4*, F3*>);

// You can strip off both `noexcept` and `safe`.
static_assert(std::is_convertible_v<F4*, F1*>);

// You can't add safe. That's unsafe.
static_assert(!std::is_convertible_v<F1*, F2*>);
static_assert(!std::is_convertible_v<F3*, F4*>);
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 12: a function pointer conversion may drop `safe` but never add it.
// Closest C++: a pointer to an __unsafe function converts to the same pointer type as a checked one.
#include <cstdio>
#include <type_traits>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

using F1 = void(int);
using F3 = void(int) noexcept;

__unsafe void unchecked(int x) { std::printf("%d\n", x); }

// Only the noexcept half of Circle's asserts can be written.
static_assert(std::is_convertible_v<F3 *, F1 *>);
static_assert(!std::is_convertible_v<F1 *, F3 *>);

int main() {
  F1 *fp = unchecked; // Circle refuses adding `safe`; here there is nothing to add
  fp(1);
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,10 +1,22 @@
-// You can strip off `safe` in function pointers.
-static_assert(std::is_convertible_v<F2*, F1*>);
-static_assert(std::is_convertible_v<F4*, F3*>);
+// Circle 12: a function pointer conversion may drop `safe` but never add it.
+// Closest C++: a pointer to an __unsafe function converts to the same pointer type as a checked one.
+#include <cstdio>
+#include <type_traits>
 
-// You can strip off both `noexcept` and `safe`.
-static_assert(std::is_convertible_v<F4*, F1*>);
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
 
-// You can't add safe. That's unsafe.
-static_assert(!std::is_convertible_v<F1*, F2*>);
-static_assert(!std::is_convertible_v<F3*, F4*>);
\ No newline at end of file
+using F1 = void(int);
+using F3 = void(int) noexcept;
+
+__unsafe void unchecked(int x) { std::printf("%d\n", x); }
+
+// Only the noexcept half of Circle's asserts can be written.
+static_assert(std::is_convertible_v<F3 *, F1 *>);
+static_assert(!std::is_convertible_v<F1 *, F3 *>);
+
+int main() {
+  F1 *fp = unchecked; // Circle refuses adding `safe`; here there is nothing to add
+  fp(1);
+}
```
