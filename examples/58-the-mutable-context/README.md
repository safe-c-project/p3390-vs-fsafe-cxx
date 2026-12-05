# 58. 2.3.1 The mutable context

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.3.1 The mutable context.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

**Result:** same verdict as Circle.

Shared borrow into B stays live across A[B[0]] += 1; no borrow error; run traps (exit 133) on the empty-vector bounds check, as in 57.

## Circle (from the proposal)

```cpp
#feature on safety
#include <std2.h>

int main() safe {
  std2::vector<size_t> A { }, B { };

  // Get a shared borrow to an element in B.
  // The borrow is live until it is loaded from below.
  const size_t^ b = B[0];

  // A is in the mutable context for its operator[] call.
  // B is not in the mutable conetxt for its operator[] call.
  // No borrow checker error.
  mut A[B[0]] += 1;

  // Keep b live.
  size_t x = *b;
}
```

## -fsafe-cxx version (accepts)

```cpp
// Example 58: shared borrow into B stays live across A[B[0]] += 1 (A mutated, B only read).
// As in the proposal, A and B are empty, so the subscripts are out of bounds at run time.
#include <cstddef>
#include <vector>

int main() {
  std::vector<std::size_t> A{}, B{};

  const std::size_t &b = B[0];

  A[B[0]] += 1;

  std::size_t x = b;
  return static_cast<int>(x);
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,18 +1,15 @@
-#feature on safety
-#include <std2.h>
+// Example 58: shared borrow into B stays live across A[B[0]] += 1 (A mutated, B only read).
+// As in the proposal, A and B are empty, so the subscripts are out of bounds at run time.
+#include <cstddef>
+#include <vector>
 
-int main() safe {
-  std2::vector<size_t> A { }, B { };
+int main() {
+  std::vector<std::size_t> A{}, B{};
 
-  // Get a shared borrow to an element in B.
-  // The borrow is live until it is loaded from below.
-  const size_t^ b = B[0];
+  const std::size_t &b = B[0];
 
-  // A is in the mutable context for its operator[] call.
-  // B is not in the mutable conetxt for its operator[] call.
-  // No borrow checker error.
-  mut A[B[0]] += 1;
+  A[B[0]] += 1;
 
-  // Keep b live.
-  size_t x = *b;
-}
\ No newline at end of file
+  std::size_t x = b;
+  return static_cast<int>(x);
+}
```
