// Circle 65: concise match(*self; .i8 | .i16 | ...) inside choice member functions.
// Closest C++: a struct wrapping std::variant with holds_alternative tests.
#include <cstdint>
#include <cstdio>
#include <string>
#include <variant>

struct Primitive {
  std::variant<int8_t, uint8_t, int16_t, uint16_t, int32_t, uint32_t, int64_t, uint64_t, std::string> v;

  bool is_signed() const noexcept {
    return std::holds_alternative<int8_t>(v) || std::holds_alternative<int16_t>(v) ||
           std::holds_alternative<int32_t>(v) || std::holds_alternative<int64_t>(v);
  }

  bool is_unsigned() const noexcept {
    return std::holds_alternative<uint8_t>(v) || std::holds_alternative<uint16_t>(v) ||
           std::holds_alternative<uint32_t>(v) || std::holds_alternative<uint64_t>(v);
  }

  bool is_string() const noexcept { return std::holds_alternative<std::string>(v); }
};

int main() {
  std::printf("%d\n", Primitive{int16_t{5}}.is_signed());
  std::printf("%d\n", Primitive{uint32_t{100}}.is_unsigned());
  std::printf("%d\n", Primitive{std::string("Hello safety")}.is_string());
}
