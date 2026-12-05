# 49. 2.2.11 Lifetimes and templates

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.11 Lifetimes and templates.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | rejects |

**Result:** no -fsafe-cxx form.

Pair<T0+, T1+> invents a template lifetime parameter for each view it holds, so Pair<string_view, string_view> is a lifetime binder. The closest C++ instantiation is refused because a field holding a view is not allowed.

**What Circle can say that -fsafe-cxx cannot:** A generic aggregate that holds borrows, with lifetimes taken from its template arguments.

## Circle (from the proposal)

```cpp
template<typename T0+, typename T1+>
struct Pair {
  T0 first;
  T1 second;
};

class string_view/(a);
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 49: Pair<T0+, T1+> invents a template lifetime parameter for each view it holds,
// so Pair<string_view, string_view> is a lifetime binder.
#include <cstdio>
#include <string>
#include <string_view>

template <typename T0, typename T1> struct Pair {
  T0 first;
  T1 second;
};

int main() {
  std::string a = "a", b = "b";
  Pair<std::string_view, std::string_view> p{a, b};
  std::printf("%zu\n", p.first.size() + p.second.size());
}
```

Compiler output:

```text
ours.cpp:8:6: error: a field holding a raw pointer, reference or view is not allowed in Safe C++; store an owning type (std::string, std::vector, std::unique_ptr, std::shared_ptr) or an index
    8 |   T0 first;
      |      ^
ours.cpp:14:44: note: in instantiation of template class 'Pair<std::string_view, std::string_view>' requested here
   14 |   Pair<std::string_view, std::string_view> p{a, b};
      |                                            ^
ours.cpp:9:6: error: a field holding a raw pointer, reference or view is not allowed in Safe C++; store an owning type (std::string, std::vector, std::unique_ptr, std::shared_ptr) or an index
    9 |   T1 second;
      |      ^
ours.cpp:14:44: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
   14 |   Pair<std::string_view, std::string_view> p{a, b};
      |                                            ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,7 +1,16 @@
-template<typename T0+, typename T1+>
-struct Pair {
+// Circle 49: Pair<T0+, T1+> invents a template lifetime parameter for each view it holds,
+// so Pair<string_view, string_view> is a lifetime binder.
+#include <cstdio>
+#include <string>
+#include <string_view>
+
+template <typename T0, typename T1> struct Pair {
   T0 first;
   T1 second;
 };
 
-class string_view/(a);
\ No newline at end of file
+int main() {
+  std::string a = "a", b = "b";
+  Pair<std::string_view, std::string_view> p{a, b};
+  std::printf("%zu\n", p.first.size() + p.second.size());
+}
```
