# vector_test. run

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

We reject safe code, in one place: vector<int^^>, a vector of borrows of borrows. int^ is ported as a class with one lifetime parameter (IntRef), and vector<IntRef>, spans over it and writes through its elements are accepted, as are vector<string_view> and the span element at line 70; but int^^ needs a class that refers to an IntRef, and a view class may not refer to a view. False positive.

**Accepted rewrite:** [ours-rewrite.cpp](ours-rewrite.cpp). the vector of borrows of borrows holds IntRef copies instead of a class that refers to an IntRef, so no view class refers to a view. Safe Rust, on the original shape: accepts.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>
#include <string>

#include "helpers.h"

void vector_constructor() safe
{
  {
    std2::vector<int> vec{};
    assert_eq(vec.size(), 0u);

    vec^.push_back(1);
    vec^.push_back(2);
    vec^.push_back(3);

    assert_eq(vec.size(), 3u);

    {
      auto s = vec^.slice();
      assert_eq(s[0], 1);
      assert_eq(s[1], 2);
      assert_eq(s[2], 3);

      s[0] = 17;
      assert_eq((^vec)[0], 17);

      (^vec)[0] = 4;
      assert_eq(vec[0], 4);
    }

    {
      auto s = vec.slice();
      assert_eq(s[0], 4);
      assert_eq(s[1], 2);
      assert_eq(s[2], 3);
    }

    {
      const std2::vector<int>^ v = ^vec;
      const int^ x = v[0];
      assert_eq(*x, 4);
    }
  }

  {
    int x = 1;
    {
      std2::vector<int^> vec = {};
      vec^.push_back(^x);
      assert_eq(vec.size(), 1u);

      {
        const [int^; dyn]^ elems = vec.slice();
        assert_eq(*elems[0], 1);
      }

      [int^; dyn]^ elems = (^vec).slice();
      *elems[0] = 20;
    }
    assert_eq(x, 20);
  }

  {
    int x = 1;
    {
      int^ p = ^x;
      std2::vector<int^^> vec = {};
      vec^.push_back(^p);
      assert_eq(vec.size(), 1u);

      int^ const^ q = vec.slice()[0];
      (void)q;

      assert_eq(**q, 1);
    }
  }

  {
    std2::vector<int> xs = { 1, 2, 3, 4, 5 };
    assert_eq(xs.size(), 5u);
    for (int i = 0; i < 5; ++i) {
      auto idx = static_cast<std::size_t>(i);
      assert_eq(xs[idx], i + 1);
    }
  }

  {
    std2::vector<std2::box<int>> xs =
      { std2::box<int>(1), std2::box<int>(2), std2::box<int>(3), std2::box<int>(4), std2::box<int>(5) };
    assert_eq(xs.size(), 5u);
    for (int i = 0; i < 5; ++i) {
      auto idx = static_cast<std::size_t>(i);
      assert_eq(*xs[idx], i + 1);
    }
  }
}

template<std2::iterator T>
void check_definition(const T^ t) safe
{
  using item_type =
    typename impl<std2::slice_iterator<const int>, std2::iterator>::item_type;
}

void vector_iterator() safe
{
  {
    std2::vector<int> v = {};
    // v.data()[0];
    auto it = v.iter();

    check_definition(^it);

    auto m_val = mut it.std2::iterator::next();
    bool b = match (m_val) -> bool {
      .none => true;
      .some(x) => false;
    };
    assert_true(v.empty());
    assert_true(b);

    v^.push_back(1);
    v^.push_back(2);
    v^.push_back(3);
    v^.push_back(4);
    v^.push_back(5);

    assert_eq(v.size(), 5u);

    int sum = 0;
    for (int x : v.iter()) {
      sum += x;
    }

    assert_eq(sum, 1 + 2 + 3 + 4 + 5);
  }
}

