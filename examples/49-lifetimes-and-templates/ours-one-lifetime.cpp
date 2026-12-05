// Circle 49 in -fsafe-cxx: a view class holding two views, one lifetime for both.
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
  std::printf("%zu\n", p.size());
}
