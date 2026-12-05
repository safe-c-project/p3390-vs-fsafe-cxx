# 05. 1.5.2 Type safety

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 1.5.2 Type safety.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

**Result:** same verdict as Circle.

choice+match ported as std::variant+std::visit (the nearest C++ form); runs.

## Circle (from the proposal)

```cpp
#feature on safety
#include <std2.h>

choice Value {
  i32(int),
  f32(float),
  f64(double),
  str(std2::string)
};

void print(Value val) safe {
  match(val) {
    // Type safety bugs are impossible inside the pattern match.
    // The alternatives listed must be exhaustive.
    .i32(i32) => std2::println(i32);
    .f32(f32) => std2::println(f32);
    .f64(f64) => std2::println(f64);
    .str(str) => std2::println(str);
  };
}

int main() safe {
  print(.i32(5));
  print(.f32(101.3f));
  print(.f64(3.15159));
  print(.str("Hello safety"));
}
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 05: choice type + exhaustive match. Analog: std::variant + std::visit.
#include <cstdio>
#include <string>
#include <variant>

using Value = std::variant<int, float, double, std::string>;

struct Printer {
  void operator()(int v) const { std::printf("%d\n", v); }
  void operator()(float v) const { std::printf("%f\n", v); }
  void operator()(double v) const { std::printf("%f\n", v); }
  void operator()(const std::string &v) const { std::printf("%s\n", v.c_str()); }
};

void print(Value val) { std::visit(Printer{}, val); }

int main() {
  print(Value(5));
  print(Value(101.3f));
  print(Value(3.15159));
  print(Value(std::string("Hello safety")));
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,27 +1,22 @@
-#feature on safety
-#include <std2.h>
+// Circle 05: choice type + exhaustive match. Analog: std::variant + std::visit.
+#include <cstdio>
+#include <string>
+#include <variant>
 
-choice Value {
-  i32(int),
-  f32(float),
-  f64(double),
-  str(std2::string)
+using Value = std::variant<int, float, double, std::string>;
+
+struct Printer {
+  void operator()(int v) const { std::printf("%d\n", v); }
+  void operator()(float v) const { std::printf("%f\n", v); }
+  void operator()(double v) const { std::printf("%f\n", v); }
+  void operator()(const std::string &v) const { std::printf("%s\n", v.c_str()); }
 };
 
-void print(Value val) safe {
-  match(val) {
-    // Type safety bugs are impossible inside the pattern match.
-    // The alternatives listed must be exhaustive.
-    .i32(i32) => std2::println(i32);
-    .f32(f32) => std2::println(f32);
-    .f64(f64) => std2::println(f64);
-    .str(str) => std2::println(str);
-  };
-}
+void print(Value val) { std::visit(Printer{}, val); }
 
-int main() safe {
-  print(.i32(5));
-  print(.f32(101.3f));
-  print(.f64(3.15159));
-  print(.str("Hello safety"));
-}
\ No newline at end of file
+int main() {
+  print(Value(5));
+  print(Value(101.3f));
+  print(Value(3.15159));
+  print(Value(std::string("Hello safety")));
+}
```
