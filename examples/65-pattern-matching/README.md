# 65. 2.5.1 Pattern matching

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.5.1 Pattern matching.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

**Result:** no -fsafe-cxx form.

Choice member functions use the concise match(*self; .i8 | .i16 ...) form. The closest C++ wraps std::variant in a struct and tests holds_alternative; it is accepted.

**What Circle can say that -fsafe-cxx cannot:** A concise pattern test over named alternatives, checked against the choice's declared alternatives.

## Circle (from the proposal)

```cpp
#feature on safety
#include <std2.h>

using namespace std2;

choice Primitive {
  i8(int8_t),
  u8(uint8_t),
  i16(int16_t),
  u16(uint16_t),
  i32(int32_t),
  u32(uint32_t),
  i64(int64_t),
  u64(uint64_t),
  s(string);

  bool is_signed(const self^) noexcept safe {
    // concise form. Equivalent to Rust's matches! macro.
    return match(*self; .i8 | .i16 | .i32 | .i64);
  }

  bool is_unsigned(const self^) noexcept safe {
    return match(*self; .u8 | .u16 | .u32 | .u64);
  }

  bool is_string(const self^) noexcept safe {
    return match(*self; .s);
  }
};

int main() safe {
  println(Primitive::i16(5i16).is_signed());
  println(Primitive::u32(100ui32).is_unsigned());
  println(Primitive::s("Hello safety").is_string());
}
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 65: concise match(*self; .i8 | .i16 | ...) inside choice member functions.
// Closest C++: a struct wrapping std::variant with holds_alternative tests.
#include <cstdint>
#include <cstdio>
#include <string>
#include <variant>

struct Primitive {
  std::variant<int8_t, uint8_t, int16_t, uint16_t, int32_t, uint32_t, int64_t, uint64_t, std::string> v;

  bool is_signed() const noexcept {
    return std::holds_alternative<int8_t>(v) || std::holds_alternative<int16_t>(v) ||
           std::holds_alternative<int32_t>(v) || std::holds_alternative<int64_t>(v);
  }

  bool is_unsigned() const noexcept {
    return std::holds_alternative<uint8_t>(v) || std::holds_alternative<uint16_t>(v) ||
           std::holds_alternative<uint32_t>(v) || std::holds_alternative<uint64_t>(v);
  }

  bool is_string() const noexcept { return std::holds_alternative<std::string>(v); }
};

int main() {
  std::printf("%d\n", Primitive{int16_t{5}}.is_signed());
  std::printf("%d\n", Primitive{uint32_t{100}}.is_unsigned());
  std::printf("%d\n", Primitive{std::string("Hello safety")}.is_string());
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,35 +1,28 @@
-#feature on safety
-#include <std2.h>
+// Circle 65: concise match(*self; .i8 | .i16 | ...) inside choice member functions.
+// Closest C++: a struct wrapping std::variant with holds_alternative tests.
+#include <cstdint>
+#include <cstdio>
+#include <string>
+#include <variant>
 
-using namespace std2;
+struct Primitive {
+  std::variant<int8_t, uint8_t, int16_t, uint16_t, int32_t, uint32_t, int64_t, uint64_t, std::string> v;
 
-choice Primitive {
-  i8(int8_t),
-  u8(uint8_t),
-  i16(int16_t),
-  u16(uint16_t),
-  i32(int32_t),
-  u32(uint32_t),
-  i64(int64_t),
-  u64(uint64_t),
-  s(string);
-
-  bool is_signed(const self^) noexcept safe {
-    // concise form. Equivalent to Rust's matches! macro.
-    return match(*self; .i8 | .i16 | .i32 | .i64);
+  bool is_signed() const noexcept {
+    return std::holds_alternative<int8_t>(v) || std::holds_alternative<int16_t>(v) ||
+           std::holds_alternative<int32_t>(v) || std::holds_alternative<int64_t>(v);
   }
 
-  bool is_unsigned(const self^) noexcept safe {
-    return match(*self; .u8 | .u16 | .u32 | .u64);
+  bool is_unsigned() const noexcept {
+    return std::holds_alternative<uint8_t>(v) || std::holds_alternative<uint16_t>(v) ||
+           std::holds_alternative<uint32_t>(v) || std::holds_alternative<uint64_t>(v);
   }
 
-  bool is_string(const self^) noexcept safe {
-    return match(*self; .s);
-  }
+  bool is_string() const noexcept { return std::holds_alternative<std::string>(v); }
 };
 
-int main() safe {
-  println(Primitive::i16(5i16).is_signed());
-  println(Primitive::u32(100ui32).is_unsigned());
-  println(Primitive::s("Hello safety").is_string());
-}
\ No newline at end of file
+int main() {
+  std::printf("%d\n", Primitive{int16_t{5}}.is_signed());
+  std::printf("%d\n", Primitive{uint32_t{100}}.is_unsigned());
+  std::printf("%d\n", Primitive{std::string("Hello safety")}.is_string());
+}
```
