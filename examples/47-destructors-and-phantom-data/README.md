# 47. 2.2.9 Destructors and phantom data

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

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

Ported the DropOnly=false half (destructor reads a dangling borrow, a real use after free); we refuse the view-holding field, not the drop; the drop_only half has no C++ analog.

## Original

```cpp
#feature on safety

template<typename T+, bool DropOnly>
struct Vec {
  Vec() safe { }

  [[unsafe::drop_only(T)]] ~Vec() safe requires(DropOnly);
                           ~Vec() safe requires(!DropOnly);

  void push(self^, T rhs) safe;

  // T is a phantom data member of Vec. The non-trivial dtor will
  // use the lifetimes of T, raising a borrow checker error if
  // T is not drop_only.
  T __phantom_data;
};

template<typename T, bool DropOnly>
void test() safe {
  Vec<const T^, DropOnly> vec { };
  {
    T x = 101;
    mut vec.push(^x);
  }

  // Use of vec is ill-formed due to drop of x above.
  // int y = 102;
  // mut vec.push(^y);

  // Should be ill-formed due to drop check.
  drp vec;
}

int main() safe {
  test<int, true>();
  test<int, false>();
}
```

## -fsafe-cxx version (rejects)

```cpp
// Example 47 (DropOnly=false case): a container whose user destructor reads its elements
// is destroyed while holding a borrow to an out-of-scope local.
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

template <typename T> struct Vec {
  std::vector<T> v;
  void push(T rhs) { v.push_back(rhs); }
  // Not drop-only: the destructor uses T (reads through the borrow).
  ~Vec() {
    for (const auto &e : v)
      std::printf("%.*s\n", static_cast<int>(e.size()), e.data());
  }
};

int main() {
  Vec<std::string_view> vec{};
  {
    std::string x = "a string too long for the small-string buffer";
    vec.push(x);
  }
  // vec's destructor reads the dangling borrow when it goes out of scope.
}
```

Compiler output:

```text
ours.cpp:9:18: error: a field holding a raw pointer, reference or view is not allowed in Safe C++; store an owning type (std::string, std::vector, std::unique_ptr, std::shared_ptr) or an index
    9 |   std::vector<T> v;
      |                  ^
ours.cpp:19:25: note: in instantiation of template class 'Vec<std::string_view>' requested here
   19 |   Vec<std::string_view> vec{};
      |                         ^
ours.cpp:19:25: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
   19 |   Vec<std::string_view> vec{};
      |                         ^
ours.cpp:19:28: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
   19 |   Vec<std::string_view> vec{};
      |                            ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,37 +1,25 @@
-#feature on safety
+// Example 47 (DropOnly=false case): a container whose user destructor reads its elements
+// is destroyed while holding a borrow to an out-of-scope local.
+#include <cstdio>
+#include <string>
+#include <string_view>
+#include <vector>
 
-template<typename T+, bool DropOnly>
-struct Vec {
-  Vec() safe { }
-
-  [[unsafe::drop_only(T)]] ~Vec() safe requires(DropOnly);
-                           ~Vec() safe requires(!DropOnly);
-
-  void push(self^, T rhs) safe;
-
-  // T is a phantom data member of Vec. The non-trivial dtor will
-  // use the lifetimes of T, raising a borrow checker error if
-  // T is not drop_only.
-  T __phantom_data;
+template <typename T> struct Vec {
+  std::vector<T> v;
+  void push(T rhs) { v.push_back(rhs); }
+  // Not drop-only: the destructor uses T (reads through the borrow).
+  ~Vec() {
+    for (const auto &e : v)
+      std::printf("%.*s\n", static_cast<int>(e.size()), e.data());
+  }
 };
 
-template<typename T, bool DropOnly>
-void test() safe {
-  Vec<const T^, DropOnly> vec { };
+int main() {
+  Vec<std::string_view> vec{};
   {
-    T x = 101;
-    mut vec.push(^x);
+    std::string x = "a string too long for the small-string buffer";
+    vec.push(x);
   }
-
-  // Use of vec is ill-formed due to drop of x above.
-  // int y = 102;
-  // mut vec.push(^y);
-
-  // Should be ill-formed due to drop check.
-  drp vec;
+  // vec's destructor reads the dangling borrow when it goes out of scope.
 }
-
-int main() safe {
-  test<int, true>();
-  test<int, false>();
-}
\ No newline at end of file
```
