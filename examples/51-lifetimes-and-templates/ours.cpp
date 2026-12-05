// Circle 51: the plain is_same definition; it must say true for is_same<string_view, string_view>.
#include <string_view>

template <typename T0, typename T1> struct is_same {
  static constexpr bool value = false;
};
template <typename T> struct is_same<T, T> {
  static constexpr bool value = true;
};

static_assert(is_same<std::string_view, std::string_view>::value);

int main() {}
