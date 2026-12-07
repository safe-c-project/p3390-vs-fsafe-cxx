// Paper 4: the annotation says the result comes from y, the body returns x.
const int &f(const int &x, const int &y [[clang::lifetimebound]]) { return x; }
