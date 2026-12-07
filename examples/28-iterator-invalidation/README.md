# 28. 2.2.2 Iterator invalidation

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

std2::vector::push_back grows raw storage and writes the element with __rel_write. In C++ the container is marked [[gsl::Owner]], and its methods that touch the raw T* buffer are marked __unsafe; the rest of the file, and every use of the container, is checked. It is accepted.

**What Circle can say that -fsafe-cxx cannot:** Relocation: push_back moves the element in, and the moved-from argument lives on until its scope ends.

## Original

```cpp
template<class T+>
class vector {
  void push_back(self^, T t) safe {
    if (self.capacity() == self.size()) { self.grow(); }

    __rel_write(self->p_ + self->size_, rel t);
    ++self->size_;
  }
  ...
};
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 28: std2::vector::push_back grows the buffer, then writes t into raw storage with __rel_write.
// C++: a [[gsl::Owner]] container owns a raw buffer and placement-constructs into it. Only its
// __unsafe methods may touch the raw storage; code that uses it is checked.
#include <cstddef>
#include <memory>
#include <utility>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <class T> class [[gsl::Owner]] vector {
  T *p_ = nullptr;
  std::size_t size_ = 0;
  std::size_t capacity_ = 0;

  __unsafe void grow() {
    std::size_t cap = capacity_ ? 2 * capacity_ : 4;
    T *p = std::allocator<T>().allocate(cap);
    for (std::size_t i = 0; i < size_; ++i) {
      std::construct_at(p + i, std::move(p_[i]));
      std::destroy_at(p_ + i);
    }
    if (p_) std::allocator<T>().deallocate(p_, capacity_);
    p_ = p;
    capacity_ = cap;
  }

public:
  vector() = default;
  vector(const vector &) = delete;
  vector &operator=(const vector &) = delete;
  __unsafe ~vector() {
    std::destroy_n(p_, size_);
    if (p_) std::allocator<T>().deallocate(p_, capacity_);
  }

  __unsafe void push_back(T t) {
    if (capacity_ == size_) grow();
    std::construct_at(p_ + size_, std::move(t));
    ++size_;
  }
};

int main() {
  vector<int> v;
  v.push_back(1);
}
```

Compiler output:

```text
ours.cpp:19:12: warning: temporary whose address is used as value of local variable 'p' will be destroyed at the end of the full-expression [-Wdangling]
   19 |     T *p = std::allocator<T>().allocate(cap);
      |            ^~~~~~~~~~~~~~~~~~~
ours.cpp:39:29: note: in instantiation of member function 'vector<int>::grow' requested here
   39 |     if (capacity_ == size_) grow();
      |                             ^
ours.cpp:47:5: note: in instantiation of member function 'vector<int>::push_back' requested here
   47 |   v.push_back(1);
      |     ^
1 warning generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,10 +1,48 @@
-template<class T+>
-class vector {
-  void push_back(self^, T t) safe {
-    if (self.capacity() == self.size()) { self.grow(); }
+// Circle 28: std2::vector::push_back grows the buffer, then writes t into raw storage with __rel_write.
+// C++: a [[gsl::Owner]] container owns a raw buffer and placement-constructs into it. Only its
+// __unsafe methods may touch the raw storage; code that uses it is checked.
+#include <cstddef>
+#include <memory>
+#include <utility>
 
-    __rel_write(self->p_ + self->size_, rel t);
-    ++self->size_;
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
+
+template <class T> class [[gsl::Owner]] vector {
+  T *p_ = nullptr;
+  std::size_t size_ = 0;
+  std::size_t capacity_ = 0;
+
+  __unsafe void grow() {
+    std::size_t cap = capacity_ ? 2 * capacity_ : 4;
+    T *p = std::allocator<T>().allocate(cap);
+    for (std::size_t i = 0; i < size_; ++i) {
+      std::construct_at(p + i, std::move(p_[i]));
+      std::destroy_at(p_ + i);
+    }
+    if (p_) std::allocator<T>().deallocate(p_, capacity_);
+    p_ = p;
+    capacity_ = cap;
   }
-  ...
-};
\ No newline at end of file
+
+public:
+  vector() = default;
+  vector(const vector &) = delete;
+  vector &operator=(const vector &) = delete;
+  __unsafe ~vector() {
+    std::destroy_n(p_, size_);
+    if (p_) std::allocator<T>().deallocate(p_, capacity_);
+  }
+
+  __unsafe void push_back(T t) {
+    if (capacity_ == size_) grow();
+    std::construct_at(p_ + size_, std::move(t));
+    ++size_;
+  }
+};
+
+int main() {
+  vector<int> v;
+  v.push_back(1);
+}
```
