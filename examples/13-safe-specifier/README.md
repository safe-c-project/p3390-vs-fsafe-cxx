# 13. 2.1.1 safe-specifier

From the Safe C++ proposal ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)), section 2.1.1 safe-specifier.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | accepts |

**Result:** no -fsafe-cxx form.

Circle constrains spawn with requires(safe(f(args...))), so the call that selects the unsafe operator() overload is refused. We have no safe-operator, so the constraint cannot be stated and both calls compile.

**What Circle can say that -fsafe-cxx cannot:** Asking at compile time whether a call is checked, so a template can require a checked callable.

## Circle (from the proposal)

```cpp
#feature on safety

template<typename F, typename... Args>
void spawn(F f, Args... args) safe requires(safe(f(args...)));

struct Foo {
  // The int overload is safe.
  void operator()(const self^, int) safe;

  // The double overload is unsafe.
  void operator()(const self^, double);
};

int main() safe {
  Foo obj { };
  spawn(obj, 1);   // OK
  spawn(obj, 1.1); // Ill-formed. Fails requires-clause.
}
```

## -fsafe-cxx version (accepts)

```cpp
// Circle 13: spawn requires safe(f(args...)); the call that picks the unsafe overload is refused.
// We have no safe-operator, so the constraint cannot be written and both calls compile.
#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <typename F, typename... Args> void spawn(F f, Args... args) { f(args...); }

struct Foo {
  // The int overload is checked.
  void operator()(int) const {}

  // The double overload is unchecked.
  __unsafe void operator()(double) const {}
};

int main() {
  Foo obj{};
  spawn(obj, 1);   // OK
  spawn(obj, 1.1); // Circle: ill-formed, fails requires-clause.
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,18 +1,21 @@
-#feature on safety
+// Circle 13: spawn requires safe(f(args...)); the call that picks the unsafe overload is refused.
+// We have no safe-operator, so the constraint cannot be written and both calls compile.
+#ifndef __SAFE_CXX__
+#define __unsafe
+#endif
 
-template<typename F, typename... Args>
-void spawn(F f, Args... args) safe requires(safe(f(args...)));
+template <typename F, typename... Args> void spawn(F f, Args... args) { f(args...); }
 
 struct Foo {
-  // The int overload is safe.
-  void operator()(const self^, int) safe;
+  // The int overload is checked.
+  void operator()(int) const {}
 
-  // The double overload is unsafe.
-  void operator()(const self^, double);
+  // The double overload is unchecked.
+  __unsafe void operator()(double) const {}
 };
 
-int main() safe {
-  Foo obj { };
+int main() {
+  Foo obj{};
   spawn(obj, 1);   // OK
-  spawn(obj, 1.1); // Ill-formed. Fails requires-clause.
-}
\ No newline at end of file
+  spawn(obj, 1.1); // Circle: ill-formed, fails requires-clause.
+}
```
