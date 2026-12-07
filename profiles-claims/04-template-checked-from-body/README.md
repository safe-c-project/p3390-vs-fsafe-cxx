# Claim program 04-template-checked-from-body

Backs a row of [Claims in Why Safety Profiles Failed](../../README.md#claims-in-why-safety-profiles-failed); paper section 2.3 Inferring safeness.

A user template that walks an iterator pair is checked from its body: two vectors refused, one vector accepted. A template that forwards its pair to std::sort is refused even for a correct call (false positive); the whole-container form is accepted.

## Variant ours-forward-to-sort.cpp (rejects)

```cpp
// Correct call, refused: the template body hands its parameters to std::sort, and std algorithms take only X.begin(), X.end().
#include <algorithm>
#include <vector>
template <class It> void my_sort(It first, It last) { std::sort(first, last); }
void f(std::vector<int> &v) { my_sort(v.begin(), v.end()); }
```

Compiler output:

```text
ours-forward-to-sort.cpp:4:72: error: an iterator range whose ends may come from different containers is not allowed in Safe C++; take both ends from the same container
    4 | template <class It> void my_sort(It first, It last) { std::sort(first, last); }
      |                                                                        ^
ours-forward-to-sort.cpp:5:31: note: in instantiation of function template specialization 'my_sort<std::__bounded_iter<std::__wrap_iter<int *>>>' requested here
    5 | void f(std::vector<int> &v) { my_sort(v.begin(), v.end()); }
      |                               ^
ours-forward-to-sort.cpp:4:65: error: an iterator range that is not X.begin(), X.end() is not allowed in Safe C++; pass the whole container, or std::span(v).subspan(i, n), to a std::ranges algorithm
    4 | template <class It> void my_sort(It first, It last) { std::sort(first, last); }
      |                                                                 ^
2 errors generated.
```

## Variant ours-ranges.cpp (accepts)

```cpp
// The same wrapper over the whole container: accepted.
#include <algorithm>
#include <vector>
template <class R> void my_sort(R &r) { std::ranges::sort(r); }
void f(std::vector<int> &v) { my_sort(v); }
```

## Variant ours-same.cpp (accepts)

```cpp
// Same template, called with both ends of one container: accepted.
#include <vector>
template <class It> int count(It first, It last) { int n = 0; for (; first != last; ++first) ++n; return n; }
int f(std::vector<int> &v) { return count(v.begin(), v.end()); }
```

## -fsafe-cxx version (rejects)

```cpp
// Paper 2.3: a user template that walks an iterator pair by hand. The call is checked against what the body does with the pair.
#include <vector>
template <class It> int count(It first, It last) { int n = 0; for (; first != last; ++first) ++n; return n; }
int f(std::vector<int> &v1, std::vector<int> &v2) { return count(v1.begin(), v2.end()); }
```

Compiler output:

```text
ours.cpp:4:81: error: an iterator range whose ends may come from different containers is not allowed in Safe C++; take both ends from the same container
    4 | int f(std::vector<int> &v1, std::vector<int> &v2) { return count(v1.begin(), v2.end()); }
      |                                                                                 ^
1 error generated.
```
