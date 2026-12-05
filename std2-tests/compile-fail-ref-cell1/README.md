# compile-fail/ref_cell1. compile-fail

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | n/a |

**Result:** no -fsafe-cxx form.

ref_cell explicit-ctor test; std has no ref_cell.

**What Circle can say that -fsafe-cxx cannot:** ref_cell explicit-ctor test; std has no ref_cell.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>

int main()
{
  std2::ref_cell<int> p{1337};
  p = 7331;
}
```
