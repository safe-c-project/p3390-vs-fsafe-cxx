# compile-fail/panic/subscript_slice. compile-fail/panic

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | traps | traps |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

Out-of-bounds subscript of a span over an array (exit 133). Port uses std::array because a span over a C array is refused at compile time.

## Original

```cpp
#feature on safety
#include <cstdint>

int main() safe {
  int array[4] { };
  
  // Stardard conversion from array borrow to slice borrow.
  [int; dyn]^ slice = ^array;

  // The slice borrow is the size of 2 pointers. It contains:
  // 1. A pointer to the data.
  // 2. A size_t of the elements after the pointer.
  static_assert(2 * sizeof(void*) == sizeof slice);

  // Panic on out-of-bounds slice subscript.
  size_t index = 10;
  int x = slice[index];
}
```

## -fsafe-cxx version (traps)

```cpp
// Port of compile-fail/panic/subscript_slice: out-of-bounds subscript of a slice made from an
// array (std::span). The array is a std::array: a span over a C array is refused before the
// subscript is reached, and the C array subscript itself is covered by subscript_array.
#include <array>
#include <cstddef>
#include <span>
int main() {
  std::array<int, 4> array{};
  std::span<int> slice = array;
  static_assert(2 * sizeof(void*) == sizeof slice);
  std::size_t index = 10;
  int x = slice[index];
  (void)x;
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,18 +1,14 @@
-#feature on safety
-#include <cstdint>
-
-int main() safe {
-  int array[4] { };
-  
-  // Stardard conversion from array borrow to slice borrow.
-  [int; dyn]^ slice = ^array;
-
-  // The slice borrow is the size of 2 pointers. It contains:
-  // 1. A pointer to the data.
-  // 2. A size_t of the elements after the pointer.
+// Port of compile-fail/panic/subscript_slice: out-of-bounds subscript of a slice made from an
+// array (std::span). The array is a std::array: a span over a C array is refused before the
+// subscript is reached, and the C array subscript itself is covered by subscript_array.
+#include <array>
+#include <cstddef>
+#include <span>
+int main() {
+  std::array<int, 4> array{};
+  std::span<int> slice = array;
   static_assert(2 * sizeof(void*) == sizeof slice);
-
-  // Panic on out-of-bounds slice subscript.
-  size_t index = 10;
+  std::size_t index = 10;
   int x = slice[index];
-}
\ No newline at end of file
+  (void)x;
+}
```
