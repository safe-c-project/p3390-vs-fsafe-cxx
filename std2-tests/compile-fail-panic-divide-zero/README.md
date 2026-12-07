# compile-fail/panic/divide_zero. compile-fail/panic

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

Division by zero stops the program (exit 133).

## Original

```cpp
#feature on safety

int main() safe {
  // Panic to prevent undefined behavior with divide-by-zero.
  // This occurs regardless of safe context.
  int x = 20;
  int y = 0;
  int z = x / y;
}
```

## -fsafe-cxx version (traps)

```cpp
// Port of compile-fail/panic/divide_zero: division by zero must stop the program.
int main() {
  int x = 20;
  int y = 0;
  int z = x / y;
  (void)z;
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,9 +1,7 @@
-#feature on safety
-
-int main() safe {
-  // Panic to prevent undefined behavior with divide-by-zero.
-  // This occurs regardless of safe context.
+// Port of compile-fail/panic/divide_zero: division by zero must stop the program.
+int main() {
   int x = 20;
   int y = 0;
   int z = x / y;
-}
\ No newline at end of file
+  (void)z;
+}
```
