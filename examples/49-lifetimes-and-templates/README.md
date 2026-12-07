# 49. 2.2.11 Lifetimes and templates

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

Pair<T0+, T1+> gives each view it holds its own lifetime. ours.cpp is the same with [[clang::lifetime_params(a, b)]]: each member borrows under its own parameter, so a view of the first member outlives the second member's source, and a view of the second used after its source dies is rejected (ours-second-dangles.cpp). Circle's template is generic over any T; ours names string_view members (ours-generic.cpp shows a generic template is refused). ours-one-lifetime.cpp is the earlier [[gsl::Pointer]] version with one lifetime for both.

**What Circle can say that -fsafe-cxx cannot:** A generic aggregate: Pair<T0, T1> over any types; ours fixes the fields to string_view and binds each lifetime in a constructor.

## Original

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
note: 16 function bodies with errors were not checked for nullable pointers, locks or lifetimes, and may have more errors
1 error generated.
```

## Variant ours-one-lifetime.cpp (accepts)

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

## Variant ours-second-dangles.cpp (rejects)

```cpp
// The same pair, but the view kept past the scope is the one into s2.
#include <cstdio>
#include <string>
#include <string_view>

struct [[clang::lifetime_params(a, b)]] Pair {
  [[clang::lifetime(a)]] std::string_view first;
  [[clang::lifetime(b)]] std::string_view second;
  [[clang::lifetimes(a = x, b = y)]] Pair(std::string_view x, std::string_view y)
      : first(x), second(y) {}
};

int main() {
  std::string s1 = "first";
  std::string_view f;
  {
    std::string s2 = "second";
    Pair p(s1, s2);
    f = p.second; // borrows s2
  }
  std::printf("%zu\n", f.size()); // error: s2 is gone
}
```

Compiler output:

```text
ours-second-dangles.cpp:18:16: error: local variable 's2' does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
   18 |     Pair p(s1, s2);
      |                ^~
ours-second-dangles.cpp:20:3: note: local variable 's2' is destroyed here
   20 |   }
      |   ^
ours-second-dangles.cpp:21:24: note: later used here
   21 |   std::printf("%zu\n", f.size()); // error: s2 is gone
      |                        ^
1 error generated.
```

## -fsafe-cxx version (accepts)

```cpp
// Pair<T0+, T1+> with string_view members: each view has its own lifetime.
#include <cstdio>
#include <string>
#include <string_view>

struct [[clang::lifetime_params(a, b)]] Pair {
  [[clang::lifetime(a)]] std::string_view first;
  [[clang::lifetime(b)]] std::string_view second;
  [[clang::lifetimes(a = x, b = y)]] Pair(std::string_view x, std::string_view y)
      : first(x), second(y) {}
};

int main() {
  std::string s1 = "first";
  std::string_view f;
  {
    std::string s2 = "second";
    Pair p(s1, s2);
    std::printf("%zu %zu\n", p.first.size(), p.second.size());
    f = p.first; // borrows s1 only
  } // s2 dies here; f does not depend on it
  std::printf("%zu\n", f.size());
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,7 +1,23 @@
-template<typename T0+, typename T1+>
-struct Pair {
-  T0 first;
-  T1 second;
+// Pair<T0+, T1+> with string_view members: each view has its own lifetime.
+#include <cstdio>
+#include <string>
+#include <string_view>
+
+struct [[clang::lifetime_params(a, b)]] Pair {
+  [[clang::lifetime(a)]] std::string_view first;
+  [[clang::lifetime(b)]] std::string_view second;
+  [[clang::lifetimes(a = x, b = y)]] Pair(std::string_view x, std::string_view y)
+      : first(x), second(y) {}
 };
 
-class string_view/(a);
\ No newline at end of file
+int main() {
+  std::string s1 = "first";
+  std::string_view f;
+  {
+    std::string s2 = "second";
+    Pair p(s1, s2);
+    std::printf("%zu %zu\n", p.first.size(), p.second.size());
+    f = p.first; // borrows s1 only
+  } // s2 dies here; f does not depend on it
+  std::printf("%zu\n", f.size());
+}
```
