# 17. 2.1.3 The unsafe type qualifier

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.1.3 The unsafe type qualifier.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

**Result:** no -fsafe-cxx form.

Vec<unsafe String> lets safe code reach String's unsafe constructor through push_back, with the one unsafe token at the template argument. We have no unsafe type qualifier; an __unsafe constructor is simply called, so the closest code is accepted with no token at all.

**What Circle can say that -fsafe-cxx cannot:** An unsafe qualifier on a template argument that marks, at the point of use, which type's unchecked operations are allowed.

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
  // Copy initialization of the `unsafe String` function parameter is
  // permitted.
  mut vec.push_back("A string");
}
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 17: Vec<unsafe String> lets safe main call String's unsafe constructor through push_back.
// We have no unsafe type qualifier; an __unsafe constructor is called without any marker.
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

  // Copy initialization of the String function parameter.
  vec.push_back("A string");
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,21 +1,21 @@
-#feature on safety
+// Circle 17: Vec<unsafe String> lets safe main call String's unsafe constructor through push_back.
+// We have no unsafe type qualifier; an __unsafe constructor is called without any marker.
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
-  // Copy initialization of the `unsafe String` function parameter is
-  // permitted.
-  mut vec.push_back("A string");
-}
\ No newline at end of file
+  // Copy initialization of the String function parameter.
+  vec.push_back("A string");
+}
```
