# optional_test. run

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | rejects |

**Result:** we reject safe code.

We reject safe code: std::expected not on the library list (optional_accessors, compiled though never called), and take_if called through a function pointer that passes a borrow (C::invoke, as in the source). False positives.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>

#include "helpers.h"

class error_code
{
  public:

  error_code() safe = default;
};

void optional_accessors() safe
{
  {
    std2::optional<int> mx = .some(-1);
    std2::expected<int, error_code> mx2 = mx.ok_or(error_code{});

    assert_eq(mx2.unwrap(), -1);
  }

  {
    std2::optional<int> mx = .some(-1);
    assert_eq(mx.expect("invalid optional used"), -1);
  }

  {
    std2::optional<int> mx = .some(-1);
    assert_eq(mx.unwrap(), -1);
  }

  {
    std2::vector<int> xs{1, 2, 3, 4};
    std2::optional<std2::vector<int>> mp = .some(rel xs);

    std2::vector<int> ys{4, 3, 2, 1, 1, 2, 3, 4};
    mp = .some(rel ys);

    assert_eq((mp rel.unwrap()).size(), 8u);
  }

  {
    std2::optional<std2::box<int>> mp = .some(std2::box<int>{1234});
    mp = .some(std2::box<int>{4321});

    assert_eq(*(mp rel.unwrap()), 4321);
  }
}

void take() safe
{
  {
    std2::optional<std2::box<int>> opt = .some(std2::box{1234});
    auto m_p = mut opt.take();

    assert_true(m_p.is_some());
    assert_true(!m_p.is_none());

    assert_true(opt.is_none());
    assert_true(!opt.is_some());
  }

  {
    std2::optional<std2::box<int>> opt = .none;
    auto m_p = mut opt.take();

    assert_true(m_p.is_none());
    assert_true(!m_p.is_some());

    assert_true(opt.is_none());
    assert_true(!opt.is_some());
  }

  struct C
  {
    static
    bool invoke/(a)(int^/a x) safe {
      bool b = (*x < 4321);
      return b;
    }
  };

  {
    std2::optional<int> opt = .some(1234);
    auto m_p = mut opt.take_if(addr C::invoke);

    assert_true(m_p.is_some());
    assert_true(!m_p.is_none());

    assert_true(opt.is_none());
    assert_true(!opt.is_some());
  }

  {
    std2::optional<int> opt = .some(43211234);
    auto m_p = mut opt.take_if(addr C::invoke);

    assert_true(!m_p.is_some());
    assert_true(m_p.is_none());

    assert_true(!opt.is_none());
    assert_true(opt.is_some());
  }

  {
    std2::optional<int> opt = .none;
    auto m_p = mut opt.take_if(addr C::invoke);

    assert_true(!m_p.is_some());
    assert_true(m_p.is_none());

    assert_true(opt.is_none());
    assert_true(!opt.is_some());
  }
}

