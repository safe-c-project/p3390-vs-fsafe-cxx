# 40. 2.2.8 Lifetime parameters

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.8 Lifetime parameters.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | accepts |

**Result:** expressed differently, same verdict.

basic_string_view/(a) declares a class that binds a lifetime. Our form is a [[gsl::Pointer]] view class, which the checker tracks like a string_view; the declaration and a use are accepted.

## Circle (from the proposal)

```cpp
template<typename char_type>
class basic_string_view/(a);
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 40: a class template that binds a lifetime, class basic_string_view/(a).
// Here a class that borrows is marked [[gsl::Pointer]]; the checker gives it the lifetime of its source.
#include <cstdio>
#include <span>
#include <string>

template <typename char_type> class [[gsl::Pointer]] basic_string_view {
  std::span<const char_type> p_;

public:
  explicit basic_string_view(std::span<const char_type> p) : p_(p) {}
  std::size_t size() const { return p_.size(); }
};

int main() {
  std::string s = "hello";
  basic_string_view<char> v(s);
  std::printf("%zu\n", v.size());
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,2 +1,19 @@
-template<typename char_type>
-class basic_string_view/(a);
\ No newline at end of file
+// Circle 40: a class template that binds a lifetime, class basic_string_view/(a).
+// Here a class that borrows is marked [[gsl::Pointer]]; the checker gives it the lifetime of its source.
+#include <cstdio>
+#include <span>
+#include <string>
+
+template <typename char_type> class [[gsl::Pointer]] basic_string_view {
+  std::span<const char_type> p_;
+
+public:
+  explicit basic_string_view(std::span<const char_type> p) : p_(p) {}
+  std::size_t size() const { return p_.size(); }
+};
+
+int main() {
+  std::string s = "hello";
+  basic_string_view<char> v(s);
+  std::printf("%zu\n", v.size());
+}
```
