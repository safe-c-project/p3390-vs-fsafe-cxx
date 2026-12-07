# compile-fail/unsafe/pointer_dereference. compile-fail/unsafe

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | traps |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** we stop at run time what Circle rejects at compile time.

Dereferences a null raw pointer. We compile it and the inserted null check stops it at run time (exit 133; plain build segfaults, 139). Not a hole; Circle refuses at compile time. ASan unavailable: snapshot lacks libclang_rt.asan_osx_dynamic.dylib.

## Original

```cpp
#feature on safety

int main() safe {
  int* p = nullptr;

  // Unsafe to dereference a legacy pointer.
  int x = *p;
}
```

## -fsafe-cxx version (traps)

```cpp
// Port of compile-fail/unsafe/pointer_dereference: dereference a raw (null) pointer.
int main() {
  int* p = nullptr;
  int x = *p;
  (void)x;
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,8 +1,6 @@
-#feature on safety
-
-int main() safe {
+// Port of compile-fail/unsafe/pointer_dereference: dereference a raw (null) pointer.
+int main() {
   int* p = nullptr;
-
-  // Unsafe to dereference a legacy pointer.
   int x = *p;
-}
\ No newline at end of file
+  (void)x;
+}
```
