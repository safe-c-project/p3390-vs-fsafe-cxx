// i and j must always alias. They must refer to the same container.
void f1(std::vector<int>::iterator i, std::vector<int>::iterator j) {
  // If i and j point into different vectors, you have real problems.
  std::sort(i, j);
}

// vec must not alias x.
void f2(std::vector<int>& vec, int& x) {
  // Resizing vec may invalidate x if x is a member of vec.
  vec.push_back(5);

  // Potential use-after-free.
  x = 6;
}

// vec may or may not alias x. It doesn't matter.
void f3(std::vector<int>& vec, const int& x) {
  vec.push_back(x);
}