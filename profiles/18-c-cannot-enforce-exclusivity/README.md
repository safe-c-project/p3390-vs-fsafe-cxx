# 18. 5.1 C++ cannot enforce exclusivity

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | n/a | accepts |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** expressed differently, same verdict.

Circle mut x syntax; the C++ form is identical to 17.

## Original

```cpp
#feature on safety

int main() safe {
  int x = 1;
  int^ ref = mut x;  // Ok. Can bind mutable references in mutable context.
}
```

## -fsafe-cxx version (accepts)

```cpp
// Baxter 18: same binding with "mut x"; Circle accepts. The plain C++ form is identical to 17.
int main() {
  int x = 1;
  int& ref = x;
  (void)ref;
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,6 +1,6 @@
-#feature on safety
-
-int main() safe {
+// Baxter 18: same binding with "mut x"; Circle accepts. The plain C++ form is identical to 17.
+int main() {
   int x = 1;
-  int^ ref = mut x;  // Ok. Can bind mutable references in mutable context.
-}
\ No newline at end of file
+  int& ref = x;
+  (void)ref;
+}
```
