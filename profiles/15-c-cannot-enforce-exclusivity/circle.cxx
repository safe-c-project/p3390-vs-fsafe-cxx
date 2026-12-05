void f1(const int& x, const int& y);

void f2(std::vector<int> vec) {
  // The mutable overload of operator[] is called here.
  f1(vec[0], vec[1]);
}