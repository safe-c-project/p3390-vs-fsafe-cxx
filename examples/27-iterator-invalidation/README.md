# 27. 2.2.2 Iterator invalidation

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

slice_iterator keeps raw pointers into a slice and yields borrows tied to it. In -fsafe-cxx the same iterator is a [[gsl::Pointer]] view class holding the std::span and an index (ours.cpp); it is accepted, and growing the vector while the iterator is live is refused (ours-invalidated.cpp). The literal port with two raw pointer fields is refused (ours-raw-pointers.cpp).

**What Circle can say that -fsafe-cxx cannot:** An iterator that stores raw pointers; ours stores the span and an index, with a bounds check on each step.

## Original

```cpp
template<class T>
class slice_iterator/(a)
{
  T* unsafe p_;
  T* end_;
  T^/a __phantom_data;

public:
  slice_iterator([T; dyn]^/a s) noexcept safe
    : p_((*s)~as_pointer), unsafe end_((*s)~as_pointer + (*s)~length) { }

  optional<T^/a> next(self^) noexcept safe {
    if (self->p_ == self->end_) { return .none; }
    return .some(^*self->p_++);
  }
};
```

## Variant ours-invalidated.cpp (rejects)

```cpp
// The same view class: growing the vector ends the iterator's borrow.
#include <cstddef>
#include <cstdio>
#include <optional>
#include <span>
#include <vector>
// A slice iterator as a view class: it holds the span and an index.
template <class T> class [[gsl::Pointer]] slice_iterator {
  std::span<T> s_;
  std::size_t i_ = 0;
public:
  explicit slice_iterator(std::span<T> s) noexcept : s_(s) {}
  bool done() const { return i_ == s_.size(); }
  T &next() { return s_[i_++]; }
};
int main() {
  std::vector<int> vec{1, 2, 3};
  slice_iterator<int> it{std::span<int>(vec)};
  while (!it.done()) std::printf("%d\n", it.next());
  vec.push_back(4);
  it.next() = 0;
}
```

Compiler output:

```text
ours-invalidated.cpp:18:41: error: 'it' points into 'vec', which a later call may move or free before 'it' is used
   18 |   slice_iterator<int> it{std::span<int>(vec)};
      |                                         ^~~
ours-invalidated.cpp:20:7: note: this call may move or free what 'vec' holds
   20 |   vec.push_back(4);
      |   ~~~~^~~~~~~~~~~~
ours-invalidated.cpp:21:3: note: 'it' is used here; keep an index instead of a reference, iterator or view, or take it again after the call
   21 |   it.next() = 0;
      |   ^~
note: 49 function bodies with errors were not checked for nullable pointers, locks or lifetimes, and may have more errors
1 error generated.
```

## Variant ours-raw-pointers.cpp (rejects)

```cpp
// Circle 27: slice_iterator keeps raw pointers into a slice and yields borrows tied to it.
// Closest C++: a view class with the same two pointer fields; next() returns nullptr at the end.
#include <cstdio>
#include <span>
#include <vector>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <class T> class [[gsl::Pointer]] slice_iterator {
  T *p_ = nullptr;
  T *end_ = nullptr;

public:
  __unsafe explicit slice_iterator(std::span<T> s [[clang::lifetimebound]]) noexcept
      : p_(s.data()), end_(s.data() + s.size()) {}

  __unsafe T *next() noexcept [[clang::lifetimebound]] {
    if (p_ == end_) return nullptr;
    return p_++;
  }
};

int main() {
  std::vector<int> vec{1, 2, 3};
  slice_iterator<int> it{std::span<int>(vec)};
  while (int *x = it.next()) std::printf("%d\n", *x);
}
```

Compiler output:

```text
ours-raw-pointers.cpp:17:12: warning: initializing pointer member 'p_' with the stack address of parameter 's' [-Wdangling-field]
   17 |       : p_(s.data()), end_(s.data() + s.size()) {}
      |            ^
ours-raw-pointers.cpp:27:23: note: in instantiation of member function 'slice_iterator<int>::slice_iterator' requested here
   27 |   slice_iterator<int> it{std::span<int>(vec)};
      |                       ^
ours-raw-pointers.cpp:12:6: note: pointer member declared here
   12 |   T *p_ = nullptr;
      |      ^
ours-raw-pointers.cpp:17:28: warning: initializing pointer member 'end_' with the stack address of parameter 's' [-Wdangling-field]
   17 |       : p_(s.data()), end_(s.data() + s.size()) {}
      |                            ^
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 27 in -fsafe-cxx: a view class holding the span and an index; next() borrows what the span borrows.
#include <cstddef>
#include <cstdio>
#include <optional>
#include <span>
#include <vector>
// A slice iterator as a view class: it holds the span and an index.
template <class T> class [[gsl::Pointer]] slice_iterator {
  std::span<T> s_;
  std::size_t i_ = 0;
public:
  explicit slice_iterator(std::span<T> s) noexcept : s_(s) {}
  bool done() const { return i_ == s_.size(); }
  T &next() { return s_[i_++]; }
};
int main() {
  std::vector<int> vec{1, 2, 3};
  slice_iterator<int> it{std::span<int>(vec)};
  while (!it.done()) std::printf("%d\n", it.next());
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,16 +1,20 @@
-template<class T>
-class slice_iterator/(a)
-{
-  T* unsafe p_;
-  T* end_;
-  T^/a __phantom_data;
-
+// Circle 27 in -fsafe-cxx: a view class holding the span and an index; next() borrows what the span borrows.
+#include <cstddef>
+#include <cstdio>
+#include <optional>
+#include <span>
+#include <vector>
+// A slice iterator as a view class: it holds the span and an index.
+template <class T> class [[gsl::Pointer]] slice_iterator {
+  std::span<T> s_;
+  std::size_t i_ = 0;
 public:
-  slice_iterator([T; dyn]^/a s) noexcept safe
-    : p_((*s)~as_pointer), unsafe end_((*s)~as_pointer + (*s)~length) { }
-
-  optional<T^/a> next(self^) noexcept safe {
-    if (self->p_ == self->end_) { return .none; }
-    return .some(^*self->p_++);
-  }
-};
\ No newline at end of file
+  explicit slice_iterator(std::span<T> s) noexcept : s_(s) {}
+  bool done() const { return i_ == s_.size(); }
+  T &next() { return s_[i_++]; }
+};
+int main() {
+  std::vector<int> vec{1, 2, 3};
+  slice_iterator<int> it{std::span<int>(vec)};
+  while (!it.done()) std::printf("%d\n", it.next());
+}
```
