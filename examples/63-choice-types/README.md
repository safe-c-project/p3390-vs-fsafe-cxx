# 63. 2.5 Choice types

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.5 Choice types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | rejects |

**Result:** no -fsafe-cxx form.

std2::expected and std2::optional are choice types whose member functions match on self. The closest C++ uses std::expected and std::optional with free functions; we refuse it because std::expected is not on our library list yet.

**What Circle can say that -fsafe-cxx cannot:** Sum types whose payload can be read only through an exhaustive match.

## Circle (from the proposal)

```cpp
template<class T+, class E+>
choice expected {
  [[safety::unwrap]] ok(T),
  err(E);

  T unwrap(self) noexcept safe {
    return match(self) -> T {
      .ok(t)  => rel t;
      .err(e) => panic("{} is err".format(expected~string));
    };
  }
};

template<class T+>
choice optional
{
  default none,
  [[safety::unwrap]] some(T);

  template<class E>
  expected<T, E> ok_or(self, E e) noexcept safe {
    return match(self) -> expected<T, E> {
      .some(t) => .ok(rel t);
      .none    => .err(rel e);
    };
  }

  T expect(self, str msg) noexcept safe {
    return match(self) -> T {
      .some(t) => rel t;
      .none    => panic(msg);
    };
  }

  T unwrap(self) noexcept safe {
    return match(self) -> T {
      .some(t) => rel t;
      .none    => panic("{} is none".format(optional~string));
    };
  }

  ...
};
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 63: std2::expected and std2::optional as choice types whose member functions match on self.
// Closest C++: std::expected and std::optional with free functions for unwrap, ok_or and expect.
#include <cstdio>
#include <cstdlib>
#include <expected>
#include <optional>
#include <string>
#include <utility>

template <class T, class E> T unwrap(std::expected<T, E> e) {
  if (!e) {
    std::puts("expected is err");
    std::abort();
  }
  return std::move(*e);
}

template <class T, class E> std::expected<T, E> ok_or(std::optional<T> o, E e) {
  if (o) return std::move(*o);
  return std::unexpected(std::move(e));
}

template <class T> T expect(std::optional<T> o, const std::string &msg) {
  if (!o) {
    std::puts(msg.c_str());
    std::abort();
  }
  return std::move(*o);
}

template <class T> T unwrap(std::optional<T> o) { return expect(std::move(o), "optional is none"); }

int main() {
  std::optional<int> some = 5;
  std::expected<int, std::string> r = ok_or(some, std::string("none"));
  std::printf("%d %d\n", unwrap(r), unwrap(some));
}
```

Compiler output:

```text
ours.cpp:35:35: error: std::expected is not allowed in Safe C++; it is not on the Safe C++ library list yet
   35 |   std::expected<int, std::string> r = ok_or(some, std::string("none"));
      |                                   ^
ours.cpp:36:33: error: 'expected' is not allowed in Safe C++; it is not on the Safe C++ library list yet; use a listed alternative, or call it from a file that is not Safe C++
   36 |   std::printf("%d %d\n", unwrap(r), unwrap(some));
      |                                 ^
ours.cpp:18:49: error: std::expected is not allowed in Safe C++; it is not on the Safe C++ library list yet
   18 | template <class T, class E> std::expected<T, E> ok_or(std::optional<T> o, E e) {
      |                                                 ^
ours.cpp:35:39: note: in instantiation of function template specialization 'ok_or<int, std::string>' requested here
   35 |   std::expected<int, std::string> r = ok_or(some, std::string("none"));
      |                                       ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,43 +1,37 @@
-template<class T+, class E+>
-choice expected {
-  [[safety::unwrap]] ok(T),
-  err(E);
+// Circle 63: std2::expected and std2::optional as choice types whose member functions match on self.
+// Closest C++: std::expected and std::optional with free functions for unwrap, ok_or and expect.
+#include <cstdio>
+#include <cstdlib>
+#include <expected>
+#include <optional>
+#include <string>
+#include <utility>
 
-  T unwrap(self) noexcept safe {
-    return match(self) -> T {
-      .ok(t)  => rel t;
-      .err(e) => panic("{} is err".format(expected~string));
-    };
+template <class T, class E> T unwrap(std::expected<T, E> e) {
+  if (!e) {
+    std::puts("expected is err");
+    std::abort();
   }
-};
+  return std::move(*e);
+}
 
-template<class T+>
-choice optional
-{
-  default none,
-  [[safety::unwrap]] some(T);
+template <class T, class E> std::expected<T, E> ok_or(std::optional<T> o, E e) {
+  if (o) return std::move(*o);
+  return std::unexpected(std::move(e));
+}
 
-  template<class E>
-  expected<T, E> ok_or(self, E e) noexcept safe {
-    return match(self) -> expected<T, E> {
-      .some(t) => .ok(rel t);
-      .none    => .err(rel e);
-    };
+template <class T> T expect(std::optional<T> o, const std::string &msg) {
+  if (!o) {
+    std::puts(msg.c_str());
+    std::abort();
   }
+  return std::move(*o);
+}
 
-  T expect(self, str msg) noexcept safe {
-    return match(self) -> T {
-      .some(t) => rel t;
-      .none    => panic(msg);
-    };
-  }
+template <class T> T unwrap(std::optional<T> o) { return expect(std::move(o), "optional is none"); }
 
-  T unwrap(self) noexcept safe {
-    return match(self) -> T {
-      .some(t) => rel t;
-      .none    => panic("{} is none".format(optional~string));
-    };
-  }
-
-  ...
-};
\ No newline at end of file
+int main() {
+  std::optional<int> some = 5;
+  std::expected<int, std::string> r = ok_or(some, std::string("none"));
+  std::printf("%d %d\n", unwrap(r), unwrap(some));
+}
```
