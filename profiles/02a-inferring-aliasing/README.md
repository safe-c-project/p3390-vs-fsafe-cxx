# 02a. 2.1 Inferring aliasing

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

Bad call f1(vec1.begin(), vec2.end()); refused, but at f1s body (line 5), not at the call; with __unsafe f1 the bad call compiles (var/u02a.cpp).

## Original

```cpp
int main() {
  std::vector<int> vec1, vec2;

  // *Incorrectly* permits call.
  // UB, because the iterators point into different containers.
  f1(vec1.begin(), vec2.end());

  // *Incorrectly* rejects call.
  // This is the correct usage, but mutable aliasing prevents compilation.
  f1(vec1.begin(), vec1.end());

  // *Correctly* rejects call.
  f2(vec1, vec1[2]);

  // *Incorrectly* rejects call.
  f3(vec1, vec1[2]);
}
```

## -fsafe-cxx version (rejects)

```cpp
// Baxter 02, call #1: f1 with iterators into different vectors (UB).
#include <algorithm>
#include <vector>
void f1(std::vector<int>::iterator i, std::vector<int>::iterator j) {
  std::sort(i, j);
}
int main() {
  std::vector<int> vec1, vec2;
  f1(vec1.begin(), vec2.end());
}
```

Compiler output:

```text
ours.cpp:5:16: error: an iterator range whose ends may come from different containers is not allowed in Safe C++; take both ends from the same container
    5 |   std::sort(i, j);
      |                ^
ours.cpp:5:13: error: an iterator range that is not X.begin(), X.end() is not allowed in Safe C++; pass the whole container, or std::span(v).subspan(i, n), to a std::ranges algorithm
    5 |   std::sort(i, j);
      |             ^
ours.cpp:9:25: error: an iterator range whose ends may come from different containers is not allowed in Safe C++; take both ends from the same container
    9 |   f1(vec1.begin(), vec2.end());
      |                         ^
3 errors generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,17 +1,10 @@
+// Baxter 02, call #1: f1 with iterators into different vectors (UB).
+#include <algorithm>
+#include <vector>
+void f1(std::vector<int>::iterator i, std::vector<int>::iterator j) {
+  std::sort(i, j);
+}
 int main() {
   std::vector<int> vec1, vec2;
-
-  // *Incorrectly* permits call.
-  // UB, because the iterators point into different containers.
   f1(vec1.begin(), vec2.end());
-
-  // *Incorrectly* rejects call.
-  // This is the correct usage, but mutable aliasing prevents compilation.
-  f1(vec1.begin(), vec1.end());
-
-  // *Correctly* rejects call.
-  f2(vec1, vec1[2]);
-
-  // *Incorrectly* rejects call.
-  f3(vec1, vec1[2]);
-}
\ No newline at end of file
+}
```
