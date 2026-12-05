// Port of compile-fail/panic/optional3: unwrap() on an empty optional (std: operator*).
#include <optional>
int main() {
  std::optional<int> mx = std::nullopt;
  (void)*mx;
}
