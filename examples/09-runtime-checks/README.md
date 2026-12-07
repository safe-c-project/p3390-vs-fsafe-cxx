# 09. 1.5.4 Runtime checks

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | accepts |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** expressed differently, same verdict.

Library code in a safe function checks the index and panics before the unchecked access. Our form is an __unsafe operator[] that does the same check and then the raw data()[i] access; the escape covers the whole function rather than one block, and calls to it need no marker.

## Original

```cpp
template<typename T+>
class vector {
public:
  const value_type^ operator[](const self^, size_type i) noexcept safe {
    if (i >= self.size()) panic_bounds("vector subscript is out-of-bounds");
    unsafe { return ^self.data()[i]; }
  }
  ...
};
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 09: a safe operator[] checks the index and panics before the unchecked access.
// Our escape is per function: the __unsafe operator[] does the check, then the raw access.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <vector>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <typename T> class vec {
  std::vector<T> v_{};

public:
  void push_back(T t) { v_.push_back(std::move(t)); }
  std::size_t size() const { return v_.size(); }
  __unsafe const T &operator[](std::size_t i) const [[clang::lifetimebound]] {
    if (i >= size()) {
      std::puts("vector subscript is out-of-bounds");
      std::abort();
    }
    return v_.data()[i];
  }
};

int main() {
  vec<int> v;
  v.push_back(1);
  v.push_back(2);
  std::printf("%d\n", v[1]);
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,9 +1,32 @@
-template<typename T+>
-class vector {
+// Circle 09: a safe operator[] checks the index and panics before the unchecked access.
+// Our escape is per function: the __unsafe operator[] does the check, then the raw access.
+#include <cstddef>
+#include <cstdio>
+#include <cstdlib>
+#include <vector>
+
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
+
+template <typename T> class vec {
+  std::vector<T> v_{};
+
 public:
-  const value_type^ operator[](const self^, size_type i) noexcept safe {
-    if (i >= self.size()) panic_bounds("vector subscript is out-of-bounds");
-    unsafe { return ^self.data()[i]; }
+  void push_back(T t) { v_.push_back(std::move(t)); }
+  std::size_t size() const { return v_.size(); }
+  __unsafe const T &operator[](std::size_t i) const [[clang::lifetimebound]] {
+    if (i >= size()) {
+      std::puts("vector subscript is out-of-bounds");
+      std::abort();
+    }
+    return v_.data()[i];
   }
-  ...
-};
\ No newline at end of file
+};
+
+int main() {
+  vec<int> v;
+  v.push_back(1);
+  v.push_back(2);
+  std::printf("%d\n", v[1]);
+}
```
