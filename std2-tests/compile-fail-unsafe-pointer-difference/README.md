# compile-fail/unsafe/pointer_difference. compile-fail/unsafe

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

Subtracts pointers into different arrays.

## Original

```cpp
#feature on safety

#include <cstdint>

int main() safe {
  int data1[2] { };
  int data2[2] { };

  int* p1 = data1;
  int* p2 = data2;

  // Undefined, because the pointers come from different allocations.
  ptrdiff_t diff = p2 - p1;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/unsafe/pointer_difference: subtract pointers into different arrays.
#include <cstddef>
int main() {
  int data1[2]{};
  int data2[2]{};
  int* p1 = data1;
  int* p2 = data2;
  std::ptrdiff_t diff = p2 - p1;
  (void)diff;
}
```

Compiler output:

```text
ours.cpp:8:28: error: pointer arithmetic is not allowed in Safe C++; use std::span, a container or an index
    8 |   std::ptrdiff_t diff = p2 - p1;
      |                            ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,14 +1,10 @@
-#feature on safety
-
-#include <cstdint>
-
-int main() safe {
-  int data1[2] { };
-  int data2[2] { };
-
+// Port of compile-fail/unsafe/pointer_difference: subtract pointers into different arrays.
+#include <cstddef>
+int main() {
+  int data1[2]{};
+  int data2[2]{};
   int* p1 = data1;
   int* p2 = data2;
-
-  // Undefined, because the pointers come from different allocations.
-  ptrdiff_t diff = p2 - p1;
-}
\ No newline at end of file
+  std::ptrdiff_t diff = p2 - p1;
+  (void)diff;
+}
```
