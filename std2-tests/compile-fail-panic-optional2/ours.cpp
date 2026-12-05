// Port of compile-fail/panic/optional2: ok_or on an empty optional, then unwrap the expected
// (std: build the expected by hand, then value()).
#include <expected>
#include <optional>
class error_code {
public:
  error_code() = default;
};
int main() {
  std::optional<int> mx = std::nullopt;
  std::expected<int, error_code> mx2 =
      mx ? std::expected<int, error_code>(*mx) : std::unexpected(error_code{});
  mx2.value();
}
