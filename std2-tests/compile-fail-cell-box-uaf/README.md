# compile-fail/cell_box_uaf. compile-fail

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | n/a |

**Result:** no -fsafe-cxx form.

Two objects point at each other through cell<optional<S^>> and drop order makes one dangle. Needs cell (interior mutability) and lifetime parameters; no std analog.

**What Circle can say that -fsafe-cxx cannot:** Two objects point at each other through cell<optional<S^>> and drop order makes one dangle. Needs cell (interior mutability) and lifetime parameters; no std analog.

## Original

```cpp
// A challenging type relation test.
// This uses the new region typing implementation.
// Requires build `sep_12_2024-1-variance.tgz` or later.

#feature on safety
#include <std2.h>

using namespace std2;

struct S/(a)
{
  cell<optional<S/a const^/a>> x_;
  box<int> p_;

  S(box<int> p) safe
    : x_(optional<S/a const^/a>(.none))
    , p_(rel p)
  {
  }

  ~S() safe {
  }
};

int main() safe
{
  // shouldn't compile
  {
    S s1(box<int>(1234));
    S s2(box<int>(4321));
    s1.x_.set(.some(^const s2));
    s2.x_.set(.some(^const s1));
  }
}
```
