// Circle 69: std2::rc, a non-atomic reference-counted pointer, is declared send(false).
// C++ has no send marker and no non-atomic shared owner; a user-written rc needs raw pointer fields.

template <class T> class rc {
  T *p_ = nullptr;
  long *count_ = nullptr;

public:
  rc() = default;
};

int main() { rc<int> r; }
