# 27. 2.2.2 Iterator invalidation

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.2 Iterator invalidation.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | rejects |

**Result:** no -fsafe-cxx form.

slice_iterator keeps raw begin and end pointers into a slice and yields borrows tied to it. The closest C++ view class with two pointer fields from one span is refused, and a version that holds a span and advances it is refused too (a view class may not change what it borrows).

**What Circle can say that -fsafe-cxx cannot:** A stateful iterator that advances through a borrowed slice and yields borrows tied to that slice.

## Circle (from the proposal)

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

## -fsafe-cxx version (rejects)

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
ours.cpp:17:12: warning: initializing pointer member 'p_' with the stack address of parameter 's' [-Wdangling-field]
   17 |       : p_(s.data()), end_(s.data() + s.size()) {}
      |            ^
ours.cpp:27:23: note: in instantiation of member function 'slice_iterator<int>::slice_iterator' requested here
   27 |   slice_iterator<int> it{std::span<int>(vec)};
      |                       ^
ours.cpp:12:6: note: pointer member declared here
   12 |   T *p_ = nullptr;
      |      ^
ours.cpp:17:28: warning: initializing pointer member 'end_' with the stack address of parameter 's' [-Wdangling-field]
   17 |       : p_(s.data()), end_(s.data() + s.size()) {}
      |                            ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,16 +1,29 @@
-template<class T>
-class slice_iterator/(a)
-{
-  T* unsafe p_;
-  T* end_;
-  T^/a __phantom_data;
+// Circle 27: slice_iterator keeps raw pointers into a slice and yields borrows tied to it.
+// Closest C++: a view class with the same two pointer fields; next() returns nullptr at the end.
+#include <cstdio>
+#include <span>
+#include <vector>
 
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
+
+template <class T> class [[gsl::Pointer]] slice_iterator {
+  T *p_ = nullptr;
+  T *end_ = nullptr;
+
 public:
-  slice_iterator([T; dyn]^/a s) noexcept safe
-    : p_((*s)~as_pointer), unsafe end_((*s)~as_pointer + (*s)~length) { }
+  __unsafe explicit slice_iterator(std::span<T> s [[clang::lifetimebound]]) noexcept
+      : p_(s.data()), end_(s.data() + s.size()) {}
 
-  optional<T^/a> next(self^) noexcept safe {
-    if (self->p_ == self->end_) { return .none; }
-    return .some(^*self->p_++);
+  __unsafe T *next() noexcept [[clang::lifetimebound]] {
+    if (p_ == end_) return nullptr;
+    return p_++;
   }
-};
\ No newline at end of file
+};
+
+int main() {
+  std::vector<int> vec{1, 2, 3};
+  slice_iterator<int> it{std::span<int>(vec)};
+  while (int *x = it.next()) std::printf("%d\n", *x);
+}
```
