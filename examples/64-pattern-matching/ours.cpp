// Circle 64: a match over a choice with value, range, variant, binding, guard and wildcard patterns.
// Closest C++: switch on std::variant::index() with checked std::get; nothing checks exhaustiveness.
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <variant>

using Primitive = std::variant<int8_t, int16_t, int32_t, int64_t, // i8 i16 i32 i64
                               int64_t, int64_t,                  // i64_2 i64_3
                               std::pair<int, int>, std::string>; // pair s

int test(const Primitive &obj) noexcept {
  switch (obj.index()) {
  case 2: {
    int32_t v = std::get<2>(obj);
    if (v == 1 || v == 2 || v == 4 || v == 8) return 1;
    if (v < 0) return 2;
    if (v >= 100 && v <= 200) return 3;
    break;
  }
  case 3:
  case 4:
  case 5: {
    int64_t v = obj.index() == 3 ? std::get<3>(obj) : obj.index() == 4 ? std::get<4>(obj) : std::get<5>(obj);
    if (obj.index() == 3 && (v == 1 || v == 2 || v == 4 || v == 8)) return 1;
    if (v == 500 || (v >= 1000 && v < 2000)) return 4;
    break;
  }
  case 6: {
    auto [x, y] = std::get<6>(obj);
    if (x > y) return 5;
    break;
  }
  }
  // Match everything else. Deleting this line is not an error in C++.
  return 6;
}

int main() {
  std::printf("%d %d %d %d\n", test(Primitive(std::in_place_index<2>, 4)),
              test(Primitive(std::in_place_index<5>, 1500)), test(Primitive(std::pair<int, int>(3, 1))),
              test(Primitive(std::string("s"))));
}