void vector_string_view() safe
{
  unsafe { std::string s1 = "hello, world!"; }
  unsafe { std::string s2 = "walking home in the moonlight"; }
  unsafe { std::string s3 = "catching glimpses of my past life"; }

  unsafe { std2::string_view sv1 = std2::slice_from_raw_parts(s1.data(), s1.size()); }
  unsafe { std2::string_view sv2 = std2::slice_from_raw_parts(s2.data(), s2.size()); }
  unsafe { std2::string_view sv3 = std2::slice_from_raw_parts(s3.data(), s3.size()); }

  std2::vector<std2::string_view> strs = {};
  strs^.push_back(sv1);
  strs^.push_back(sv2);
  strs^.push_back(sv3);

  assert_eq(strs.size(), 3u);

  const std2::vector<std2::string_view>^ v = ^strs;
  const std2::string_view^ sv = v[0];
  assert_eq(sv, sv1);
}

void vector_box() safe
{
  std2::vector<std2::box<int>> xs = {};

  for (int i = 0; i < 16; ++i) {
    xs^.push_back(std2::box(1));
  }

  assert_eq(xs.size(), 16u);
}

int main()
{
  vector_constructor();
  vector_iterator();
  vector_string_view();
  vector_box();
}
```

## Variant ours-rewrite.cpp (accepts)

```cpp
// Port of vector_test: std2::vector -> std::vector, slices -> std::span, slice_iterator ->
// begin()/end() and range-for, int^ elements -> a class with a lifetime parameter (IntRef), std2::string_view ->
// std::string_view (built from std::string, as the source does with slice_from_raw_parts in an
// unsafe block). Rewrite: the vector<int^^> block holds IntRef copies (a view class may not refer
// to another view), so the element is a second borrow of x, not a borrow of the IntRef p.
// The vector of boxes is filled by push_back because a std::vector of
// std::unique_ptr cannot be list-initialized (the list is copied).
#include <cstddef>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// int^ as a class with one lifetime parameter.
struct [[clang::lifetime_params(a)]] IntRef {
  [[clang::lifetime(a)]] int &r;
  [[clang::lifetimes(a = x)]] explicit IntRef(int &x) : r(x) {}
};

template <class T, class U>
void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
void assert_true(bool b) { if (!b) throw std::runtime_error("failed boolean assertion"); }

void vector_constructor() {
  {
    std::vector<int> vec{};
    assert_eq(vec.size(), 0u);
    vec.push_back(1);
    vec.push_back(2);
    vec.push_back(3);
    assert_eq(vec.size(), 3u);
    {
      std::span<int> s = vec;
      assert_eq(s[0], 1);
      assert_eq(s[1], 2);
      assert_eq(s[2], 3);
      s[0] = 17;
      assert_eq(vec[0], 17);
      vec[0] = 4;
      assert_eq(vec[0], 4);
    }
    {
      std::span<const int> s = vec;
      assert_eq(s[0], 4);
      assert_eq(s[1], 2);
      assert_eq(s[2], 3);
    }
    {
      const std::vector<int>& v = vec;
      const int& x = v[0];
      assert_eq(x, 4);
    }
  }
  {
    int x = 1;
    {
      std::vector<IntRef> vec = {};
      vec.push_back(IntRef(x));
      assert_eq(vec.size(), 1u);
      {
        std::span<const IntRef> elems = vec;
        assert_eq(elems[0].r, 1);
      }
      std::span<IntRef> elems = vec;
      elems[0].r = 20;
    }
    assert_eq(x, 20);
  }
  {
    int x = 1;
    {
      IntRef p(x);
      std::vector<IntRef> vec = {};
      vec.push_back(p);
      assert_eq(vec.size(), 1u);
      std::span<const IntRef> elems = vec;
      const IntRef &q = elems[0];
      assert_eq(q.r, 1);
    }
  }
  {
    std::vector<int> xs = {1, 2, 3, 4, 5};
    assert_eq(xs.size(), 5u);
    for (int i = 0; i < 5; ++i) {
      auto idx = static_cast<std::size_t>(i);
      assert_eq(xs[idx], i + 1);
    }
  }
  {
    std::vector<std::unique_ptr<int>> xs;
    for (int i = 1; i <= 5; ++i)
      xs.push_back(std::make_unique<int>(i));
    assert_eq(xs.size(), 5u);
    for (int i = 0; i < 5; ++i) {
      auto idx = static_cast<std::size_t>(i);
      assert_eq(*xs[idx], i + 1);
    }
  }
}

