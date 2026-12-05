# 62. 2.5 Choice types

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.5 Choice types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

**Result:** no -fsafe-cxx form.

Choice declarations with and without payloads, a default alternative, and choice initializers. The closest C++ (enum class and std::variant) is accepted, but enum class still converts from its underlying type and variant alternatives are named only by their types.

**What Circle can say that -fsafe-cxx cannot:** Named alternatives with no conversion to or from an integer, which is what makes exhaustive matching possible.

## Circle (from the proposal)

```cpp
#feature on safety

// An enum-like choice that has alternatives but no payloads.
// Unlike enums, it is not permitted to cast between C1 and its underlying
// integral type.
choice C1 {
  A, B, C,
};

// A choice type with payloads for each alternative.
choice C2 {
  i8(int8_t),
  i16(int16_t),
  i32(int32_t),
  i64(int64_t),
};

// A choice type with mixed payload and no-payload alternatives.
choice C3 {
  // default allowed once per choice, on a no-payload alternative.
  default none,
  i(int),
  f(float),
};

int main() safe {
  // choice-initializer uses scope resolution to name the alternative.
  C1 x1 = C1::B();

  // abbreviated-choice-name infers the choice type from the lhs.
  // If there's no payload type, using () is optional.
  C1 x2 = .B();
  C1 x3 = .B;

  // Create choice objects with initializers.
  C2 y1 = C2::i32(55);
  C2 y2 = .i32(55);

  // If there's a defaulted alternative, the choice type has a default
  // initializer that makes an instance with that value.
  C3 z1 { };
  C3 z2 = C3();
  C3 z3 = C3::none();
  C3 z4 = .none;
}
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 62: choice declarations and choice initializers.
// Closest C++: enum class for the payload-free choice, std::variant for the others.
#include <cstdint>
#include <variant>

// Unlike a choice, an enum class still converts to its underlying type with static_cast.
enum class C1 { A, B, C };

// Alternatives are named only by their payload type.
using C2 = std::variant<int8_t, int16_t, int32_t, int64_t>;

// monostate plays the default `none` alternative.
using C3 = std::variant<std::monostate, int, float>;

int main() {
  C1 x1 = C1::B;
  C1 x2 = C1{1}; // Circle has no conversion from the underlying type

  C2 y1 = int32_t{55};
  C2 y2(std::in_place_index<2>, 55);

  C3 z1{};
  C3 z2 = C3();
  C3 z3 = std::monostate{};
  return static_cast<int>(x1) + static_cast<int>(x2) + static_cast<int>(y1.index() + y2.index() +
                                                                       z1.index() + z2.index() + z3.index());
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,45 +1,27 @@
-#feature on safety
+// Circle 62: choice declarations and choice initializers.
+// Closest C++: enum class for the payload-free choice, std::variant for the others.
+#include <cstdint>
+#include <variant>
 
-// An enum-like choice that has alternatives but no payloads.
-// Unlike enums, it is not permitted to cast between C1 and its underlying
-// integral type.
-choice C1 {
-  A, B, C,
-};
+// Unlike a choice, an enum class still converts to its underlying type with static_cast.
+enum class C1 { A, B, C };
 
-// A choice type with payloads for each alternative.
-choice C2 {
-  i8(int8_t),
-  i16(int16_t),
-  i32(int32_t),
-  i64(int64_t),
-};
+// Alternatives are named only by their payload type.
+using C2 = std::variant<int8_t, int16_t, int32_t, int64_t>;
 
-// A choice type with mixed payload and no-payload alternatives.
-choice C3 {
-  // default allowed once per choice, on a no-payload alternative.
-  default none,
-  i(int),
-  f(float),
-};
+// monostate plays the default `none` alternative.
+using C3 = std::variant<std::monostate, int, float>;
 
-int main() safe {
-  // choice-initializer uses scope resolution to name the alternative.
-  C1 x1 = C1::B();
+int main() {
+  C1 x1 = C1::B;
+  C1 x2 = C1{1}; // Circle has no conversion from the underlying type
 
-  // abbreviated-choice-name infers the choice type from the lhs.
-  // If there's no payload type, using () is optional.
-  C1 x2 = .B();
-  C1 x3 = .B;
+  C2 y1 = int32_t{55};
+  C2 y2(std::in_place_index<2>, 55);
 
-  // Create choice objects with initializers.
-  C2 y1 = C2::i32(55);
-  C2 y2 = .i32(55);
-
-  // If there's a defaulted alternative, the choice type has a default
-  // initializer that makes an instance with that value.
-  C3 z1 { };
+  C3 z1{};
   C3 z2 = C3();
-  C3 z3 = C3::none();
-  C3 z4 = .none;
-}
\ No newline at end of file
+  C3 z3 = std::monostate{};
+  return static_cast<int>(x1) + static_cast<int>(x2) + static_cast<int>(y1.index() + y2.index() +
+                                                                       z1.index() + z2.index() + z3.index());
+}
```
