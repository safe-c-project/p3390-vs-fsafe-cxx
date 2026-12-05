# 04. 1.5.2 Type safety

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 1.5.2 Type safety.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | rejects |

**Result:** no -fsafe-cxx form.

std2::optional is a choice type whose payload can only be reached through match. The closest C++ uses std::optional, where hardened libc++ traps on a bad *o at run time instead of the compiler ruling it out; we refuse the file because std::expected (needed for ok_or) is not on our library list yet, and the optional-only part is accepted.

**What Circle can say that -fsafe-cxx cannot:** A sum type whose payload can be read only through an exhaustive match, so reading the wrong state is a compile error rather than a run-time trap.

## Circle (from the proposal)

```cpp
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
};
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 04: std2::optional as a choice type with ok_or, expect, unwrap.
// Closest C++: free functions over std::optional; hardened libc++ traps on a bad *o at run time.
#include <cstdio>
#include <cstdlib>
#include <expected>
#include <optional>
#include <string>
#include <utility>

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
  std::optional<std::string> some = std::string("hi");
  std::optional<std::string> none;
  std::expected<std::string, int> r = ok_or(none, 7);
  std::printf("%s %d\n", unwrap(some).c_str(), r.error());
}
```

Compiler output:

```text
ours.cpp:28:35: error: std::expected is not allowed in Safe C++; it is not on the Safe C++ library list yet
   28 |   std::expected<std::string, int> r = ok_or(none, 7);
      |                                   ^
ours.cpp:29:48: error: 'error' is not allowed in Safe C++; it is not on the Safe C++ library list yet; use a listed alternative, or call it from a file that is not Safe C++
   29 |   std::printf("%s %d\n", unwrap(some).c_str(), r.error());
      |                                                ^
ours.cpp:10:49: error: std::expected is not allowed in Safe C++; it is not on the Safe C++ library list yet
   10 | template <class T, class E> std::expected<T, E> ok_or(std::optional<T> o, E e) {
      |                                                 ^
ours.cpp:28:39: note: in instantiation of function template specialization 'ok_or<std::string, int>' requested here
   28 |   std::expected<std::string, int> r = ok_or(none, 7);
      |                                       ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,28 +1,30 @@
-template<class T+>
-choice optional
-{
-  default none,
-  [[safety::unwrap]] some(T);
+// Circle 04: std2::optional as a choice type with ok_or, expect, unwrap.
+// Closest C++: free functions over std::optional; hardened libc++ traps on a bad *o at run time.
+#include <cstdio>
+#include <cstdlib>
+#include <expected>
+#include <optional>
+#include <string>
+#include <utility>
 
-  template<class E>
-  expected<T, E> ok_or(self, E e) noexcept safe {
-    return match(self) -> expected<T, E> {
-      .some(t) => .ok(rel t);
-      .none    => .err(rel e);
-    };
-  }
+template <class T, class E> std::expected<T, E> ok_or(std::optional<T> o, E e) {
+  if (o) return std::move(*o);
+  return std::unexpected(std::move(e));
+}
 
-  T expect(self, str msg) noexcept safe {
-    return match(self) -> T {
-      .some(t) => rel t;
-      .none    => panic(msg);
-    };
+template <class T> T expect(std::optional<T> o, const std::string &msg) {
+  if (!o) {
+    std::puts(msg.c_str());
+    std::abort();
   }
+  return std::move(*o);
+}
 
-  T unwrap(self) noexcept safe {
-    return match(self) -> T {
-      .some(t) => rel t;
-      .none    => panic("{} is none".format(optional~string));
-    };
-  }
-};
\ No newline at end of file
+template <class T> T unwrap(std::optional<T> o) { return expect(std::move(o), "optional is none"); }
+
+int main() {
+  std::optional<std::string> some = std::string("hi");
+  std::optional<std::string> none;
+  std::expected<std::string, int> r = ok_or(none, 7);
+  std::printf("%s %d\n", unwrap(some).c_str(), r.error());
+}
```
