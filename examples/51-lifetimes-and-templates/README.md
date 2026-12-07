# 51. 2.2.11 Lifetimes and templates

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | accepts |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** expressed differently, same verdict.

The ordinary is_same definition, which must say true for is_same<string_view, string_view>. It is plain C++ with no lifetime in the types, and the assertion is accepted.

## Original

```cpp
template<typename T0, typename T1>
struct is_same {
  static constexpr bool value = false;
};
template<typename T>
struct is_same<T, T> {
  static constexpr bool value = true;
};
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 51: the plain is_same definition; it must say true for is_same<string_view, string_view>.
#include <string_view>

template <typename T0, typename T1> struct is_same {
  static constexpr bool value = false;
};
template <typename T> struct is_same<T, T> {
  static constexpr bool value = true;
};

static_assert(is_same<std::string_view, std::string_view>::value);

int main() {}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,8 +1,13 @@
-template<typename T0, typename T1>
-struct is_same {
+// Circle 51: the plain is_same definition; it must say true for is_same<string_view, string_view>.
+#include <string_view>
+
+template <typename T0, typename T1> struct is_same {
   static constexpr bool value = false;
 };
-template<typename T>
-struct is_same<T, T> {
+template <typename T> struct is_same<T, T> {
   static constexpr bool value = true;
-};
\ No newline at end of file
+};
+
+static_assert(is_same<std::string_view, std::string_view>::value);
+
+int main() {}
```
