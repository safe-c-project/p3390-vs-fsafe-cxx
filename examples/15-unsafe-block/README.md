# 15. 2.1.2 unsafe-block

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.1.2 unsafe-block.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

**Result:** no -fsafe-cxx form.

Circle requires an `unsafe` token on a mem-initializer, an if-condition or a match-body that calls an unsafe function. Our __unsafe functions are called with no call-site marker, so the closest code is the same program without the tokens, and it is accepted.

**What Circle can say that -fsafe-cxx cannot:** A marker at each call to an unchecked function, so every such call is visible where it is made.

## Circle (from the proposal)

```cpp
#feature on safety

// Unsafe function.
bool func();

struct Foo {
  // This constructor is safe, but the mem-initializer is unsafe.
  // Use an unsafe-block here.
  Foo() safe : unsafe b(func()) { }
  bool b;
};

int main() safe {
  // main() is safe, but the if-condition is unsafe.
  // Use an unsafe-block.
  if(unsafe func()) { }

  int x = match(1) {
    // Use an unsafe block in the match-body.
    _ => unsafe func();
  };
}
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 15: unsafe on a mem-initializer, an if-condition and a match-body.
// We have no call-site marker: an __unsafe function is called like any other.
#ifndef __SAFE_CXX__
#define __unsafe
#endif

// Unchecked function.
__unsafe bool func() { return true; }

struct Foo {
  Foo() : b(func()) {}
  bool b = false;
};

int main() {
  if (func()) {
  }
  int x = func(); // Circle's match with one wildcard arm is just this value
  Foo foo;
  return x && foo.b ? 0 : 1;
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,22 +1,21 @@
-#feature on safety
+// Circle 15: unsafe on a mem-initializer, an if-condition and a match-body.
+// We have no call-site marker: an __unsafe function is called like any other.
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
 
-// Unsafe function.
-bool func();
+// Unchecked function.
+__unsafe bool func() { return true; }
 
 struct Foo {
-  // This constructor is safe, but the mem-initializer is unsafe.
-  // Use an unsafe-block here.
-  Foo() safe : unsafe b(func()) { }
-  bool b;
+  Foo() : b(func()) {}
+  bool b = false;
 };
 
-int main() safe {
-  // main() is safe, but the if-condition is unsafe.
-  // Use an unsafe-block.
-  if(unsafe func()) { }
-
-  int x = match(1) {
-    // Use an unsafe block in the match-body.
-    _ => unsafe func();
-  };
-}
\ No newline at end of file
+int main() {
+  if (func()) {
+  }
+  int x = func(); // Circle's match with one wildcard arm is just this value
+  Foo foo;
+  return x && foo.b ? 0 : 1;
+}
```
