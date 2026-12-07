# 07. 1.5.4 Runtime checks

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | panics | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | warns |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | warns |

**Result:** we reject at compile time what Circle stops at run time.

stricter, not a hole: C array indexing is banned outright; the std::array form ours-stdarray.cpp traps (exit 133) like Circle panics.

## Original

```cpp
#feature on safety
#include <cstdint>

int main() safe {
  int array[4] { 1, 2, 3, 4 };
  size_t index = 10;

  // Panic on out-of-bounds array subscript.
  int x = array[index];
}
```

## Variant ours-stdarray.cpp (accepts)

```cpp
// Circle 07 with std::array in place of the builtin array (what our rules ask for).
#include <array>
#include <cstddef>

int main() {
  std::array<int, 4> array{1, 2, 3, 4};
  std::size_t index = 10;
  int x = array[index];
  return x;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 07: out-of-bounds subscript of a builtin array (Circle panics at run time).
#include <cstddef>

int main() {
  int array[4]{1, 2, 3, 4};
  std::size_t index = 10;
  int x = array[index];
  return x;
}
```

Compiler output:

```text
ours.cpp:7:11: error: indexing a C array or raw pointer is not allowed in Safe C++; use std::array, std::vector or std::span, whose operator[] is checked
    7 |   int x = array[index];
      |           ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,10 +1,9 @@
-#feature on safety
-#include <cstdint>
+// Circle 07: out-of-bounds subscript of a builtin array (Circle panics at run time).
+#include <cstddef>
 
-int main() safe {
-  int array[4] { 1, 2, 3, 4 };
-  size_t index = 10;
-
-  // Panic on out-of-bounds array subscript.
+int main() {
+  int array[4]{1, 2, 3, 4};
+  std::size_t index = 10;
   int x = array[index];
-}
\ No newline at end of file
+  return x;
+}
```
