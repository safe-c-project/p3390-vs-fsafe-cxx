# 21. 2.1.4 unsafe subscripts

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

std2::vector gets an unchecked operator[] overload selected by a no_runtime_check tag. C++23 multi-argument operator[] expresses the same overload set; the unchecked overload is __unsafe, and unlike Circle the caller writes no unsafe token, only the tag.

## Original

```cpp
template<class T+>
class vector
{
  value_type^ operator[](self^, size_type i) noexcept safe {
    if (i >= self.size()) panic_bounds("vector subscript is out-of-bounds");
    unsafe { return ^self.data()[i]; }
  }
  value_type^ operator[](self^, size_type i, no_runtime_check) noexcept {
    return ^self.data()[i];
  }

  const value_type^ operator[](const self^, size_type i) noexcept safe {
    if (i >= self.size()) panic_bounds("vector subscript is out-of-bounds");
    unsafe { return ^self.data()[i]; }
  }
  const value_type^ operator[](const self^, size_type i, no_runtime_check) noexcept {
    return ^self.data()[i];
  }
  ...
};
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 21: vector has a checked operator[] and an unchecked overload tagged no_runtime_check.
// C++23 allows a multi-argument operator[]; the unchecked overload is an __unsafe function.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

struct no_runtime_check {};

template <class T> class vector {
  std::vector<T> v_{};

public:
  void push_back(T t) { v_.push_back(std::move(t)); }
  std::size_t size() const { return v_.size(); }

  __unsafe T &operator[](std::size_t i) [[clang::lifetimebound]] {
    if (i >= size()) {
      std::puts("vector subscript is out-of-bounds");
      std::abort();
    }
    return v_.data()[i];
  }
  __unsafe T &operator[](std::size_t i, no_runtime_check) [[clang::lifetimebound]] { return v_.data()[i]; }

  __unsafe const T &operator[](std::size_t i) const [[clang::lifetimebound]] {
    if (i >= size()) {
      std::puts("vector subscript is out-of-bounds");
      std::abort();
    }
    return v_.data()[i];
  }
  __unsafe const T &operator[](std::size_t i, no_runtime_check) const [[clang::lifetimebound]] {
    return v_.data()[i];
  }
};

int main() {
  vector<int> v;
  v.push_back(1);
  v.push_back(2);
  v[0] += v[1, no_runtime_check{}];
  std::printf("%d\n", v[0]);
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,20 +1,49 @@
-template<class T+>
-class vector
-{
-  value_type^ operator[](self^, size_type i) noexcept safe {
-    if (i >= self.size()) panic_bounds("vector subscript is out-of-bounds");
-    unsafe { return ^self.data()[i]; }
+// Circle 21: vector has a checked operator[] and an unchecked overload tagged no_runtime_check.
+// C++23 allows a multi-argument operator[]; the unchecked overload is an __unsafe function.
+#include <cstddef>
+#include <cstdio>
+#include <cstdlib>
+#include <utility>
+#include <vector>
+
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
+
+struct no_runtime_check {};
+
+template <class T> class vector {
+  std::vector<T> v_{};
+
+public:
+  void push_back(T t) { v_.push_back(std::move(t)); }
+  std::size_t size() const { return v_.size(); }
+
+  __unsafe T &operator[](std::size_t i) [[clang::lifetimebound]] {
+    if (i >= size()) {
+      std::puts("vector subscript is out-of-bounds");
+      std::abort();
+    }
+    return v_.data()[i];
   }
-  value_type^ operator[](self^, size_type i, no_runtime_check) noexcept {
-    return ^self.data()[i];
-  }
+  __unsafe T &operator[](std::size_t i, no_runtime_check) [[clang::lifetimebound]] { return v_.data()[i]; }
 
-  const value_type^ operator[](const self^, size_type i) noexcept safe {
-    if (i >= self.size()) panic_bounds("vector subscript is out-of-bounds");
-    unsafe { return ^self.data()[i]; }
+  __unsafe const T &operator[](std::size_t i) const [[clang::lifetimebound]] {
+    if (i >= size()) {
+      std::puts("vector subscript is out-of-bounds");
+      std::abort();
+    }
+    return v_.data()[i];
   }
-  const value_type^ operator[](const self^, size_type i, no_runtime_check) noexcept {
-    return ^self.data()[i];
+  __unsafe const T &operator[](std::size_t i, no_runtime_check) const [[clang::lifetimebound]] {
+    return v_.data()[i];
   }
-  ...
-};
\ No newline at end of file
+};
+
+int main() {
+  vector<int> v;
+  v.push_back(1);
+  v.push_back(2);
+  v[0] += v[1, no_runtime_check{}];
+  std::printf("%d\n", v[0]);
+}
```
