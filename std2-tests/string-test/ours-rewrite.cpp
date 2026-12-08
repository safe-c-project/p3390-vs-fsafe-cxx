// Port of string_test: std2::string -> std::string. Capacity checks are dropped (std::string's
// capacity is implementation-defined; libc++ uses a small-string buffer). Circle's string built
// from a char array keeps the NUL (size 14); std::string from the decayed array stops at it, and
// from a span of the whole array keeps it.
// Rewrite: the string is filled from the span by a range-for loop, and compared with std::ranges::equal.
#include <algorithm>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
template <class T, class U>
void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
void assert_true(bool b) { if (!b) throw std::runtime_error("failed boolean assertion"); }
void string_constructor() {
  {
    std::string s = {};
    assert_eq(s.size(), 0u);
  }
  {
    std::string s("hello, world!");
    assert_eq(s.size(), 13u);
    assert_true(s == std::string_view("hello, world!"));
    assert_true(s != std::string_view(""));
  }
  {
    std::string s{"hello, world!"};
    assert_eq(s.size(), 13u);
    assert_true(s == std::string_view("hello, world!"));
    assert_true(s != std::string_view(""));
  }
  {
    char const buf[] = "hello, world!";
    std::string s{buf};
    assert_eq(s.size(), 13u);
    assert_true(s == std::string_view(buf));
    assert_true(s != std::string_view(""));
  }
  {
    char const buf[] = "hello, world!";
    std::span<const char> p_buf = buf;
    std::string s;
    for (char c : p_buf) s.push_back(c);
    assert_eq(s.size(), 14u);
    assert_true(std::ranges::equal(s, p_buf));
    assert_true(s != std::string_view(""));
  }
  {
    std::string_view sv = "hello, world!";
    std::string s(sv);
    assert_eq(s.size(), 13u);
    assert_true(s == sv);
    assert_true(s != std::string_view(""));
  }
}
void string_append() {
  {
    std::string_view sv1 = "if I only had the heart";
    std::string_view sv2 = " to find out exactly who you are";
    std::string s(sv1);
    s.append(sv2);
    assert_eq(s.size(), sv1.size() + sv2.size());
    assert_eq(s, std::string_view("if I only had the heart to find out exactly who you are"));
    assert_true(s != std::string_view(""));
  }
  {
    std::string_view sv1 = "if I only had the heart";
    std::string_view sv2 = " to find out exactly who you are";
    std::string s1(sv1);
    std::string s2(sv2);
    std::string s(s1 + s2);
    assert_eq(s.size(), sv1.size() + sv2.size());
    assert_eq(s, std::string_view("if I only had the heart to find out exactly who you are"));
    assert_true(s != std::string_view(""));
  }
}
void literal_test() {
  using namespace std::literals::string_literals;
  {
    std::string s = "hello, world!"s;
    assert_true(s == std::string_view("hello, world!"));
  }
  {
    std::u8string s = u8"hello, world!"s;
    assert_true(s == std::u8string_view(u8"hello, world!"));
  }
  {
    std::u16string s = u"hello, world!"s;
    assert_true(s == std::u16string_view(u"hello, world!"));
  }
  {
    std::u32string s = U"hello, world!"s;
    assert_true(s == std::u32string_view(U"hello, world!"));
  }
  {
    std::wstring s = L"hello, world!"s;
    assert_true(s == std::wstring_view(L"hello, world!"));
  }
}
int main() {
  string_constructor();
  string_append();
  literal_test();
}
