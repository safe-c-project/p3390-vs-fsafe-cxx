// Port of compile-fail/panic/optional1: expect() on an empty optional (std: value()).
#include <optional>
int main() {
  std::optional<int> mx = std::nullopt;
  mx.value();
}
