# 19. 2.1.3 The unsafe type qualifier

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.1.3 The unsafe type qualifier.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

**Result:** no -fsafe-cxx form.

Inside Vec<unsafe String>::emplace_back, T(obj...) may call the unsafe constructor because T is unsafe-qualified. We accept the closest code too, but only because __unsafe functions need no marker anywhere, not because of a qualifier.

**What Circle can say that -fsafe-cxx cannot:** An unsafe qualifier that flows through a template so its body may call the type's unchecked operations.

## Circle (from the proposal)

```cpp
#feature on safety

template<typename T+>
struct Vec {
  Vec() safe;
  void push_back(self^, T obj) safe;

  template<typename... Ts>
  void emplace_back(self^, Ts... obj) safe {
    // Direct initialization with the String(const char*) ctor.
    // This compiles, because T is unsafe-qualified.
    self.push_back(T(rel obj...));
  }
};

struct String {
  String(const char*); // Unsafe ctor.
};

int main() safe {
  // Vec has a safe constructor.
  Vec<unsafe String> vec { };

  // void Vec<unsafe String>::emplace_back(self^, const char*) safe;
  mut vec.emplace_back("A string");
}
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 19: emplace_back direct-initializes T with an unsafe ctor; allowed because T is unsafe String.
// We have no unsafe type qualifier; the __unsafe constructor is called without any marker.
#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <typename T> struct Vec {
  Vec();
  void push_back(T obj);

  template <typename... Ts> void emplace_back(Ts... obj) {
    // Direct initialization with the String(const char*) ctor; Circle relocates obj, a pointer copy is the same.
    push_back(T(obj...));
  }
};

struct String {
  __unsafe String(const char *); // Unchecked ctor.
};

int main() {
  Vec<String> vec{};
  vec.emplace_back("A string");
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,26 +1,24 @@
-#feature on safety
+// Circle 19: emplace_back direct-initializes T with an unsafe ctor; allowed because T is unsafe String.
+// We have no unsafe type qualifier; the __unsafe constructor is called without any marker.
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
 
-  template<typename... Ts>
-  void emplace_back(self^, Ts... obj) safe {
-    // Direct initialization with the String(const char*) ctor.
-    // This compiles, because T is unsafe-qualified.
-    self.push_back(T(rel obj...));
+  template <typename... Ts> void emplace_back(Ts... obj) {
+    // Direct initialization with the String(const char*) ctor; Circle relocates obj, a pointer copy is the same.
+    push_back(T(obj...));
   }
 };
 
 struct String {
-  String(const char*); // Unsafe ctor.
+  __unsafe String(const char *); // Unchecked ctor.
 };
 
-int main() safe {
-  // Vec has a safe constructor.
-  Vec<unsafe String> vec { };
-
-  // void Vec<unsafe String>::emplace_back(self^, const char*) safe;
-  mut vec.emplace_back("A string");
-}
\ No newline at end of file
+int main() {
+  Vec<String> vec{};
+  vec.emplace_back("A string");
+}
```
