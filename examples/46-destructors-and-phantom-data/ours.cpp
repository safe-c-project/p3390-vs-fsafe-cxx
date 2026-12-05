// Circle 46: Vec keeps its elements behind T* and declares `T __phantom_data` so the drop check
// knows the destructor may use T. C++ has no phantom member; the closest is the bare container.
#include <cstddef>
#include <memory>

#ifndef __SAFE_CXX__
#define __unsafe
#endif

template <typename T> struct Vec {
  __unsafe ~Vec() { std::allocator<T>().deallocate(_data, 1); }

  // Pointer to the data.
  T *_data = nullptr;
};

int main() { Vec<int> v; }
