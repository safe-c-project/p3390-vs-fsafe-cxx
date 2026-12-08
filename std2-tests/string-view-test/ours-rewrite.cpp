// Port of string_view_test: std2::string_view -> std::string_view, [T; dyn]^ -> std::span.
// Rewrite: a view is made from a string that holds the same characters (no iterator-pair or
// pointer constructors), and the data() identity checks become size and content checks.
// Dropped: std2::string_view validates UTF on construction and throws on bad input (the
// assert_throws blocks); std::string_view does no validation, so those checks have no analog.
// Circle's views of a literal include the NUL; std::string_view of a literal does not, so sizes
// are one less. string_constant -> a string literal.
#include <algorithm>
#include <array>
#include <span>
#include <string>
#include <stdexcept>
#include <string_view>
template <class T, class U>
void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
void assert_true(bool b) { if (!b) throw std::runtime_error("failed boolean assertion"); }

// The characters of a span, as a string the caller can take a view of.
template <class C>
std::basic_string<C> copy_of(std::span<const C> s) {
  std::basic_string<C> r;
  for (C c : s) r.push_back(c);
  return r;
}

void string_view_constructor() {
  std::string_view sc = "hello, world!";
  std::string_view sv = sc;
  assert_eq(sv.size(), sc.size());
  assert_true(sv == sc);
  assert_true(!(sv != sc));
}

// Encodes ucs into the buffer s and returns the encoded prefix of s.
template <class C>
std::span<const C> to_utf8(std::array<C, 4>& s, char32_t ucs) {
  std::span<const C> all = s;
  if (ucs <= 0x007f) {
    s[0] = static_cast<C>(ucs);
    return all.subspan(0, 1);
  } else if (ucs <= 0x07ff) {
    s[0] = static_cast<C>(0xc0 | (ucs >> 6));
    s[1] = static_cast<C>(0x80 | (0x3f & ucs));
    return all.subspan(0, 2);
  } else if (ucs <= 0xffff) {
    s[0] = static_cast<C>(0xe0 | (ucs >> 12));
    s[1] = static_cast<C>(0x80 | (0x3f & (ucs >> 6)));
    s[2] = static_cast<C>(0x80 | (0x3f & ucs));
    return all.subspan(0, 3);
  } else if (ucs <= 0x10ffff) {
    s[0] = static_cast<C>(0xf0 | (ucs >> 18));
    s[1] = static_cast<C>(0x80 | (0x3f & (ucs >> 12)));
    s[2] = static_cast<C>(0x80 | (0x3f & (ucs >> 6)));
    s[3] = static_cast<C>(0x80 | (0x3f & ucs));
    return all.subspan(0, 4);
  }
  return all.subspan(0, 0);
}

std::span<const char16_t> to_utf16(std::array<char16_t, 2>& s, char32_t ucs) {
  std::span<const char16_t> all = s;
  if (ucs <= 0xffff) {
    s[0] = static_cast<char16_t>(ucs);
    return all.subspan(0, 1);
  }
  if (ucs <= 0x10ffff) {
    ucs -= 0x10000;
    s[0] = static_cast<char16_t>(0xd800 + (ucs >> 10));
    s[1] = static_cast<char16_t>(0xdc00 + (ucs & 0x03ff));
    return all.subspan(0, 2);
  }
  return all.subspan(0, 0);
}

void string_view_slice_ordinary_utf8_constructor() {
  {
    std::span<const char> str = "rawr";
    std::string owned = copy_of(str);
    std::string_view sv = owned;
    assert_eq(sv.size(), 5u);
    assert_true(std::ranges::equal(sv, str));
  }
  {
    char const str[] = {(char)0xcf, (char)0xbf};
    std::span<const char> s = str;
    std::string owned = copy_of(s);
    std::string_view sv = owned;
    assert_eq(sv.size(), 2u);
    assert_true(std::ranges::equal(sv, s));
  }
  {
    std::string_view sv = "\xF0\x90\x8D\x88";
    assert_eq(sv.size(), 4u);
  }
  // Every code point encodes, and a view of the encoding has the same length and characters.
  for (char32_t i = 0; i <= 0x10ffff; ++i) {
    std::array<char, 4> buf = {};
    auto str = to_utf8(buf, i);
    assert_true(str.size() > 0);
    std::string owned = copy_of(str);
    std::string_view sv = owned;
    assert_true(sv.size() > 0u);
    assert_true(std::ranges::equal(sv, str));
  }
  {
    std::string_view sv = "$\xC2\xA3\xD0\x98\xE0\xA4\xB9\xE2\x82\xAC\xED\x95\x9C\xF0\x90\x8D\x88";
    assert_eq(sv.size(), 18u);
  }
}

