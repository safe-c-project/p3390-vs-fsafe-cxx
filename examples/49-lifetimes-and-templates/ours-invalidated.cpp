// The same pair: reassigning one source ends the pair's borrow.
#include <cstdio>
#include <string>
#include <string_view>
class [[gsl::Pointer]] Pair {
  std::string_view first_, second_;
public:
  Pair(std::string_view a, std::string_view b) : first_(a), second_(b) {}
  std::size_t size() const { return first_.size() + second_.size(); }
};
int main() {
  std::string a = "a", b = "b";
  Pair p{a, b};
  b = std::string(100, 'x');
  std::printf("%zu\n", p.size());
}
