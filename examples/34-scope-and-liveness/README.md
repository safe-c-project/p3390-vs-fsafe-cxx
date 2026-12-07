# 34. 2.2.4 Scope and liveness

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

int* rebound from &x to &y, used after y dies; flagged by dataflow (not the &x ban); ours-view.cpp with string_view gives the same error.

## Original

```cpp
#feature on safety
void f(int);

int main() {
  int^ ref;   // An uninitialized borrow.
  {
    int x = 1;
    ref = ^x; // *ref is dereferenced below, so ref is live.
    f(*ref);  // now ref is dead.

    int y = 2;
    ref = ^y; // ref is live again
    f(*ref);  // ref is still live, due to read below.
  }

  f(*ref);    // ref is live but y is uninitialized.
}
```

## Variant ours-view.cpp (rejects)

```cpp
// Circle 34 with string_view as the rebindable borrow (no &x, which our rules ban outright).
#include <string>
#include <string_view>

void f(std::string_view) {}

int main() {
  std::string_view ref;
  {
    std::string x = "1";
    ref = x;
    f(ref);
    std::string y = "2";
    ref = y;
    f(ref);
  }
  f(ref);
}
```

Compiler output:

```text
ours-view.cpp:14:11: error: local variable 'y' does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
   14 |     ref = y;
      |           ^
ours-view.cpp:16:3: note: local variable 'y' is destroyed here
   16 |   }
      |   ^
ours-view.cpp:17:5: note: later used here
   17 |   f(ref);
      |     ^~~
1 error generated.
```

## -fsafe-cxx version (rejects)

```cpp
// Circle 34: a rebindable borrow is pointed at x, then at y; y dies while the borrow is still used.
void f(int) {}

int main() {
  int *ref;
  {
    int x = 1;
    ref = &x;
    f(*ref);
    int y = 2;
    ref = &y;
    f(*ref);
  }
  f(*ref);
}
```

Compiler output:

```text
ours.cpp:11:12: error: local variable 'y' does not live long enough [-Werror,-Wlifetime-safety-use-after-scope]
   11 |     ref = &y;
      |            ^
ours.cpp:13:3: note: local variable 'y' is destroyed here
   13 |   }
      |   ^
ours.cpp:14:5: note: later used here
   14 |   f(*ref);
      |     ^~~~
ours.cpp:8:11: error: taking the address of an object is not allowed in Safe C++; use a reference
    8 |     ref = &x;
      |           ^
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,17 +1,15 @@
-#feature on safety
-void f(int);
+// Circle 34: a rebindable borrow is pointed at x, then at y; y dies while the borrow is still used.
+void f(int) {}
 
 int main() {
-  int^ ref;   // An uninitialized borrow.
+  int *ref;
   {
     int x = 1;
-    ref = ^x; // *ref is dereferenced below, so ref is live.
-    f(*ref);  // now ref is dead.
-
+    ref = &x;
+    f(*ref);
     int y = 2;
-    ref = ^y; // ref is live again
-    f(*ref);  // ref is still live, due to read below.
+    ref = &y;
+    f(*ref);
   }
-
-  f(*ref);    // ref is live but y is uninitialized.
-}
\ No newline at end of file
+  f(*ref);
+}
```
