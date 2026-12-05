# 10a. 2.3 Inferring safeness

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | accepts |

**Result:** we accept a memory error.

Opaque user sort(it, it) with its body in an unchecked TU, called with vec1.begin(), vec2.end(); accepted. ASan link fails (no libclang_rt.asan_osx_dynamic.dylib in the snapshot); a plain run with 1000-int vectors sorts a 2024-element range spanning both heap blocks and exits 0 (var/m10b.cpp).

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
// Baxter 10: opaque user sort (no safe specifier, body elsewhere) called with mismatched iterators.
#include <vector>
void sort(std::vector<int>::iterator begin, std::vector<int>::iterator end);
void func(std::vector<int> vec1, std::vector<int> vec2) {
  sort(vec1.begin(), vec2.end());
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
