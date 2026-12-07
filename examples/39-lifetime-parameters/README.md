# 39. 2.2.8 Lifetime parameters

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | accepts |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** expressed differently, same verdict.

f1/(a, b) takes two borrows with independent lifetimes, both on a declaration and on a function type. Our default for reference parameters already gives each its own lifetime, and a call through the F1 function pointer is accepted since references to numbers may cross a function pointer. Lifetimes are still not part of our function types, so a pointer type cannot state them for class references.

**What Circle can say that -fsafe-cxx cannot:** A function type whose borrow parameters carry lifetimes, so the function can be called through a pointer.

## Original

```cpp
// A function type declarator.
using F1 = void/(a, b)(int^/a, int^/b) safe;

// A function declaration with the same type
void f1/(a, b)(int^/a, int^/b) safe;
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 39: f1/(a, b) takes two borrows with independent lifetimes. That is the default for
// reference parameters here, so no annotation is needed.
#include <cstdio>

// A function type.
using F1 = void(int &, int &);

// A function declaration with the same type.
void f1(int &a, int &b) { std::printf("%d %d\n", a, b); }

int main() {
  int x = 1;
  int y = 2;
  F1 *fp = f1;
  fp(x, y);
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,5 +1,16 @@
-// A function type declarator.
-using F1 = void/(a, b)(int^/a, int^/b) safe;
+// Circle 39: f1/(a, b) takes two borrows with independent lifetimes. That is the default for
+// reference parameters here, so no annotation is needed.
+#include <cstdio>
 
-// A function declaration with the same type
-void f1/(a, b)(int^/a, int^/b) safe;
\ No newline at end of file
+// A function type.
+using F1 = void(int &, int &);
+
+// A function declaration with the same type.
+void f1(int &a, int &b) { std::printf("%d %d\n", a, b); }
+
+int main() {
+  int x = 1;
+  int y = 2;
+  F1 *fp = f1;
+  fp(x, y);
+}
```
