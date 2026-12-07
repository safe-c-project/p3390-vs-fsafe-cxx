# 09b. 2.3 Inferring safeness

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

sort(vec1.begin(), vec2.end()) is refused by the same-container range rule.

## Original

```cpp
void func(std::vector<int> vec1, std::vector<int> vec2) {
  // #1 - *Incorrectly* rejects correct call for mutable aliasing
  sort(vec1.begin(), vec1.end());

  // #2 - *Incorrectly* permits out-of-contract call.
  sort(vec1.begin(), vec2.end());
}
```

## -fsafe-cxx version (rejects)

```cpp
// Baxter 09 #2: sort with iterators from two containers (out of contract).
#include <algorithm>
#include <vector>
void func(std::vector<int> vec1, std::vector<int> vec2) {
  std::sort(vec1.begin(), vec2.end());
}
```

Compiler output:

```text
ours.cpp:5:32: error: an iterator range whose ends may come from different containers is not allowed in Safe C++; take both ends from the same container
    5 |   std::sort(vec1.begin(), vec2.end());
      |                                ^
ours.cpp:5:13: error: an iterator range that is not X.begin(), X.end() is not allowed in Safe C++; pass the whole container, or std::span(v).subspan(i, n), to a std::ranges algorithm
    5 |   std::sort(vec1.begin(), vec2.end());
      |             ^
2 errors generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,7 +1,6 @@
+// Baxter 09 #2: sort with iterators from two containers (out of contract).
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
+  std::sort(vec1.begin(), vec2.end());
+}
```
