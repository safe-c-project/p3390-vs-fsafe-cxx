# 01a. 2.1 Inferring aliasing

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

f1 sorts two unrelated iterators; Baxter treats it as unsafe (sort has preconditions), and we refuse the body.

## Original

```cpp
// i and j must always alias. They must refer to the same container.
void f1(std::vector<int>::iterator i, std::vector<int>::iterator j) {
  // If i and j point into different vectors, you have real problems.
  std::sort(i, j);
}

// vec must not alias x.
void f2(std::vector<int>& vec, int& x) {
  // Resizing vec may invalidate x if x is a member of vec.
  vec.push_back(5);

  // Potential use-after-free.
  x = 6;
}

// vec may or may not alias x. It doesn't matter.
void f3(std::vector<int>& vec, const int& x) {
  vec.push_back(x);
}
```

## -fsafe-cxx version (rejects)

```cpp
// Baxter 01, f1: i and j must point into the same container.
#include <algorithm>
#include <vector>
void f1(std::vector<int>::iterator i, std::vector<int>::iterator j) {
  std::sort(i, j);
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
2 errors generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,19 +1,6 @@
-// i and j must always alias. They must refer to the same container.
+// Baxter 01, f1: i and j must point into the same container.
+#include <algorithm>
+#include <vector>
 void f1(std::vector<int>::iterator i, std::vector<int>::iterator j) {
-  // If i and j point into different vectors, you have real problems.
   std::sort(i, j);
 }
-
-// vec must not alias x.
-void f2(std::vector<int>& vec, int& x) {
-  // Resizing vec may invalidate x if x is a member of vec.
-  vec.push_back(5);
-
-  // Potential use-after-free.
-  x = 6;
-}
-
-// vec may or may not alias x. It doesn't matter.
-void f3(std::vector<int>& vec, const int& x) {
-  vec.push_back(x);
-}
\ No newline at end of file
```
