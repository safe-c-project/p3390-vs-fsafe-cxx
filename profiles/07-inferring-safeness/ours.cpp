// Baxter 07: hand-written vector; raw pointer subscript after a bounds check.
// Circle allows it only inside an unsafe block; plain C++ has no such block.
#include <cstddef>
#include <cstdlib>
template <typename T>
class vector {
public:
  size_t size() const noexcept { return _len; }
  T& operator[](size_t index) noexcept {
    if (index >= size())
      std::abort();
    return _data[index];
  }
private:
  T* _data = nullptr;
  size_t _len = 0, _cap = 0;
};
int main() {
  vector<int> v;
  return v.size() ? v[0] : 0;
}
