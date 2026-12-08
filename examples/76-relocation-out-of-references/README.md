# 76. 2.8.4 Relocation out of references

From the Safe C++ proposal, P3390 ([paper](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html), [current draft](https://safecpp.org/draft.html)).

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

**Result:** we reject safe code.

Swap by moving out of a reference and back; safe in C++; Circle refuses relocation out of a reference, we refuse only the name swap (renamed copy ours-renamed.cpp is accepted and correct), so the verdicts agree for unrelated reasons.

**Accepted rewrite:** [ours-renamed.cpp](ours-renamed.cpp). the user-written swap is renamed swap_vals, because only the name swap is refused (the library calls it with an object and itself). Safe Rust, on the original shape: refuses.

## Original

```cpp
template<typename T>
void swap(T^ a, T^ b) safe {
  T tmp = rel *a;
  *a = rel *b;
  *b = rel tmp;
}
```

## Variant ours-renamed.cpp (accepts)

```cpp
// Example 76: swap_vals by moving out of one reference and back in before returning.
#include <string>
#include <utility>

template <typename T> void swap_vals(T &a, T &b) {
  T tmp = std::move(a);
  a = std::move(b);
  b = std::move(tmp);
}

int main() {
  std::string a = "a", b = "b";
  ::swap_vals(a, b);
  return a == "b" && b == "a" ? 0 : 1;
}
```

## -fsafe-cxx version (rejects)

```cpp
// Example 76: swap by moving out of one reference and back in before returning.
#include <string>
#include <utility>

template <typename T> void swap(T &a, T &b) {
  T tmp = std::move(a);
  a = std::move(b);
  b = std::move(tmp);
}

int main() {
  std::string a = "a", b = "b";
  ::swap(a, b);
  return a == "b" && b == "a" ? 0 : 1;
}
```

Compiler output:

```text
ours.cpp:5:28: error: a swap, iter_swap or iter_move of our own is not allowed in Safe C++; the library calls it with an object and itself; use the standard one, which moves member by member, or a swap whose parameters cannot name one object (another type, by non-const reference)
    5 | template <typename T> void swap(T &a, T &b) {
      |                            ^
ours.cpp:13:5: note: in instantiation of function template specialization 'swap<std::string>' requested here
   13 |   ::swap(a, b);
      |     ^
1 error generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,6 +1,15 @@
-template<typename T>
-void swap(T^ a, T^ b) safe {
-  T tmp = rel *a;
-  *a = rel *b;
-  *b = rel tmp;
-}
\ No newline at end of file
+// Example 76: swap by moving out of one reference and back in before returning.
+#include <string>
+#include <utility>
+
+template <typename T> void swap(T &a, T &b) {
+  T tmp = std::move(a);
+  a = std::move(b);
+  b = std::move(tmp);
+}
+
+int main() {
+  std::string a = "a", b = "b";
+  ::swap(a, b);
+  return a == "b" && b == "a" ? 0 : 1;
+}
```
