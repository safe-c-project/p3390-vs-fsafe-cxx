# 28. 2.2.2 Iterator invalidation

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.2 Iterator invalidation.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | rejects |

**Result:** no -fsafe-cxx form.

std2::vector::push_back grows raw storage and writes the element with __rel_write. The closest C++ container owns a raw T* buffer, and a field holding a raw pointer is refused, so such a container cannot be declared in a -fsafe-cxx file even with __unsafe methods.

**What Circle can say that -fsafe-cxx cannot:** A container that owns raw storage, written in checked code with unsafe internals.

## Circle (from the proposal)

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

## -fsafe-cxx version (rejects)

```cpp
// Circle 28: std2::vector::push_back grows the buffer, then writes t into raw storage with __rel_write.
// Closest C++: the container owns a raw buffer and placement-constructs into it.
#include <cstddef>
#include <memory>
#include <utility>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <class T> class vector {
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
ours.cpp:12:6: error: a field holding a raw pointer, reference or view is not allowed in Safe C++; store an owning type (std::string, std::vector, std::unique_ptr, std::shared_ptr) or an index
   12 |   T *p_ = nullptr;
      |      ^
ours.cpp:44:15: note: in instantiation of template class 'vector<int>' requested here
   44 |   vector<int> v;
      |               ^
ours.cpp:44:15: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
   44 |   vector<int> v;
      |               ^
ours.cpp:44:15: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
ours.cpp:18:12: warning: temporary whose address is used as value of local variable 'p' will be destroyed at the end of the full-expression [-Wdangling]
   18 |     T *p = std::allocator<T>().allocate(cap);
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,10 +1,46 @@
-template<class T+>
-class vector {
-  void push_back(self^, T t) safe {
-    if (self.capacity() == self.size()) { self.grow(); }
+// Circle 28: std2::vector::push_back grows the buffer, then writes t into raw storage with __rel_write.
+// Closest C++: the container owns a raw buffer and placement-constructs into it.
+#include <cstddef>
+#include <memory>
+#include <utility>
 
-    __rel_write(self->p_ + self->size_, rel t);
-    ++self->size_;
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
+
+template <class T> class vector {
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
