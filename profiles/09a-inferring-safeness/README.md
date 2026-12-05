# 09a. 2.3 Inferring safeness

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

**Result:** same verdict.

sort(vec1.begin(), vec1.end()) is accepted; Profiles would refuse it for mutable aliasing.

## Original

```cpp
void func(std::vector<int> vec1, std::vector<int> vec2) {
  // #1 - *Incorrectly* rejects correct call for mutable aliasing
  sort(vec1.begin(), vec1.end());

  // #2 - *Incorrectly* permits out-of-contract call.
  sort(vec1.begin(), vec2.end());
}
```

## -fsafe-cxx version (accepts)

```cpp
// Baxter 09 #1: sort over one container (correct call).
#include <algorithm>
#include <vector>
void func(std::vector<int> vec1, std::vector<int> vec2) {
  std::sort(vec1.begin(), vec1.end());
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,7 +1,6 @@
+// Baxter 09 #1: sort over one container (correct call).
+#include <algorithm>
+#include <vector>
 void func(std::vector<int> vec1, std::vector<int> vec2) {
-  // #1 - *Incorrectly* rejects correct call for mutable aliasing
-  sort(vec1.begin(), vec1.end());
-
-  // #2 - *Incorrectly* permits out-of-contract call.
-  sort(vec1.begin(), vec2.end());
-}
\ No newline at end of file
+  std::sort(vec1.begin(), vec1.end());
+}
```
