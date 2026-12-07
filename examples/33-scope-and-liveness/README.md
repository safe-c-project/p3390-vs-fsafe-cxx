# 33. 2.2.4 Scope and liveness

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

liveness illustration with no borrows.

## Original

```cpp
void f(int);

int main() {
  int x = 1;  // x is live due to use of 1 below.
  f(x);       // not live, because 1 isn't loaded out again.

  x = 2;      // not live, because 2 isn't loaded out.

  x = 3;      // live because 3 is used below.
  f(x);       // still live, because 3 is used below.
  f(x);       // not live, because 3 isn't used again.
}
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 33: liveness illustration; ordinary code with no borrows.
void f(int) {}

int main() {
  int x = 1;
  f(x);
  x = 2;
  x = 3;
  f(x);
  f(x);
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,12 +1,11 @@
-void f(int);
+// Circle 33: liveness illustration; ordinary code with no borrows.
+void f(int) {}
 
 int main() {
-  int x = 1;  // x is live due to use of 1 below.
-  f(x);       // not live, because 1 isn't loaded out again.
-
-  x = 2;      // not live, because 2 isn't loaded out.
-
-  x = 3;      // live because 3 is used below.
-  f(x);       // still live, because 3 is used below.
-  f(x);       // not live, because 3 isn't used again.
-}
\ No newline at end of file
+  int x = 1;
+  f(x);
+  x = 2;
+  x = 3;
+  f(x);
+  f(x);
+}
```
