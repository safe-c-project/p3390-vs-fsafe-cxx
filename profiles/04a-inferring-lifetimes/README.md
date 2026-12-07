# 04a. 2.2 Inferring lifetimes

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** expressed differently, same verdict.

f4 marked static: the compiler infers from its body that the result borrows only map, so no annotation is needed (#54). Left external (ours-external.cpp) it still needs [[clang::lifetimebound]] on map, because callers in other files cannot see the body.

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

## Variant ours-external.cpp (rejects)

```cpp
// Baxter 04, f4: result bound only to map, not key.
#include <map>
const int& f4(std::map<int, int>& map, const int& key) {
  return map[key];
}
```

Compiler output:

```text
ours-external.cpp:3:38: error: parameter in intra-TU function should be marked [[clang::lifetimebound]] [-Werror,-Wlifetime-safety-intra-tu-suggestions]
    3 | const int& f4(std::map<int, int>& map, const int& key) {
      |               ~~~~~~~~~~~~~~~~~~~~~~~^
      |                                       [[clang::lifetimebound]]
ours-external.cpp:4:10: note: param returned here
    4 |   return map[key];
      |          ^~~~~~~~
ours-external.cpp:3:12: note: or make the function static (or put it in an anonymous namespace); Safe C++ then takes what its result borrows from its body
    3 | const int& f4(std::map<int, int>& map, const int& key) {
      |            ^
1 error generated.
```

## -fsafe-cxx version (accepts)

```cpp
// Baxter 04, f4: result bound only to map, not key.
#include <map>
static const int& f4(std::map<int, int>& map, const int& key) {
  return map[key];
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,19 +1,5 @@
-// The returned reference is only constrained by the lifetime of the map
-// parameter.
-// It is not constrained by the lifetime of the key parameter.
-const int& f4(std::map<int, int>& map, const int& key) {
+// Baxter 04, f4: result bound only to map, not key.
+#include <map>
+static const int& f4(std::map<int, int>& map, const int& key) {
   return map[key];
 }
-
-// The returned reference is constrained by the lifetime of both x and y
-// parameters.
-const int& f5(const int& x, const int& y) {
-  return std::min(x, y);
-}
-
-// The returned reference is not constrained by the lifetime of any
-// reference parameter.
-const int& f6(const int& key) {
-  static std::map<int, int> map;
-  return map[key];
-}
\ No newline at end of file
```
