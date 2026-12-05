// Port of tuple_test: an empty element takes no space in a tuple.
#include <tuple>
struct empty {};
static_assert(sizeof(std::tuple<int, empty>) == sizeof(std::tuple<int>));
int main() {}
