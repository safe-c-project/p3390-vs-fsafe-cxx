# 39. 2.2.8 Lifetime parameters

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.8 Lifetime parameters.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | rejects |

**Result:** no -fsafe-cxx form.

f1/(a, b) takes two borrows with independent lifetimes, both on a declaration and on a function type. Our default for reference parameters already gives each its own lifetime, so f1 called by name is fine, but a call through the F1 function pointer is refused because our function types carry no lifetimes.

**What Circle can say that -fsafe-cxx cannot:** A function type whose borrow parameters carry lifetimes, so the function can be called through a pointer.

## Circle (from the proposal)

```cpp
// A function type declarator.
using F1 = void/(a, b)(int^/a, int^/b) safe;

// A function declaration with the same type
void f1/(a, b)(int^/a, int^/b) safe;
```

## -fsafe-cxx version (rejects)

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

Compiler output:

```text
ours.cpp:15:3: error: a call through a function pointer that passes or returns a borrow is not allowed in Safe C++; call the function by name, or pass a lambda to a template
   15 |   fp(x, y);
      |   ^
1 error generated.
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
