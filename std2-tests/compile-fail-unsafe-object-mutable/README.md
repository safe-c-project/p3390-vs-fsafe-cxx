# compile-fail/unsafe/object_mutable. compile-fail/unsafe

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

Changes a mutable member through a const object. Port adds {} to the field (we require field initializers; aggregate init unchanged).

## Original

```cpp
#feature on safety

struct Object {
  mutable int member;

  void mutate() const safe {
    // Unsafe to name a mutable data member from a const expression.
    // This would break the law of exclusivity.
    ++member;
  }
};

int main() safe {
  const Object obj { 1 };
  obj.mutate();
  
  obj.member++;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of compile-fail/unsafe/object_mutable: change a mutable member through a const object.
struct Object {
  mutable int member{};
  void mutate() const {
    ++member;
  }
};
int main() {
  const Object obj{1};
  obj.mutate();
  obj.member++;
}
```

Compiler output:

```text
ours.cpp:3:15: error: a 'mutable' field is not allowed in Safe C++; const methods must not change the object
    3 |   mutable int member{};
      |               ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,19 +1,12 @@
-#feature on safety
-
+// Port of compile-fail/unsafe/object_mutable: change a mutable member through a const object.
 struct Object {
-  mutable int member;
-
-  void mutate() const safe {
-    // Unsafe to name a mutable data member from a const expression.
-    // This would break the law of exclusivity.
+  mutable int member{};
+  void mutate() const {
     ++member;
   }
 };
-
-int main() safe {
-  const Object obj { 1 };
+int main() {
+  const Object obj{1};
   obj.mutate();
-  
   obj.member++;
 }
-
```
