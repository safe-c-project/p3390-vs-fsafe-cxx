// Circle 60: rel refuses to relocate out of a tuple element (via get), a runtime array subscript
// and a global's subobject. std::move leaves a valid object behind, so C++ has nothing to refuse there.
#include <array>
#include <tuple>
#include <utility>

struct Pair {
  int x = 0, y = 0;
};

Pair g{10, 20};

int main() {
  // Move from an std::tuple element.
  auto tup = std::make_tuple(5, 1.619);
  int x = std::move(std::get<0>(tup));

  // Move from a runtime subscript (std::array: C arrays are banned outright).
  std::array<int, 5> data{};
  int index = 1;
  int y = std::move(data[index]);

  // Move from a subobject of a global.
  int gy = std::move(g.y);
}
