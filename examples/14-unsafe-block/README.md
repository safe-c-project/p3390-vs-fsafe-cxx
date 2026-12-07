# 14. 2.1.2 unsafe-block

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

pointer ops behind an explicit escape; our escape is per function (__unsafe), not per block; ours-noescape.cpp without it is rejected (pointer arithmetic).

## Original

```cpp
#feature on safety

int func(const int* p) safe {
  // Most pointer operations are unsafe. Use unsafe-block to perform them in
  // a safe function.

  // Pointer offset is unsafe.
  unsafe { ++p; }

  // Put multiple statements in an unsafe-block.
  unsafe {
    // Pointer difference is unsafe.
    ptrdiff_t diff = p - p;

    // unsafe-blocks do not open lexical scopes. Declarations will be
    // visible below.
    int x = p[4];
  }

  // Can use unsafe-block like compound-statement inside control flow.
  if(x == 1) unsafe { return p[5]; }

  return x;
}
```

## Variant ours-noescape.cpp (rejects)

```cpp
// Circle 14 without the escape (check that the escape is what admits it): pointer offset, difference and subscript inside unsafe blocks of a safe function.
// Our escape hatch is per function (__unsafe), not per block.
#include <cstddef>

// __unsafe is predefined under -fsafe-cxx; to other compilers it is nothing.
#ifndef __SAFE_CXX__
#define __unsafe
#endif

int func(const int *p) {
  ++p;
  std::ptrdiff_t diff = p - p;
  int x = p[4];
  if (x == 1) return p[5];
  return x + (int)diff;
}
```

Compiler output:

```text
ours-noescape.cpp:11:3: error: pointer arithmetic is not allowed in Safe C++; use std::span, a container or an index
   11 |   ++p;
      |   ^
ours-noescape.cpp:12:27: error: pointer arithmetic is not allowed in Safe C++; use std::span, a container or an index
   12 |   std::ptrdiff_t diff = p - p;
      |                           ^
ours-noescape.cpp:13:11: error: indexing a C array or raw pointer is not allowed in Safe C++; use std::array, std::vector or std::span, whose operator[] is checked
   13 |   int x = p[4];
      |           ^
ours-noescape.cpp:14:22: error: indexing a C array or raw pointer is not allowed in Safe C++; use std::array, std::vector or std::span, whose operator[] is checked
   14 |   if (x == 1) return p[5];
      |                      ^
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 14: pointer offset, difference and subscript inside unsafe blocks of a safe function.
// Our escape hatch is per function (__unsafe), not per block.
#include <cstddef>

// __unsafe is predefined under -fsafe-cxx; to other compilers it is nothing.
#ifndef __SAFE_CXX__
#define __unsafe
#endif

__unsafe int func(const int *p) {
  ++p;
  std::ptrdiff_t diff = p - p;
  int x = p[4];
  if (x == 1) return p[5];
  return x + (int)diff;
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,24 +1,16 @@
-#feature on safety
+// Circle 14: pointer offset, difference and subscript inside unsafe blocks of a safe function.
+// Our escape hatch is per function (__unsafe), not per block.
+#include <cstddef>
 
-int func(const int* p) safe {
-  // Most pointer operations are unsafe. Use unsafe-block to perform them in
-  // a safe function.
+// __unsafe is predefined under -fsafe-cxx; to other compilers it is nothing.
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
 
-  // Pointer offset is unsafe.
-  unsafe { ++p; }
-
-  // Put multiple statements in an unsafe-block.
-  unsafe {
-    // Pointer difference is unsafe.
-    ptrdiff_t diff = p - p;
-
-    // unsafe-blocks do not open lexical scopes. Declarations will be
-    // visible below.
-    int x = p[4];
-  }
-
-  // Can use unsafe-block like compound-statement inside control flow.
-  if(x == 1) unsafe { return p[5]; }
-
-  return x;
-}
\ No newline at end of file
+__unsafe int func(const int *p) {
+  ++p;
+  std::ptrdiff_t diff = p - p;
+  int x = p[4];
+  if (x == 1) return p[5];
+  return x + (int)diff;
+}
```
