// Circle 31 with int elements: the same dangling backing array, without a borrow in the element type.
#include <cstdio>
#include <initializer_list>
#include <vector>

int main() {
  std::initializer_list<int> initlist;
  initlist = {1, 2, 3, 4};
  std::vector<int> vec(initlist);
  for (int v : vec)
    std::printf("%d\n", v);
}
