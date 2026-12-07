# compile-fail/unsafe/global_mutable. compile-fail/unsafe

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

Increments a mutable global.

## Original

```cpp
#feature on safety

int global = 1;

int main() safe {
  // Unsafe. Potential data race if one thread is writing to the global
  // and another is reading it.
  ++global;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/unsafe/global_mutable: write a mutable global.
int global = 1;
int main() {
  ++global;
}
```

Compiler output:

```text
ours.cpp:2:5: error: a mutable global or static variable is not allowed in Safe C++; pass it as a parameter, or make it const
    2 | int global = 1;
      |     ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,9 +1,5 @@
-#feature on safety
-
+// Port of compile-fail/unsafe/global_mutable: write a mutable global.
 int global = 1;
-
-int main() safe {
-  // Unsafe. Potential data race if one thread is writing to the global
-  // and another is reading it.
+int main() {
   ++global;
-}
\ No newline at end of file
+}
```
