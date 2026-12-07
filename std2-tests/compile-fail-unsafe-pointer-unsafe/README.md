# compile-fail/unsafe/pointer_unsafe. compile-fail/unsafe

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

Port is f3 only (deref, ++, +, < on a raw pointer); f1 (unsafe block) and f2 (unsafe pointer qualifier) have no plain C++ form. We already refuse the &x that Circle allows.

## Original

```cpp
#feature on safety

void f1() safe {
  int x = 0;
  int* p = &x;
  unsafe {
    // These unsafe operations are permitted in a safe context.
    int y = *p;
    ++p;
    p++;
    p = p + 1;
    bool pred = p < p;
  }
}

void f2() safe {
  int x = 0;
  int* unsafe p = &x;

  // These unsafe operations are permitted on safe pointer types. 
  int y = *p;
  ++p;
  p++;
  p = p + 1;
  bool pred = p < p;
}

void f3() safe {
  int x = 0;
  int* p = &x;

  // These unsafe operations are make the program ill-formed.
  int y = *p;
  ++p;
  p++;
  p = p + 1;
  bool pred = p < p;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/unsafe/pointer_unsafe, function f3 only (the one that makes Circle reject
// the file). f1 uses an unsafe block and f2 the `unsafe` pointer qualifier; neither has a plain
// C++ form.
void f3() {
  int x = 0;
  int* p = &x;
  int y = *p;
  ++p;
  p++;
  p = p + 1;
  bool pred = p < p;
  (void)y;
  (void)pred;
}
int main() { f3(); }
```

Compiler output:

```text
ours.cpp:11:17: warning: self-comparison always evaluates to false [-Wtautological-compare]
   11 |   bool pred = p < p;
      |                 ^
ours.cpp:6:12: error: taking the address of an object is not allowed in Safe C++; use a reference
    6 |   int* p = &x;
      |            ^
ours.cpp:8:3: error: pointer arithmetic is not allowed in Safe C++; use std::span, a container or an index
    8 |   ++p;
      |   ^
ours.cpp:9:4: error: pointer arithmetic is not allowed in Safe C++; use std::span, a container or an index
    9 |   p++;
      |    ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,38 +1,15 @@
-#feature on safety
-
-void f1() safe {
+// Port of compile-fail/unsafe/pointer_unsafe, function f3 only (the one that makes Circle reject
+// the file). f1 uses an unsafe block and f2 the `unsafe` pointer qualifier; neither has a plain
+// C++ form.
+void f3() {
   int x = 0;
   int* p = &x;
-  unsafe {
-    // These unsafe operations are permitted in a safe context.
-    int y = *p;
-    ++p;
-    p++;
-    p = p + 1;
-    bool pred = p < p;
-  }
-}
-
-void f2() safe {
-  int x = 0;
-  int* unsafe p = &x;
-
-  // These unsafe operations are permitted on safe pointer types. 
   int y = *p;
   ++p;
   p++;
   p = p + 1;
   bool pred = p < p;
+  (void)y;
+  (void)pred;
 }
-
-void f3() safe {
-  int x = 0;
-  int* p = &x;
-
-  // These unsafe operations are make the program ill-formed.
-  int y = *p;
-  ++p;
-  p++;
-  p = p + 1;
-  bool pred = p < p;
-}
\ No newline at end of file
+int main() { f3(); }
```
