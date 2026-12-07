# 07. 2.3 Inferring safeness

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

Hand-written vector with raw-pointer subscript; Circle needs an unsafe block, we refuse the raw-pointer field (our escape is __unsafe, not tested since it is not plain C++).

## Original

```cpp
template<typename T>
class vector {
public:
  size_t size() const noexcept safe {
    return _len;
  }

  T& operator[](size_t index) noexcept safe {
    // Can call size() because it's a safe function.
    if(index >= size())
      panic("Out-of-bounds vector::operator[]");

    unsafe {
      // Pointer operations only allowed in unsafe context.
      // Safety proof:
      // The allocation has size() valid elements and index < size().
      return _data[index];
    }
  }

private:
  T* _data;
  size_t _len, _cap;
};
```

## -fsafe-cxx version (rejects)

```cpp
// Baxter 07: hand-written vector; raw pointer subscript after a bounds check.
// Circle allows it only inside an unsafe block; plain C++ has no such block.
#include <cstddef>
#include <cstdlib>
template <typename T>
class vector {
public:
  size_t size() const noexcept { return _len; }
  T& operator[](size_t index) noexcept {
    if (index >= size())
      std::abort();
    return _data[index];
  }
private:
  T* _data = nullptr;
  size_t _len = 0, _cap = 0;
};
int main() {
  vector<int> v;
  return v.size() ? v[0] : 0;
}
```

Compiler output:

```text
ours.cpp:15:6: error: a field holding a raw pointer, reference or view is not allowed in Safe C++; store an owning type (std::string, std::vector, std::unique_ptr, std::shared_ptr) or an index
   15 |   T* _data = nullptr;
      |      ^
ours.cpp:19:15: note: in instantiation of template class 'vector<int>' requested here
   19 |   vector<int> v;
      |               ^
ours.cpp:19:15: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
   19 |   vector<int> v;
      |               ^
ours.cpp:19:15: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
ours.cpp:12:12: error: indexing a C array or raw pointer is not allowed in Safe C++; use std::array, std::vector or std::span, whose operator[] is checked
   12 |     return _data[index];
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,24 +1,21 @@
-template<typename T>
+// Baxter 07: hand-written vector; raw pointer subscript after a bounds check.
+// Circle allows it only inside an unsafe block; plain C++ has no such block.
+#include <cstddef>
+#include <cstdlib>
+template <typename T>
 class vector {
 public:
-  size_t size() const noexcept safe {
-    return _len;
+  size_t size() const noexcept { return _len; }
+  T& operator[](size_t index) noexcept {
+    if (index >= size())
+      std::abort();
+    return _data[index];
   }
-
-  T& operator[](size_t index) noexcept safe {
-    // Can call size() because it's a safe function.
-    if(index >= size())
-      panic("Out-of-bounds vector::operator[]");
-
-    unsafe {
-      // Pointer operations only allowed in unsafe context.
-      // Safety proof:
-      // The allocation has size() valid elements and index < size().
-      return _data[index];
-    }
-  }
-
 private:
-  T* _data;
-  size_t _len, _cap;
-};
\ No newline at end of file
+  T* _data = nullptr;
+  size_t _len = 0, _cap = 0;
+};
+int main() {
+  vector<int> v;
+  return v.size() ? v[0] : 0;
+}
```
