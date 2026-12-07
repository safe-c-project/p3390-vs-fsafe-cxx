# compile-fail/unsafe/unsafe_function. compile-fail/unsafe

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | accepts |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** we accept a call Circle wants marked unsafe (no memory error).

Calls a function not declared safe. By design we have no function colouring: every function in a -fsafe-cxx file is checked and other files are trusted. Not a memory error.

## Original

```cpp
#feature on safety

int f();

int main() safe {
  // Ill-formed to call an unsafe function from a safe function.
  f();
}
```

## -fsafe-cxx version (accepts)

```cpp
// Port of compile-fail/unsafe/unsafe_function: call a function declared without `safe`.
int f();
int main() {
  f();
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,8 +1,5 @@
-#feature on safety
-
+// Port of compile-fail/unsafe/unsafe_function: call a function declared without `safe`.
 int f();
-
-int main() safe {
-  // Ill-formed to call an unsafe function from a safe function.
+int main() {
   f();
-}
\ No newline at end of file
+}
```
