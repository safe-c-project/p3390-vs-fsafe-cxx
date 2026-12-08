# 04c. 2.2 Inferring lifetimes

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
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

f6 is lifetime-safe but a mutable function static is refused; our reason is races (two threads calling f6 would race), not lifetime.

**Accepted rewrite:** [ours-rewrite.cpp](ours-rewrite.cpp). the map is a parameter of f6 instead of a mutable function-local static, and f6 is static so its result is inferred from its body; there is no main in either file, so the rewrite is only compiled. Safe Rust, on the original shape: refuses.

## Original

```cpp
// The returned reference is only constrained by the lifetime of the map
// parameter.
// It is not constrained by the lifetime of the key parameter.
const int& f4(std::map<int, int>& map, const int& key) {
  return map[key];
}

// The returned reference is constrained by the lifetime of both x and y
// parameters.
const int& f5(const int& x, const int& y) {
  return std::min(x, y);
}

// The returned reference is not constrained by the lifetime of any
// reference parameter.
const int& f6(const int& key) {
  static std::map<int, int> map;
  return map[key];
}
```

## Variant ours-rewrite.cpp (accepts)

```cpp
// Baxter 04, f6, rewritten: the map is a parameter instead of a mutable function-local static.
#include <map>
static const int& f6(std::map<int, int>& map, const int& key) {
  return map[key];
}
```

## -fsafe-cxx version (rejects)

```cpp
// Baxter 04, f6: result bound to a function-local static, not to key.
#include <map>
const int& f6(const int& key) {
  static std::map<int, int> map;
  return map[key];
}
```

Compiler output:

```text
ours.cpp:4:29: error: a mutable global or static variable is not allowed in Safe C++; pass it as a parameter, or make it const
    4 |   static std::map<int, int> map;
      |                             ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,19 +1,6 @@
-// The returned reference is only constrained by the lifetime of the map
-// parameter.
-// It is not constrained by the lifetime of the key parameter.
-const int& f4(std::map<int, int>& map, const int& key) {
-  return map[key];
-}
-
-// The returned reference is constrained by the lifetime of both x and y
-// parameters.
-const int& f5(const int& x, const int& y) {
-  return std::min(x, y);
-}
-
-// The returned reference is not constrained by the lifetime of any
-// reference parameter.
+// Baxter 04, f6: result bound to a function-local static, not to key.
+#include <map>
 const int& f6(const int& key) {
   static std::map<int, int> map;
   return map[key];
-}
\ No newline at end of file
+}
```
