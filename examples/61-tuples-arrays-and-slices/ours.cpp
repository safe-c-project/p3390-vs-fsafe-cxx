// Example 61: nested tuples built from values; read one field out of a nested tuple.
#include <tuple>
#include <type_traits>

using T0 = std::tuple<>;
using T1 = std::tuple<int>;
using T2 = std::tuple<int, double>;
using T3 = std::tuple<std::tuple<std::tuple<int, double>, float>, char>;

int main() {
  auto t0 = std::make_tuple();
  static_assert(std::is_same_v<T0, decltype(t0)>);

  auto t1 = std::make_tuple(4);
  static_assert(std::is_same_v<T1, decltype(t1)>);

  auto t2 = std::make_tuple(5, 3.14);
  static_assert(std::is_same_v<T2, decltype(t2)>);

  auto t3 = std::make_tuple(std::make_tuple(std::make_tuple(1, 1.618), 3.3f), 'T');
  static_assert(std::is_same_v<T3, decltype(t3)>);

  auto x = std::get<1>(std::get<0>(std::get<0>(t3)));
  static_assert(std::is_same_v<double, decltype(x)>);
  return x > 1.6 ? 0 : 1;
}
