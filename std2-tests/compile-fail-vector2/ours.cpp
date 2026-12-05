// Port of compile-fail/vector2: an iterator outlives its vector and is then advanced
// (slice_iterator::next reads the element and steps).
#include <vector>
int main() {
  std::vector<int>::iterator it;
  {
    std::vector<int> vec = {1, 2, 3, 4, 5};
    it = vec.begin();
  }
  (void)*it++;
}
