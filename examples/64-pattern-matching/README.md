# 64. 2.5.1 Pattern matching

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.5.1 Pattern matching.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

**Result:** no -fsafe-cxx form.

A match with value, range, variant-type, structured-binding, guard and wildcard patterns; removing the wildcard is an exhaustiveness error. The closest C++ switches on std::variant::index() with checked std::get and is accepted, but nothing checks exhaustiveness and every pattern is spelled out by hand.

**What Circle can say that -fsafe-cxx cannot:** Pattern matching with compile-time exhaustiveness checking.

## Circle (from the proposal)

```cpp
#feature on safety
#include <std2.h>

choice Primitive {
  i8(int8_t),
  i16(int16_t),
  i32(int32_t),
  i64(int64_t),
  i64_2(int64_t),
  i64_3(int64_t),
  pair(int, int),
  s(std2::string)
};

int test(Primitive obj) noexcept safe {
  return match(obj) {
    // Match 1, 2, 4, or 8 for either i32 or i64.
    .i32(1|2|4|8) | .i64(1|2|4|8)   => 1;

    // Match less than 0. ..a is half-open interval.
    .i32(..0)                       => 2;

    // Match 100 to 200 inclusive. ..= is closed interval.
    .i32(100..=200)                 => 3;

    // variant-style access. Match all alternatives with
    // a `int64_t` type. In this case, i64, i64_2 or i64_3
    // matches the pattern.
    {int64_t}(500 | 1000..2000)     => 4;

    // Match a 2-tuple/aggregate. Bind declarations x and y to
    // the tuple elements. The match-guard passes when x > y.
    .pair([x, y]) if (x > y)        => 5;

    // Match everything else.
    // Comment the wildcard for an exhaustiveness error.
    _                               => 6;
  };
}
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 64: a match over a choice with value, range, variant, binding, guard and wildcard patterns.
// Closest C++: switch on std::variant::index() with checked std::get; nothing checks exhaustiveness.
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <variant>

using Primitive = std::variant<int8_t, int16_t, int32_t, int64_t, // i8 i16 i32 i64
                               int64_t, int64_t,                  // i64_2 i64_3
                               std::pair<int, int>, std::string>; // pair s

int test(const Primitive &obj) noexcept {
  switch (obj.index()) {
  case 2: {
    int32_t v = std::get<2>(obj);
    if (v == 1 || v == 2 || v == 4 || v == 8) return 1;
    if (v < 0) return 2;
    if (v >= 100 && v <= 200) return 3;
    break;
  }
  case 3:
  case 4:
  case 5: {
    int64_t v = obj.index() == 3 ? std::get<3>(obj) : obj.index() == 4 ? std::get<4>(obj) : std::get<5>(obj);
    if (obj.index() == 3 && (v == 1 || v == 2 || v == 4 || v == 8)) return 1;
    if (v == 500 || (v >= 1000 && v < 2000)) return 4;
    break;
  }
  case 6: {
    auto [x, y] = std::get<6>(obj);
    if (x > y) return 5;
    break;
  }
  }
  // Match everything else. Deleting this line is not an error in C++.
  return 6;
}

int main() {
  std::printf("%d %d %d %d\n", test(Primitive(std::in_place_index<2>, 4)),
              test(Primitive(std::in_place_index<5>, 1500)), test(Primitive(std::pair<int, int>(3, 1))),
              test(Primitive(std::string("s"))));
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,39 +1,44 @@
-#feature on safety
-#include <std2.h>
+// Circle 64: a match over a choice with value, range, variant, binding, guard and wildcard patterns.
+// Closest C++: switch on std::variant::index() with checked std::get; nothing checks exhaustiveness.
+#include <cstdint>
+#include <cstdio>
+#include <string>
+#include <utility>
+#include <variant>
 
-choice Primitive {
-  i8(int8_t),
-  i16(int16_t),
-  i32(int32_t),
-  i64(int64_t),
-  i64_2(int64_t),
-  i64_3(int64_t),
-  pair(int, int),
-  s(std2::string)
-};
+using Primitive = std::variant<int8_t, int16_t, int32_t, int64_t, // i8 i16 i32 i64
+                               int64_t, int64_t,                  // i64_2 i64_3
+                               std::pair<int, int>, std::string>; // pair s
 
-int test(Primitive obj) noexcept safe {
-  return match(obj) {
-    // Match 1, 2, 4, or 8 for either i32 or i64.
-    .i32(1|2|4|8) | .i64(1|2|4|8)   => 1;
+int test(const Primitive &obj) noexcept {
+  switch (obj.index()) {
+  case 2: {
+    int32_t v = std::get<2>(obj);
+    if (v == 1 || v == 2 || v == 4 || v == 8) return 1;
+    if (v < 0) return 2;
+    if (v >= 100 && v <= 200) return 3;
+    break;
+  }
+  case 3:
+  case 4:
+  case 5: {
+    int64_t v = obj.index() == 3 ? std::get<3>(obj) : obj.index() == 4 ? std::get<4>(obj) : std::get<5>(obj);
+    if (obj.index() == 3 && (v == 1 || v == 2 || v == 4 || v == 8)) return 1;
+    if (v == 500 || (v >= 1000 && v < 2000)) return 4;
+    break;
+  }
+  case 6: {
+    auto [x, y] = std::get<6>(obj);
+    if (x > y) return 5;
+    break;
+  }
+  }
+  // Match everything else. Deleting this line is not an error in C++.
+  return 6;
+}
 
-    // Match less than 0. ..a is half-open interval.
-    .i32(..0)                       => 2;
-
-    // Match 100 to 200 inclusive. ..= is closed interval.
-    .i32(100..=200)                 => 3;
-
-    // variant-style access. Match all alternatives with
-    // a `int64_t` type. In this case, i64, i64_2 or i64_3
-    // matches the pattern.
-    {int64_t}(500 | 1000..2000)     => 4;
-
-    // Match a 2-tuple/aggregate. Bind declarations x and y to
-    // the tuple elements. The match-guard passes when x > y.
-    .pair([x, y]) if (x > y)        => 5;
-
-    // Match everything else.
-    // Comment the wildcard for an exhaustiveness error.
-    _                               => 6;
-  };
-}
\ No newline at end of file
+int main() {
+  std::printf("%d %d %d %d\n", test(Primitive(std::in_place_index<2>, 4)),
+              test(Primitive(std::in_place_index<5>, 1500)), test(Primitive(std::pair<int, int>(3, 1))),
+              test(Primitive(std::string("s"))));
+}
```
