# 75. 2.8.3 Non-static member functions with lifetimes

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

Member functions of a class with a lifetime: self-parameter syntax (supported in Circle) and ^, const^ and rel ref-qualifiers (proposed, not implemented). C++23 has explicit object parameters and &, const & and && qualifiers, and with Foo as a view class we accept func2 to func5 but refuse func1, since `this Foo &self` is a non-const reference to a view.

## Original

```cpp
struct Foo/a {
  // Self parameter syntax. Supported.
  void func1(Foo^/a self, int x) safe;

  // Equivalent abbreviated self parameter syntax. Supported.
  void func2(self^, int x) safe;

  // Possible non-static member function syntax.
  // Bind a mutable borrow.
  void func3(int x) ^ safe;

  // Bind a shared borrow.
  void func4(int x) const^ safe;

  // Bind a consuming object. cv-qualifiers are unsupported.
  void func5(int x) rel safe;
};
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 75: member functions of a class with a lifetime (Foo/a): self-parameter syntax (supported)
// and ^, const^, rel ref-qualifiers (proposed). C++23 has explicit object parameters and
// & / const & / && ref-qualifiers; Foo binds a lifetime by being a [[gsl::Pointer]] view class.
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>

struct [[gsl::Pointer]] Foo {
  std::string_view v;

  explicit Foo(std::string_view s) : v(s) {}

  // Self parameter syntax.
  void func1(this Foo &self, int x) { self.v.remove_prefix(x); }

  // Abbreviated self parameter: an ordinary non-const member.
  void func2(int x) { v.remove_prefix(x); }

  // Bind a mutable borrow.
  void func3(int x) & { v.remove_prefix(x); }

  // Bind a shared borrow.
  void func4(int x) const & { std::printf("%zu %d\n", v.size(), x); }

  // Bind a consuming object.
  std::string_view func5(int x) && { return v.substr(x); }
};

int main() {
  std::string s = "abcdefgh";
  Foo foo{s};
  foo.func1(1);
  foo.func2(1);
  foo.func3(1);
  foo.func4(4);
  std::string_view r = std::move(foo).func5(1);
  std::printf("%zu\n", r.size());
}
```

Compiler output:

```text
ours.cpp:15:14: error: this points into 'self', which a later call may move or free before this is used
   15 |   void func1(this Foo &self, int x) { self.v.remove_prefix(x); }
      |              ^~~~~~~~~~~~~~
ours.cpp:15:46: note: this call may move or free what 'self' holds
   15 |   void func1(this Foo &self, int x) { self.v.remove_prefix(x); }
      |                                       ~~~~~~~^~~~~~~~~~~~~~~~
ours.cpp:15:44: note: this is used here; keep an index instead of a reference, iterator or view, or take it again after the call
   15 |   void func1(this Foo &self, int x) { self.v.remove_prefix(x); }
      |                                       ~~~~~^
ours.cpp:15:24: error: a parameter that is a non-const reference to a reference, pointer, view or iterator is not allowed in Safe C++; return the new view or iterator instead
   15 |   void func1(this Foo &self, int x) { self.v.remove_prefix(x); }
      |                        ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,17 +1,39 @@
-struct Foo/a {
-  // Self parameter syntax. Supported.
-  void func1(Foo^/a self, int x) safe;
+// Circle 75: member functions of a class with a lifetime (Foo/a): self-parameter syntax (supported)
+// and ^, const^, rel ref-qualifiers (proposed). C++23 has explicit object parameters and
+// & / const & / && ref-qualifiers; Foo binds a lifetime by being a [[gsl::Pointer]] view class.
+#include <cstdio>
+#include <string>
+#include <string_view>
+#include <utility>
 
-  // Equivalent abbreviated self parameter syntax. Supported.
-  void func2(self^, int x) safe;
+struct [[gsl::Pointer]] Foo {
+  std::string_view v;
 
-  // Possible non-static member function syntax.
+  explicit Foo(std::string_view s) : v(s) {}
+
+  // Self parameter syntax.
+  void func1(this Foo &self, int x) { self.v.remove_prefix(x); }
+
+  // Abbreviated self parameter: an ordinary non-const member.
+  void func2(int x) { v.remove_prefix(x); }
+
   // Bind a mutable borrow.
-  void func3(int x) ^ safe;
+  void func3(int x) & { v.remove_prefix(x); }
 
   // Bind a shared borrow.
-  void func4(int x) const^ safe;
+  void func4(int x) const & { std::printf("%zu %d\n", v.size(), x); }
 
-  // Bind a consuming object. cv-qualifiers are unsupported.
-  void func5(int x) rel safe;
-};
\ No newline at end of file
+  // Bind a consuming object.
+  std::string_view func5(int x) && { return v.substr(x); }
+};
+
+int main() {
+  std::string s = "abcdefgh";
+  Foo foo{s};
+  foo.func1(1);
+  foo.func2(1);
+  foo.func3(1);
+  foo.func4(4);
+  std::string_view r = std::move(foo).func5(1);
+  std::printf("%zu\n", r.size());
+}
```
