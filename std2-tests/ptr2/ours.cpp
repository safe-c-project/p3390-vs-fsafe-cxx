// Port of ptr2: a namespace-scope function pointer to a template instantiation that takes and
// returns a borrow.
template <typename T>
T call(T t) { return t; }
int& (*pf)(int&) = call<int&>;
int main() {}
