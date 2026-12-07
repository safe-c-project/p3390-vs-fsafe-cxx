# 43. 2.2.8 Lifetime parameters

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

Mutable borrow of x and shared borrow of y passed to one call; distinct objects, so no overlap.

## Original

```cpp
template<typename T>
void f/(a, b where a : b)(T^/a x, const T^/b y) { }

int main() {
  int x = 1;
  int y = 2;
  f(^x, y);
}
```

## -fsafe-cxx version (accepts)

```cpp
// Example 43: mutable borrow of x and shared borrow of y passed to one call (distinct objects).
template <typename T> void f(T &x, const T &y) { x = y; }

int main() {
  int x = 1;
  int y = 2;
  f(x, y);
  return x == 2 ? 0 : 1;
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,8 +1,9 @@
-template<typename T>
-void f/(a, b where a : b)(T^/a x, const T^/b y) { }
+// Example 43: mutable borrow of x and shared borrow of y passed to one call (distinct objects).
+template <typename T> void f(T &x, const T &y) { x = y; }
 
 int main() {
   int x = 1;
   int y = 2;
-  f(^x, y);
-}
\ No newline at end of file
+  f(x, y);
+  return x == 2 ? 0 : 1;
+}
```
