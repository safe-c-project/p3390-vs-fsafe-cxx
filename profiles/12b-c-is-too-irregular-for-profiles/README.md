# 12b. 5 C++ is too irregular for Profiles

From Sean Baxter's [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html); the reference verdict is the one the paper says a sound checker must give.

| | Baxter's verdict | -fsafe-cxx |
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

Analog: all_of with first/last from different vectors; refused.

## Original

```cpp
// Unsafe!
// Precondition: `first` and `last` must alias.
template< class InputIt, class UnaryPred >
bool all_of( InputIt first, InputIt last, UnaryPred p );

template< class InputIt, class UnaryPred >
bool any_of( InputIt first, InputIt last, UnaryPred p );

template< class InputIt, class UnaryPred >
bool none_of( InputIt first, InputIt last, UnaryPred p );

// Unsafe!
// Precondition 1: `first` and `last` must alias.
// Lifetime: The return type is not constrained by the lifetime of `value`
template< class InputIt, class T >
InputIt find( InputIt first, InputIt last, const T& value );

template< class InputIt, class UnaryPred >
InputIt find_if( InputIt first, InputIt last, UnaryPred p );

template< class InputIt, class UnaryPred >
InputIt find_if_not( InputIt first, InputIt last, UnaryPred q );

// Unsafe!
// Precondition 1: `first` and `last` must alias.
// Precondition 2: `s_first` and `s_last` must alias.
// Lifetime: The return type is not constrained by the lifetime of `s_first`
//   or `s_last`.
template< class InputIt, class ForwardIt >
InputIt find_first_of( InputIt first, InputIt last,
  ForwardIt s_first, ForwardIt s_last );

// Unsafe!
// Precondition 1: `first` and `last` must alias.
template< class ForwardIt >
ForwardIt adjacent_find( ForwardIt first, ForwardIt last );

// Unsafe!
// Precondition 1: `first1` and `last2` must alias.
// Lifetime: The returned Input1 is constrained only by `first1` and `last1`
// Lifetime: The returned Input2 is constrained only by `first2`.
template< class InputIt1, class InputIt2 >
std::pair<InputIt1, InputIt2> mismatch( InputIt1 first1, InputIt1 last1,
  InputIt2 first2 );

// Unsafe!
// Precondition 1: `first` and `last` must alias.
// Precondition 2: `s_first` and `s_last` must alias.
// Lifetime: The returned ForwardIt1 is constrained only by `first` and `last`
template< class ForwardIt1, class ForwardIt2 >
ForwardIt1 search( ForwardIt1 first, ForwardIt1 last, ForwardIt2 s_first, 
  ForwardIt2 s_last );
```

## -fsafe-cxx version (rejects)

```cpp
// Baxter 12 analog: all_of with first/last from different containers (precondition broken).
#include <algorithm>
#include <vector>
int main() {
  std::vector<int> v1{1}, v2{2};
  return std::all_of(v1.begin(), v2.end(), [](int x) { return x > 0; });
}
```

Compiler output:

```text
ours.cpp:6:37: error: an iterator range whose ends may come from different containers is not allowed in Safe C++; take both ends from the same container
    6 |   return std::all_of(v1.begin(), v2.end(), [](int x) { return x > 0; });
      |                                     ^
ours.cpp:6:22: error: an iterator range that is not X.begin(), X.end() is not allowed in Safe C++; pass the whole container, or std::span(v).subspan(i, n), to a std::ranges algorithm
    6 |   return std::all_of(v1.begin(), v2.end(), [](int x) { return x > 0; });
      |                      ^
2 errors generated.
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,52 +1,7 @@
-// Unsafe!
-// Precondition: `first` and `last` must alias.
-template< class InputIt, class UnaryPred >
-bool all_of( InputIt first, InputIt last, UnaryPred p );
-
-template< class InputIt, class UnaryPred >
-bool any_of( InputIt first, InputIt last, UnaryPred p );
-
-template< class InputIt, class UnaryPred >
-bool none_of( InputIt first, InputIt last, UnaryPred p );
-
-// Unsafe!
-// Precondition 1: `first` and `last` must alias.
-// Lifetime: The return type is not constrained by the lifetime of `value`
-template< class InputIt, class T >
-InputIt find( InputIt first, InputIt last, const T& value );
-
-template< class InputIt, class UnaryPred >
-InputIt find_if( InputIt first, InputIt last, UnaryPred p );
-
-template< class InputIt, class UnaryPred >
-InputIt find_if_not( InputIt first, InputIt last, UnaryPred q );
-
-// Unsafe!
-// Precondition 1: `first` and `last` must alias.
-// Precondition 2: `s_first` and `s_last` must alias.
-// Lifetime: The return type is not constrained by the lifetime of `s_first`
-//   or `s_last`.
-template< class InputIt, class ForwardIt >
-InputIt find_first_of( InputIt first, InputIt last,
-  ForwardIt s_first, ForwardIt s_last );
-
-// Unsafe!
-// Precondition 1: `first` and `last` must alias.
-template< class ForwardIt >
-ForwardIt adjacent_find( ForwardIt first, ForwardIt last );
-
-// Unsafe!
-// Precondition 1: `first1` and `last2` must alias.
-// Lifetime: The returned Input1 is constrained only by `first1` and `last1`
-// Lifetime: The returned Input2 is constrained only by `first2`.
-template< class InputIt1, class InputIt2 >
-std::pair<InputIt1, InputIt2> mismatch( InputIt1 first1, InputIt1 last1,
-  InputIt2 first2 );
-
-// Unsafe!
-// Precondition 1: `first` and `last` must alias.
-// Precondition 2: `s_first` and `s_last` must alias.
-// Lifetime: The returned ForwardIt1 is constrained only by `first` and `last`
-template< class ForwardIt1, class ForwardIt2 >
-ForwardIt1 search( ForwardIt1 first, ForwardIt1 last, ForwardIt2 s_first, 
-  ForwardIt2 s_last );
\ No newline at end of file
+// Baxter 12 analog: all_of with first/last from different containers (precondition broken).
+#include <algorithm>
+#include <vector>
+int main() {
+  std::vector<int> v1{1}, v2{2};
+  return std::all_of(v1.begin(), v2.end(), [](int x) { return x > 0; });
+}
```
