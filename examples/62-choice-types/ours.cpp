// Circle 62: choice declarations and choice initializers.
// Closest C++: enum class for the payload-free choice, std::variant for the others.
#include <cstdint>
#include <variant>

// Unlike a choice, an enum class still converts to its underlying type with static_cast.
enum class C1 { A, B, C };

// Alternatives are named only by their payload type.
using C2 = std::variant<int8_t, int16_t, int32_t, int64_t>;

// monostate plays the default `none` alternative.
using C3 = std::variant<std::monostate, int, float>;

int main() {
  C1 x1 = C1::B;
  C1 x2 = C1{1}; // Circle has no conversion from the underlying type

  C2 y1 = int32_t{55};
  C2 y2(std::in_place_index<2>, 55);

  C3 z1{};
  C3 z2 = C3();
  C3 z3 = std::monostate{};
  return static_cast<int>(x1) + static_cast<int>(x2) + static_cast<int>(y1.index() + y2.index() +
                                                                       z1.index() + z2.index() + z3.index());
}
