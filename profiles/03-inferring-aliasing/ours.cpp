// Baxter 03: write after free when x is an element of vec.
#include <vector>
#include <iostream>
void func(std::vector<int>& vec, int& x) {
  vec.push_back(1);
  x = 2;
}
int main() {
  std::vector<int> vec;
  vec.push_back(1);
  func(vec, vec[0]);
  std::cout << vec[0] << "\n";
  std::cout << vec[1] << "\n";
}
