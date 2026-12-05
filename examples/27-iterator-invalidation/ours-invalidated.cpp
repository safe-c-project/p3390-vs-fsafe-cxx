// The same view class: growing the vector ends the iterator's borrow.
#include <cstddef>
#include <cstdio>
#include <optional>
#include <span>
#include <vector>
// A slice iterator as a view class: it holds the span and an index.
template <class T> class [[gsl::Pointer]] slice_iterator {
  std::span<T> s_;
  std::size_t i_ = 0;
public:
  explicit slice_iterator(std::span<T> s) noexcept : s_(s) {}
  bool done() const { return i_ == s_.size(); }
  T &next() { return s_[i_++]; }
};
int main() {
  std::vector<int> vec{1, 2, 3};
  slice_iterator<int> it{std::span<int>(vec)};
  while (!it.done()) std::printf("%d\n", it.next());
  vec.push_back(4);
  it.next() = 0;
}
