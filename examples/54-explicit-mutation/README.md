# 54. 2.3 Explicit mutation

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

Const vs non-const member overload returning a reference into a by-value parameter; overload choice differs from Circle but no memory-safety property is involved.

## Original

```cpp
struct Obj {
  const int& func() const;   // #1
        int& func();         // #2
};

void func(Obj obj) {
  // In ISO C++, calls overload #2.
  // In Safe C++, calls overload #1.
  obj.func();

  // In Safe C++, these all call overload #2.
  (&obj).func();
  obj&.func();
  mut obj.func();
}
```

## -fsafe-cxx version (accepts)

```cpp
// Example 54: const and non-const overloads of a member returning a reference; plain call on a local.
#include <utility>
struct Obj {
  int v = 0;
  const int &func() const { return v; } // #1
  int &func() { return v; }             // #2
};

int func(Obj obj) {
  int a = obj.func();      // ISO C++ picks #2
  int b = std::as_const(obj).func(); // explicitly #1
  obj.func() = 3;          // explicit mutation through #2
  return a + b + obj.func();
}

int main() { return func(Obj{}) == 3 ? 0 : 1; }
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,15 +1,16 @@
+// Example 54: const and non-const overloads of a member returning a reference; plain call on a local.
+#include <utility>
 struct Obj {
-  const int& func() const;   // #1
-        int& func();         // #2
+  int v = 0;
+  const int &func() const { return v; } // #1
+  int &func() { return v; }             // #2
 };
 
-void func(Obj obj) {
-  // In ISO C++, calls overload #2.
-  // In Safe C++, calls overload #1.
-  obj.func();
+int func(Obj obj) {
+  int a = obj.func();      // ISO C++ picks #2
+  int b = std::as_const(obj).func(); // explicitly #1
+  obj.func() = 3;          // explicit mutation through #2
+  return a + b + obj.func();
+}
 
-  // In Safe C++, these all call overload #2.
-  (&obj).func();
-  obj&.func();
-  mut obj.func();
-}
\ No newline at end of file
+int main() { return func(Obj{}) == 3 ? 0 : 1; }
```
