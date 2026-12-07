# Claim program 02-sort-reversed

Backs a row of [Claims in Why Safety Profiles Failed](../../README.md#claims-in-why-safety-profiles-failed); paper section 2.3 Inferring safeness.

std::sort(v.end(), v.begin()) is refused: a std algorithm takes only X.begin(), X.end().

## -fsafe-cxx version (rejects)

```cpp
// Paper 2.3: sort's second precondition, first must not come after last.
#include <algorithm>
#include <vector>
void f(std::vector<int> &v) { std::sort(v.end(), v.begin()); }
```

Compiler output:

```text
ours.cpp:4:41: error: an iterator range that is not X.begin(), X.end() is not allowed in Safe C++; pass the whole container, or std::span(v).subspan(i, n), to a std::ranges algorithm
    4 | void f(std::vector<int> &v) { std::sort(v.end(), v.begin()); }
      |                                         ^
1 error generated.
```
