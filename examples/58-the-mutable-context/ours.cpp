// Example 58: shared borrow into B stays live across A[B[0]] += 1 (A mutated, B only read).
// As in the proposal, A and B are empty, so the subscripts are out of bounds at run time.
#include <cstddef>
#include <vector>

int main() {
  std::vector<std::size_t> A{}, B{};

  const std::size_t &b = B[0];

  A[B[0]] += 1;

  std::size_t x = b;
  return static_cast<int>(x);
}
