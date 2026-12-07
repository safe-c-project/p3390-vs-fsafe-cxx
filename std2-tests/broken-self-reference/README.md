# broken/self_reference. broken

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

Known Circle failure; intended verdict inferred as rejects (object stores a shared borrow of itself while assigning its own field). We also report the reference field and the overlapping argument.

## Original

```cpp
#feature on safety

template<class T+>
choice optional {
  some(T),
  default none;
};

struct X/(a) {
  mutable int x;
  optional<X const^/a> b;
};

int main()
{
  X x{1234, .none};
  x.b = .some(^x);
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of broken/self_reference: an object stores a shared borrow of itself in one of its own
// fields.
#include <functional>
#include <optional>
struct X {
  mutable int x{};
  std::optional<std::reference_wrapper<const X>> b;
};
int main() {
  X x{1234, std::nullopt};
  x.b = std::cref(x);
}
```

Compiler output:

```text
ours.cpp:6:15: error: a 'mutable' field is not allowed in Safe C++; const methods must not change the object
    6 |   mutable int x{};
      |               ^
ours.cpp:7:50: error: std::reference_wrapper is not allowed in Safe C++; it is not on the Safe C++ library list yet
    7 |   std::optional<std::reference_wrapper<const X>> b;
      |                                                  ^
ours.cpp:7:50: error: a field holding a raw pointer, reference or view is not allowed in Safe C++; store an owning type (std::string, std::vector, std::unique_ptr, std::shared_ptr) or an index
ours.cpp:11:9: error: an argument that overlaps a mutable reference argument is not allowed in Safe C++; pass the object once, or copy what the call needs first
   11 |   x.b = std::cref(x);
      |         ^
ours.cpp:11:19: error: this points into 'x', which a later call may move or free before this is used
   11 |   x.b = std::cref(x);
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,18 +1,12 @@
-#feature on safety
-
-template<class T+>
-choice optional {
-  some(T),
-  default none;
+// Port of broken/self_reference: an object stores a shared borrow of itself in one of its own
+// fields.
+#include <functional>
+#include <optional>
+struct X {
+  mutable int x{};
+  std::optional<std::reference_wrapper<const X>> b;
 };
-
-struct X/(a) {
-  mutable int x;
-  optional<X const^/a> b;
-};
-
-int main()
-{
-  X x{1234, .none};
-  x.b = .some(^x);
+int main() {
+  X x{1234, std::nullopt};
+  x.b = std::cref(x);
 }
```
