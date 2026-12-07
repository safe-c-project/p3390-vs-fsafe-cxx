# 11. 2.3 Inferring safeness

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
| Profiles (per the paper) | accepts |

**Result:** same verdict.

std::sort(v1.end(), v2.end()) that double-frees in the paper; refused.

## Original

```cpp
#include <memory>
#include <vector>
#include <algorithm>

int main() {
  std::vector<int> v1, v2;
  v1.push_back(1);
  v2.push_back(2);
  
  // UB!
  std::sort(v1.end(), v2.end());
}
```

## -fsafe-cxx version (rejects)

```cpp
// Baxter 11: std::sort(v1.end(), v2.end()); heap corruption at run time.
#include <memory>
#include <vector>
#include <algorithm>
int main() {
  std::vector<int> v1, v2;
  v1.push_back(1);
  v2.push_back(2);
  std::sort(v1.end(), v2.end());
}
```

Compiler output:

```text
ours.cpp:9:26: error: an iterator range whose ends may come from different containers is not allowed in Safe C++; take both ends from the same container
    9 |   std::sort(v1.end(), v2.end());
      |                          ^
ours.cpp:9:13: error: an iterator range that is not X.begin(), X.end() is not allowed in Safe C++; pass the whole container, or std::span(v).subspan(i, n), to a std::ranges algorithm
    9 |   std::sort(v1.end(), v2.end());
      |             ^
2 errors generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,12 +1,10 @@
+// Baxter 11: std::sort(v1.end(), v2.end()); heap corruption at run time.
 #include <memory>
 #include <vector>
 #include <algorithm>
-
 int main() {
   std::vector<int> v1, v2;
   v1.push_back(1);
   v2.push_back(2);
-  
-  // UB!
   std::sort(v1.end(), v2.end());
-}
\ No newline at end of file
+}
```
