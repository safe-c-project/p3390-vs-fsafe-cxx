# Claim program 01-sort-mixed-containers

Backs a row of [Claims in Why Safety Profiles Failed](../../README.md#claims-in-why-safety-profiles-failed); paper section 2.3 Inferring safeness.

std::sort with ends from two vectors is refused; with both ends from one vector it is accepted.

## Variant ours-same.cpp (accepts)

```cpp
// Paper 2.3: sort with both ends from one container is accepted.
#include <algorithm>
#include <vector>
void f(std::vector<int> &v) { std::sort(v.begin(), v.end()); }
```

## -fsafe-cxx version (rejects)

```cpp
// Paper 2.3: sort's first precondition, both iterators from one container.
#include <algorithm>
#include <vector>
void f(std::vector<int> &v1, std::vector<int> &v2) { std::sort(v1.begin(), v2.end()); }
```

Compiler output:

```text
ours.cpp:4:79: error: an iterator range whose ends may come from different containers is not allowed in Safe C++; take both ends from the same container
    4 | void f(std::vector<int> &v1, std::vector<int> &v2) { std::sort(v1.begin(), v2.end()); }
      |                                                                               ^
ours.cpp:4:64: error: an iterator range that is not X.begin(), X.end() is not allowed in Safe C++; pass the whole container, or std::span(v).subspan(i, n), to a std::ranges algorithm
    4 | void f(std::vector<int> &v1, std::vector<int> &v2) { std::sort(v1.begin(), v2.end()); }
      |                                                                ^
2 errors generated.
```
