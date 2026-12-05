// Circle 16: legacy std::string held in the safe vector; push_back, append through operator[], print.
#include <cstdio>
#include <string>
#include <vector>

int main() {
  std::vector<std::string> vec{};
  vec.push_back("Hello unsafe type qualifier!");
  vec[0] += "Another unsafe string";
  std::printf("%s\n", vec[0].c_str());
}
