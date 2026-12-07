# Claim program 08-declaration-range-roles

Backs a row of [Claims in Why Safety Profiles Failed](../../README.md#claims-in-why-safety-profiles-failed); paper section 2.1 Inferring aliasing.

With the body out of sight only iterator pairs are checked (adjacent or not). The precondition that an iterator points into a container parameter is trusted; if the body is compiled with -fsafe-cxx it is refused there.

## Variant ours-body-visible.cpp (rejects)

```cpp
// The same erase_at with its body in a checked file: refused inside the body.
#include <vector>
void erase_at(std::vector<int> &v, std::vector<int>::iterator it) { v.erase(it); }
void f(std::vector<int> &v1, std::vector<int> &v2) { erase_at(v1, v2.begin()); }
```

Compiler output:

```text
ours-body-visible.cpp:3:77: error: an iterator that may not come from this container is not allowed in Safe C++; take the iterator from the same container, by name, in this call
    3 | void erase_at(std::vector<int> &v, std::vector<int>::iterator it) { v.erase(it); }
      |                                                                             ^
1 error generated.
```

## Variant ours-split.cpp (rejects)

```cpp
// Body not visible, the two iterators are not adjacent parameters: still paired by type.
#include <vector>
void fill_n_until(std::vector<int>::iterator first, int value, std::vector<int>::iterator last);
void f(std::vector<int> &v1, std::vector<int> &v2) { fill_n_until(v1.begin(), 7, v2.end()); }
```

Compiler output:

```text
ours-split.cpp:4:85: error: an iterator range whose ends may come from different containers is not allowed in Safe C++; take both ends from the same container
    4 | void f(std::vector<int> &v1, std::vector<int> &v2) { fill_n_until(v1.begin(), 7, v2.end()); }
      |                                                                                     ^
1 error generated.
```

## -fsafe-cxx version (accepts)

```cpp
// Paper 2.1 f2-like precondition: it must point into v. The body is not visible, so the call is trusted.
#include <vector>
void erase_at(std::vector<int> &v, std::vector<int>::iterator it);
void f(std::vector<int> &v1, std::vector<int> &v2) { erase_at(v1, v2.begin()); }
```