void vector_iterator() {
  std::vector<int> v = {};
  auto it = v.begin();
  bool b = (it == v.end());
  assert_true(v.empty());
  assert_true(b);
  v.push_back(1);
  v.push_back(2);
  v.push_back(3);
  v.push_back(4);
  v.push_back(5);
  assert_eq(v.size(), 5u);
  int sum = 0;
  for (int x : v)
    sum += x;
  assert_eq(sum, 1 + 2 + 3 + 4 + 5);
}

void vector_string_view() {
  std::string s1 = "hello, world!";
  std::string s2 = "walking home in the moonlight";
  std::string s3 = "catching glimpses of my past life";
  std::string_view sv1 = s1;
  std::string_view sv2 = s2;
  std::string_view sv3 = s3;
  std::vector<std::string_view> strs = {};
  strs.push_back(sv1);
  strs.push_back(sv2);
  strs.push_back(sv3);
  assert_eq(strs.size(), 3u);
  const std::vector<std::string_view>& v = strs;
  const std::string_view& sv = v[0];
  assert_eq(sv, sv1);
}

void vector_box() {
  std::vector<std::unique_ptr<int>> xs = {};
  for (int i = 0; i < 16; ++i)
    xs.push_back(std::make_unique<int>(1));
  assert_eq(xs.size(), 16u);
}

