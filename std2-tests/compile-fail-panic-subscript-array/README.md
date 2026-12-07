# compile-fail/panic/subscript_array. compile-fail/panic

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | traps | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** we reject at compile time what Circle stops at run time.

Out-of-bounds subscript of a built-in array; we refuse C array indexing at compile time.

## Original

```cpp
#feature on safety
#include <cstdint>

int main() safe {
  int array[4] { };
  size_t index = 10;

  // Panic on out-of-bounds array subscript.
  int x = array[index];
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/panic/subscript_array: out-of-bounds subscript of a built-in array.
#include <cstddef>
int main() {
  int array[4]{};
  std::size_t index = 10;
  int x = array[index];
  (void)x;
}
```

Compiler output:

```text
ours.cpp:6:11: error: indexing a C array or raw pointer is not allowed in Safe C++; use std::array, std::vector or std::span, whose operator[] is checked
    6 |   int x = array[index];
      |           ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,10 +1,8 @@
-#feature on safety
-#include <cstdint>
-
-int main() safe {
-  int array[4] { };
-  size_t index = 10;
-
-  // Panic on out-of-bounds array subscript.
+// Port of compile-fail/panic/subscript_array: out-of-bounds subscript of a built-in array.
+#include <cstddef>
+int main() {
+  int array[4]{};
+  std::size_t index = 10;
   int x = array[index];
-}
\ No newline at end of file
+  (void)x;
+}
```
