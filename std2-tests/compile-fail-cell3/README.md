# compile-fail/cell3. compile-fail

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | rejects | n/a |

**Result:** no -fsafe-cxx form.

cell::get requires a copyable T; std has no cell.

**What Circle can say that -fsafe-cxx cannot:** cell::get requires a copyable T; std has no cell.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>

struct not_copy
{
  int x_;

  not_copy() safe
    : x_{-1}
  {
  }

  not_copy(not_copy const^ rhs) safe
    : x_{rhs->x_}
  {
  }
};

int main()
{
  std2::cell<not_copy> c{not_copy{}};
  (void) c.get();
}
```
