# 32. 2.2.3 Initializer lists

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

std2::initializer_list borrows its backing store through lifetime /a, owns and destroys unconsumed elements, and hands them out by relocation. In C++ the class takes the same lifetime parameter ([[clang::lifetime_params(a)]] on the class, [[clang::lifetime(a)]] on a span field, [[clang::lifetimes(a = data)]] on the constructor) and moves elements out by index. It is accepted, and a list that outlives its store (ours-outlives-store.cpp) is refused.

**What Circle can say that -fsafe-cxx cannot:** Ownership of the unconsumed elements: the backing store still owns and destroys them, and taken elements are moved, not relocated.

## Original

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

## Variant ours-outlives-store.cpp (rejects)

```cpp
// Circle 32: std2::initializer_list borrows the backing store (lifetime /a), owns and destroys
// unconsumed elements, and hands them out by relocation. C++: the same lifetime parameter on the
// class, a span over the store, and elements moved out (the store keeps ownership).
#include <array>
#include <cstddef>
#include <cstdio>
#include <optional>
#include <span>
#include <utility>
template <class T> class [[clang::lifetime_params(a)]] initializer_list {
  [[clang::lifetime(a)]] std::span<T> data_;
  std::size_t cur_ = 0;

public:
  [[clang::lifetimes(a = data)]] explicit initializer_list(std::span<T> data) noexcept : data_(data) {}

  std::optional<T> next() noexcept {
    if (cur_ == data_.size()) return std::nullopt;
    return std::optional<T>(std::move(data_[cur_++]));
  }

  std::size_t size() const noexcept { return data_.size() - cur_; }
};

// The list outlives its backing store.
initializer_list<int> leak() {
  std::array<int, 3> store{1, 2, 3};
  return initializer_list<int>{std::span<int>(store)};
}

int main() { leak().next(); }
```

Compiler output:

```text
ours-outlives-store.cpp:28:47: warning: address of stack memory associated with local variable 'store' returned [-Wreturn-stack-address]
   28 |   return initializer_list<int>{std::span<int>(store)};
      |                                               ^~~~~
ours-outlives-store.cpp:28:47: error: stack memory associated with local variable 'store' is returned [-Werror,-Wlifetime-safety-return-stack-addr]
   28 |   return initializer_list<int>{std::span<int>(store)};
      |                                               ^~~~~
ours-outlives-store.cpp:28:10: note: returned here
   28 |   return initializer_list<int>{std::span<int>(store)};
      |          ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
1 warning and 1 error generated.
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 32: std2::initializer_list borrows the backing store (lifetime /a), owns and destroys
// unconsumed elements, and hands them out by relocation. C++: the same lifetime parameter on the
// class, a span over the store, and elements moved out (the store keeps ownership).
#include <array>
#include <cstddef>
#include <cstdio>
#include <optional>
#include <span>
#include <utility>
template <class T> class [[clang::lifetime_params(a)]] initializer_list {
  [[clang::lifetime(a)]] std::span<T> data_;
  std::size_t cur_ = 0;

public:
  [[clang::lifetimes(a = data)]] explicit initializer_list(std::span<T> data) noexcept : data_(data) {}

  std::optional<T> next() noexcept {
    if (cur_ == data_.size()) return std::nullopt;
    return std::optional<T>(std::move(data_[cur_++]));
  }

  std::size_t size() const noexcept { return data_.size() - cur_; }
};

int main() {
  std::array<int, 3> store{1, 2, 3};
  initializer_list<int> il{std::span<int>(store)};
  while (std::optional<int> x = il.next()) std::printf("%d\n", *x);
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,48 +1,29 @@
-template<class T+>
-class initializer_list/(a) {
-  // Point to byte data on the stack.
-  T* unsafe _cur;
-  T* _end;
-  T^/a __phantom_data;
+// Circle 32: std2::initializer_list borrows the backing store (lifetime /a), owns and destroys
+// unconsumed elements, and hands them out by relocation. C++: the same lifetime parameter on the
+// class, a span over the store, and elements moved out (the store keeps ownership).
+#include <array>
+#include <cstddef>
+#include <cstdio>
+#include <optional>
+#include <span>
+#include <utility>
+template <class T> class [[clang::lifetime_params(a)]] initializer_list {
+  [[clang::lifetime(a)]] std::span<T> data_;
+  std::size_t cur_ = 0;
 
-  explicit
-  initializer_list([T; dyn]^/a data) noexcept safe :
-    _cur((*data)~as_pointer),
-    unsafe _end((*data)~as_pointer + (*data)~length) { }
-
 public:
+  [[clang::lifetimes(a = data)]] explicit initializer_list(std::span<T> data) noexcept : data_(data) {}
 
-  ~initializer_list() safe requires(T~is_trivially_destructible) = default;
-
-  [[unsafe::drop_only(T)]]
-  ~initializer_list() safe requires(!T~is_trivially_destructible) {
-    std::destroy_n(_cur, _end - _cur);
+  std::optional<T> next() noexcept {
+    if (cur_ == data_.size()) return std::nullopt;
+    return std::optional<T>(std::move(data_[cur_++]));
   }
 
-  optional<T> next(self^) noexcept safe {
-    if(self->_cur != self->_end)
-      return .some(__rel_read(self->_cur++));
-    else
-      return .none;
-  }
+  std::size_t size() const noexcept { return data_.size() - cur_; }
+};
 
-  T* data(self^) noexcept safe {
-    return self->_cur;
-  }
-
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
