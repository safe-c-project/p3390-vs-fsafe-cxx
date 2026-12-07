// Port of vector_test: std2::vector -> std::vector, slices -> std::span, slice_iterator ->
// begin()/end() and range-for, int^ elements -> a class with a lifetime parameter (IntRef), std2::string_view ->
// std::string_view (built from std::string, as the source does with slice_from_raw_parts in an
// unsafe block). The vector of boxes is filled by push_back because a std::vector of
// std::unique_ptr cannot be list-initialized (the list is copied).
#include <cstddef>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// int^ as a class with one lifetime parameter.
struct [[clang::lifetime_params(a)]] IntRef {
  [[clang::lifetime(a)]] int &r;
  [[clang::lifetimes(a = x)]] explicit IntRef(int &x) : r(x) {}
};

// int^^: a borrow of an IntRef.
struct [[clang::lifetime_params(a)]] IntRefRef {
  [[clang::lifetime(a)]] const IntRef &r;
  [[clang::lifetimes(a = x)]] explicit IntRefRef(const IntRef &x) : r(x) {}
};
template <class T, class U>
void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
void assert_true(bool b) { if (!b) throw std::runtime_error("failed boolean assertion"); }

void vector_constructor() {
  {
    std::vector<int> vec{};
    assert_eq(vec.size(), 0u);
    vec.push_back(1);
    vec.push_back(2);
    vec.push_back(3);
    assert_eq(vec.size(), 3u);
    {
      std::span<int> s = vec;
      assert_eq(s[0], 1);
      assert_eq(s[1], 2);
      assert_eq(s[2], 3);
      s[0] = 17;
      assert_eq(vec[0], 17);
      vec[0] = 4;
      assert_eq(vec[0], 4);
    }
    {
      std::span<const int> s = vec;
      assert_eq(s[0], 4);
      assert_eq(s[1], 2);
      assert_eq(s[2], 3);
    }
    {
      const std::vector<int>& v = vec;
      const int& x = v[0];
      assert_eq(x, 4);
    }
  }
  {
    int x = 1;
    {
      std::vector<IntRef> vec = {};
      vec.push_back(IntRef(x));
      assert_eq(vec.size(), 1u);
      {
        std::span<const IntRef> elems = vec;
        assert_eq(elems[0].r, 1);
      }
      std::span<IntRef> elems = vec;
      elems[0].r = 20;
    }
    assert_eq(x, 20);
  }
  {
    int x = 1;
    {
      IntRef p(x);
      std::vector<IntRefRef> vec = {};
      vec.push_back(IntRefRef(p));
      assert_eq(vec.size(), 1u);
      const IntRefRef &q = std::span(vec)[0];
      assert_eq(q.r.r, 1);
    }
  }
  {
    std::vector<int> xs = {1, 2, 3, 4, 5};
    assert_eq(xs.size(), 5u);
    for (int i = 0; i < 5; ++i) {
      auto idx = static_cast<std::size_t>(i);
      assert_eq(xs[idx], i + 1);
    }
  }
  {
    std::vector<std::unique_ptr<int>> xs;
    for (int i = 1; i <= 5; ++i)
      xs.push_back(std::make_unique<int>(i));
    assert_eq(xs.size(), 5u);
    for (int i = 0; i < 5; ++i) {
      auto idx = static_cast<std::size_t>(i);
      assert_eq(*xs[idx], i + 1);
    }
  }
}

void vector_iterator() {
  std::vector<int> v = {};
  auto it = v.begin();
  bool b = (it == v.end());
  assert_true(v.empty());
  assert_true(b);
  v.push_back(1);
  v.push_back(2);
  v.push_back(3);
  v.push_back(4);
  v.push_back(5);
  assert_eq(v.size(), 5u);
  int sum = 0;
  for (int x : v)
    sum += x;
  assert_eq(sum, 1 + 2 + 3 + 4 + 5);
}

void vector_string_view() {
  std::string s1 = "hello, world!";
  std::string s2 = "walking home in the moonlight";
  std::string s3 = "catching glimpses of my past life";
  std::string_view sv1 = s1;
  std::string_view sv2 = s2;
  std::string_view sv3 = s3;
  std::vector<std::string_view> strs = {};
  strs.push_back(sv1);
  strs.push_back(sv2);
  strs.push_back(sv3);
  assert_eq(strs.size(), 3u);
  const std::vector<std::string_view>& v = strs;
  const std::string_view& sv = v[0];
  assert_eq(sv, sv1);
}

void vector_box() {
  std::vector<std::unique_ptr<int>> xs = {};
  for (int i = 0; i < 16; ++i)
    xs.push_back(std::make_unique<int>(1));
  assert_eq(xs.size(), 16u);
}

int main() {
  vector_constructor();
  vector_iterator();
  vector_string_view();
  vector_box();
}
