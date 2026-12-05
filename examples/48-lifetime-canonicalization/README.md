# 48. 2.2.10 Lifetime canonicalization

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.2.10 Lifetime canonicalization.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

**Result:** no -fsafe-cxx form.

Lifetime parameters and outlives-constraints are part of a function type, so F1 != F2 and F2 != F4, while F2 == F3 and F4 == F5 after canonicalization. Without lifetimes in the type all five aliases are the same type; the closest program asserts that and is accepted.

**What Circle can say that -fsafe-cxx cannot:** Function types that differ by their lifetime parameters and outlives-constraints.

## Circle (from the proposal)

```cpp
#feature on safety

// Two distinct lifetimes with no constraint.
using F1 = void/(a, b)(int^/a, int^/b) safe;

// These are the same.
using F2 = void/(a, b where a : b)(int^/a, int^/b) safe;
using F3 = void/(a, b where b : a)(int^/b, int^/a) safe;
static_assert(F2 == F3);

// They differ from F1, due to the outlives-constraint.
static_assert(F1 != F2);

// These are the same.
using F4 = void/(a, b where a : b, b : a)(int^/a, int^/b) safe;
using F5 = void/(a)                      (int^/a, int^/a) safe;
static_assert(F4 == F5);

// They differ from F2, due to the constraint going both directions.
static_assert(F2 != F4);
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 48: lifetime parameterizations and outlives-constraints are part of a function type,
// so F1 != F2 and F2 != F4. Without lifetimes in the type, all five are the same type.
#include <type_traits>

using F1 = void(int &, int &);
using F2 = void(int &, int &);
using F3 = void(int &, int &);
using F4 = void(int &, int &);
using F5 = void(int &, int &);

static_assert(std::is_same_v<F2, F3>);
static_assert(std::is_same_v<F1, F2>); // Circle: F1 != F2
static_assert(std::is_same_v<F4, F5>);
static_assert(std::is_same_v<F2, F4>); // Circle: F2 != F4

int main() {}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,20 +1,16 @@
-#feature on safety
+// Circle 48: lifetime parameterizations and outlives-constraints are part of a function type,
+// so F1 != F2 and F2 != F4. Without lifetimes in the type, all five are the same type.
+#include <type_traits>
 
-// Two distinct lifetimes with no constraint.
-using F1 = void/(a, b)(int^/a, int^/b) safe;
+using F1 = void(int &, int &);
+using F2 = void(int &, int &);
+using F3 = void(int &, int &);
+using F4 = void(int &, int &);
+using F5 = void(int &, int &);
 
-// These are the same.
-using F2 = void/(a, b where a : b)(int^/a, int^/b) safe;
-using F3 = void/(a, b where b : a)(int^/b, int^/a) safe;
-static_assert(F2 == F3);
+static_assert(std::is_same_v<F2, F3>);
+static_assert(std::is_same_v<F1, F2>); // Circle: F1 != F2
+static_assert(std::is_same_v<F4, F5>);
+static_assert(std::is_same_v<F2, F4>); // Circle: F2 != F4
 
-// They differ from F1, due to the outlives-constraint.
-static_assert(F1 != F2);
-
-// These are the same.
-using F4 = void/(a, b where a : b, b : a)(int^/a, int^/b) safe;
-using F5 = void/(a)                      (int^/a, int^/a) safe;
-static_assert(F4 == F5);
-
-// They differ from F2, due to the constraint going both directions.
-static_assert(F2 != F4);
\ No newline at end of file
+int main() {}
```