int main() safe
{
  // optional_accessors();
  take();
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of optional_test: std2::optional -> std::optional, ok_or -> a hand-built std::expected,
// expect/unwrap -> value(), take -> std::exchange with nullopt, take_if -> a free function (std
// has no take_if; same body as broken/optional_take_if), box -> std::unique_ptr.
#include <expected>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>
template <class T, class U>
void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
void assert_true(bool b) { if (!b) throw std::runtime_error("failed boolean assertion"); }
class error_code {
public:
  error_code() = default;
};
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
void optional_accessors() {
  {
    std::optional<int> mx = -1;
    std::expected<int, error_code> mx2 =
        mx ? std::expected<int, error_code>(*mx) : std::unexpected(error_code{});
    assert_eq(mx2.value(), -1);
  }
  {
    std::optional<int> mx = -1;
    assert_eq(mx.value(), -1);
  }
  {
    std::vector<int> xs{1, 2, 3, 4};
    std::optional<std::vector<int>> mp = std::move(xs);
    std::vector<int> ys{4, 3, 2, 1, 1, 2, 3, 4};
    mp = std::move(ys);
    assert_eq(std::move(mp).value().size(), 8u);
  }
  {
    std::optional<std::unique_ptr<int>> mp = std::make_unique<int>(1234);
    mp = std::make_unique<int>(4321);
    assert_eq(*std::move(mp).value(), 4321);
  }
}
void take() {
  {
    std::optional<std::unique_ptr<int>> opt = std::make_unique<int>(1234);
    auto m_p = std::exchange(opt, std::nullopt);
    assert_true(m_p.has_value());
    assert_true(!opt.has_value());
  }
  {
    std::optional<std::unique_ptr<int>> opt = std::nullopt;
    auto m_p = std::exchange(opt, std::nullopt);
    assert_true(!m_p.has_value());
    assert_true(!opt.has_value());
  }
  struct C {
    static bool invoke(int& x) {
      bool b = (x < 4321);
      return b;
    }
  };
  {
    std::optional<int> opt = 1234;
    auto m_p = take_if(opt, C::invoke);
    assert_true(m_p.has_value());
    assert_true(!opt.has_value());
  }
  {
    std::optional<int> opt = 43211234;
    auto m_p = take_if(opt, C::invoke);
    assert_true(!m_p.has_value());
    assert_true(opt.has_value());
  }
  {
    std::optional<int> opt = std::nullopt;
    auto m_p = take_if(opt, C::invoke);
    assert_true(!m_p.has_value());
    assert_true(!opt.has_value());
  }
}
int main() {
  // optional_accessors(); is commented out in the source too.
  take();
}
```

Compiler output:

```text
ours.cpp:30:36: error: std::expected is not allowed in Safe C++; it is not on the Safe C++ library list yet
   30 |     std::expected<int, error_code> mx2 =
      |                                    ^
ours.cpp:31:14: error: 'expected' is not allowed in Safe C++; it is not on the Safe C++ library list yet; use a listed alternative, or call it from a file that is not Safe C++
   31 |         mx ? std::expected<int, error_code>(*mx) : std::unexpected(error_code{});
      |              ^
ours.cpp:31:52: error: 'expected' is not allowed in Safe C++; it is not on the Safe C++ library list yet; use a listed alternative, or call it from a file that is not Safe C++
   31 |         mx ? std::expected<int, error_code>(*mx) : std::unexpected(error_code{});
      |                                                    ^
ours.cpp:31:52: error: 'unexpected' is not allowed in Safe C++; it is not on the Safe C++ library list yet; use a listed alternative, or call it from a file that is not Safe C++
ours.cpp:32:15: error: 'value' is not allowed in Safe C++; it is not on the Safe C++ library list yet; use a listed alternative, or call it from a file that is not Safe C++
   32 |     assert_eq(mx2.value(), -1);
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,126 +1,92 @@
-// Copyright 2024 Christian Mazakas
-// Distributed under the Boost Software License, Version 1.0. (See accompanying
-// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
-
-#feature on safety
-
-#include <std2.h>
-
-#include "helpers.h"
-
-class error_code
-{
-  public:
-
-  error_code() safe = default;
+// Port of optional_test: std2::optional -> std::optional, ok_or -> a hand-built std::expected,
+// expect/unwrap -> value(), take -> std::exchange with nullopt, take_if -> a free function (std
+// has no take_if; same body as broken/optional_take_if), box -> std::unique_ptr.
+#include <expected>
+#include <memory>
+#include <optional>
+#include <stdexcept>
+#include <utility>
+#include <vector>
+template <class T, class U>
+void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
+void assert_true(bool b) { if (!b) throw std::runtime_error("failed boolean assertion"); }
+class error_code {
+public:
+  error_code() = default;
 };
-
-void optional_accessors() safe
-{
-  {
-    std2::optional<int> mx = .some(-1);
-    std2::expected<int, error_code> mx2 = mx.ok_or(error_code{});
-
-    assert_eq(mx2.unwrap(), -1);
+template <class T, class P>
+std::optional<T> take_if(std::optional<T>& self, P p) {
+  if (self) {
+    T& x = *self;
+    if (p(x))
+      return std::exchange(self, std::optional<T>{});
+    return std::nullopt;
   }
-
+  return std::nullopt;
+}
+void optional_accessors() {
   {
-    std2::optional<int> mx = .some(-1);
-    assert_eq(mx.expect("invalid optional used"), -1);
+    std::optional<int> mx = -1;
+    std::expected<int, error_code> mx2 =
+        mx ? std::expected<int, error_code>(*mx) : std::unexpected(error_code{});
+    assert_eq(mx2.value(), -1);
   }
-
   {
-    std2::optional<int> mx = .some(-1);
-    assert_eq(mx.unwrap(), -1);
+    std::optional<int> mx = -1;
+    assert_eq(mx.value(), -1);
   }
-
   {
-    std2::vector<int> xs{1, 2, 3, 4};
-    std2::optional<std2::vector<int>> mp = .some(rel xs);
-
-    std2::vector<int> ys{4, 3, 2, 1, 1, 2, 3, 4};
-    mp = .some(rel ys);
-
-    assert_eq((mp rel.unwrap()).size(), 8u);
+    std::vector<int> xs{1, 2, 3, 4};
+    std::optional<std::vector<int>> mp = std::move(xs);
+    std::vector<int> ys{4, 3, 2, 1, 1, 2, 3, 4};
+    mp = std::move(ys);
+    assert_eq(std::move(mp).value().size(), 8u);
   }
-
   {
-    std2::optional<std2::box<int>> mp = .some(std2::box<int>{1234});
-    mp = .some(std2::box<int>{4321});
-
-    assert_eq(*(mp rel.unwrap()), 4321);
+    std::optional<std::unique_ptr<int>> mp = std::make_unique<int>(1234);
+    mp = std::make_unique<int>(4321);
+    assert_eq(*std::move(mp).value(), 4321);
   }
 }
-
-void take() safe
-{
+void take() {
   {
-    std2::optional<std2::box<int>> opt = .some(std2::box{1234});
-    auto m_p = mut opt.take();
-
-    assert_true(m_p.is_some());
-    assert_true(!m_p.is_none());
-
-    assert_true(opt.is_none());
-    assert_true(!opt.is_some());
+    std::optional<std::unique_ptr<int>> opt = std::make_unique<int>(1234);
+    auto m_p = std::exchange(opt, std::nullopt);
+    assert_true(m_p.has_value());
+    assert_true(!opt.has_value());
   }
-
   {
-    std2::optional<std2::box<int>> opt = .none;
-    auto m_p = mut opt.take();
-
-    assert_true(m_p.is_none());
-    assert_true(!m_p.is_some());
-
-    assert_true(opt.is_none());
-    assert_true(!opt.is_some());
+    std::optional<std::unique_ptr<int>> opt = std::nullopt;
+    auto m_p = std::exchange(opt, std::nullopt);
+    assert_true(!m_p.has_value());
+    assert_true(!opt.has_value());
   }
-
-  struct C
-  {
-    static
-    bool invoke/(a)(int^/a x) safe {
-      bool b = (*x < 4321);
+  struct C {
+    static bool invoke(int& x) {
+      bool b = (x < 4321);
       return b;
     }
   };
-
   {
-    std2::optional<int> opt = .some(1234);
-    auto m_p = mut opt.take_if(addr C::invoke);
-
-    assert_true(m_p.is_some());
-    assert_true(!m_p.is_none());
-
-    assert_true(opt.is_none());
-    assert_true(!opt.is_some());
+    std::optional<int> opt = 1234;
+    auto m_p = take_if(opt, C::invoke);
+    assert_true(m_p.has_value());
+    assert_true(!opt.has_value());
   }
-
   {
-    std2::optional<int> opt = .some(43211234);
-    auto m_p = mut opt.take_if(addr C::invoke);
-
-    assert_true(!m_p.is_some());
-    assert_true(m_p.is_none());
-
-    assert_true(!opt.is_none());
-    assert_true(opt.is_some());
+    std::optional<int> opt = 43211234;
+    auto m_p = take_if(opt, C::invoke);
+    assert_true(!m_p.has_value());
+    assert_true(opt.has_value());
   }
-
   {
-    std2::optional<int> opt = .none;
-    auto m_p = mut opt.take_if(addr C::invoke);
-
-    assert_true(!m_p.is_some());
-    assert_true(m_p.is_none());
-
-    assert_true(opt.is_none());
-    assert_true(!opt.is_some());
+    std::optional<int> opt = std::nullopt;
+    auto m_p = take_if(opt, C::invoke);
+    assert_true(!m_p.has_value());
+    assert_true(!opt.has_value());
   }
 }
-
-int main() safe
-{
-  // optional_accessors();
+int main() {
+  // optional_accessors(); is commented out in the source too.
   take();
 }
```
