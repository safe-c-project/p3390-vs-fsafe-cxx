# string_test. run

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

We reject safe code: std::string from a local char array (decays to pointer), string_view of it, span over a C array, string from span iterators. False positives (easy rewrites). Capacity checks dropped.

**Accepted rewrite:** [ours-rewrite.cpp](ours-rewrite.cpp). the one string built from a span's iterator pair is filled by a range-for loop over the span and compared with std::ranges::equal. Safe Rust, on the original shape: accepts.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>

#include "helpers.h"

void string_constructor() safe
{
  {
    std2::string s = {};
    assert_eq(s.size(), 0u);
    assert_eq(s.capacity(), 0u);
  }

  {
    std2::string s("hello, world!");
    assert_eq(s.size(), 13u);
    assert_eq(s.capacity(), 13u);
    assert_true(s == std2::string_view("hello, world!"));
    assert_true(s != std2::string_view(""));
  }

  {
    std2::string s{"hello, world!"};
    assert_eq(s.size(), 13u);
    assert_eq(s.capacity(), 13u);
    assert_true(s == std2::string_view("hello, world!"));
    assert_true(s != std2::string_view(""));
  }

  {
    char const buf[] = "hello, world!";
    std2::string s{buf};
    assert_eq(s.size(), 14u); // null terminator
    assert_eq(s.capacity(), 14u);
    assert_true(s == std2::string_view(buf));
    assert_true(s != std2::string_view(""));
  }

  {
    char const buf[] = "hello, world!";
    const [char; dyn]^ p_buf = buf;
    std2::string s{p_buf};
    assert_eq(s.size(), 14u); // null terminator
    assert_eq(s.capacity(), 14u);
    assert_true(s == std2::string_view(p_buf));
    assert_true(s != std2::string_view(""));
  }

  {
    std2::string_view sv = "hello, world!";
    std2::string s(sv);
    assert_eq(s.size(), 13u);
    assert_eq(s.capacity(), 13u);
    assert_true(s == sv);
    assert_true(s != std2::string_view(""));
  }
}

void string_append() safe
{
  {
    std2::string_view sv1 = "if I only had the heart";
    std2::string_view sv2 = " to find out exactly who you are";

    std2::string s(sv1);
    mut s.append(sv2);

    assert_eq(s.size(), sv1.size() + sv2.size());
    assert_eq(s.capacity(), s.size());
    assert_eq(s, std2::string_view("if I only had the heart to find out exactly who you are"));
    assert_true(s != std2::string_view(""));
  }

  {
    std2::string_view sv1 = "if I only had the heart";
    std2::string_view sv2 = " to find out exactly who you are";

    std2::string s1(sv1);
    std2::string s2(sv2);

    std2::string s(s1 + s2);

    assert_eq(s.size(), sv1.size() + sv2.size());
    assert_eq(s.capacity(), s.size());
    assert_eq(s, std2::string_view("if I only had the heart to find out exactly who you are"));
    assert_true(s != std2::string_view(""));
  }
}

void literal_test() safe
{
  using namespace std2::literals::string_literals;

  {
    std2::string s = "hello, world!"s2;
    assert_true(s == std2::string_view("hello, world!"));
  }

  {
    std2::u8string s = u8"hello, world!"s2;
    assert_true(s == std2::u8string_view(u8"hello, world!"));
  }
  {
    std2::u16string s = u"hello, world!"s2;
    assert_true(s == std2::u16string_view(u"hello, world!"));
  }
  {
    std2::u32string s = U"hello, world!"s2;
    assert_true(s == std2::u32string_view(U"hello, world!"));
  }
  {
    std2::wstring s = L"hello, world!"s2;
    assert_true(s == std2::wstring_view(L"hello, world!"));
  }

}

