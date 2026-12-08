# ptr2. run

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** we reject safe code.

Namespace-scope non-const function pointer to call<int&>. We refuse the declaration; Circle only refuses naming a mutable global in safe code. False positive by design; a const pointer is the rewrite.

**Accepted rewrite:** [ours-rewrite.cpp](ours-rewrite.cpp). the namespace-scope function pointer is const, so it is not a mutable global. Safe Rust, on the original shape: refuses.

## Original

```cpp
#feature on safety

template<typename T>
T call(T t) { return t; }

int^(*pf)(int^) = call<int^>;

int main() safe {}
```

## Variant ours-rewrite.cpp (accepts)

```cpp
// Port of ptr2, rewritten: the namespace-scope function pointer is const, so nothing can reassign it.
template <typename T>
T call(T t) { return t; }
int& (*const pf)(int&) = call<int&>;
int main() {}
```

## -fsafe-cxx version (rejects)

```cpp
// Port of ptr2: a namespace-scope function pointer to a template instantiation that takes and
// returns a borrow.
template <typename T>
T call(T t) { return t; }
int& (*pf)(int&) = call<int&>;
int main() {}
```

Compiler output:

```text
ours.cpp:5:8: error: a mutable global or static variable is not allowed in Safe C++; pass it as a parameter, or make it const
    5 | int& (*pf)(int&) = call<int&>;
      |        ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,8 +1,6 @@
-#feature on safety
-
-template<typename T>
+// Port of ptr2: a namespace-scope function pointer to a template instantiation that takes and
+// returns a borrow.
+template <typename T>
 T call(T t) { return t; }
-
-int^(*pf)(int^) = call<int^>;
-
-int main() safe {}
+int& (*pf)(int&) = call<int&>;
+int main() {}
```
