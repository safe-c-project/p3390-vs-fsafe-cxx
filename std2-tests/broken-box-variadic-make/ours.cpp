// Port of broken/box_variadic_make: a heap object holds a borrow of a local that goes out of
// scope; the box is then dereferenced.
#include <memory>
struct dangling {
  const int& x_;
  dangling(const int& x) : x_(x) {}
};
int main() {
  std::unique_ptr<dangling> ps;
  {
    int x = 1234;
    ps = std::make_unique<dangling>(x);
  }
  *ps;
}
