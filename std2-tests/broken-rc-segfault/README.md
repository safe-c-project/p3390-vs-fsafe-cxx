# broken/rc_segfault. broken

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** we reject safe code.

Known Circle failure; intended verdict accepts: a refcounted holder of a borrow outlives the borrowed local but is only dropped (drop_only). rc ported as shared_ptr (atomicity irrelevant). We refuse classes holding borrows: false positive by design.

**Accepted rewrite:** [ours-rewrite.cpp](ours-rewrite.cpp). the shared holder owns a copy of the int instead of a std::reference_wrapper to the local; the program has the same output but no longer holds a borrow past the local's scope, so it stops testing drop_only. Safe Rust, on the original shape: accepts.

## Original

```cpp
#feature on safety

#include <new>

template<class T+>
class manually_drop
{
  T t_;

public:
  explicit manually_drop(T t) noexcept safe;
  ~manually_drop() = trivial;

  void destroy(self^) noexcept;
  T const^ get(self const^) noexcept safe;
};

template<class T+>
struct rc_inner
{
  manually_drop<T> data_;
  std::size_t strong_;
  std::size_t weak_;

  explicit
  rc_inner(T data) noexcept safe;
};

template<class T+>
class [[unsafe::send(false)]] rc
{
  rc_inner<T>* unsafe p_;

public:

  explicit
  rc(T t) safe
    : p_(new(std::nothrow) rc_inner<T>(rel t))
  {
  }

  rc(rc const^ rhs) safe;

  [[unsafe::drop_only(T)]] ~rc() safe;

  T const^ operator*(self const^) noexcept safe {
    return *self->p_->data_.get();
  }
};

template<class T, class U>
void assert_eq(const T^ t, const U^ u) safe
{
  if (*t != *u) throw "unequal values";
}

void drop_only() safe
{
  {
    rc<int^> p;

    {
      int x = 1234;
      p = rc<int^>(^x);
      assert_eq(**p, 1234);
    }
  }
}

int main() safe
{
  drop_only();
}
```

## Variant ours-rewrite.cpp (accepts)

```cpp
// Port of broken/rc_segfault, rewritten: the shared holder owns a copy of the int instead of
// borrowing the local, so there is no borrow left to outlive it. The program no longer exercises
// drop_only; it only shows the same observable behavior.
#include <memory>
#include <stdexcept>
void drop_only() {
  {
    std::shared_ptr<int> p;
    {
      int x = 1234;
      p = std::make_shared<int>(x);
      if (*p != 1234) throw std::runtime_error("unequal values");
    }
  }
}
int main() { drop_only(); }
```

## -fsafe-cxx version (rejects)

```cpp
// Port of broken/rc_segfault: a reference-counted holder of a mutable borrow outlives the
// borrowed local, but is only dropped after that (drop_only). rc -> std::shared_ptr; atomicity
// plays no part in this test.
#include <functional>
#include <memory>
#include <stdexcept>
void drop_only() {
  {
    std::shared_ptr<std::reference_wrapper<int>> p;
    {
      int x = 1234;
      p = std::make_shared<std::reference_wrapper<int>>(x);
      if (p->get() != 1234) throw std::runtime_error("unequal values");
    }
  }
}
int main() { drop_only(); }
```

Compiler output:

```text
ours.cpp:9:50: error: std::reference_wrapper is not allowed in Safe C++; it is not on the Safe C++ library list yet
    9 |     std::shared_ptr<std::reference_wrapper<int>> p;
      |                                                  ^
ours.cpp:9:50: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
ours.cpp:9:50: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
ours.cpp:12:11: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
   12 |       p = std::make_shared<std::reference_wrapper<int>>(x);
      |           ^
ours.cpp:13:11: error: 'get' is not allowed in Safe C++; it is not on the Safe C++ library list yet; use a listed alternative, or call it from a file that is not Safe C++
   13 |       if (p->get() != 1234) throw std::runtime_error("unequal values");
      |           ^
5 errors generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,73 +1,17 @@
-#feature on safety
-
-#include <new>
-
-template<class T+>
-class manually_drop
-{
-  T t_;
-
-public:
-  explicit manually_drop(T t) noexcept safe;
-  ~manually_drop() = trivial;
-
-  void destroy(self^) noexcept;
-  T const^ get(self const^) noexcept safe;
-};
-
-template<class T+>
-struct rc_inner
-{
-  manually_drop<T> data_;
-  std::size_t strong_;
-  std::size_t weak_;
-
-  explicit
-  rc_inner(T data) noexcept safe;
-};
-
-template<class T+>
-class [[unsafe::send(false)]] rc
-{
-  rc_inner<T>* unsafe p_;
-
-public:
-
-  explicit
-  rc(T t) safe
-    : p_(new(std::nothrow) rc_inner<T>(rel t))
+// Port of broken/rc_segfault: a reference-counted holder of a mutable borrow outlives the
+// borrowed local, but is only dropped after that (drop_only). rc -> std::shared_ptr; atomicity
+// plays no part in this test.
+#include <functional>
+#include <memory>
+#include <stdexcept>
+void drop_only() {
   {
-  }
-
-  rc(rc const^ rhs) safe;
-
-  [[unsafe::drop_only(T)]] ~rc() safe;
-
-  T const^ operator*(self const^) noexcept safe {
-    return *self->p_->data_.get();
-  }
-};
-
-template<class T, class U>
-void assert_eq(const T^ t, const U^ u) safe
-{
-  if (*t != *u) throw "unequal values";
-}
-
-void drop_only() safe
-{
-  {
-    rc<int^> p;
-
+    std::shared_ptr<std::reference_wrapper<int>> p;
     {
       int x = 1234;
-      p = rc<int^>(^x);
-      assert_eq(**p, 1234);
+      p = std::make_shared<std::reference_wrapper<int>>(x);
+      if (p->get() != 1234) throw std::runtime_error("unequal values");
     }
   }
 }
-
-int main() safe
-{
-  drop_only();
-}
+int main() { drop_only(); }
```
