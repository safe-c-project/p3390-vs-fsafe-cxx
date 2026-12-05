# 04b. 2.2 Inferring lifetimes

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

**Result:** same verdict.

f5 returns std::min(x, y); accepted with its lifetime inferred from both params.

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

## -fsafe-cxx version (accepts)

```cpp
// Baxter 04, f5: result bound to both x and y.
#include <algorithm>
const int& f5(const int& x, const int& y) {
  return std::min(x, y);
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
-  return map[key];
-}
-
-// The returned reference is constrained by the lifetime of both x and y
-// parameters.
+// Baxter 04, f5: result bound to both x and y.
+#include <algorithm>
 const int& f5(const int& x, const int& y) {
   return std::min(x, y);
 }
-
-// The returned reference is not constrained by the lifetime of any
-// reference parameter.
-const int& f6(const int& key) {
-  static std::map<int, int> map;
-  return map[key];
-}
\ No newline at end of file
```
