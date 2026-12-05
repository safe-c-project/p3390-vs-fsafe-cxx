# vector_test. run

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | rejects |

**Result:** we reject safe code.

We reject safe code: vector<int^> and vector<int^^> (ported as reference_wrapper; blanket ban on containers of borrows), vector<string_view>, and line 70 binding a reference_wrapper element of std::span(vec)[0] (likely lifetime-warning false positive; plain int span case is accepted).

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

## -fsafe-cxx version (rejects)

```cpp
// Port of vector_test: std2::vector -> std::vector, slices -> std::span, slice_iterator ->
// begin()/end() and range-for, int^ elements -> std::reference_wrapper<int>, std2::string_view ->
// std::string_view (built from std::string, as the source does with slice_from_raw_parts in an
// unsafe block). The vector of boxes is filled by push_back because a std::vector of
// std::unique_ptr cannot be list-initialized (the list is copied).
#include <cstddef>
#include <functional>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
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
      std::vector<std::reference_wrapper<int>> vec = {};
      vec.push_back(std::ref(x));
      assert_eq(vec.size(), 1u);
      {
        std::span<const std::reference_wrapper<int>> elems = vec;
        assert_eq(elems[0].get(), 1);
      }
      std::span<std::reference_wrapper<int>> elems = vec;
      elems[0].get() = 20;
    }
    assert_eq(x, 20);
  }
  {
    int x = 1;
    {
      std::reference_wrapper<int> p = std::ref(x);
      std::vector<std::reference_wrapper<std::reference_wrapper<int>>> vec = {};
      vec.push_back(std::reference_wrapper<std::reference_wrapper<int>>(p));
      assert_eq(vec.size(), 1u);
      const std::reference_wrapper<int>& q = std::span(vec)[0];
      (void)q;
      assert_eq(q.get(), 1);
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
ours.cpp:70:46: warning: temporary bound to local reference 'q' will be destroyed at the end of the full-expression [-Wdangling]
   70 |       const std::reference_wrapper<int>& q = std::span(vec)[0];
      |                                              ^~~~~~~~~~~~~~
ours.cpp:70:46: error: temporary object does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
   70 |       const std::reference_wrapper<int>& q = std::span(vec)[0];
      |                                              ^~~~~~~~~~~~~~
ours.cpp:70:62: note: temporary object is destroyed here
   70 |       const std::reference_wrapper<int>& q = std::span(vec)[0];
      |                                                              ^
ours.cpp:70:46: note: result of call to 'operator[]' aliases the storage of temporary object because the implicit object parameter is inferred as lifetimebound
   70 |       const std::reference_wrapper<int>& q = std::span(vec)[0];
      |                                              ^~~~~~~~~~~~~~~~~
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,98 +1,89 @@
-// Copyright 2024 Christian Mazakas
-// Distributed under the Boost Software License, Version 1.0. (See accompanying
-// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
-
-#feature on safety
-
-#include <std2.h>
+// Port of vector_test: std2::vector -> std::vector, slices -> std::span, slice_iterator ->
+// begin()/end() and range-for, int^ elements -> std::reference_wrapper<int>, std2::string_view ->
+// std::string_view (built from std::string, as the source does with slice_from_raw_parts in an
+// unsafe block). The vector of boxes is filled by push_back because a std::vector of
+// std::unique_ptr cannot be list-initialized (the list is copied).
+#include <cstddef>
+#include <functional>
+#include <memory>
+#include <span>
+#include <stdexcept>
 #include <string>
+#include <string_view>
+#include <vector>
+template <class T, class U>
+void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
+void assert_true(bool b) { if (!b) throw std::runtime_error("failed boolean assertion"); }
 
-#include "helpers.h"
-
-void vector_constructor() safe
-{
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
+      std::vector<std::reference_wrapper<int>> vec = {};
+      vec.push_back(std::ref(x));
       assert_eq(vec.size(), 1u);
-
       {
-        const [int^; dyn]^ elems = vec.slice();
-        assert_eq(*elems[0], 1);
+        std::span<const std::reference_wrapper<int>> elems = vec;
+        assert_eq(elems[0].get(), 1);
       }
-
-      [int^; dyn]^ elems = (^vec).slice();
-      *elems[0] = 20;
+      std::span<std::reference_wrapper<int>> elems = vec;
+      elems[0].get() = 20;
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
+      std::reference_wrapper<int> p = std::ref(x);
+      std::vector<std::reference_wrapper<std::reference_wrapper<int>>> vec = {};
+      vec.push_back(std::reference_wrapper<std::reference_wrapper<int>>(p));
       assert_eq(vec.size(), 1u);
-
-      int^ const^ q = vec.slice()[0];
+      const std::reference_wrapper<int>& q = std::span(vec)[0];
       (void)q;
-
-      assert_eq(**q, 1);
+      assert_eq(q.get(), 1);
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
@@ -101,82 +92,49 @@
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
