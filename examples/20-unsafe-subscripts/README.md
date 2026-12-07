# 20. 2.1.4 unsafe subscripts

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

**Result:** expressed differently, same verdict.

Circle's `[i; unsafe]` skips the bounds check on one subscript of an array, slice or vector. Our form is an __unsafe function that indexes data() directly; the escape covers the whole function, not a single subscript.

## Original

```cpp
#feature on safety
#include <std2.h>

void subscript_array([int; 10] array, size_t i, size_t j) safe {
  array[i; unsafe] += array[j; unsafe];
}

void subscript_slice([int; dyn]^ slice, size_t i, size_t j) safe {
  slice[i; unsafe] += slice[j; unsafe];
}

void subscript_vector(std2::vector<int> vec, size_t i, size_t j) safe {
  mut vec[i; unsafe] += vec[j; unsafe];
}
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 20: `[i; unsafe]` skips the bounds check on one subscript.
// Our escape is per function: inside an __unsafe function, data()[i] is an unchecked access.
#include <array>
#include <cstddef>
#include <cstdio>
#include <span>
#include <vector>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

__unsafe void subscript_array(std::array<int, 10> array, std::size_t i, std::size_t j) {
  array.data()[i] += array.data()[j];
}

__unsafe void subscript_slice(std::span<int> slice, std::size_t i, std::size_t j) {
  slice.data()[i] += slice.data()[j];
}

__unsafe void subscript_vector(std::vector<int> vec, std::size_t i, std::size_t j) {
  vec.data()[i] += vec.data()[j];
}

int main() {
  std::array<int, 10> a{};
  std::vector<int> v{1, 2, 3};
  subscript_array(a, 1, 2);
  subscript_slice(v, 0, 1);
  subscript_vector(v, 0, 1);
  std::printf("%d\n", v[0]);
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,14 +1,32 @@
-#feature on safety
-#include <std2.h>
+// Circle 20: `[i; unsafe]` skips the bounds check on one subscript.
+// Our escape is per function: inside an __unsafe function, data()[i] is an unchecked access.
+#include <array>
+#include <cstddef>
+#include <cstdio>
+#include <span>
+#include <vector>
 
-void subscript_array([int; 10] array, size_t i, size_t j) safe {
-  array[i; unsafe] += array[j; unsafe];
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
+
+__unsafe void subscript_array(std::array<int, 10> array, std::size_t i, std::size_t j) {
+  array.data()[i] += array.data()[j];
 }
 
-void subscript_slice([int; dyn]^ slice, size_t i, size_t j) safe {
-  slice[i; unsafe] += slice[j; unsafe];
+__unsafe void subscript_slice(std::span<int> slice, std::size_t i, std::size_t j) {
+  slice.data()[i] += slice.data()[j];
 }
 
-void subscript_vector(std2::vector<int> vec, size_t i, size_t j) safe {
-  mut vec[i; unsafe] += vec[j; unsafe];
-}
\ No newline at end of file
+__unsafe void subscript_vector(std::vector<int> vec, std::size_t i, std::size_t j) {
+  vec.data()[i] += vec.data()[j];
+}
+
+int main() {
+  std::array<int, 10> a{};
+  std::vector<int> v{1, 2, 3};
+  subscript_array(a, 1, 2);
+  subscript_slice(v, 0, 1);
+  subscript_vector(v, 0, 1);
+  std::printf("%d\n", v[0]);
+}
```
