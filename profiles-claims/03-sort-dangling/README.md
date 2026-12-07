# Claim program 03-sort-dangling

Backs a row of [Claims in Why Safety Profiles Failed](../../README.md#claims-in-why-safety-profiles-failed); paper section 2.3 Inferring safeness.

Iterators kept across a push_back are refused at the sort.

## -fsafe-cxx version (rejects)

```cpp
// Paper 2.3: sort's third precondition, the iterators may not dangle.
#include <algorithm>
#include <vector>
void f(std::vector<int> &v) {
  auto first = v.begin();
  auto last = v.end();
  v.push_back(1); // may reallocate: first and last dangle
  std::sort(first, last);
}
```

Compiler output:

```text
ours.cpp:4:8: error: 'last' points into 'v', which a later call may move or free before 'last' is used
    4 | void f(std::vector<int> &v) {
      |        ^~~~~~~~~~~~~~~~~~~
ours.cpp:7:5: note: this call may move or free what 'v' holds
    7 |   v.push_back(1); // may reallocate: first and last dangle
      |   ~~^~~~~~~~~~~~
ours.cpp:8:20: note: 'last' is used here; keep an index instead of a reference, iterator or view, or take it again after the call
    8 |   std::sort(first, last);
      |                    ^~~~
ours.cpp:8:13: error: an iterator range that is not X.begin(), X.end() is not allowed in Safe C++; pass the whole container, or std::span(v).subspan(i, n), to a std::ranges algorithm
    8 |   std::sort(first, last);
      |             ^
```
