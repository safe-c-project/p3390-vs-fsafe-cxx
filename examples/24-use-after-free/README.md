# 24. 2.2.1 Use-after-free

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** expressed differently, we reject safe code.

basic_string_view/(a) is tied to the string it views, and basic_string returns one from str() and from a conversion operator. We refuse the conversion operator because the checker does not see implicit conversions; with only the named str() method the view class is accepted and a view of a dead temporary is caught.

## Original

```cpp
class basic_string_view/(a) {
public:
  basic_string_view(const [value_type; dyn]^/a str, no_utf_check) noexcept
    : p_(str) { }
};

class basic_string {
public:
  basic_string_view<value_type> str(self const^) noexcept safe {
    using no_utf_check = typename basic_string_view<value_type>::no_utf_check;
    unsafe { return basic_string_view<value_type>(self.slice(), no_utf_check{}); }
  }

  operator basic_string_view<value_type>(self const^) noexcept safe {
    return self.str();
  }
  ...
};
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 24: basic_string_view/(a) is tied to the string it views; basic_string::str() and the
// conversion operator return a view of self. Here the view is a [[gsl::Pointer]] class.
#include <cstdio>
#include <span>
#include <string>
#include <utility>

class [[gsl::Pointer]] my_string_view {
  std::span<const char> p_;

public:
  explicit my_string_view(std::span<const char> str) noexcept : p_(str) {}
  std::size_t size() const { return p_.size(); }
  char operator[](std::size_t i) const { return p_[i]; }
};

class my_string {
  std::string s_{};

public:
  explicit my_string(std::string s) : s_(std::move(s)) {}
  my_string_view str() const { return my_string_view(std::span<const char>(s_)); }
  operator my_string_view() const { return str(); }
};

int main() {
  my_string s("Hello");
  my_string_view sv = s;
  std::printf("%zu %c\n", sv.size(), sv[0]);
}
```

Compiler output:

```text
ours.cpp:23:3: error: a conversion operator to a reference, pointer or view is not allowed in Safe C++; the borrow checker does not see implicit conversions; write a named method
   23 |   operator my_string_view() const { return str(); }
      |   ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,18 +1,30 @@
-class basic_string_view/(a) {
+// Circle 24: basic_string_view/(a) is tied to the string it views; basic_string::str() and the
+// conversion operator return a view of self. Here the view is a [[gsl::Pointer]] class.
+#include <cstdio>
+#include <span>
+#include <string>
+#include <utility>
+
+class [[gsl::Pointer]] my_string_view {
+  std::span<const char> p_;
+
 public:
-  basic_string_view(const [value_type; dyn]^/a str, no_utf_check) noexcept
-    : p_(str) { }
+  explicit my_string_view(std::span<const char> str) noexcept : p_(str) {}
+  std::size_t size() const { return p_.size(); }
+  char operator[](std::size_t i) const { return p_[i]; }
 };
 
-class basic_string {
+class my_string {
+  std::string s_{};
+
 public:
-  basic_string_view<value_type> str(self const^) noexcept safe {
-    using no_utf_check = typename basic_string_view<value_type>::no_utf_check;
-    unsafe { return basic_string_view<value_type>(self.slice(), no_utf_check{}); }
-  }
+  explicit my_string(std::string s) : s_(std::move(s)) {}
+  my_string_view str() const { return my_string_view(std::span<const char>(s_)); }
+  operator my_string_view() const { return str(); }
+};
 
-  operator basic_string_view<value_type>(self const^) noexcept safe {
-    return self.str();
-  }
-  ...
-};
\ No newline at end of file
+int main() {
+  my_string s("Hello");
+  my_string_view sv = s;
+  std::printf("%zu %c\n", sv.size(), sv[0]);
+}
```