int main() safe
{
  string_constructor();
  string_append();
  literal_test();
}
```

## Variant ours-rewrite.cpp (accepts)

```cpp
// Port of string_test: std2::string -> std::string. Capacity checks are dropped (std::string's
// capacity is implementation-defined; libc++ uses a small-string buffer). Circle's string built
// from a char array keeps the NUL (size 14); std::string from the decayed array stops at it, and
// from a span of the whole array keeps it.
// Rewrite: the string is filled from the span by a range-for loop, and compared with std::ranges::equal.
#include <algorithm>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
template <class T, class U>
void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
void assert_true(bool b) { if (!b) throw std::runtime_error("failed boolean assertion"); }
void string_constructor() {
  {
    std::string s = {};
    assert_eq(s.size(), 0u);
  }
  {
    std::string s("hello, world!");
    assert_eq(s.size(), 13u);
    assert_true(s == std::string_view("hello, world!"));
    assert_true(s != std::string_view(""));
  }
  {
    std::string s{"hello, world!"};
    assert_eq(s.size(), 13u);
    assert_true(s == std::string_view("hello, world!"));
    assert_true(s != std::string_view(""));
  }
  {
    char const buf[] = "hello, world!";
    std::string s{buf};
    assert_eq(s.size(), 13u);
    assert_true(s == std::string_view(buf));
    assert_true(s != std::string_view(""));
  }
  {
    char const buf[] = "hello, world!";
    std::span<const char> p_buf = buf;
    std::string s;
    for (char c : p_buf) s.push_back(c);
    assert_eq(s.size(), 14u);
    assert_true(std::ranges::equal(s, p_buf));
    assert_true(s != std::string_view(""));
  }
  {
    std::string_view sv = "hello, world!";
    std::string s(sv);
    assert_eq(s.size(), 13u);
    assert_true(s == sv);
    assert_true(s != std::string_view(""));
  }
}
void string_append() {
  {
    std::string_view sv1 = "if I only had the heart";
    std::string_view sv2 = " to find out exactly who you are";
    std::string s(sv1);
    s.append(sv2);
    assert_eq(s.size(), sv1.size() + sv2.size());
    assert_eq(s, std::string_view("if I only had the heart to find out exactly who you are"));
    assert_true(s != std::string_view(""));
  }
  {
    std::string_view sv1 = "if I only had the heart";
    std::string_view sv2 = " to find out exactly who you are";
    std::string s1(sv1);
    std::string s2(sv2);
    std::string s(s1 + s2);
    assert_eq(s.size(), sv1.size() + sv2.size());
    assert_eq(s, std::string_view("if I only had the heart to find out exactly who you are"));
    assert_true(s != std::string_view(""));
  }
}
void literal_test() {
  using namespace std::literals::string_literals;
  {
    std::string s = "hello, world!"s;
    assert_true(s == std::string_view("hello, world!"));
  }
  {
    std::u8string s = u8"hello, world!"s;
    assert_true(s == std::u8string_view(u8"hello, world!"));
  }
  {
    std::u16string s = u"hello, world!"s;
    assert_true(s == std::u16string_view(u"hello, world!"));
  }
  {
    std::u32string s = U"hello, world!"s;
    assert_true(s == std::u32string_view(U"hello, world!"));
  }
  {
    std::wstring s = L"hello, world!"s;
    assert_true(s == std::wstring_view(L"hello, world!"));
  }
}
int main() {
  string_constructor();
  string_append();
  literal_test();
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of string_test: std2::string -> std::string. Capacity checks are dropped (std::string's
// capacity is implementation-defined; libc++ uses a small-string buffer). Circle's string built
// from a char array keeps the NUL (size 14); std::string from the decayed array stops at it, and
// from a span of the whole array keeps it.
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
template <class T, class U>
void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
void assert_true(bool b) { if (!b) throw std::runtime_error("failed boolean assertion"); }
void string_constructor() {
  {
    std::string s = {};
    assert_eq(s.size(), 0u);
  }
  {
    std::string s("hello, world!");
    assert_eq(s.size(), 13u);
    assert_true(s == std::string_view("hello, world!"));
    assert_true(s != std::string_view(""));
  }
  {
    std::string s{"hello, world!"};
    assert_eq(s.size(), 13u);
    assert_true(s == std::string_view("hello, world!"));
    assert_true(s != std::string_view(""));
  }
  {
    char const buf[] = "hello, world!";
    std::string s{buf};
    assert_eq(s.size(), 13u);
    assert_true(s == std::string_view(buf));
    assert_true(s != std::string_view(""));
  }
  {
    char const buf[] = "hello, world!";
    std::span<const char> p_buf = buf;
    std::string s(p_buf.begin(), p_buf.end());
    assert_eq(s.size(), 14u);
    assert_true(s == std::string_view(p_buf.begin(), p_buf.end()));
    assert_true(s != std::string_view(""));
  }
  {
    std::string_view sv = "hello, world!";
    std::string s(sv);
    assert_eq(s.size(), 13u);
    assert_true(s == sv);
    assert_true(s != std::string_view(""));
  }
}
void string_append() {
  {
    std::string_view sv1 = "if I only had the heart";
    std::string_view sv2 = " to find out exactly who you are";
    std::string s(sv1);
    s.append(sv2);
    assert_eq(s.size(), sv1.size() + sv2.size());
    assert_eq(s, std::string_view("if I only had the heart to find out exactly who you are"));
    assert_true(s != std::string_view(""));
  }
  {
    std::string_view sv1 = "if I only had the heart";
    std::string_view sv2 = " to find out exactly who you are";
    std::string s1(sv1);
    std::string s2(sv2);
    std::string s(s1 + s2);
    assert_eq(s.size(), sv1.size() + sv2.size());
    assert_eq(s, std::string_view("if I only had the heart to find out exactly who you are"));
    assert_true(s != std::string_view(""));
  }
}
void literal_test() {
  using namespace std::literals::string_literals;
  {
    std::string s = "hello, world!"s;
    assert_true(s == std::string_view("hello, world!"));
  }
  {
    std::u8string s = u8"hello, world!"s;
    assert_true(s == std::u8string_view(u8"hello, world!"));
  }
  {
    std::u16string s = u"hello, world!"s;
    assert_true(s == std::u16string_view(u"hello, world!"));
  }
  {
    std::u32string s = U"hello, world!"s;
    assert_true(s == std::u32string_view(U"hello, world!"));
  }
  {
    std::wstring s = L"hello, world!"s;
    assert_true(s == std::wstring_view(L"hello, world!"));
  }
}
int main() {
  string_constructor();
  string_append();
  literal_test();
}
```

Compiler output:

```text
ours.cpp:41:22: error: building a view from iterators or an initializer_list is not allowed in Safe C++; view a container, then take subspan() or substr()
   41 |     assert_true(s == std::string_view(p_buf.begin(), p_buf.end()));
      |                      ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,127 +1,99 @@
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
-void string_constructor() safe
-{
+// Port of string_test: std2::string -> std::string. Capacity checks are dropped (std::string's
+// capacity is implementation-defined; libc++ uses a small-string buffer). Circle's string built
+// from a char array keeps the NUL (size 14); std::string from the decayed array stops at it, and
+// from a span of the whole array keeps it.
+#include <span>
+#include <stdexcept>
+#include <string>
+#include <string_view>
+template <class T, class U>
+void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
+void assert_true(bool b) { if (!b) throw std::runtime_error("failed boolean assertion"); }
+void string_constructor() {
   {
-    std2::string s = {};
+    std::string s = {};
     assert_eq(s.size(), 0u);
-    assert_eq(s.capacity(), 0u);
   }
-
   {
-    std2::string s("hello, world!");
+    std::string s("hello, world!");
     assert_eq(s.size(), 13u);
-    assert_eq(s.capacity(), 13u);
-    assert_true(s == std2::string_view("hello, world!"));
-    assert_true(s != std2::string_view(""));
+    assert_true(s == std::string_view("hello, world!"));
+    assert_true(s != std::string_view(""));
   }
-
   {
-    std2::string s{"hello, world!"};
+    std::string s{"hello, world!"};
     assert_eq(s.size(), 13u);
-    assert_eq(s.capacity(), 13u);
-    assert_true(s == std2::string_view("hello, world!"));
-    assert_true(s != std2::string_view(""));
+    assert_true(s == std::string_view("hello, world!"));
+    assert_true(s != std::string_view(""));
   }
-
   {
     char const buf[] = "hello, world!";
-    std2::string s{buf};
-    assert_eq(s.size(), 14u); // null terminator
-    assert_eq(s.capacity(), 14u);
-    assert_true(s == std2::string_view(buf));
-    assert_true(s != std2::string_view(""));
+    std::string s{buf};
+    assert_eq(s.size(), 13u);
+    assert_true(s == std::string_view(buf));
+    assert_true(s != std::string_view(""));
   }
-
   {
     char const buf[] = "hello, world!";
-    const [char; dyn]^ p_buf = buf;
-    std2::string s{p_buf};
-    assert_eq(s.size(), 14u); // null terminator
-    assert_eq(s.capacity(), 14u);
-    assert_true(s == std2::string_view(p_buf));
-    assert_true(s != std2::string_view(""));
+    std::span<const char> p_buf = buf;
+    std::string s(p_buf.begin(), p_buf.end());
+    assert_eq(s.size(), 14u);
+    assert_true(s == std::string_view(p_buf.begin(), p_buf.end()));
+    assert_true(s != std::string_view(""));
   }
-
   {
-    std2::string_view sv = "hello, world!";
-    std2::string s(sv);
+    std::string_view sv = "hello, world!";
+    std::string s(sv);
     assert_eq(s.size(), 13u);
-    assert_eq(s.capacity(), 13u);
     assert_true(s == sv);
-    assert_true(s != std2::string_view(""));
+    assert_true(s != std::string_view(""));
   }
 }
-
-void string_append() safe
-{
+void string_append() {
   {
-    std2::string_view sv1 = "if I only had the heart";
-    std2::string_view sv2 = " to find out exactly who you are";
-
-    std2::string s(sv1);
-    mut s.append(sv2);
-
+    std::string_view sv1 = "if I only had the heart";
+    std::string_view sv2 = " to find out exactly who you are";
+    std::string s(sv1);
+    s.append(sv2);
     assert_eq(s.size(), sv1.size() + sv2.size());
-    assert_eq(s.capacity(), s.size());
-    assert_eq(s, std2::string_view("if I only had the heart to find out exactly who you are"));
-    assert_true(s != std2::string_view(""));
+    assert_eq(s, std::string_view("if I only had the heart to find out exactly who you are"));
+    assert_true(s != std::string_view(""));
   }
-
   {
-    std2::string_view sv1 = "if I only had the heart";
-    std2::string_view sv2 = " to find out exactly who you are";
-
-    std2::string s1(sv1);
-    std2::string s2(sv2);
-
-    std2::string s(s1 + s2);
-
+    std::string_view sv1 = "if I only had the heart";
+    std::string_view sv2 = " to find out exactly who you are";
+    std::string s1(sv1);
+    std::string s2(sv2);
+    std::string s(s1 + s2);
     assert_eq(s.size(), sv1.size() + sv2.size());
-    assert_eq(s.capacity(), s.size());
-    assert_eq(s, std2::string_view("if I only had the heart to find out exactly who you are"));
-    assert_true(s != std2::string_view(""));
+    assert_eq(s, std::string_view("if I only had the heart to find out exactly who you are"));
+    assert_true(s != std::string_view(""));
   }
 }
-
-void literal_test() safe
-{
-  using namespace std2::literals::string_literals;
-
+void literal_test() {
+  using namespace std::literals::string_literals;
   {
-    std2::string s = "hello, world!"s2;
-    assert_true(s == std2::string_view("hello, world!"));
+    std::string s = "hello, world!"s;
+    assert_true(s == std::string_view("hello, world!"));
   }
-
   {
-    std2::u8string s = u8"hello, world!"s2;
-    assert_true(s == std2::u8string_view(u8"hello, world!"));
+    std::u8string s = u8"hello, world!"s;
+    assert_true(s == std::u8string_view(u8"hello, world!"));
   }
   {
-    std2::u16string s = u"hello, world!"s2;
-    assert_true(s == std2::u16string_view(u"hello, world!"));
+    std::u16string s = u"hello, world!"s;
+    assert_true(s == std::u16string_view(u"hello, world!"));
   }
   {
-    std2::u32string s = U"hello, world!"s2;
-    assert_true(s == std2::u32string_view(U"hello, world!"));
+    std::u32string s = U"hello, world!"s;
+    assert_true(s == std::u32string_view(U"hello, world!"));
   }
   {
-    std2::wstring s = L"hello, world!"s2;
-    assert_true(s == std2::wstring_view(L"hello, world!"));
+    std::wstring s = L"hello, world!"s;
+    assert_true(s == std::wstring_view(L"hello, world!"));
   }
-
 }
-
-int main() safe
-{
+int main() {
   string_constructor();
   string_append();
   literal_test();
```
