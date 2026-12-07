# ptr1. run

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | accepts |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** same verdict.

Function template called by value and a pointer to call<int>; runs, exit 0. func1 (lifetime parameters, where-clauses) has no C++ form.

## Original

```cpp
#feature on safety

template<typename T>
void call/(where T:static)(T) { }

template<class T>
void call2/(a, where T: a)(int^/a, T) {}

void func1(int^/static ref) {
  // Should work for calls with a lifetime parameter.
  call(ref);

  int x = 1234;
  call2(^x, ref);
}

void func2(int x) {
  // Should work for calls without a lifetime parameter.
  // In this case, call's instantiation does not have SCCs.
  call(x);
}

int main() {
  // This had been breaking before build_sep_18_2024-1.
  void(*pf)(int) = addr call<int>;
  // void(*pf2)(int^/static) = addr call<int^/static>;
}
```

## -fsafe-cxx version (accepts)

```cpp
// Port of ptr1, the parts without lifetime parameters: call a function template by value and
// take a pointer to one of its instantiations. func1 (int^/static, where-clauses) has no C++ form.
template <typename T>
void call(T) {}
void func2(int x) {
  call(x);
}
int main() {
  void (*pf)(int) = call<int>;
  (void)pf;
  func2(1);
}
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,27 +1,12 @@
-#feature on safety
-
-template<typename T>
-void call/(where T:static)(T) { }
-
-template<class T>
-void call2/(a, where T: a)(int^/a, T) {}
-
-void func1(int^/static ref) {
-  // Should work for calls with a lifetime parameter.
-  call(ref);
-
-  int x = 1234;
-  call2(^x, ref);
-}
-
+// Port of ptr1, the parts without lifetime parameters: call a function template by value and
+// take a pointer to one of its instantiations. func1 (int^/static, where-clauses) has no C++ form.
+template <typename T>
+void call(T) {}
 void func2(int x) {
-  // Should work for calls without a lifetime parameter.
-  // In this case, call's instantiation does not have SCCs.
   call(x);
 }
-
 int main() {
-  // This had been breaking before build_sep_18_2024-1.
-  void(*pf)(int) = addr call<int>;
-  // void(*pf2)(int^/static) = addr call<int^/static>;
+  void (*pf)(int) = call<int>;
+  (void)pf;
+  func2(1);
 }
```
