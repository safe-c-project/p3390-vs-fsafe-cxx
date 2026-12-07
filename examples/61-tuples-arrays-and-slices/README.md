# 61. 2.4.1 Tuples, arrays and slices

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

Nested tuples built from values and one field read out; std::tuple stands in for first-class tuples.

## Original

```cpp
#feature on safety
#include <std2.h>          // Pull in the definition of std2::tuple.

using T0 = ();             // Zero-length tuple type.
using T1 = (int, );        // One-length tuple type.
using T2 = (int, double);  // Longer tuples type.

// Nest at your leisure.
using T3 = (((int, double), float), char);

int main() {
   // Zero-length tuple expression.
  auto t0 = (,);
  static_assert(T0 == decltype(t0));

  // One-length tuple expression.
  auto t1 = (4, );
  static_assert(T1 == decltype(t1));

  // Longer tuple expression.
  auto t2 = (5, 3.14);
  static_assert(T2 == decltype(t2));

  // Nest tuples.
  auto t3 = (((1, 1.618), 3.3f), 'T');
  static_assert(T3 == decltype(t3));

  // Access the 1.618 double field:
  auto x = t3.0.0.1;
  static_assert(double == decltype(x));
}
```

## -fsafe-cxx version (accepts)

```cpp
// Example 61: nested tuples built from values; read one field out of a nested tuple.
#include <tuple>
#include <type_traits>

using T0 = std::tuple<>;
using T1 = std::tuple<int>;
using T2 = std::tuple<int, double>;
using T3 = std::tuple<std::tuple<std::tuple<int, double>, float>, char>;

int main() {
  auto t0 = std::make_tuple();
  static_assert(std::is_same_v<T0, decltype(t0)>);

  auto t1 = std::make_tuple(4);
  static_assert(std::is_same_v<T1, decltype(t1)>);

  auto t2 = std::make_tuple(5, 3.14);
  static_assert(std::is_same_v<T2, decltype(t2)>);

  auto t3 = std::make_tuple(std::make_tuple(std::make_tuple(1, 1.618), 3.3f), 'T');
  static_assert(std::is_same_v<T3, decltype(t3)>);

  auto x = std::get<1>(std::get<0>(std::get<0>(t3)));
  static_assert(std::is_same_v<double, decltype(x)>);
  return x > 1.6 ? 0 : 1;
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,31 +1,26 @@
-#feature on safety
-#include <std2.h>          // Pull in the definition of std2::tuple.
+// Example 61: nested tuples built from values; read one field out of a nested tuple.
+#include <tuple>
+#include <type_traits>
 
-using T0 = ();             // Zero-length tuple type.
-using T1 = (int, );        // One-length tuple type.
-using T2 = (int, double);  // Longer tuples type.
+using T0 = std::tuple<>;
+using T1 = std::tuple<int>;
+using T2 = std::tuple<int, double>;
+using T3 = std::tuple<std::tuple<std::tuple<int, double>, float>, char>;
 
-// Nest at your leisure.
-using T3 = (((int, double), float), char);
-
 int main() {
-   // Zero-length tuple expression.
-  auto t0 = (,);
-  static_assert(T0 == decltype(t0));
+  auto t0 = std::make_tuple();
+  static_assert(std::is_same_v<T0, decltype(t0)>);
 
-  // One-length tuple expression.
-  auto t1 = (4, );
-  static_assert(T1 == decltype(t1));
+  auto t1 = std::make_tuple(4);
+  static_assert(std::is_same_v<T1, decltype(t1)>);
 
-  // Longer tuple expression.
-  auto t2 = (5, 3.14);
-  static_assert(T2 == decltype(t2));
+  auto t2 = std::make_tuple(5, 3.14);
+  static_assert(std::is_same_v<T2, decltype(t2)>);
 
-  // Nest tuples.
-  auto t3 = (((1, 1.618), 3.3f), 'T');
-  static_assert(T3 == decltype(t3));
+  auto t3 = std::make_tuple(std::make_tuple(std::make_tuple(1, 1.618), 3.3f), 'T');
+  static_assert(std::is_same_v<T3, decltype(t3)>);
 
-  // Access the 1.618 double field:
-  auto x = t3.0.0.1;
-  static_assert(double == decltype(x));
-}
\ No newline at end of file
+  auto x = std::get<1>(std::get<0>(std::get<0>(t3)));
+  static_assert(std::is_same_v<double, decltype(x)>);
+  return x > 1.6 ? 0 : 1;
+}
```
