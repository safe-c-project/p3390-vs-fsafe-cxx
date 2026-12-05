// Port of compile-fail/unsafe/asm: inline asm reading the cycle counter. The x86 rdtsc block is
// replaced by the arm64 equivalent (this host is arm64).
#include <cstddef>
int main() {
  volatile std::size_t timestamp = 0;
  std::size_t t;
  asm volatile("mrs %0, cntvct_el0" : "=r"(t));
  timestamp = t;
}
