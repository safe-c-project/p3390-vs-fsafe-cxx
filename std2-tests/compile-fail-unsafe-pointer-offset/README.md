# compile-fail/unsafe/pointer_offset. compile-fail/unsafe

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | warns |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | warns |

**Result:** same verdict.

Offsets and subscripts a raw pointer out of bounds.

## Original

```cpp
#feature on safety

int main() safe {
  int data[10] { };
  int* p = data;

  // Illegal to offset a pointer.
  // This would be UB.
  int* p2 = p + 12;

  // Illegal to subscript a pointer, because of bounds safety.
  int x = p[30];
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/unsafe/pointer_offset: offset and subscript a raw pointer out of bounds.
int main() {
  int data[10]{};
  int* p = data;
  int* p2 = p + 12;
  int x = p[30];
  (void)p2;
  (void)x;
}
```

Compiler output:

```text
ours.cpp:5:15: error: pointer arithmetic is not allowed in Safe C++; use std::span, a container or an index
    5 |   int* p2 = p + 12;
      |               ^
ours.cpp:6:11: error: indexing a C array or raw pointer is not allowed in Safe C++; use std::array, std::vector or std::span, whose operator[] is checked
    6 |   int x = p[30];
      |           ^
2 errors generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,13 +1,9 @@
-#feature on safety
-
-int main() safe {
-  int data[10] { };
+// Port of compile-fail/unsafe/pointer_offset: offset and subscript a raw pointer out of bounds.
+int main() {
+  int data[10]{};
   int* p = data;
-
-  // Illegal to offset a pointer.
-  // This would be UB.
   int* p2 = p + 12;
-
-  // Illegal to subscript a pointer, because of bounds safety.
   int x = p[30];
-}
\ No newline at end of file
+  (void)p2;
+  (void)x;
+}
```
