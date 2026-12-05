// Circle 26: vector implements the make_iter interface: a const iterator, a mutable iterator and a
// consuming iterator that takes the elements and ends the vector. C++ has no interface/impl;
// range-for uses begin()/end(), and the closest consuming form is iterating a moved-out vector.
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

template <class T> class vector {
  std::vector<T> v_{};

public:
  void push_back(T t) { v_.push_back(std::move(t)); }

  // iter(const self^)
  auto begin() const { return v_.begin(); }
  auto end() const { return v_.end(); }

  // iter(self^)
  auto begin() { return v_.begin(); }
  auto end() { return v_.end(); }

  // iter(self): hand over the elements; the moved-from vector stays valid but empty.
  std::vector<T> into_iter() && { return std::move(v_); }
};

int main() {
  vector<std::string> vec;
  vec.push_back("a");
  vec.push_back("b");
  for (std::string &s : vec) s += "!";
  const vector<std::string> &cvec = vec;
  for (const std::string &s : cvec) std::puts(s.c_str());
  for (std::string s : std::move(vec).into_iter()) std::puts(s.c_str());
}
