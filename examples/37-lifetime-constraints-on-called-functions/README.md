# 37. 2.2.7 Lifetime constraints on called functions

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | warns |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

/a /b ported as [[clang::lifetimebound]] on string_view params; error points at the ref2 use; ours-ok.cpp (ref1 only) is accepted.

## Original

```cpp
#feature on safety

auto get_x/(a, b)(const int^/a x, const int^/b y) -> const int^/a {
  return x;
}
auto get_y/(a, b)(const int^/a x, const int^/b y) -> const int^/b {
  return y;
}

int main() {
  const int^ ref1;
  const int^ ref2;
  int x = 1;
  {
    int y = 2;
    ref1 = get_x(x, y);
    ref2 = get_y(x, y);
  }
  int val1 = *ref1;  // OK.
  int val2 = *ref2;  // Borrow checker error.
}
```

## Variant ours-ok.cpp (accepts)

```cpp
// Circle 37 with the bad ref2 use removed: only the safe ref1 use remains (precision check).
#include <cstdio>
#include <string>
#include <string_view>


std::string_view get_x(std::string_view x [[clang::lifetimebound]], std::string_view y) { return x; }
std::string_view get_y(std::string_view x, std::string_view y [[clang::lifetimebound]]) { return y; }

int main() {
  std::string_view ref1;
  std::string_view ref2;
  std::string x = "1";
  {
    std::string y = "2";
    ref1 = get_x(x, y);
    ref2 = get_y(x, y);
  }
  char val1 = ref1[0];
  std::printf("%c\n", val1);
}
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 37: get_x returns a borrow of x, get_y of y; y dies, so only the ref2 use is a bug.
// int^ has no rebindable C++ equivalent without &x, so the borrows are string_views of strings.
#include <cstdio>
#include <string>
#include <string_view>


std::string_view get_x(std::string_view x [[clang::lifetimebound]], std::string_view y) { return x; }
std::string_view get_y(std::string_view x, std::string_view y [[clang::lifetimebound]]) { return y; }

int main() {
  std::string_view ref1;
  std::string_view ref2;
  std::string x = "1";
  {
    std::string y = "2";
    ref1 = get_x(x, y);
    ref2 = get_y(x, y);
  }
  char val1 = ref1[0];  // OK.
  char val2 = ref2[0];  // Circle: borrow checker error.
  std::printf("%c %c\n", val1, val2);
}
```

Compiler output:

```text
ours.cpp:18:21: error: local variable 'y' does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
   18 |     ref2 = get_y(x, y);
      |                     ^
ours.cpp:19:3: note: local variable 'y' is destroyed here
   19 |   }
      |   ^
ours.cpp:21:15: note: later used here
   21 |   char val2 = ref2[0];  // Circle: borrow checker error.
      |               ^~~~
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,21 +1,23 @@
-#feature on safety
+// Circle 37: get_x returns a borrow of x, get_y of y; y dies, so only the ref2 use is a bug.
+// int^ has no rebindable C++ equivalent without &x, so the borrows are string_views of strings.
+#include <cstdio>
+#include <string>
+#include <string_view>
 
-auto get_x/(a, b)(const int^/a x, const int^/b y) -> const int^/a {
-  return x;
-}
-auto get_y/(a, b)(const int^/a x, const int^/b y) -> const int^/b {
-  return y;
-}
 
+std::string_view get_x(std::string_view x [[clang::lifetimebound]], std::string_view y) { return x; }
+std::string_view get_y(std::string_view x, std::string_view y [[clang::lifetimebound]]) { return y; }
+
 int main() {
-  const int^ ref1;
-  const int^ ref2;
-  int x = 1;
+  std::string_view ref1;
+  std::string_view ref2;
+  std::string x = "1";
   {
-    int y = 2;
+    std::string y = "2";
     ref1 = get_x(x, y);
     ref2 = get_y(x, y);
   }
-  int val1 = *ref1;  // OK.
-  int val2 = *ref2;  // Borrow checker error.
-}
\ No newline at end of file
+  char val1 = ref1[0];  // OK.
+  char val2 = ref2[0];  // Circle: borrow checker error.
+  std::printf("%c %c\n", val1, val2);
+}
```
