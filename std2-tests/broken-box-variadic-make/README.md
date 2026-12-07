# broken/box_variadic_make. broken

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

Known Circle failure; intended verdict rejects: boxed struct holds a borrow of a local that dies, then the box is dereferenced.

## Original

```cpp
#feature on safety

#include <cstring>
#include <type_traits>
#include <cstdio>

namespace std2
{

template<class T+>
class
[[safety::niche_zero, unsafe::send(T~is_send), unsafe::sync(T~is_sync)]]
box
{
  T* unsafe p_;
  T __phantom_data;

public:
  box(T* p) noexcept
    : p_(p)
  {
  }

  explicit
  box(T t) safe : p_(new T(rel t)) { }

  [[unsafe::drop_only(T)]]
  ~box() safe {
    delete p_;
  }

  template<typename... Ts+>
  static box make(Ts... args) safe {
    unsafe { return box(new T(rel args...)); }
  }

  T^ borrow(self^) noexcept safe {
    return ^*self->p_;
  }

  T const^ borrow(self const^) noexcept safe {
    return ^*self->p_;
  }

  T^ operator*(self^) noexcept safe {
    return self.borrow();
  }

  const T^ operator*(const self^) noexcept safe {
    return self.borrow();
  }

  T^ operator->(self^) noexcept safe {
    return ^*self->p_;
  }

  const T^ operator->(self const^) noexcept safe {
    return ^*self->p_;
  }

  T* get(self const^) noexcept safe {
    return self->p_;
  }

  T* leak(self) noexcept safe {
    auto p = self.p_;
    forget(rel self);
    return p;
  }

  T into_inner(self) noexcept safe {
    unsafe { T t = __rel_read(self.p_); }
    unsafe { ::operator delete(self.p_); }
    return rel t;
  }
};

}

struct dangling/(a)
{
  int const^/a x_;

  dangling(int const^/a x) safe : x_(x) {}
};

int main()
{
  std2::box<dangling> ps;
  {
    int x = 1234;
    ps = std2::box<dangling>::make(^const x);
  }
  *ps;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of broken/box_variadic_make: a heap object holds a borrow of a local that goes out of
// scope; the box is then dereferenced.
#include <memory>
struct dangling {
  const int& x_;
  dangling(const int& x) : x_(x) {}
};
int main() {
  std::unique_ptr<dangling> ps;
  {
    int x = 1234;
    ps = std::make_unique<dangling>(x);
  }
  *ps;
}
```

Compiler output:

```text
ours.cpp:5:14: error: a field holding a raw pointer, reference or view is not allowed in Safe C++; store an owning type (std::string, std::vector, std::unique_ptr, std::shared_ptr) or an index
    5 |   const int& x_;
      |              ^
ours.cpp:14:3: warning: ignoring return value of function declared with 'nodiscard' attribute [-Wunused-result]
   14 |   *ps;
      |   ^~~
ours.cpp:9:29: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
    9 |   std::unique_ptr<dangling> ps;
      |                             ^
ours.cpp:9:29: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
ours.cpp:12:10: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
   12 |     ps = std::make_unique<dangling>(x);
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,95 +1,15 @@
-#feature on safety
-
-#include <cstring>
-#include <type_traits>
-#include <cstdio>
-
-namespace std2
-{
-
-template<class T+>
-class
-[[safety::niche_zero, unsafe::send(T~is_send), unsafe::sync(T~is_sync)]]
-box
-{
-  T* unsafe p_;
-  T __phantom_data;
-
-public:
-  box(T* p) noexcept
-    : p_(p)
-  {
-  }
-
-  explicit
-  box(T t) safe : p_(new T(rel t)) { }
-
-  [[unsafe::drop_only(T)]]
-  ~box() safe {
-    delete p_;
-  }
-
-  template<typename... Ts+>
-  static box make(Ts... args) safe {
-    unsafe { return box(new T(rel args...)); }
-  }
-
-  T^ borrow(self^) noexcept safe {
-    return ^*self->p_;
-  }
-
-  T const^ borrow(self const^) noexcept safe {
-    return ^*self->p_;
-  }
-
-  T^ operator*(self^) noexcept safe {
-    return self.borrow();
-  }
-
-  const T^ operator*(const self^) noexcept safe {
-    return self.borrow();
-  }
-
-  T^ operator->(self^) noexcept safe {
-    return ^*self->p_;
-  }
-
-  const T^ operator->(self const^) noexcept safe {
-    return ^*self->p_;
-  }
-
-  T* get(self const^) noexcept safe {
-    return self->p_;
-  }
-
-  T* leak(self) noexcept safe {
-    auto p = self.p_;
-    forget(rel self);
-    return p;
-  }
-
-  T into_inner(self) noexcept safe {
-    unsafe { T t = __rel_read(self.p_); }
-    unsafe { ::operator delete(self.p_); }
-    return rel t;
-  }
+// Port of broken/box_variadic_make: a heap object holds a borrow of a local that goes out of
+// scope; the box is then dereferenced.
+#include <memory>
+struct dangling {
+  const int& x_;
+  dangling(const int& x) : x_(x) {}
 };
-
-}
-
-struct dangling/(a)
-{
-  int const^/a x_;
-
-  dangling(int const^/a x) safe : x_(x) {}
-};
-
-int main()
-{
-  std2::box<dangling> ps;
+int main() {
+  std::unique_ptr<dangling> ps;
   {
     int x = 1234;
-    ps = std2::box<dangling>::make(^const x);
+    ps = std::make_unique<dangling>(x);
   }
   *ps;
 }
```