int main() {
  vector_constructor();
  vector_iterator();
  vector_string_view();
  vector_box();
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of vector_test: std2::vector -> std::vector, slices -> std::span, slice_iterator ->
// begin()/end() and range-for, int^ elements -> a class with a lifetime parameter (IntRef), std2::string_view ->
// std::string_view (built from std::string, as the source does with slice_from_raw_parts in an
// unsafe block). The vector of boxes is filled by push_back because a std::vector of
// std::unique_ptr cannot be list-initialized (the list is copied).
#include <cstddef>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// int^ as a class with one lifetime parameter.
struct [[clang::lifetime_params(a)]] IntRef {
  [[clang::lifetime(a)]] int &r;
  [[clang::lifetimes(a = x)]] explicit IntRef(int &x) : r(x) {}
};

// int^^: a borrow of an IntRef.
struct [[clang::lifetime_params(a)]] IntRefRef {
  [[clang::lifetime(a)]] const IntRef &r;
  [[clang::lifetimes(a = x)]] explicit IntRefRef(const IntRef &x) : r(x) {}
};
template <class T, class U>
void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
void assert_true(bool b) { if (!b) throw std::runtime_error("failed boolean assertion"); }

void vector_constructor() {
  {
    std::vector<int> vec{};
    assert_eq(vec.size(), 0u);
    vec.push_back(1);
    vec.push_back(2);
    vec.push_back(3);
    assert_eq(vec.size(), 3u);
    {
      std::span<int> s = vec;
      assert_eq(s[0], 1);
      assert_eq(s[1], 2);
      assert_eq(s[2], 3);
      s[0] = 17;
      assert_eq(vec[0], 17);
      vec[0] = 4;
      assert_eq(vec[0], 4);
    }
    {
      std::span<const int> s = vec;
      assert_eq(s[0], 4);
      assert_eq(s[1], 2);
      assert_eq(s[2], 3);
    }
    {
      const std::vector<int>& v = vec;
      const int& x = v[0];
      assert_eq(x, 4);
    }
  }
  {
    int x = 1;
    {
      std::vector<IntRef> vec = {};
      vec.push_back(IntRef(x));
      assert_eq(vec.size(), 1u);
      {
        std::span<const IntRef> elems = vec;
        assert_eq(elems[0].r, 1);
      }
      std::span<IntRef> elems = vec;
      elems[0].r = 20;
    }
    assert_eq(x, 20);
  }
  {
    int x = 1;
    {
      IntRef p(x);
      std::vector<IntRefRef> vec = {};
      vec.push_back(IntRefRef(p));
      assert_eq(vec.size(), 1u);
      const IntRefRef &q = std::span(vec)[0];
      assert_eq(q.r.r, 1);
    }
  }
  {
    std::vector<int> xs = {1, 2, 3, 4, 5};
    assert_eq(xs.size(), 5u);
    for (int i = 0; i < 5; ++i) {
      auto idx = static_cast<std::size_t>(i);
      assert_eq(xs[idx], i + 1);
    }
  }
  {
    std::vector<std::unique_ptr<int>> xs;
    for (int i = 1; i <= 5; ++i)
      xs.push_back(std::make_unique<int>(i));
    assert_eq(xs.size(), 5u);
    for (int i = 0; i < 5; ++i) {
      auto idx = static_cast<std::size_t>(i);
      assert_eq(*xs[idx], i + 1);
    }
  }
}

void vector_iterator() {
  std::vector<int> v = {};
  auto it = v.begin();
  bool b = (it == v.end());
  assert_true(v.empty());
  assert_true(b);
  v.push_back(1);
  v.push_back(2);
  v.push_back(3);
  v.push_back(4);
  v.push_back(5);
  assert_eq(v.size(), 5u);
  int sum = 0;
  for (int x : v)
    sum += x;
  assert_eq(sum, 1 + 2 + 3 + 4 + 5);
}

void vector_string_view() {
  std::string s1 = "hello, world!";
  std::string s2 = "walking home in the moonlight";
  std::string s3 = "catching glimpses of my past life";
  std::string_view sv1 = s1;
  std::string_view sv2 = s2;
  std::string_view sv3 = s3;
  std::vector<std::string_view> strs = {};
  strs.push_back(sv1);
  strs.push_back(sv2);
  strs.push_back(sv3);
  assert_eq(strs.size(), 3u);
  const std::vector<std::string_view>& v = strs;
  const std::string_view& sv = v[0];
  assert_eq(sv, sv1);
}

void vector_box() {
  std::vector<std::unique_ptr<int>> xs = {};
  for (int i = 0; i < 16; ++i)
    xs.push_back(std::make_unique<int>(1));
  assert_eq(xs.size(), 16u);
}

int main() {
  vector_constructor();
  vector_iterator();
  vector_string_view();
  vector_box();
}
```

Compiler output:

```text
ours.cpp:22:40: error: a view class field that refers to a view is not allowed in Safe C++; hold the view by value
   22 |   [[clang::lifetime(a)]] const IntRef &r;
      |                                        ^
ours.cpp:23:71: error: handing out the view object a reference parameter refers to, rather than what that view borrows is not allowed in Safe C++; callers keep only what the view borrows alive; return a copy of the value instead
   23 |   [[clang::lifetimes(a = x)]] explicit IntRefRef(const IntRef &x) : r(x) {}
      |                                                                       ^
ours.cpp:81:28: warning: temporary bound to local reference 'q' will be destroyed at the end of the full-expression [-Wdangling]
   81 |       const IntRefRef &q = std::span(vec)[0];
      |                            ^~~~~~~~~~~~~~
1 warning and 2 errors generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,98 +1,99 @@
-// Copyright 2024 Christian Mazakas
-// Distributed under the Boost Software License, Version 1.0. (See accompanying
-// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
-
-#feature on safety
-
-#include <std2.h>
+// Port of vector_test: std2::vector -> std::vector, slices -> std::span, slice_iterator ->
+// begin()/end() and range-for, int^ elements -> a class with a lifetime parameter (IntRef), std2::string_view ->
+// std::string_view (built from std::string, as the source does with slice_from_raw_parts in an
+// unsafe block). The vector of boxes is filled by push_back because a std::vector of
+// std::unique_ptr cannot be list-initialized (the list is copied).
+#include <cstddef>
+#include <memory>
+#include <span>
+#include <stdexcept>
 #include <string>
+#include <string_view>
+#include <vector>
 
-#include "helpers.h"
+// int^ as a class with one lifetime parameter.
+struct [[clang::lifetime_params(a)]] IntRef {
+  [[clang::lifetime(a)]] int &r;
+  [[clang::lifetimes(a = x)]] explicit IntRef(int &x) : r(x) {}
+};
 
-void vector_constructor() safe
-{
+// int^^: a borrow of an IntRef.
+struct [[clang::lifetime_params(a)]] IntRefRef {
+  [[clang::lifetime(a)]] const IntRef &r;
+  [[clang::lifetimes(a = x)]] explicit IntRefRef(const IntRef &x) : r(x) {}
+};
+template <class T, class U>
+void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
+void assert_true(bool b) { if (!b) throw std::runtime_error("failed boolean assertion"); }
+
+void vector_constructor() {
   {
-    std2::vector<int> vec{};
+    std::vector<int> vec{};
     assert_eq(vec.size(), 0u);
-
-    vec^.push_back(1);
-    vec^.push_back(2);
-    vec^.push_back(3);
-
+    vec.push_back(1);
+    vec.push_back(2);
+    vec.push_back(3);
     assert_eq(vec.size(), 3u);
-
     {
-      auto s = vec^.slice();
+      std::span<int> s = vec;
       assert_eq(s[0], 1);
       assert_eq(s[1], 2);
       assert_eq(s[2], 3);
-
       s[0] = 17;
-      assert_eq((^vec)[0], 17);
-
-      (^vec)[0] = 4;
+      assert_eq(vec[0], 17);
+      vec[0] = 4;
       assert_eq(vec[0], 4);
     }
-
     {
-      auto s = vec.slice();
+      std::span<const int> s = vec;
       assert_eq(s[0], 4);
       assert_eq(s[1], 2);
       assert_eq(s[2], 3);
     }
-
     {
-      const std2::vector<int>^ v = ^vec;
-      const int^ x = v[0];
-      assert_eq(*x, 4);
+      const std::vector<int>& v = vec;
+      const int& x = v[0];
+      assert_eq(x, 4);
     }
   }
-
   {
     int x = 1;
     {
-      std2::vector<int^> vec = {};
-      vec^.push_back(^x);
+      std::vector<IntRef> vec = {};
+      vec.push_back(IntRef(x));
       assert_eq(vec.size(), 1u);
-
       {
-        const [int^; dyn]^ elems = vec.slice();
-        assert_eq(*elems[0], 1);
+        std::span<const IntRef> elems = vec;
+        assert_eq(elems[0].r, 1);
       }
-
-      [int^; dyn]^ elems = (^vec).slice();
-      *elems[0] = 20;
+      std::span<IntRef> elems = vec;
+      elems[0].r = 20;
     }
     assert_eq(x, 20);
   }
-
   {
     int x = 1;
     {
-      int^ p = ^x;
-      std2::vector<int^^> vec = {};
-      vec^.push_back(^p);
+      IntRef p(x);
+      std::vector<IntRefRef> vec = {};
+      vec.push_back(IntRefRef(p));
       assert_eq(vec.size(), 1u);
-
-      int^ const^ q = vec.slice()[0];
-      (void)q;
-
-      assert_eq(**q, 1);
+      const IntRefRef &q = std::span(vec)[0];
+      assert_eq(q.r.r, 1);
     }
   }
-
   {
-    std2::vector<int> xs = { 1, 2, 3, 4, 5 };
+    std::vector<int> xs = {1, 2, 3, 4, 5};
     assert_eq(xs.size(), 5u);
     for (int i = 0; i < 5; ++i) {
       auto idx = static_cast<std::size_t>(i);
       assert_eq(xs[idx], i + 1);
     }
   }
-
   {
-    std2::vector<std2::box<int>> xs =
-      { std2::box<int>(1), std2::box<int>(2), std2::box<int>(3), std2::box<int>(4), std2::box<int>(5) };
+    std::vector<std::unique_ptr<int>> xs;
+    for (int i = 1; i <= 5; ++i)
+      xs.push_back(std::make_unique<int>(i));
     assert_eq(xs.size(), 5u);
     for (int i = 0; i < 5; ++i) {
       auto idx = static_cast<std::size_t>(i);
@@ -101,82 +102,49 @@
   }
 }
 
-template<std2::iterator T>
-void check_definition(const T^ t) safe
-{
-  using item_type =
-    typename impl<std2::slice_iterator<const int>, std2::iterator>::item_type;
+void vector_iterator() {
+  std::vector<int> v = {};
+  auto it = v.begin();
+  bool b = (it == v.end());
+  assert_true(v.empty());
+  assert_true(b);
+  v.push_back(1);
+  v.push_back(2);
+  v.push_back(3);
+  v.push_back(4);
+  v.push_back(5);
+  assert_eq(v.size(), 5u);
+  int sum = 0;
+  for (int x : v)
+    sum += x;
+  assert_eq(sum, 1 + 2 + 3 + 4 + 5);
 }
 
-void vector_iterator() safe
-{
-  {
-    std2::vector<int> v = {};
-    // v.data()[0];
-    auto it = v.iter();
-
-    check_definition(^it);
-
-    auto m_val = mut it.std2::iterator::next();
-    bool b = match (m_val) -> bool {
-      .none => true;
-      .some(x) => false;
-    };
-    assert_true(v.empty());
-    assert_true(b);
-
-    v^.push_back(1);
-    v^.push_back(2);
-    v^.push_back(3);
-    v^.push_back(4);
-    v^.push_back(5);
-
-    assert_eq(v.size(), 5u);
-
-    int sum = 0;
-    for (int x : v.iter()) {
-      sum += x;
-    }
-
-    assert_eq(sum, 1 + 2 + 3 + 4 + 5);
-  }
-}
-
-void vector_string_view() safe
-{
-  unsafe { std::string s1 = "hello, world!"; }
-  unsafe { std::string s2 = "walking home in the moonlight"; }
-  unsafe { std::string s3 = "catching glimpses of my past life"; }
-
-  unsafe { std2::string_view sv1 = std2::slice_from_raw_parts(s1.data(), s1.size()); }
-  unsafe { std2::string_view sv2 = std2::slice_from_raw_parts(s2.data(), s2.size()); }
-  unsafe { std2::string_view sv3 = std2::slice_from_raw_parts(s3.data(), s3.size()); }
-
-  std2::vector<std2::string_view> strs = {};
-  strs^.push_back(sv1);
-  strs^.push_back(sv2);
-  strs^.push_back(sv3);
-
+void vector_string_view() {
+  std::string s1 = "hello, world!";
+  std::string s2 = "walking home in the moonlight";
+  std::string s3 = "catching glimpses of my past life";
+  std::string_view sv1 = s1;
+  std::string_view sv2 = s2;
+  std::string_view sv3 = s3;
+  std::vector<std::string_view> strs = {};
+  strs.push_back(sv1);
+  strs.push_back(sv2);
+  strs.push_back(sv3);
   assert_eq(strs.size(), 3u);
-
-  const std2::vector<std2::string_view>^ v = ^strs;
-  const std2::string_view^ sv = v[0];
+  const std::vector<std::string_view>& v = strs;
+  const std::string_view& sv = v[0];
   assert_eq(sv, sv1);
 }
 
-void vector_box() safe
-{
-  std2::vector<std2::box<int>> xs = {};
-
-  for (int i = 0; i < 16; ++i) {
-    xs^.push_back(std2::box(1));
-  }
-
+void vector_box() {
+  std::vector<std::unique_ptr<int>> xs = {};
+  for (int i = 0; i < 16; ++i)
+    xs.push_back(std::make_unique<int>(1));
   assert_eq(xs.size(), 16u);
 }
 
-int main()
-{
+int main() {
   vector_constructor();
   vector_iterator();
   vector_string_view();
```
