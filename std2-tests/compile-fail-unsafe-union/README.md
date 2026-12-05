# compile-fail/unsafe/union. compile-fail/unsafe

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

**Result:** same verdict.

Reads an inactive union member.

## Original

```cpp
#feature on safety

union Variant {
  float f;
  double d;
  int i;
  long l;
};  

int main() safe {
  Variant v;
  v.d = 3.14;

  // TODO: Bug here. initialization analysis complains of 
  // uninitialized object v.f.
  // It's unsafe to access a variant member. This is likely to
  // violate type safety.
  float f = v.f;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/unsafe/union: read an inactive union member.
union Variant {
  float f;
  double d;
  int i;
  long l;
};
int main() {
  Variant v;
  v.d = 3.14;
  float f = v.f;
  (void)f;
}
```

Compiler output:

```text
ours.cpp:2:7: error: a union is not allowed in Safe C++; use std::variant
    2 | union Variant {
      |       ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,19 +1,13 @@
-#feature on safety
-
+// Port of compile-fail/unsafe/union: read an inactive union member.
 union Variant {
   float f;
   double d;
   int i;
   long l;
-};  
-
-int main() safe {
+};
+int main() {
   Variant v;
   v.d = 3.14;
-
-  // TODO: Bug here. initialization analysis complains of 
-  // uninitialized object v.f.
-  // It's unsafe to access a variant member. This is likely to
-  // violate type safety.
   float f = v.f;
-}
\ No newline at end of file
+  (void)f;
+}
```
