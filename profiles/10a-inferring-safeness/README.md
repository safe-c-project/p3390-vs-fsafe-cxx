# 10a. 2.3 Inferring safeness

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

Opaque user sort(it, it) with its body in an unchecked file, called with vec1.begin(), vec2.end(). Two iterators of one type in a row, passed to any function, must come from one container, so the call is rejected without seeing the body.

## Original

```cpp
// No safe-specifier means unsafe.
void sort(vector<int>::iterator begin, vector<int>::iterator end);

// A safe-specifier means it can only call safe functions.
void func(vector<int> vec1, vector<int> vec2) safe {
  // Ill-formed: sort is an unsafe function.
  // Averts potential undefined behavior.
  sort(vec1.begin(), vec2.end());

  unsafe {
    // Well-formed: call unsafe function from unsafe context.
    // Safety proof:
    // sort requires both iterators point into the same container.
    // Here, they both point into vec1.
    sort(vec1.begin(), vec1.end());
  }
}
```

## -fsafe-cxx version (rejects)

```cpp
// Baxter 10: opaque user sort (no safe specifier, body elsewhere) called with mismatched iterators.
#include <vector>
void sort(std::vector<int>::iterator begin, std::vector<int>::iterator end);
void func(std::vector<int> vec1, std::vector<int> vec2) {
  sort(vec1.begin(), vec2.end());
}
```

Compiler output:

```text
ours.cpp:5:27: error: an iterator range whose ends may come from different containers is not allowed in Safe C++; take both ends from the same container
    5 |   sort(vec1.begin(), vec2.end());
      |                           ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,17 +1,6 @@
-// No safe-specifier means unsafe.
-void sort(vector<int>::iterator begin, vector<int>::iterator end);
-
-// A safe-specifier means it can only call safe functions.
-void func(vector<int> vec1, vector<int> vec2) safe {
-  // Ill-formed: sort is an unsafe function.
-  // Averts potential undefined behavior.
+// Baxter 10: opaque user sort (no safe specifier, body elsewhere) called with mismatched iterators.
+#include <vector>
+void sort(std::vector<int>::iterator begin, std::vector<int>::iterator end);
+void func(std::vector<int> vec1, std::vector<int> vec2) {
   sort(vec1.begin(), vec2.end());
-
-  unsafe {
-    // Well-formed: call unsafe function from unsafe context.
-    // Safety proof:
-    // sort requires both iterators point into the same container.
-    // Here, they both point into vec1.
-    sort(vec1.begin(), vec1.end());
-  }
-}
\ No newline at end of file
+}
```
