# rc_test. run

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | n/a |

**Result:** no -fsafe-cxx form.

rc and rc<ref_cell>; no std analog for rc or ref_cell.

**What Circle can say that -fsafe-cxx cannot:** rc and rc<ref_cell>; no std analog for rc or ref_cell.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>

#include "helpers.h"

void rc_constructor() safe
{
  {
    std2::rc<int> p{-1};
    assert_eq(*p, -1);
  }

  {
    using cell_type = std2::ref_cell<int>;

    std2::rc<cell_type> p{cell_type{1234}};
    auto b = p->borrow();
    assert_eq(*b, 1234);

    std2::rc<cell_type> p2 = cpy p;
    auto b2 = p2->borrow();
    assert_eq(*b2, 1234);

    assert_eq(addr *b, addr *b2);
  }
}

int main() safe
{
  rc_constructor();
}
```