void string_view_slice_utf8_constructor() {
  std::span<const char8_t> str = u8"rawr";
  std::u8string owned = copy_of(str);
  std::u8string_view sv = owned;
  assert_eq(sv.size(), 5u);
  assert_true(std::ranges::equal(sv, str));
}

void string_view_slice_utf16_constructor() {
  {
    std::span<const char16_t> str = u"rawr";
    std::u16string owned = copy_of(str);
    std::u16string_view sv = owned;
    assert_eq(sv.size(), 5u);
    assert_true(std::ranges::equal(sv, str));
  }
  {
    const char16_t str[] = {(char16_t)0xd801, (char16_t)0xdc37};
    std::span<const char16_t> s = str;
    std::u16string owned = copy_of(s);
    std::u16string_view sv = owned;
    assert_eq(sv.size(), 2u);
    assert_true(std::ranges::equal(sv, s));
  }
  for (char32_t i = 0; i <= 0x10ffff; ++i) {
    if (i >= 0xd800 && i <= 0xdfff) continue;
    std::array<char16_t, 2> buf = {};
    auto str = to_utf16(buf, i);
    assert_true(str.size() > 0);
    std::u16string owned = copy_of(str);
    std::u16string_view sv = owned;
    assert_true(sv.size() > 0u);
    assert_true(std::ranges::equal(sv, str));
  }
}

void string_view_slice_utf32_constructor() {
  for (char32_t i = 0; i <= 0x10ffff; ++i) {
    if (i >= 0xd800 && i <= 0xdfff) continue;
    const std::array<char32_t, 1> str = {i};
    std::span<const char32_t> s = str;
    std::u32string owned = copy_of(s);
    std::u32string_view sv = owned;
    assert_true(sv.size() > 0u);
    assert_true(std::ranges::equal(sv, s));
  }
}

void string_view_slice_wstring_constructor() {
  std::span<const wchar_t> str = L"rawr";
  std::wstring owned = copy_of(str);
  std::wstring_view sv = owned;
  assert_eq(sv.size(), 5u);
  assert_true(std::ranges::equal(sv, str));
}

void string_view_compare() {
  {
    std::string_view str = "\xC2\xA3";
    std::string_view sv1 = str;
    std::string_view sv2 = str;
    assert_true(sv1 == sv2);
    assert_true(!(sv1 != sv2));
  }
  {
    std::string_view sv1 = "\xC2\xA3";
    std::string_view sv2 = "rawr";
    assert_true(sv1 != sv2);
    assert_true(!(sv1 == sv2));
  }
}

void string_view_slice() {
  std::string_view sv = "\xC2\xA3";
  std::span<const char> s = sv;
  assert_eq(s.size(), sv.size());
  assert_true(std::ranges::equal(s, sv));
}

void literal_test() {
  using namespace std::literals::string_view_literals;
  {
    std::string_view sv = "hello, world!"sv;
    assert_true(sv == std::string_view("hello, world!"));
  }
  {
    std::u8string_view sv = u8"hello, world!"sv;
    assert_true(sv == std::u8string_view(u8"hello, world!"));
  }
  {
    std::u16string_view sv = u"hello, world!"sv;
    assert_true(sv == std::u16string_view(u"hello, world!"));
  }
  {
    std::u32string_view sv = U"hello, world!"sv;
    assert_true(sv == std::u32string_view(U"hello, world!"));
  }
  {
    std::wstring_view sv = L"hello, world!"sv;
    assert_true(sv == std::wstring_view(L"hello, world!"));
  }
}

int main() {
  string_view_constructor();
  string_view_slice_ordinary_utf8_constructor();
  string_view_slice_utf8_constructor();
  string_view_slice_utf16_constructor();
  string_view_slice_utf32_constructor();
  string_view_slice_wstring_constructor();
  string_view_compare();
  string_view_slice();
  literal_test();
}
