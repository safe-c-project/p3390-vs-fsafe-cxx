std::is_same<int^, int^>::value;

// Implicitly add placeholders to unbound binders in class template arguments.
// The above transforms to:
std::is_same<int^/_, int^_>::value; 

// During normalization, replace lifetime arguments with invented
// template lifetime parameters. 
// If the complete template was chosen (but it won't be), you'd get:
std::is_same<int^/#T0, int^/#T1>/_/_::value