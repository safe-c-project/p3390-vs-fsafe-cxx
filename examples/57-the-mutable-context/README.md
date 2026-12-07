# 57. 2.3.1 The mutable context

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

Shared borrow into B stays live across A[0] += B[0]; no borrow error; both vectors are empty as in the proposal, so the run traps (exit 133) on the bounds check.

## Original

```cpp
#feature on safety
#include <std2.h>

int main() safe {
  std2::vector<size_t> A { }, B { };

  // Get a shared borrow to an element in B.
  // The borrow is live until it is loaded from below.
  const size_t^ b = B[0];

  // A[0] is in the mutable context, so A[0] is the mutable operator[].
  // B[0] is outside the mutable context, so B[0] is the const operator[].
  // No borrow checking error.
  mut A[0] += B[0];

  // Keep b live.
  size_t x = *b;
}
```

## Variant ours-sanity.cpp (rejects)

```cpp
// Example 57: shared borrow into B stays live across A[0] += B[0] (A mutated, B only read).
// As in the proposal, A and B are empty, so the subscripts are out of bounds at run time.
#include <cstddef>
#include <vector>

int main() {
  std::vector<std::size_t> A{}, B{};

  const std::size_t &b = B[0];

  B.push_back(1);

  std::size_t x = b;
  return static_cast<int>(x);
}
```

Compiler output:

```text
ours-sanity.cpp:9:26: error: 'b' points into 'B', which a later call may move or free before 'b' is used
    9 |   const std::size_t &b = B[0];
      |                          ^
ours-sanity.cpp:11:5: note: this call may move or free what 'B' holds
   11 |   B.push_back(1);
      |   ~~^~~~~~~~~~~~
ours-sanity.cpp:13:19: note: 'b' is used here; keep an index instead of a reference, iterator or view, or take it again after the call
   13 |   std::size_t x = b;
      |                   ^
note: 46 function bodies with errors were not checked for nullable pointers, locks or lifetimes, and may have more errors
1 error generated.
```

## -fsafe-cxx version (accepts)

```cpp
// Example 57: shared borrow into B stays live across A[0] += B[0] (A mutated, B only read).
// As in the proposal, A and B are empty, so the subscripts are out of bounds at run time.
#include <cstddef>
#include <vector>

int main() {
  std::vector<std::size_t> A{}, B{};

  const std::size_t &b = B[0];

  A[0] += B[0];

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
+// Example 57: shared borrow into B stays live across A[0] += B[0] (A mutated, B only read).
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
 
-  // A[0] is in the mutable context, so A[0] is the mutable operator[].
-  // B[0] is outside the mutable context, so B[0] is the const operator[].
-  // No borrow checking error.
-  mut A[0] += B[0];
+  A[0] += B[0];
 
-  // Keep b live.
-  size_t x = *b;
-}
\ No newline at end of file
+  std::size_t x = b;
+  return static_cast<int>(x);
+}
```
