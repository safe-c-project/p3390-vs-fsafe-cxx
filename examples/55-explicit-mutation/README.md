# 55. 2.3 Explicit mutation

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** we reject safe code.

We refuse std::cout (Circle main here is not marked safe); a style-cost false positive, and with std::puts in place of cout (ours-nocout.cpp) we accept.

**Accepted rewrite:** [ours-nocout.cpp](ours-nocout.cpp). std::puts replaces std::cout, since a global standard stream is refused. Safe Rust, on the original shape: n/a.

## Original

```cpp
#feature on safety
#include <iostream>

void f1(int^);
void f2(const int^);

void f3(int&);
void f4(const int&);

void f5(int&&);

int main() {
  int x = 1;

  // Explicit ^ for mut borrow required.
  f1(^x);
  f1(mut x);

  // Standard conversion or explicit ^const for shared borrow.
  f2(x);
  f2(^const x);

  // Explicit & for lvalue ref required.
  f3(&x);
  f3(mut x);

  // Standard conversion or explicit &const for const lvalue ref.
  f4(x);
  f4(&const x);

  // Explicit rvalue ref.
  f5(&&x);

  // Explicit & for non-const lvalue reference operands.
  &std::cout<< "Hello mutation\n";
}
```

## Variant ours-nocout.cpp (accepts)

```cpp
// Example 55: pass one local by mutable ref, const ref, and rvalue ref; then write to std::cout.
#include <cstdio>
#include <utility>

void f1(int &x) { x += 1; }
void f2(const int &x) { (void)x; }
void f3(int &x) { x += 1; }
void f4(const int &x) { (void)x; }
void f5(int &&x) { (void)x; }

int main() {
  int x = 1;

  f1(x);
  f1(x);

  f2(x);
  f2(x);

  f3(x);
  f3(x);

  f4(x);
  f4(x);

  f5(std::move(x));

  std::puts("Hello mutation");
}
```

## -fsafe-cxx version (rejects)

```cpp
// Example 55: pass one local by mutable ref, const ref, and rvalue ref; then write to std::cout.
#include <iostream>
#include <utility>

void f1(int &x) { x += 1; }
void f2(const int &x) { (void)x; }
void f3(int &x) { x += 1; }
void f4(const int &x) { (void)x; }
void f5(int &&x) { (void)x; }

int main() {
  int x = 1;

  f1(x);
  f1(x);

  f2(x);
  f2(x);

  f3(x);
  f3(x);

  f4(x);
  f4(x);

  f5(std::move(x));

  std::cout << "Hello mutation\n";
}
```

Compiler output:

```text
ours.cpp:28:3: error: a global standard stream is not allowed in Safe C++; every thread shares its formatting state unlocked; use std::println, std::printf or std::puts
   28 |   std::cout << "Hello mutation\n";
      |   ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,36 +1,29 @@
-#feature on safety
+// Example 55: pass one local by mutable ref, const ref, and rvalue ref; then write to std::cout.
 #include <iostream>
+#include <utility>
 
-void f1(int^);
-void f2(const int^);
+void f1(int &x) { x += 1; }
+void f2(const int &x) { (void)x; }
+void f3(int &x) { x += 1; }
+void f4(const int &x) { (void)x; }
+void f5(int &&x) { (void)x; }
 
-void f3(int&);
-void f4(const int&);
-
-void f5(int&&);
-
 int main() {
   int x = 1;
 
-  // Explicit ^ for mut borrow required.
-  f1(^x);
-  f1(mut x);
+  f1(x);
+  f1(x);
 
-  // Standard conversion or explicit ^const for shared borrow.
   f2(x);
-  f2(^const x);
+  f2(x);
 
-  // Explicit & for lvalue ref required.
-  f3(&x);
-  f3(mut x);
+  f3(x);
+  f3(x);
 
-  // Standard conversion or explicit &const for const lvalue ref.
   f4(x);
-  f4(&const x);
+  f4(x);
 
-  // Explicit rvalue ref.
-  f5(&&x);
+  f5(std::move(x));
 
-  // Explicit & for non-const lvalue reference operands.
-  &std::cout<< "Hello mutation\n";
-}
\ No newline at end of file
+  std::cout << "Hello mutation\n";
+}
```
