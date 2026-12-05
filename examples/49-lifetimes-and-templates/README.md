# 49. 2.2.11 Lifetimes and templates

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.11 Lifetimes and templates.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | declaration | accepts |

**Result:** expressed differently, same verdict.

Pair<T0+, T1+> gives each view it holds its own lifetime. In -fsafe-cxx a pair of views is a [[gsl::Pointer]] view class (ours.cpp), accepted, with one lifetime covering both sources: changing either one while the pair is live is refused (ours-invalidated.cpp). A generic aggregate Pair<string_view, string_view> with public fields is refused (ours-generic.cpp).

**What Circle can say that -fsafe-cxx cannot:** Separate lifetimes for the two halves, and a generic aggregate whose fields are views; ours ties both halves to one lifetime and needs a class with a constructor.

## Circle (from the proposal)

```cpp
template<typename T0+, typename T1+>
struct Pair {
  T0 first;
  T1 second;
};

class string_view/(a);
```

## Variant ours-generic.cpp (rejects)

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
ours-generic.cpp:8:6: error: a field holding a raw pointer, reference or view is not allowed in Safe C++; store an owning type (std::string, std::vector, std::unique_ptr, std::shared_ptr) or an index
    8 |   T0 first;
      |      ^
ours-generic.cpp:14:44: note: in instantiation of template class 'Pair<std::string_view, std::string_view>' requested here
   14 |   Pair<std::string_view, std::string_view> p{a, b};
      |                                            ^
ours-generic.cpp:9:6: error: a field holding a raw pointer, reference or view is not allowed in Safe C++; store an owning type (std::string, std::vector, std::unique_ptr, std::shared_ptr) or an index
    9 |   T1 second;
      |      ^
ours-generic.cpp:14:44: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
   14 |   Pair<std::string_view, std::string_view> p{a, b};
      |                                            ^
```

## Variant ours-invalidated.cpp (rejects)

```cpp
// The same pair: reassigning one source ends the pair's borrow.
#include <cstdio>
#include <string>
#include <string_view>
class [[gsl::Pointer]] Pair {
  std::string_view first_, second_;
public:
  Pair(std::string_view a, std::string_view b) : first_(a), second_(b) {}
  std::size_t size() const { return first_.size() + second_.size(); }
};
int main() {
  std::string a = "a", b = "b";
  Pair p{a, b};
  b = std::string(100, 'x');
  std::printf("%zu\n", p.size());
}
```

Compiler output:

```text
ours-invalidated.cpp:13:13: error: 'p' points into 'b', which a later call may move or free before 'p' is used
   13 |   Pair p{a, b};
      |             ^
ours-invalidated.cpp:14:5: note: this call may move or free what 'b' holds
   14 |   b = std::string(100, 'x');
      |   ~~^~~~~~~~~~~~~~~~~~~~~~~
ours-invalidated.cpp:15:24: note: 'p' is used here; keep an index instead of a reference, iterator or view, or take it again after the call
   15 |   std::printf("%zu\n", p.size());
      |                        ^
1 error generated.
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 49 in -fsafe-cxx: a view class holding two views, one lifetime for both.
#include <cstdio>
#include <string>
#include <string_view>
class [[gsl::Pointer]] Pair {
  std::string_view first_, second_;
public:
  Pair(std::string_view a, std::string_view b) : first_(a), second_(b) {}
  std::size_t size() const { return first_.size() + second_.size(); }
};
int main() {
  std::string a = "a", b = "b";
  Pair p{a, b};
  std::printf("%zu\n", p.size());
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,7 +1,15 @@
-template<typename T0+, typename T1+>
-struct Pair {
-  T0 first;
-  T1 second;
+// Circle 49 in -fsafe-cxx: a view class holding two views, one lifetime for both.
+#include <cstdio>
+#include <string>
+#include <string_view>
+class [[gsl::Pointer]] Pair {
+  std::string_view first_, second_;
+public:
+  Pair(std::string_view a, std::string_view b) : first_(a), second_(b) {}
+  std::size_t size() const { return first_.size() + second_.size(); }
 };
-
-class string_view/(a);
\ No newline at end of file
+int main() {
+  std::string a = "a", b = "b";
+  Pair p{a, b};
+  std::printf("%zu\n", p.size());
+}
```
