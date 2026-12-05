# 18. 2.1.3 The unsafe type qualifier

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.1.3 The unsafe type qualifier.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | accepts |

**Result:** no -fsafe-cxx form.

Circle refuses direct construction String("A string") in safe code because the type being initialized is not unsafe-qualified. We have neither the qualifier nor a call-site marker, so the same call is accepted.

**What Circle can say that -fsafe-cxx cannot:** Refusing a direct call to an unsafe constructor from checked code when no unsafe token covers it.

## Circle (from the proposal)

```cpp
#feature on safety

template<typename T+>
struct Vec {
  Vec() safe;
  void push_back(self^, T obj) safe;
};

struct String {
  String(const char*); // Unsafe ctor.
};

int main() safe {
  // Vec has a safe constructor.
  Vec<unsafe String> vec { };

  // void Vec<unsafe String>::push_back(self^, unsafe String) safe;
  // This is ill-formed. We can't invoke the unsafe String constructor
  // to initialize an unsafe type.
  mut vec.push_back(String("A string"));
}
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 18: direct initialization String("A string") calls an unsafe ctor in a safe context: refused.
// We have no unsafe type qualifier and no call-site marker, so this compiles.
#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <typename T> struct Vec {
  Vec();
  void push_back(T obj);
};

struct String {
  __unsafe String(const char *); // Unchecked ctor.
};

int main() {
  Vec<String> vec{};

  // Circle: ill-formed, cannot call unsafe constructor in safe context.
  vec.push_back(String("A string"));
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,21 +1,21 @@
-#feature on safety
+// Circle 18: direct initialization String("A string") calls an unsafe ctor in a safe context: refused.
+// We have no unsafe type qualifier and no call-site marker, so this compiles.
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
 
-template<typename T+>
-struct Vec {
-  Vec() safe;
-  void push_back(self^, T obj) safe;
+template <typename T> struct Vec {
+  Vec();
+  void push_back(T obj);
 };
 
 struct String {
-  String(const char*); // Unsafe ctor.
+  __unsafe String(const char *); // Unchecked ctor.
 };
 
-int main() safe {
-  // Vec has a safe constructor.
-  Vec<unsafe String> vec { };
+int main() {
+  Vec<String> vec{};
 
-  // void Vec<unsafe String>::push_back(self^, unsafe String) safe;
-  // This is ill-formed. We can't invoke the unsafe String constructor
-  // to initialize an unsafe type.
-  mut vec.push_back(String("A string"));
-}
\ No newline at end of file
+  // Circle: ill-formed, cannot call unsafe constructor in safe context.
+  vec.push_back(String("A string"));
+}
```
