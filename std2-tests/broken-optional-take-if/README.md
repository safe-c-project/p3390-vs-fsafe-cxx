# broken/optional_take_if. broken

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

Known Circle failure; intended verdict accepts (take_if borrows the value for the predicate, then replaces self). We refuse the function-pointer predicate; the same take_if with a lambda is accepted and runs (exit 0). False positive.

## Original

```cpp
#feature on safety

template<class T+>
T replace/(a)(T^/a dst, T src) safe
{
  unsafe {
    T result = __rel_read(addr *dst);
    __rel_write(addr *dst, rel src);
    return result;
  }
}

template<class F, class R, class ...Args>
concept FnMut = requires(F f, Args ...args)
{
  requires safe(mut f(^args...));
};

template<class T+>
choice optional
{
  default none,
  [[safety::unwrap]] some(T);

  T unwrap(self) noexcept safe {
    return match(rel self) -> T {
      .some(t) => rel t;
      .none    => throw "invalid";
    };
  }

  template<class P>
  optional<T> take_if(self^, P p) safe
  requires FnMut<P, bool, T>
  {
    return match(*self) -> optional<T> {
      .some(^x) => return (
        // p(x) ? replace<optional<T>>(self, .none) : optional<T>::none
        match(bool{p(x)}) -> optional<T> {
          true => replace<optional<T>>(self, .none);
          _ => .none;
        }
      );
      .none => return .none;
    };
  }

  bool is_some(self const^) noexcept safe {
    return match(*self) {
      .some(_) => true;
      .none => false;
    };
  }

  bool is_none(self const^) noexcept safe {
    return !self.is_some();
  }
};

int main() safe
{
  struct C
  {
    static
    bool invoke/(a)(int^/a x) safe {
      bool b = (*x < 4321);
      return b;
    }
  };

  optional<int> opt = .some(1234);
  auto m_p = mut opt.take_if(addr C::invoke);

  if(!m_p.is_some()) throw 1234;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of broken/optional_take_if: take_if borrows the optional's value for the predicate, then
// replaces the optional when the predicate says so (if/else form of the source's inner match).
#include <optional>
#include <stdexcept>
#include <utility>
template <class T, class P>
std::optional<T> take_if(std::optional<T>& self, P p) {
  if (self) {
    T& x = *self;
    if (p(x))
      return std::exchange(self, std::optional<T>{});
    return std::nullopt;
  }
  return std::nullopt;
}
struct C {
  static bool invoke(int& x) {
    bool b = (x < 4321);
    return b;
  }
};
int main() {
  std::optional<int> opt = 1234;
  auto m_p = take_if(opt, C::invoke);
  if (!m_p.has_value()) throw std::runtime_error("1234");
}
```

Compiler output:

```text
ours.cpp:10:9: error: a call through a function pointer that passes or returns a borrow is not allowed in Safe C++; call the function by name, or pass a lambda to a template
   10 |     if (p(x))
      |         ^
ours.cpp:24:14: note: in instantiation of function template specialization 'take_if<int, bool (*)(int &)>' requested here
   24 |   auto m_p = take_if(opt, C::invoke);
      |              ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,75 +1,26 @@
-#feature on safety
-
-template<class T+>
-T replace/(a)(T^/a dst, T src) safe
-{
-  unsafe {
-    T result = __rel_read(addr *dst);
-    __rel_write(addr *dst, rel src);
-    return result;
+// Port of broken/optional_take_if: take_if borrows the optional's value for the predicate, then
+// replaces the optional when the predicate says so (if/else form of the source's inner match).
+#include <optional>
+#include <stdexcept>
+#include <utility>
+template <class T, class P>
+std::optional<T> take_if(std::optional<T>& self, P p) {
+  if (self) {
+    T& x = *self;
+    if (p(x))
+      return std::exchange(self, std::optional<T>{});
+    return std::nullopt;
   }
+  return std::nullopt;
 }
-
-template<class F, class R, class ...Args>
-concept FnMut = requires(F f, Args ...args)
-{
-  requires safe(mut f(^args...));
-};
-
-template<class T+>
-choice optional
-{
-  default none,
-  [[safety::unwrap]] some(T);
-
-  T unwrap(self) noexcept safe {
-    return match(rel self) -> T {
-      .some(t) => rel t;
-      .none    => throw "invalid";
-    };
+struct C {
+  static bool invoke(int& x) {
+    bool b = (x < 4321);
+    return b;
   }
-
-  template<class P>
-  optional<T> take_if(self^, P p) safe
-  requires FnMut<P, bool, T>
-  {
-    return match(*self) -> optional<T> {
-      .some(^x) => return (
-        // p(x) ? replace<optional<T>>(self, .none) : optional<T>::none
-        match(bool{p(x)}) -> optional<T> {
-          true => replace<optional<T>>(self, .none);
-          _ => .none;
-        }
-      );
-      .none => return .none;
-    };
-  }
-
-  bool is_some(self const^) noexcept safe {
-    return match(*self) {
-      .some(_) => true;
-      .none => false;
-    };
-  }
-
-  bool is_none(self const^) noexcept safe {
-    return !self.is_some();
-  }
 };
-
-int main() safe
-{
-  struct C
-  {
-    static
-    bool invoke/(a)(int^/a x) safe {
-      bool b = (*x < 4321);
-      return b;
-    }
-  };
-
-  optional<int> opt = .some(1234);
-  auto m_p = mut opt.take_if(addr C::invoke);
-
-  if(!m_p.is_some()) throw 1234;
+int main() {
+  std::optional<int> opt = 1234;
+  auto m_p = take_if(opt, C::invoke);
+  if (!m_p.has_value()) throw std::runtime_error("1234");
 }
```
