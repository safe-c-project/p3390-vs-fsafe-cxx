// Circle 64: a match over a choice with value, range, variant, binding, guard and wildcard patterns.
// C++: std::visit over a variant of one struct per alternative. The visitor must handle every
// alternative, so deleting a lambda is a compile error (exhaustiveness over alternatives).
// Value and range patterns become ordinary ifs inside each lambda.
#include <cstdint>
#include <cstdio>
#include <string>
#include <variant>

template <class... Fs> struct overloaded : Fs... { using Fs::operator()...; };

struct I8 { int8_t v = 0; };
struct I16 { int16_t v = 0; };
struct I32 { int32_t v = 0; };
struct I64 { int64_t v = 0; };
struct I64_2 { int64_t v = 0; };
struct I64_3 { int64_t v = 0; };
struct Pair { int x = 0, y = 0; };
struct S { std::string s; };
using Primitive = std::variant<I8, I16, I32, I64, I64_2, I64_3, Pair, S>;

static bool pow2(int64_t v) { return v == 1 || v == 2 || v == 4 || v == 8; }
static int wide(int64_t v) { return v == 500 || (v >= 1000 && v < 2000) ? 4 : 6; }

int test(const Primitive &obj) noexcept {
  return std::visit(overloaded{
      [](const I32 &a) { return pow2(a.v) ? 1 : a.v < 0 ? 2 : (a.v >= 100 && a.v <= 200) ? 3 : 6; },
      [](const I64 &a) { return pow2(a.v) ? 1 : wide(a.v); },
      [](const I64_2 &a) { return wide(a.v); },
      [](const I64_3 &a) { return wide(a.v); },
      [](const Pair &p) { return p.x > p.y ? 5 : 6; },
      [](const I8 &) { return 6; },
      [](const I16 &) { return 6; },
      [](const S &) { return 6; },
  }, obj);
}

int main() {
  std::printf("%d %d %d %d\n", test(I32{4}), test(I64_3{1500}), test(Pair{3, 1}), test(S{"s"}));
}
