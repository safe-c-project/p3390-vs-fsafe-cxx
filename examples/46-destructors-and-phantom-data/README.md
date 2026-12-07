# 46. 2.2.9 Destructors and phantom data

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

Vec holds its elements behind T* and declares `T __phantom_data` so the drop check knows its destructor may use T. In C++ Vec is a [[gsl::Owner]] class whose destructor is __unsafe; it is accepted. There is no drop check to inform: a container of your own may not hold borrows at all (ours-holds-borrow.cpp is refused), so its destructor never sees a dead object.

**What Circle can say that -fsafe-cxx cannot:** Phantom data and a drop check: a container of borrows whose destructor does not touch them.

## Original

```cpp
template<typename T+>
struct Vec {
  ~Vec() safe;

  // Pointer to the data. Since T* has a trivial destructor, template
  // lifetime parameters of T are not used by Vec's dtor.
  T* _data;

  // For the purpose of drop check, declare a member of type T.
  // This is a phantom data member that does not effect data
  // layout or initialization.
  T __phantom_data;
};
```

## Variant ours-holds-borrow.cpp (rejects)

```cpp
// Circle 46: Vec keeps its elements behind T* and declares `T __phantom_data` so the drop check
// knows the destructor may use T. C++ has no phantom member. A [[gsl::Owner]] container is
// checked more strictly instead: it may not outlive anything its elements borrow, whether or
// not the destructor touches them.
#include <memory>
#include <string>
#include <string_view>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <typename T> struct [[gsl::Owner]] Vec {
  Vec() = default;
  Vec(const Vec &) = delete;
  Vec &operator=(const Vec &) = delete;
  __unsafe ~Vec() { std::allocator<T>().deallocate(_data, 1); }

  // Pointer to the data.
  T *_data = nullptr;
};

// A container of borrows: refused, so its destructor can never see a dead object.
int main() {
  Vec<std::string_view> v;
  std::string s = "x";
}
```

Compiler output:

```text
ours-holds-borrow.cpp:25:25: error: a variable whose type holds a borrow inside a class is not allowed in Safe C++; keep the reference, view or iterator in a variable of its own
   25 |   Vec<std::string_view> v;
      |                         ^
ours-holds-borrow.cpp:25:25: error: a temporary of a class that holds a borrow is not allowed in Safe C++; the checker cannot follow the borrow inside it; pass the reference, view or iterator itself
2 errors generated.
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 46: Vec keeps its elements behind T* and declares `T __phantom_data` so the drop check
// knows the destructor may use T. C++ has no phantom member. A [[gsl::Owner]] container is
// checked more strictly instead: it may not outlive anything its elements borrow, whether or
// not the destructor touches them.
#include <memory>
#include <string>
#include <string_view>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <typename T> struct [[gsl::Owner]] Vec {
  Vec() = default;
  Vec(const Vec &) = delete;
  Vec &operator=(const Vec &) = delete;
  __unsafe ~Vec() { std::allocator<T>().deallocate(_data, 1); }

  // Pointer to the data.
  T *_data = nullptr;
};

int main() { Vec<int> v; }
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,13 +1,23 @@
-template<typename T+>
-struct Vec {
-  ~Vec() safe;
+// Circle 46: Vec keeps its elements behind T* and declares `T __phantom_data` so the drop check
+// knows the destructor may use T. C++ has no phantom member. A [[gsl::Owner]] container is
+// checked more strictly instead: it may not outlive anything its elements borrow, whether or
+// not the destructor touches them.
+#include <memory>
+#include <string>
+#include <string_view>
 
-  // Pointer to the data. Since T* has a trivial destructor, template
-  // lifetime parameters of T are not used by Vec's dtor.
-  T* _data;
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
 
-  // For the purpose of drop check, declare a member of type T.
-  // This is a phantom data member that does not effect data
-  // layout or initialization.
-  T __phantom_data;
-};
\ No newline at end of file
+template <typename T> struct [[gsl::Owner]] Vec {
+  Vec() = default;
+  Vec(const Vec &) = delete;
+  Vec &operator=(const Vec &) = delete;
+  __unsafe ~Vec() { std::allocator<T>().deallocate(_data, 1); }
+
+  // Pointer to the data.
+  T *_data = nullptr;
+};
+
+int main() { Vec<int> v; }
```
