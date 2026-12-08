# 64. 2.5.1 Pattern matching

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

**Result:** no -fsafe-cxx form.

A match with value, range, variant-type, structured-binding, guard and wildcard patterns; removing the wildcard is an exhaustiveness error. The C++ form is std::visit over a variant with one struct per alternative: -fsafe-cxx accepts it, and leaving out an alternative is a compile error, so exhaustiveness over alternatives is checked. Value and range patterns are written as ifs inside each case, and nothing checks those for completeness.

**What Circle can say that -fsafe-cxx cannot:** match syntax: value, range and or-patterns, and exhaustiveness checking of values within an alternative.

## Original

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
// C++: std::visit over a variant of one struct per alternative. The visitor must handle every
// alternative, so deleting a lambda is a compile error (exhaustiveness over alternatives).
// Value and range patterns become ordinary ifs inside each lambda.
#include <cstdint>
#include <cstdio>
#include <string>
#include <variant>

template <class... Fs> struct overloaded : Fs... { using Fs::operator()...; };

struct I8 { int8_t v = 0; };
struct I16 { int16_t v = 0; };
struct I32 { int32_t v = 0; };
struct I64 { int64_t v = 0; };
struct I64_2 { int64_t v = 0; };
struct I64_3 { int64_t v = 0; };
struct Pair { int x = 0, y = 0; };
struct S { std::string s; };
using Primitive = std::variant<I8, I16, I32, I64, I64_2, I64_3, Pair, S>;

static bool pow2(int64_t v) { return v == 1 || v == 2 || v == 4 || v == 8; }
static int wide(int64_t v) { return v == 500 || (v >= 1000 && v < 2000) ? 4 : 6; }

int test(const Primitive &obj) noexcept {
  return std::visit(overloaded{
      [](const I32 &a) { return pow2(a.v) ? 1 : a.v < 0 ? 2 : (a.v >= 100 && a.v <= 200) ? 3 : 6; },
      [](const I64 &a) { return pow2(a.v) ? 1 : wide(a.v); },
      [](const I64_2 &a) { return wide(a.v); },
      [](const I64_3 &a) { return wide(a.v); },
      [](const Pair &p) { return p.x > p.y ? 5 : 6; },
      [](const I8 &) { return 6; },
      [](const I16 &) { return 6; },
      [](const S &) { return 6; },
  }, obj);
}

int main() {
  std::printf("%d %d %d %d\n", test(I32{4}), test(I64_3{1500}), test(Pair{3, 1}), test(S{"s"}));
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,39 +1,40 @@
-#feature on safety
-#include <std2.h>
+// Circle 64: a match over a choice with value, range, variant, binding, guard and wildcard patterns.
+// C++: std::visit over a variant of one struct per alternative. The visitor must handle every
+// alternative, so deleting a lambda is a compile error (exhaustiveness over alternatives).
+// Value and range patterns become ordinary ifs inside each lambda.
+#include <cstdint>
+#include <cstdio>
+#include <string>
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
+template <class... Fs> struct overloaded : Fs... { using Fs::operator()...; };
 
-int test(Primitive obj) noexcept safe {
-  return match(obj) {
-    // Match 1, 2, 4, or 8 for either i32 or i64.
-    .i32(1|2|4|8) | .i64(1|2|4|8)   => 1;
+struct I8 { int8_t v = 0; };
+struct I16 { int16_t v = 0; };
+struct I32 { int32_t v = 0; };
+struct I64 { int64_t v = 0; };
+struct I64_2 { int64_t v = 0; };
+struct I64_3 { int64_t v = 0; };
+struct Pair { int x = 0, y = 0; };
+struct S { std::string s; };
+using Primitive = std::variant<I8, I16, I32, I64, I64_2, I64_3, Pair, S>;
 
-    // Match less than 0. ..a is half-open interval.
-    .i32(..0)                       => 2;
+static bool pow2(int64_t v) { return v == 1 || v == 2 || v == 4 || v == 8; }
+static int wide(int64_t v) { return v == 500 || (v >= 1000 && v < 2000) ? 4 : 6; }
 
-    // Match 100 to 200 inclusive. ..= is closed interval.
-    .i32(100..=200)                 => 3;
+int test(const Primitive &obj) noexcept {
+  return std::visit(overloaded{
+      [](const I32 &a) { return pow2(a.v) ? 1 : a.v < 0 ? 2 : (a.v >= 100 && a.v <= 200) ? 3 : 6; },
+      [](const I64 &a) { return pow2(a.v) ? 1 : wide(a.v); },
+      [](const I64_2 &a) { return wide(a.v); },
+      [](const I64_3 &a) { return wide(a.v); },
+      [](const Pair &p) { return p.x > p.y ? 5 : 6; },
+      [](const I8 &) { return 6; },
+      [](const I16 &) { return 6; },
+      [](const S &) { return 6; },
+  }, obj);
+}
 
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
+  std::printf("%d %d %d %d\n", test(I32{4}), test(I64_3{1500}), test(Pair{3, 1}), test(S{"s"}));
+}
```
