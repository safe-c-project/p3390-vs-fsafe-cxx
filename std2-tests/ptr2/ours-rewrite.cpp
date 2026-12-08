// Port of ptr2, rewritten: the namespace-scope function pointer is const, so nothing can reassign it.
template <typename T>
T call(T t) { return t; }
int& (*const pf)(int&) = call<int&>;
int main() {}
