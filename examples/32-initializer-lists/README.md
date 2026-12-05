# 32. 2.2.3 Initializer lists

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.3 Initializer lists.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | rejects |

**Result:** no -fsafe-cxx form.

std2::initializer_list borrows its backing store through lifetime /a, owns and destroys unconsumed elements, and hands them out by relocation. The closest C++ class needs raw pointer fields, which are refused, and a temporary of it is refused as a class that holds a borrow.

**What Circle can say that -fsafe-cxx cannot:** A type that both borrows storage (with a lifetime) and owns the elements in it.

## Circle (from the proposal)

```cpp
template<class T+>
class initializer_list/(a) {
  // Point to byte data on the stack.
  T* unsafe _cur;
  T* _end;
  T^/a __phantom_data;

  explicit
  initializer_list([T; dyn]^/a data) noexcept safe :
    _cur((*data)~as_pointer),
    unsafe _end((*data)~as_pointer + (*data)~length) { }

public:

  ~initializer_list() safe requires(T~is_trivially_destructible) = default;

  [[unsafe::drop_only(T)]]
  ~initializer_list() safe requires(!T~is_trivially_destructible) {
    std::destroy_n(_cur, _end - _cur);
  }

  optional<T> next(self^) noexcept safe {
    if(self->_cur != self->_end)
      return .some(__rel_read(self->_cur++));
    else
      return .none;
  }

  T* data(self^) noexcept safe {
    return self->_cur;
  }

  const T* data(const self^) noexcept safe {
    return self->_cur;
  }

  std::size_t size(const self^) noexcept safe {
    return (std::size_t)(self->_end - self->_cur);
  }

  // Unsafe call to advance. Use this after relocating data out of
  // data().
  void advance(self^, std::size_t size) noexcept {
    self->_cur += static_cast<std::ptrdiff_t>(size);
  }

  ...
};
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 32: std2::initializer_list borrows the backing store (lifetime /a), owns and destroys
// unconsumed elements, and hands them out by relocation. Closest C++: the same class with raw pointers.
#include <array>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <optional>
#include <span>
#include <utility>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <class T> class initializer_list {
  // Point to the backing store on the stack.
  T *_cur = nullptr;
  T *_end = nullptr;

public:
  __unsafe explicit initializer_list(std::span<T> data) noexcept
      : _cur(data.data()), _end(data.data() + data.size()) {}

  __unsafe ~initializer_list() { std::destroy(_cur, _end); }

  __unsafe std::optional<T> next() noexcept {
    if (_cur != _end) return std::optional<T>(std::move(*_cur++));
    return std::nullopt;
  }

  std::size_t size() const noexcept { return static_cast<std::size_t>(_end - _cur); }

  // Unchecked: use after moving data out of data().
  __unsafe void advance(std::size_t size) noexcept { _cur += static_cast<std::ptrdiff_t>(size); }
};

int main() {
  std::array<int, 3> store{1, 2, 3};
  initializer_list<int> il{std::span<int>(store)};
  while (std::optional<int> x = il.next()) std::printf("%d\n", *x);
}
```

Compiler output:

```text
ours.cpp:17:6: error: a field holding a raw pointer, reference or view is not allowed in Safe C++; store an owning type (std::string, std::vector, std::unique_ptr, std::shared_ptr) or an index
   17 |   T *_cur = nullptr;
      |      ^
ours.cpp:39:25: note: in instantiation of template class 'initializer_list<int>' requested here
   39 |   initializer_list<int> il{std::span<int>(store)};
      |                         ^
ours.cpp:18:6: error: a field holding a raw pointer, reference or view is not allowed in Safe C++; store an owning type (std::string, std::vector, std::unique_ptr, std::shared_ptr) or an index
   18 |   T *_end = nullptr;
      |      ^
ours.cpp:39:25: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
   39 |   initializer_list<int> il{std::span<int>(store)};
      |                         ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,48 +1,41 @@
-template<class T+>
-class initializer_list/(a) {
-  // Point to byte data on the stack.
-  T* unsafe _cur;
-  T* _end;
-  T^/a __phantom_data;
+// Circle 32: std2::initializer_list borrows the backing store (lifetime /a), owns and destroys
+// unconsumed elements, and hands them out by relocation. Closest C++: the same class with raw pointers.
+#include <array>
+#include <cstddef>
+#include <cstdio>
+#include <memory>
+#include <optional>
+#include <span>
+#include <utility>
 
-  explicit
-  initializer_list([T; dyn]^/a data) noexcept safe :
-    _cur((*data)~as_pointer),
-    unsafe _end((*data)~as_pointer + (*data)~length) { }
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
 
+template <class T> class initializer_list {
+  // Point to the backing store on the stack.
+  T *_cur = nullptr;
+  T *_end = nullptr;
+
 public:
+  __unsafe explicit initializer_list(std::span<T> data) noexcept
+      : _cur(data.data()), _end(data.data() + data.size()) {}
 
-  ~initializer_list() safe requires(T~is_trivially_destructible) = default;
+  __unsafe ~initializer_list() { std::destroy(_cur, _end); }
 
-  [[unsafe::drop_only(T)]]
-  ~initializer_list() safe requires(!T~is_trivially_destructible) {
-    std::destroy_n(_cur, _end - _cur);
+  __unsafe std::optional<T> next() noexcept {
+    if (_cur != _end) return std::optional<T>(std::move(*_cur++));
+    return std::nullopt;
   }
 
-  optional<T> next(self^) noexcept safe {
-    if(self->_cur != self->_end)
-      return .some(__rel_read(self->_cur++));
-    else
-      return .none;
-  }
+  std::size_t size() const noexcept { return static_cast<std::size_t>(_end - _cur); }
 
-  T* data(self^) noexcept safe {
-    return self->_cur;
-  }
+  // Unchecked: use after moving data out of data().
+  __unsafe void advance(std::size_t size) noexcept { _cur += static_cast<std::ptrdiff_t>(size); }
+};
 
-  const T* data(const self^) noexcept safe {
-    return self->_cur;
-  }
-
-  std::size_t size(const self^) noexcept safe {
-    return (std::size_t)(self->_end - self->_cur);
-  }
-
-  // Unsafe call to advance. Use this after relocating data out of
-  // data().
-  void advance(self^, std::size_t size) noexcept {
-    self->_cur += static_cast<std::ptrdiff_t>(size);
-  }
-
-  ...
-};
\ No newline at end of file
+int main() {
+  std::array<int, 3> store{1, 2, 3};
+  initializer_list<int> il{std::span<int>(store)};
+  while (std::optional<int> x = il.next()) std::printf("%d\n", *x);
+}
```
