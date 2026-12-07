# 10b. 2.3 Inferring safeness

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | n/a | accepts |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** we accept a call Circle wants marked unsafe (no memory error).

Same opaque sort with vec1.begin(), vec1.end(); correct use, Circle wants an unsafe block, we trust the external callee.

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

## -fsafe-cxx version (accepts)

```cpp
// Baxter 10: opaque user sort called with vec1.begin(), vec1.end(); Circle needs an unsafe block for this.
#include <vector>
void sort(std::vector<int>::iterator begin, std::vector<int>::iterator end);
void func(std::vector<int> vec1, std::vector<int> vec2) {
  sort(vec1.begin(), vec1.end());
}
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
-  sort(vec1.begin(), vec2.end());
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
+// Baxter 10: opaque user sort called with vec1.begin(), vec1.end(); Circle needs an unsafe block for this.
+#include <vector>
+void sort(std::vector<int>::iterator begin, std::vector<int>::iterator end);
+void func(std::vector<int> vec1, std::vector<int> vec2) {
+  sort(vec1.begin(), vec1.end());
+}
```
