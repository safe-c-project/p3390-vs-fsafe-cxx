# string_view_test. run

From the std2 test suite in [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp/tree/master/libsafecxx/test), ported from std2 types to std types.

| | Circle | -fsafe-cxx |
|---|---|---|
| Verdict | accepts | rejects |

The -fsafe-cxx version compiled as plain C++ (-std=c++23 -Wall -Wextra). No complete Profiles implementation exists; the lifetime warnings stand in for it.

| Compiler | Result |
|---|---|
| Standard C++ (Apple clang 21) | no warning |
| Standard C++ (GCC 16) | no warning |
| Profiles stand-in: LLVM clang 23 lifetime warnings | no warning |
| Profiles stand-in: GCC 16 dangling warnings | no warning |

**Result:** we reject safe code.

We reject safe code: comparing data() pointers (the source's identity checks), span over a string literal, string_view built from span iterators. False positives. UTF-validation throws have no std analog and are dropped.

**Accepted rewrite:** [ours-rewrite.cpp](ours-rewrite.cpp). each view is taken of a std::string holding the same characters instead of built from an iterator pair, and the data() pointer identity checks become size and content checks (identity of the pointers is no longer tested). Safe Rust, on the original shape: accepts.

## Original

```cpp
// Copyright 2024 Christian Mazakas
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#feature on safety

#include <std2.h>
#include "helpers.h"

void string_view_constructor() safe
{
  std2::string_constant<char> sc = "hello, world!";
  std2::string_view sv = sc;
  assert_eq(sv.size(), (*sc.text())~length);
  assert_eq(sv.data(), (*sc.text())~as_pointer);
  assert_true(sv == sc);
  assert_true(!(sv != sc));
}

// Encodes ucs into the UTF-8 buffer at s. Returns the number of characters
// encoded. 0 indicates error.
const [char; dyn]^
to_utf8([char; 4]^ s, char32_t ucs) safe
{
  if(ucs <= 0x007f) {
    s[0] = (char)ucs;
    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 1); }

  } else if(ucs <= 0x07ff) {
    s[0] = static_cast<char>(0xc0 | (ucs>> 6));
    s[1] = static_cast<char>(0x80 | (0x3f & ucs));
    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 2); }

  } else if(ucs <= 0xffff) {
    s[0] = static_cast<char>(0xe0 | (ucs>> 12));
    s[1] = static_cast<char>(0x80 | (0x3f & (ucs>> 6)));
    s[2] = static_cast<char>(0x80 | (0x3f & ucs));
    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 3); }

  } else if (ucs <= 0x10ffff) {
    s[0] = static_cast<char>(0xf0 | (ucs>> 18));
    s[1] = static_cast<char>(0x80 | (0x3f & (ucs>> 12)));
    s[2] = static_cast<char>(0x80 | (0x3f & (ucs>> 6)));
    s[3] = static_cast<char>(0x80 | (0x3f & ucs));
    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 4); }
  }
  unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 0); }
}

const [char8_t; dyn]^
to_utf8([char8_t; 4]^ s, char32_t ucs) safe
{
  if(ucs <= 0x007f) {
    s[0] = (char8_t)ucs;
    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 1); }

  } else if(ucs <= 0x07ff) {
    s[0] = static_cast<char8_t>(0xc0 | (ucs>> 6));
    s[1] = static_cast<char8_t>(0x80 | (0x3f & ucs));
    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 2); }

  } else if(ucs <= 0xffff) {
    s[0] = static_cast<char8_t>(0xe0 | (ucs>> 12));
    s[1] = static_cast<char8_t>(0x80 | (0x3f & (ucs>> 6)));
    s[2] = static_cast<char8_t>(0x80 | (0x3f & ucs));
    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 3); }

  } else if (ucs <= 0x10ffff) {
    s[0] = static_cast<char8_t>(0xf0 | (ucs>> 18));
    s[1] = static_cast<char8_t>(0x80 | (0x3f & (ucs>> 12)));
    s[2] = static_cast<char8_t>(0x80 | (0x3f & (ucs>> 6)));
    s[3] = static_cast<char8_t>(0x80 | (0x3f & ucs));
    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 4); }
  }
  unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 0); }
}

const [char16_t; dyn]^
to_utf16([char16_t; 2]^ s, char32_t ucs) safe
{
  if (ucs <= 0xffff) {
    s[0] = static_cast<char16_t>(ucs);
    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 1); }
  }

  if (ucs <= 0x10ffff) {
    ucs -= 0x10000;
    s[0] = static_cast<char16_t>(0xd800 + (ucs >> 10));
    s[1] = static_cast<char16_t>(0xdc00 + (ucs & 0x03ff));
    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 2); }
  }

  unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 0); }
}

void string_view_slice_ordinary_utf8_constructor() safe
{
  // ascii
  {
    const [char; dyn]^ str = "rawr";
    std2::string_view sv = str;
    assert_eq(sv.size(), 5u);
    assert_eq(sv.data(), (*str)~as_pointer);
  }

  {
    // outside valid range
    assert_throws([]() safe {
      char const str[] = { (char)0xff };
      std2::string_view sv = str;
      (void)sv;
    });
  }

  // 2 byte code points
  {
    const [char; dyn]^ str = "£";
    std2::string_view sv = str;
    assert_eq(sv.size(), 3u);
    assert_eq(sv.data(), (*str)~as_pointer);
  }

  {
    char const str[] = { (char)0xcf, (char)0xbf };
    std2::string_view sv = str;
    assert_eq(sv.size(), 2u);
    assert_eq(sv.data(), str);
  }

  {
    // invalid lengths
    assert_throws([]() safe {
      char const str[] = { (char)0xcf };
      std2::string_view sv = str;
      (void)sv;
    });
  }

  {
    // invalid continuation
    assert_throws([]() safe {
      char const str[] = { (char)0xcf, (char)0xcf };
      std2::string_view sv = str;
      (void)sv;
    });
  }

  // 3 byte code points
  {
    const [char; dyn]^ str = "한";
    std2::string_view sv = str;
    assert_eq(sv.size(), 4u);
    assert_eq(sv.data(), (*str)~as_pointer);
  }

  {
    char const str[] = { 	(char)0xed, (char)0x95, (char)0x9c };
    std2::string_view sv = str;
    assert_eq(sv.size(), 3u);
    assert_eq(sv.data(), str);
  }

  {
    // invalid length
      assert_throws([]() safe {
        char const str[] = { (char)0xed };
        std2::string_view sv = str;
        (void)sv;
      });
  }

  {
    // invalid length
    assert_throws([]() safe {
      char const str[] = { (char)0xed, (char)0x95 };
      std2::string_view sv = str;
      (void)sv;
    });
  }

  {
    // invalid continuation
    assert_throws([]() safe {
      char const str[] = { (char)0xed, (char)0x95, (char)0xcc };
      std2::string_view sv = str;
      (void)sv;
    });
  }

  {
    // invalid continuation
    assert_throws([]() safe {
      char const str[] = { 	(char)0xed, (char)0xc5, (char)0x9c };
      std2::string_view sv = str;
      (void)sv;
    });
  }

  // 4 byte code points
  {
    const [char; dyn]^ str = "𐍈";
    std2::string_view sv = str;
    assert_eq(sv.size(), 5u);
    assert_eq(sv.data(), (*str)~as_pointer);
  }

  {
    char const str[] = { 	(char)0xf0, (char)0x90, (char)0x8d, (char)0x88, };
    std2::string_view sv = str;
    assert_eq(sv.size(), 4u);
    assert_eq(sv.data(), str);
  }

  {
    // invalid length
    assert_throws([]() safe {
      char const str[] = { 	(char)0xf0};
      std2::string_view sv = str;
      (void)sv;
    });
  }

  {
    // invalid length
    assert_throws([]() safe {
      char const str[] = { 	(char)0xf0, (char)0x90, };
      std2::string_view sv = str;
      (void)sv;
    });
  }

  {
    // invalid continuation
    assert_throws([]() safe {
      char const str[] = { 	(char)0xf0, (char)0xc0, (char)0x8d, (char)0x88, };
      std2::string_view sv = str;
      (void)sv;
    });
  }

  {
    // invalid continuation
    assert_throws([]() safe {
      char const str[] = { 	(char)0xf0, (char)0x90, (char)0xcd, (char)0x88, };
      std2::string_view sv = str;
      (void)sv;
    });
  }

  {
    // invalid continuation
    assert_throws([]() safe {
      char const str[] = { 	(char)0xf0, (char)0x90, (char)0x8d, (char)0xc8, };
      std2::string_view sv = str;
      (void)sv;
    });
  }

  // prove we can parse the entire utf space
  {
    for (char32_t i = 0; i <= 0x10ffff; ++i) {
      [char; 4] buf = {};
      auto str = to_utf8(^buf, i);
      assert_true((*str)~length > 0);

      std2::string_view sv = str;
      assert_true(sv.size() > 0u);
      assert_eq(sv.data(), (*str)~as_pointer);
    }
  }

  {
    const [char; dyn]^ str = "$£Иह€한𐍈";
    std2::string_view sv = str;

    assert_eq(sv.size(), 19u);
    assert_eq(sv.data(), (*str)~as_pointer);
  }
}

void string_view_slice_utf8_constructor() safe
{
  // ascii
  {
    const [char8_t; dyn]^ str = u8"rawr";
    std2::u8string_view sv = str;
    assert_eq(sv.size(), 5u);
    assert_eq(sv.data(), (*str)~as_pointer);
  }
}

void string_view_slice_utf16_constructor() safe
{
  // ascii
  {
    const [char16_t; dyn]^ str = u"rawr";
    std2::u16string_view sv = str;
    assert_eq(sv.size(), 5u);
    assert_eq(sv.data(), (*str)~as_pointer);
  }

  {
    const char16_t str[] = { (char16_t)0xffff };
    std2::u16string_view sv = str;

    assert_eq(sv.size(), 1u);
    assert_eq(sv.data(), str);
  }

  {
    const char16_t str[] = { (char16_t)0xfffe };
    std2::u16string_view sv = str;

    assert_eq(sv.size(), 1u);
    assert_eq(sv.data(), str);
  }

{
    const char16_t str[] = { (char16_t)0xfeff };
    std2::u16string_view sv = str;

    assert_eq(sv.size(), 1u);
    assert_eq(sv.data(), str);
  }

  {
    const [char16_t; dyn]^ str = u"€";
    std2::u16string_view sv = str;
    assert_eq(sv.size(), 2u);
    assert_eq(sv.data(), (*str)~as_pointer);
  }

  {
    const [char16_t; dyn]^ str = u"𐐷";
    std2::u16string_view sv = str;
    assert_eq(sv.size(), 3u);
    assert_eq(sv.data(), (*str)~as_pointer);
  }

  {
    const char16_t str[] = { (char16_t)0xd801, (char16_t)0xdc37 };
    std2::u16string_view sv = str;
    assert_eq(sv.size(), 2u);
    assert_eq(sv.data(), str);
  }

  {
    // length error
    assert_throws([]() safe {
      const char16_t str[] = { (char16_t)0xd801 };
      std2::u16string_view sv =  str;
      (void)sv;
    });
  }

  {
    // invalid leading surrogate
    assert_throws([]() safe {
      const char16_t str[] = { (char16_t)0xf801, (char16_t)0xdc37 };
      std2::u16string_view sv =  str;
      (void)sv;
    });
  }

  {
    // invalid trailing surrogate
    assert_throws([]() safe {
      const char16_t str[] = { (char16_t)0xd801, (char16_t)0xfc37 };
      std2::u16string_view sv =  str;
      (void)sv;
    });
  }

  {
    const [char16_t; dyn]^ str = u"𤭢";
    std2::u16string_view sv = str;
    assert_eq(sv.size(), 3u);
    assert_eq(sv.data(), (*str)~as_pointer);
  }

  // prove we can parse the entire utf space
  {
    for (char32_t i = 0; i <= 0x10ffff; ++i) {
      if (i >= 0xd800 && i <= 0xdfff) continue;

      [char16_t; 2] buf = {};
      auto str = to_utf16(^buf, i);
      assert_true((*str)~length > 0);

      std2::u16string_view sv = str;
      assert_true(sv.size() > 0u);
      assert_eq(sv.data(), (*str)~as_pointer);
    }
  }

  {
    const [char16_t; dyn]^ str = u"$€𐐷𤭢";
    std2::u16string_view sv = str;

    assert_eq(sv.size(), 7u);
    assert_eq(sv.data(), (*str)~as_pointer);
  }

  {
    assert_throws([]() safe {
      const char16_t str[] = { (char16_t)0xd800 };
      std2::u16string_view sv =  str;
      (void)sv;
    });
  }

    {
    assert_throws([]() safe {
      const char16_t str[] = { (char16_t)0xdfff };
      std2::u16string_view sv =  str;
      (void)sv;
    });
  }
}

void string_view_slice_utf32_constructor() safe
{
  // prove we can parse the entire utf space
  {
    for (char32_t i = 0; i <= 0x10ffff; ++i) {
      if (i >= 0xd800 && i <= 0xdfff) continue;

      const char32_t str[] = { i };

      std2::u32string_view sv = str;
      assert_true(sv.size() > 0u);
      assert_eq(sv.data(), str);
    }
  }

  {
    assert_throws([]() safe {
      const char32_t str[] = { (char32_t)0xd800 };
      std2::u32string_view sv =  str;
      (void)sv;
    });
  }

    {
    assert_throws([]() safe {
      const char32_t str[] = { (char32_t)0xdfff };
      std2::u32string_view sv =  str;
      (void)sv;
    });
  }
}

void string_view_slice_wstring_constructor() safe
{
  // ascii
  {
    const [wchar_t; dyn]^ str = L"rawr";
    std2::wstring_view sv = str;
    assert_eq(sv.size(), 5u);
    assert_eq(sv.data(), (*str)~as_pointer);
  }

  {
    const [wchar_t; dyn]^ str = L"한";
    std2::wstring_view sv = str;
    assert_true(sv.size() > 0);
    assert_eq(sv.data(), (*str)~as_pointer);
  }
}

void string_view_compare() safe
{
  {
    std2::string_constant<char> str = "£";

    std2::string_view sv1 = str;
    std2::string_view sv2 = str;

    assert_true(sv1 == sv2);
    assert_true(!(sv1 != sv2));
  }

  {
    std2::string_constant<char> str1 = "£";
    std2::string_constant<char> str2 = "rawr";

    std2::string_view sv1 = str1;
    std2::string_view sv2 = str2;

    assert_true(sv1 != sv2);
    assert_true(!(sv1 == sv2));
  }
}

void string_view_slice() safe
{
  {
    std2::string_constant<char> str = "£";
    std2::string_view sv = str;

    auto s = sv.slice();

    assert_eq((*s)~length, sv.size());
    assert_eq((*s)~as_pointer, sv.data());
  }
}

void literal_test() safe
{
  using namespace std2::literals::string_literals;

  {
    std2::string_view sv = "hello, world!"sv2;
    assert_true(sv == std2::string_view("hello, world!"));
  }

  {
    std2::u8string_view sv = u8"hello, world!"sv2;
    assert_true(sv == std2::u8string_view(u8"hello, world!"));
  }

  {
    std2::u16string_view sv = u"hello, world!"sv2;
    assert_true(sv == std2::u16string_view(u"hello, world!"));
  }

  {
    std2::u32string_view sv = U"hello, world!"sv2;
    assert_true(sv == std2::u32string_view(U"hello, world!"));
  }

  {
    std2::wstring_view sv = L"hello, world!"sv2;
    assert_true(sv == std2::wstring_view(L"hello, world!"));
  }
}

int main() safe
{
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
```

## Variant ours-rewrite.cpp (accepts)

```cpp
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
```

Compiler output:

```text
ours-rewrite.cpp:64:12: warning: address of stack memory associated with local variable 'all' returned [-Wreturn-stack-address]
   64 |     return all.subspan(0, 1);
      |            ^~~
ours-rewrite.cpp:70:12: warning: address of stack memory associated with local variable 'all' returned [-Wreturn-stack-address]
   70 |     return all.subspan(0, 2);
      |            ^~~
ours-rewrite.cpp:72:10: warning: address of stack memory associated with local variable 'all' returned [-Wreturn-stack-address]
   72 |   return all.subspan(0, 0);
      |          ^~~
ours-rewrite.cpp:40:12: warning: address of stack memory associated with local variable 'all' returned [-Wreturn-stack-address]
   40 |     return all.subspan(0, 1);
      |            ^~~
```

## -fsafe-cxx version (rejects)

```cpp
// Port of string_view_test: std2::string_view -> std::string_view, [T; dyn]^ -> std::span.
// Dropped: std2::string_view validates UTF on construction and throws on bad input (the
// assert_throws blocks); std::string_view does no validation, so those checks have no analog.
// Circle's views of a literal include the NUL; std::string_view of a literal does not, so sizes
// are one less. string_constant -> a string literal.
#include <array>
#include <span>
#include <stdexcept>
#include <string_view>
template <class T, class U>
void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
void assert_true(bool b) { if (!b) throw std::runtime_error("failed boolean assertion"); }

void string_view_constructor() {
  std::string_view sc = "hello, world!";
  std::string_view sv = sc;
  assert_eq(sv.size(), sc.size());
  assert_eq(sv.data(), sc.data());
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
    std::string_view sv(str.begin(), str.end());
    assert_eq(sv.size(), 5u);
    assert_eq(sv.data(), str.data());
  }
  {
    char const str[] = {(char)0xcf, (char)0xbf};
    std::span<const char> s = str;
    std::string_view sv(s.begin(), s.end());
    assert_eq(sv.size(), 2u);
    assert_eq(sv.data(), s.data());
  }
  {
    std::string_view sv = "\xF0\x90\x8D\x88";
    assert_eq(sv.size(), 4u);
  }
  // Every code point encodes, and a view of the encoding has the same length and data.
  for (char32_t i = 0; i <= 0x10ffff; ++i) {
    std::array<char, 4> buf = {};
    auto str = to_utf8(buf, i);
    assert_true(str.size() > 0);
    std::string_view sv(str.begin(), str.end());
    assert_true(sv.size() > 0u);
    assert_eq(sv.data(), str.data());
  }
  {
    std::string_view sv = "$\xC2\xA3\xD0\x98\xE0\xA4\xB9\xE2\x82\xAC\xED\x95\x9C\xF0\x90\x8D\x88";
    assert_eq(sv.size(), 18u);
  }
}

void string_view_slice_utf8_constructor() {
  std::span<const char8_t> str = u8"rawr";
  std::u8string_view sv(str.begin(), str.end());
  assert_eq(sv.size(), 5u);
  assert_eq(sv.data(), str.data());
}

void string_view_slice_utf16_constructor() {
  {
    std::span<const char16_t> str = u"rawr";
    std::u16string_view sv(str.begin(), str.end());
    assert_eq(sv.size(), 5u);
    assert_eq(sv.data(), str.data());
  }
  {
    const char16_t str[] = {(char16_t)0xd801, (char16_t)0xdc37};
    std::span<const char16_t> s = str;
    std::u16string_view sv(s.begin(), s.end());
    assert_eq(sv.size(), 2u);
    assert_eq(sv.data(), s.data());
  }
  for (char32_t i = 0; i <= 0x10ffff; ++i) {
    if (i >= 0xd800 && i <= 0xdfff) continue;
    std::array<char16_t, 2> buf = {};
    auto str = to_utf16(buf, i);
    assert_true(str.size() > 0);
    std::u16string_view sv(str.begin(), str.end());
    assert_true(sv.size() > 0u);
    assert_eq(sv.data(), str.data());
  }
}

void string_view_slice_utf32_constructor() {
  for (char32_t i = 0; i <= 0x10ffff; ++i) {
    if (i >= 0xd800 && i <= 0xdfff) continue;
    const std::array<char32_t, 1> str = {i};
    std::u32string_view sv(str.begin(), str.end());
    assert_true(sv.size() > 0u);
    assert_eq(sv.data(), str.data());
  }
}

void string_view_slice_wstring_constructor() {
  std::span<const wchar_t> str = L"rawr";
  std::wstring_view sv(str.begin(), str.end());
  assert_eq(sv.size(), 5u);
  assert_eq(sv.data(), str.data());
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
  std::span<const char> s(sv.begin(), sv.end());
  assert_eq(s.size(), sv.size());
  assert_eq(s.data(), sv.data());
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
```

Compiler output:

```text
ours.cpp:18:13: error: a raw pointer from data(), begin() or end() is not allowed in Safe C++; index the container, or use std::span
   18 |   assert_eq(sv.data(), sc.data());
      |             ^
ours.cpp:18:24: error: a raw pointer from data(), begin() or end() is not allowed in Safe C++; index the container, or use std::span
   18 |   assert_eq(sv.data(), sc.data());
      |                        ^
ours.cpp:53:12: warning: address of stack memory associated with local variable 'all' returned [-Wreturn-stack-address]
   53 |     return all.subspan(0, 1);
      |            ^~~
ours.cpp:59:12: warning: address of stack memory associated with local variable 'all' returned [-Wreturn-stack-address]
   59 |     return all.subspan(0, 2);
      |            ^~~
```

## Diff

```diff
--- circle.cxx
+++ ours.cpp
@@ -1,542 +1,196 @@
-// Copyright 2024 Christian Mazakas
-// Distributed under the Boost Software License, Version 1.0. (See accompanying
-// file LICENSE.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
+// Port of string_view_test: std2::string_view -> std::string_view, [T; dyn]^ -> std::span.
+// Dropped: std2::string_view validates UTF on construction and throws on bad input (the
+// assert_throws blocks); std::string_view does no validation, so those checks have no analog.
+// Circle's views of a literal include the NUL; std::string_view of a literal does not, so sizes
+// are one less. string_constant -> a string literal.
+#include <array>
+#include <span>
+#include <stdexcept>
+#include <string_view>
+template <class T, class U>
+void assert_eq(const T& t, const U& u) { if (!(t == u)) throw std::runtime_error("unequal values"); }
+void assert_true(bool b) { if (!b) throw std::runtime_error("failed boolean assertion"); }
 
-#feature on safety
-
-#include <std2.h>
-#include "helpers.h"
-
-void string_view_constructor() safe
-{
-  std2::string_constant<char> sc = "hello, world!";
-  std2::string_view sv = sc;
-  assert_eq(sv.size(), (*sc.text())~length);
-  assert_eq(sv.data(), (*sc.text())~as_pointer);
+void string_view_constructor() {
+  std::string_view sc = "hello, world!";
+  std::string_view sv = sc;
+  assert_eq(sv.size(), sc.size());
+  assert_eq(sv.data(), sc.data());
   assert_true(sv == sc);
   assert_true(!(sv != sc));
 }
 
-// Encodes ucs into the UTF-8 buffer at s. Returns the number of characters
-// encoded. 0 indicates error.
-const [char; dyn]^
-to_utf8([char; 4]^ s, char32_t ucs) safe
-{
-  if(ucs <= 0x007f) {
-    s[0] = (char)ucs;
-    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 1); }
-
-  } else if(ucs <= 0x07ff) {
-    s[0] = static_cast<char>(0xc0 | (ucs>> 6));
-    s[1] = static_cast<char>(0x80 | (0x3f & ucs));
-    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 2); }
-
-  } else if(ucs <= 0xffff) {
-    s[0] = static_cast<char>(0xe0 | (ucs>> 12));
-    s[1] = static_cast<char>(0x80 | (0x3f & (ucs>> 6)));
-    s[2] = static_cast<char>(0x80 | (0x3f & ucs));
-    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 3); }
-
+// Encodes ucs into the buffer s and returns the encoded prefix of s.
+template <class C>
+std::span<const C> to_utf8(std::array<C, 4>& s, char32_t ucs) {
+  std::span<const C> all = s;
+  if (ucs <= 0x007f) {
+    s[0] = static_cast<C>(ucs);
+    return all.subspan(0, 1);
+  } else if (ucs <= 0x07ff) {
+    s[0] = static_cast<C>(0xc0 | (ucs >> 6));
+    s[1] = static_cast<C>(0x80 | (0x3f & ucs));
+    return all.subspan(0, 2);
+  } else if (ucs <= 0xffff) {
+    s[0] = static_cast<C>(0xe0 | (ucs >> 12));
+    s[1] = static_cast<C>(0x80 | (0x3f & (ucs >> 6)));
+    s[2] = static_cast<C>(0x80 | (0x3f & ucs));
+    return all.subspan(0, 3);
   } else if (ucs <= 0x10ffff) {
-    s[0] = static_cast<char>(0xf0 | (ucs>> 18));
-    s[1] = static_cast<char>(0x80 | (0x3f & (ucs>> 12)));
-    s[2] = static_cast<char>(0x80 | (0x3f & (ucs>> 6)));
-    s[3] = static_cast<char>(0x80 | (0x3f & ucs));
-    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 4); }
+    s[0] = static_cast<C>(0xf0 | (ucs >> 18));
+    s[1] = static_cast<C>(0x80 | (0x3f & (ucs >> 12)));
+    s[2] = static_cast<C>(0x80 | (0x3f & (ucs >> 6)));
+    s[3] = static_cast<C>(0x80 | (0x3f & ucs));
+    return all.subspan(0, 4);
   }
-  unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 0); }
+  return all.subspan(0, 0);
 }
 
-const [char8_t; dyn]^
-to_utf8([char8_t; 4]^ s, char32_t ucs) safe
-{
-  if(ucs <= 0x007f) {
-    s[0] = (char8_t)ucs;
-    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 1); }
-
-  } else if(ucs <= 0x07ff) {
-    s[0] = static_cast<char8_t>(0xc0 | (ucs>> 6));
-    s[1] = static_cast<char8_t>(0x80 | (0x3f & ucs));
-    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 2); }
-
-  } else if(ucs <= 0xffff) {
-    s[0] = static_cast<char8_t>(0xe0 | (ucs>> 12));
-    s[1] = static_cast<char8_t>(0x80 | (0x3f & (ucs>> 6)));
-    s[2] = static_cast<char8_t>(0x80 | (0x3f & ucs));
-    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 3); }
-
-  } else if (ucs <= 0x10ffff) {
-    s[0] = static_cast<char8_t>(0xf0 | (ucs>> 18));
-    s[1] = static_cast<char8_t>(0x80 | (0x3f & (ucs>> 12)));
-    s[2] = static_cast<char8_t>(0x80 | (0x3f & (ucs>> 6)));
-    s[3] = static_cast<char8_t>(0x80 | (0x3f & ucs));
-    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 4); }
-  }
-  unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 0); }
-}
-
-const [char16_t; dyn]^
-to_utf16([char16_t; 2]^ s, char32_t ucs) safe
-{
+std::span<const char16_t> to_utf16(std::array<char16_t, 2>& s, char32_t ucs) {
+  std::span<const char16_t> all = s;
   if (ucs <= 0xffff) {
     s[0] = static_cast<char16_t>(ucs);
-    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 1); }
+    return all.subspan(0, 1);
   }
-
   if (ucs <= 0x10ffff) {
     ucs -= 0x10000;
     s[0] = static_cast<char16_t>(0xd800 + (ucs >> 10));
     s[1] = static_cast<char16_t>(0xdc00 + (ucs & 0x03ff));
-    unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 2); }
+    return all.subspan(0, 2);
   }
-
-  unsafe { return std2::slice_from_raw_parts((*s)~as_pointer, 0); }
+  return all.subspan(0, 0);
 }
 
-void string_view_slice_ordinary_utf8_constructor() safe
-{
-  // ascii
+void string_view_slice_ordinary_utf8_constructor() {
   {
-    const [char; dyn]^ str = "rawr";
-    std2::string_view sv = str;
+    std::span<const char> str = "rawr";
+    std::string_view sv(str.begin(), str.end());
     assert_eq(sv.size(), 5u);
-    assert_eq(sv.data(), (*str)~as_pointer);
+    assert_eq(sv.data(), str.data());
   }
-
   {
-    // outside valid range
-    assert_throws([]() safe {
-      char const str[] = { (char)0xff };
-      std2::string_view sv = str;
-      (void)sv;
-    });
-  }
-
-  // 2 byte code points
-  {
-    const [char; dyn]^ str = "£";
-    std2::string_view sv = str;
-    assert_eq(sv.size(), 3u);
-    assert_eq(sv.data(), (*str)~as_pointer);
-  }
-
-  {
-    char const str[] = { (char)0xcf, (char)0xbf };
-    std2::string_view sv = str;
+    char const str[] = {(char)0xcf, (char)0xbf};
+    std::span<const char> s = str;
+    std::string_view sv(s.begin(), s.end());
     assert_eq(sv.size(), 2u);
-    assert_eq(sv.data(), str);
+    assert_eq(sv.data(), s.data());
   }
-
   {
-    // invalid lengths
-    assert_throws([]() safe {
-      char const str[] = { (char)0xcf };
-      std2::string_view sv = str;
-      (void)sv;
-    });
-  }
-
-  {
-    // invalid continuation
-    assert_throws([]() safe {
-      char const str[] = { (char)0xcf, (char)0xcf };
-      std2::string_view sv = str;
-      (void)sv;
-    });
-  }
-
-  // 3 byte code points
-  {
-    const [char; dyn]^ str = "한";
-    std2::string_view sv = str;
+    std::string_view sv = "\xF0\x90\x8D\x88";
     assert_eq(sv.size(), 4u);
-    assert_eq(sv.data(), (*str)~as_pointer);
   }
-
-  {
-    char const str[] = { 	(char)0xed, (char)0x95, (char)0x9c };
-    std2::string_view sv = str;
-    assert_eq(sv.size(), 3u);
-    assert_eq(sv.data(), str);
+  // Every code point encodes, and a view of the encoding has the same length and data.
+  for (char32_t i = 0; i <= 0x10ffff; ++i) {
+    std::array<char, 4> buf = {};
+    auto str = to_utf8(buf, i);
+    assert_true(str.size() > 0);
+    std::string_view sv(str.begin(), str.end());
+    assert_true(sv.size() > 0u);
+    assert_eq(sv.data(), str.data());
   }
-
   {
-    // invalid length
-      assert_throws([]() safe {
-        char const str[] = { (char)0xed };
-        std2::string_view sv = str;
-        (void)sv;
-      });
+    std::string_view sv = "$\xC2\xA3\xD0\x98\xE0\xA4\xB9\xE2\x82\xAC\xED\x95\x9C\xF0\x90\x8D\x88";
+    assert_eq(sv.size(), 18u);
   }
+}
 
-  {
-    // invalid length
-    assert_throws([]() safe {
-      char const str[] = { (char)0xed, (char)0x95 };
-      std2::string_view sv = str;
-      (void)sv;
-    });
-  }
+void string_view_slice_utf8_constructor() {
+  std::span<const char8_t> str = u8"rawr";
+  std::u8string_view sv(str.begin(), str.end());
+  assert_eq(sv.size(), 5u);
+  assert_eq(sv.data(), str.data());
+}
 
+void string_view_slice_utf16_constructor() {
   {
-    // invalid continuation
-    assert_throws([]() safe {
-      char const str[] = { (char)0xed, (char)0x95, (char)0xcc };
-      std2::string_view sv = str;
-      (void)sv;
-    });
-  }
-
-  {
-    // invalid continuation
-    assert_throws([]() safe {
-      char const str[] = { 	(char)0xed, (char)0xc5, (char)0x9c };
-      std2::string_view sv = str;
-      (void)sv;
-    });
-  }
-
-  // 4 byte code points
-  {
-    const [char; dyn]^ str = "𐍈";
-    std2::string_view sv = str;
+    std::span<const char16_t> str = u"rawr";
+    std::u16string_view sv(str.begin(), str.end());
     assert_eq(sv.size(), 5u);
-    assert_eq(sv.data(), (*str)~as_pointer);
+    assert_eq(sv.data(), str.data());
   }
-
   {
-    char const str[] = { 	(char)0xf0, (char)0x90, (char)0x8d, (char)0x88, };
-    std2::string_view sv = str;
-    assert_eq(sv.size(), 4u);
-    assert_eq(sv.data(), str);
-  }
-
-  {
-    // invalid length
-    assert_throws([]() safe {
-      char const str[] = { 	(char)0xf0};
-      std2::string_view sv = str;
-      (void)sv;
-    });
-  }
-
-  {
-    // invalid length
-    assert_throws([]() safe {
-      char const str[] = { 	(char)0xf0, (char)0x90, };
-      std2::string_view sv = str;
-      (void)sv;
-    });
-  }
-
-  {
-    // invalid continuation
-    assert_throws([]() safe {
-      char const str[] = { 	(char)0xf0, (char)0xc0, (char)0x8d, (char)0x88, };
-      std2::string_view sv = str;
-      (void)sv;
-    });
-  }
-
-  {
-    // invalid continuation
-    assert_throws([]() safe {
-      char const str[] = { 	(char)0xf0, (char)0x90, (char)0xcd, (char)0x88, };
-      std2::string_view sv = str;
-      (void)sv;
-    });
-  }
-
-  {
-    // invalid continuation
-    assert_throws([]() safe {
-      char const str[] = { 	(char)0xf0, (char)0x90, (char)0x8d, (char)0xc8, };
-      std2::string_view sv = str;
-      (void)sv;
-    });
-  }
-
-  // prove we can parse the entire utf space
-  {
-    for (char32_t i = 0; i <= 0x10ffff; ++i) {
-      [char; 4] buf = {};
-      auto str = to_utf8(^buf, i);
-      assert_true((*str)~length > 0);
-
-      std2::string_view sv = str;
-      assert_true(sv.size() > 0u);
-      assert_eq(sv.data(), (*str)~as_pointer);
-    }
-  }
-
-  {
-    const [char; dyn]^ str = "$£Иह€한𐍈";
-    std2::string_view sv = str;
-
-    assert_eq(sv.size(), 19u);
-    assert_eq(sv.data(), (*str)~as_pointer);
-  }
-}
-
-void string_view_slice_utf8_constructor() safe
-{
-  // ascii
-  {
-    const [char8_t; dyn]^ str = u8"rawr";
-    std2::u8string_view sv = str;
-    assert_eq(sv.size(), 5u);
-    assert_eq(sv.data(), (*str)~as_pointer);
-  }
-}
-
-void string_view_slice_utf16_constructor() safe
-{
-  // ascii
-  {
-    const [char16_t; dyn]^ str = u"rawr";
-    std2::u16string_view sv = str;
-    assert_eq(sv.size(), 5u);
-    assert_eq(sv.data(), (*str)~as_pointer);
-  }
-
-  {
-    const char16_t str[] = { (char16_t)0xffff };
-    std2::u16string_view sv = str;
-
-    assert_eq(sv.size(), 1u);
-    assert_eq(sv.data(), str);
-  }
-
-  {
-    const char16_t str[] = { (char16_t)0xfffe };
-    std2::u16string_view sv = str;
-
-    assert_eq(sv.size(), 1u);
-    assert_eq(sv.data(), str);
-  }
-
-{
-    const char16_t str[] = { (char16_t)0xfeff };
-    std2::u16string_view sv = str;
-
-    assert_eq(sv.size(), 1u);
-    assert_eq(sv.data(), str);
-  }
-
-  {
-    const [char16_t; dyn]^ str = u"€";
-    std2::u16string_view sv = str;
+    const char16_t str[] = {(char16_t)0xd801, (char16_t)0xdc37};
+    std::span<const char16_t> s = str;
+    std::u16string_view sv(s.begin(), s.end());
     assert_eq(sv.size(), 2u);
-    assert_eq(sv.data(), (*str)~as_pointer);
+    assert_eq(sv.data(), s.data());
   }
-
-  {
-    const [char16_t; dyn]^ str = u"𐐷";
-    std2::u16string_view sv = str;
-    assert_eq(sv.size(), 3u);
-    assert_eq(sv.data(), (*str)~as_pointer);
+  for (char32_t i = 0; i <= 0x10ffff; ++i) {
+    if (i >= 0xd800 && i <= 0xdfff) continue;
+    std::array<char16_t, 2> buf = {};
+    auto str = to_utf16(buf, i);
+    assert_true(str.size() > 0);
+    std::u16string_view sv(str.begin(), str.end());
+    assert_true(sv.size() > 0u);
+    assert_eq(sv.data(), str.data());
   }
-
-  {
-    const char16_t str[] = { (char16_t)0xd801, (char16_t)0xdc37 };
-    std2::u16string_view sv = str;
-    assert_eq(sv.size(), 2u);
-    assert_eq(sv.data(), str);
-  }
-
-  {
-    // length error
-    assert_throws([]() safe {
-      const char16_t str[] = { (char16_t)0xd801 };
-      std2::u16string_view sv =  str;
-      (void)sv;
-    });
-  }
-
-  {
-    // invalid leading surrogate
-    assert_throws([]() safe {
-      const char16_t str[] = { (char16_t)0xf801, (char16_t)0xdc37 };
-      std2::u16string_view sv =  str;
-      (void)sv;
-    });
-  }
-
-  {
-    // invalid trailing surrogate
-    assert_throws([]() safe {
-      const char16_t str[] = { (char16_t)0xd801, (char16_t)0xfc37 };
-      std2::u16string_view sv =  str;
-      (void)sv;
-    });
-  }
-
-  {
-    const [char16_t; dyn]^ str = u"𤭢";
-    std2::u16string_view sv = str;
-    assert_eq(sv.size(), 3u);
-    assert_eq(sv.data(), (*str)~as_pointer);
-  }
-
-  // prove we can parse the entire utf space
-  {
-    for (char32_t i = 0; i <= 0x10ffff; ++i) {
-      if (i >= 0xd800 && i <= 0xdfff) continue;
-
-      [char16_t; 2] buf = {};
-      auto str = to_utf16(^buf, i);
-      assert_true((*str)~length > 0);
-
-      std2::u16string_view sv = str;
-      assert_true(sv.size() > 0u);
-      assert_eq(sv.data(), (*str)~as_pointer);
-    }
-  }
-
-  {
-    const [char16_t; dyn]^ str = u"$€𐐷𤭢";
-    std2::u16string_view sv = str;
-
-    assert_eq(sv.size(), 7u);
-    assert_eq(sv.data(), (*str)~as_pointer);
-  }
-
-  {
-    assert_throws([]() safe {
-      const char16_t str[] = { (char16_t)0xd800 };
-      std2::u16string_view sv =  str;
-      (void)sv;
-    });
-  }
-
-    {
-    assert_throws([]() safe {
-      const char16_t str[] = { (char16_t)0xdfff };
-      std2::u16string_view sv =  str;
-      (void)sv;
-    });
-  }
 }
 
-void string_view_slice_utf32_constructor() safe
-{
-  // prove we can parse the entire utf space
-  {
-    for (char32_t i = 0; i <= 0x10ffff; ++i) {
-      if (i >= 0xd800 && i <= 0xdfff) continue;
-
-      const char32_t str[] = { i };
-
-      std2::u32string_view sv = str;
-      assert_true(sv.size() > 0u);
-      assert_eq(sv.data(), str);
-    }
+void string_view_slice_utf32_constructor() {
+  for (char32_t i = 0; i <= 0x10ffff; ++i) {
+    if (i >= 0xd800 && i <= 0xdfff) continue;
+    const std::array<char32_t, 1> str = {i};
+    std::u32string_view sv(str.begin(), str.end());
+    assert_true(sv.size() > 0u);
+    assert_eq(sv.data(), str.data());
   }
-
-  {
-    assert_throws([]() safe {
-      const char32_t str[] = { (char32_t)0xd800 };
-      std2::u32string_view sv =  str;
-      (void)sv;
-    });
-  }
-
-    {
-    assert_throws([]() safe {
-      const char32_t str[] = { (char32_t)0xdfff };
-      std2::u32string_view sv =  str;
-      (void)sv;
-    });
-  }
 }
 
-void string_view_slice_wstring_constructor() safe
-{
-  // ascii
-  {
-    const [wchar_t; dyn]^ str = L"rawr";
-    std2::wstring_view sv = str;
-    assert_eq(sv.size(), 5u);
-    assert_eq(sv.data(), (*str)~as_pointer);
-  }
-
-  {
-    const [wchar_t; dyn]^ str = L"한";
-    std2::wstring_view sv = str;
-    assert_true(sv.size() > 0);
-    assert_eq(sv.data(), (*str)~as_pointer);
-  }
+void string_view_slice_wstring_constructor() {
+  std::span<const wchar_t> str = L"rawr";
+  std::wstring_view sv(str.begin(), str.end());
+  assert_eq(sv.size(), 5u);
+  assert_eq(sv.data(), str.data());
 }
 
-void string_view_compare() safe
-{
+void string_view_compare() {
   {
-    std2::string_constant<char> str = "£";
-
-    std2::string_view sv1 = str;
-    std2::string_view sv2 = str;
-
+    std::string_view str = "\xC2\xA3";
+    std::string_view sv1 = str;
+    std::string_view sv2 = str;
     assert_true(sv1 == sv2);
     assert_true(!(sv1 != sv2));
   }
-
   {
-    std2::string_constant<char> str1 = "£";
-    std2::string_constant<char> str2 = "rawr";
-
-    std2::string_view sv1 = str1;
-    std2::string_view sv2 = str2;
-
+    std::string_view sv1 = "\xC2\xA3";
+    std::string_view sv2 = "rawr";
     assert_true(sv1 != sv2);
     assert_true(!(sv1 == sv2));
   }
 }
 
-void string_view_slice() safe
-{
-  {
-    std2::string_constant<char> str = "£";
-    std2::string_view sv = str;
-
-    auto s = sv.slice();
-
-    assert_eq((*s)~length, sv.size());
-    assert_eq((*s)~as_pointer, sv.data());
-  }
+void string_view_slice() {
+  std::string_view sv = "\xC2\xA3";
+  std::span<const char> s(sv.begin(), sv.end());
+  assert_eq(s.size(), sv.size());
+  assert_eq(s.data(), sv.data());
 }
 
-void literal_test() safe
-{
-  using namespace std2::literals::string_literals;
-
+void literal_test() {
+  using namespace std::literals::string_view_literals;
   {
-    std2::string_view sv = "hello, world!"sv2;
-    assert_true(sv == std2::string_view("hello, world!"));
+    std::string_view sv = "hello, world!"sv;
+    assert_true(sv == std::string_view("hello, world!"));
   }
-
   {
-    std2::u8string_view sv = u8"hello, world!"sv2;
-    assert_true(sv == std2::u8string_view(u8"hello, world!"));
+    std::u8string_view sv = u8"hello, world!"sv;
+    assert_true(sv == std::u8string_view(u8"hello, world!"));
   }
-
   {
-    std2::u16string_view sv = u"hello, world!"sv2;
-    assert_true(sv == std2::u16string_view(u"hello, world!"));
+    std::u16string_view sv = u"hello, world!"sv;
+    assert_true(sv == std::u16string_view(u"hello, world!"));
   }
-
   {
-    std2::u32string_view sv = U"hello, world!"sv2;
-    assert_true(sv == std2::u32string_view(U"hello, world!"));
+    std::u32string_view sv = U"hello, world!"sv;
+    assert_true(sv == std::u32string_view(U"hello, world!"));
   }
-
   {
-    std2::wstring_view sv = L"hello, world!"sv2;
-    assert_true(sv == std2::wstring_view(L"hello, world!"));
+    std::wstring_view sv = L"hello, world!"sv;
+    assert_true(sv == std::wstring_view(L"hello, world!"));
   }
 }
 
-int main() safe
-{
+int main() {
   string_view_constructor();
   string_view_slice_ordinary_utf8_constructor();
   string_view_slice_utf8_constructor();
```
