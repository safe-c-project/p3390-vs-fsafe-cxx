# 66. 2.6 Interior mutability

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.6 Interior mutability.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | rejects |

**Result:** no -fsafe-cxx form.

unsafe_cell::get strips const so that types with interior mutability can be built on it. The closest C++ needs const_cast and &t_, both refused.

**What Circle can say that -fsafe-cxx cannot:** Interior mutability: changing an object through a const borrow, as the base for cell, ref_cell and mutex.

## Circle (from the proposal)

```cpp
template<class T+>
class [[unsafe::sync(false)]] unsafe_cell
{
  T t_;

public:
  unsafe_cell() = default;

  explicit
  unsafe_cell(T t) noexcept safe
    : t_(rel t) { }

  T* get(self const^) noexcept safe {
    return const_cast<T*>(addr self->t_);
  }
};
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 66: unsafe_cell::get strips const from its payload; interior-mutable types build on it.
// Closest C++: the same class with const_cast; a user's get() needs both & and const_cast.
#include <utility>

template <class T> class unsafe_cell {
  T t_{};

public:
  unsafe_cell() = default;
  explicit unsafe_cell(T t) noexcept : t_(std::move(t)) {}

  T *get() const noexcept { return const_cast<T *>(&t_); }
};

int main() {
  const unsafe_cell<int> c(1);
  *c.get() = 2;
}
```

Compiler output:

```text
ours.cpp:12:36: error: const_cast is not allowed in Safe C++; take a non-const reference in the first place
   12 |   T *get() const noexcept { return const_cast<T *>(&t_); }
      |                                    ^
ours.cpp:17:6: note: in instantiation of member function 'unsafe_cell<int>::get' requested here
   17 |   *c.get() = 2;
      |      ^
ours.cpp:12:52: error: taking the address of an object is not allowed in Safe C++; use a reference
   12 |   T *get() const noexcept { return const_cast<T *>(&t_); }
      |                                                    ^
2 errors generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,16 +1,18 @@
-template<class T+>
-class [[unsafe::sync(false)]] unsafe_cell
-{
-  T t_;
+// Circle 66: unsafe_cell::get strips const from its payload; interior-mutable types build on it.
+// Closest C++: the same class with const_cast; a user's get() needs both & and const_cast.
+#include <utility>
 
+template <class T> class unsafe_cell {
+  T t_{};
+
 public:
   unsafe_cell() = default;
+  explicit unsafe_cell(T t) noexcept : t_(std::move(t)) {}
 
-  explicit
-  unsafe_cell(T t) noexcept safe
-    : t_(rel t) { }
+  T *get() const noexcept { return const_cast<T *>(&t_); }
+};
 
-  T* get(self const^) noexcept safe {
-    return const_cast<T*>(addr self->t_);
-  }
-};
\ No newline at end of file
+int main() {
+  const unsafe_cell<int> c(1);
+  *c.get() = 2;
+}
```
