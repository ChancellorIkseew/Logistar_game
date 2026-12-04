#include "catch2/catch_amalgamated.hpp"
#include "engine/custom_stl/string.hpp"

// AI_GENRATED

namespace {
    // 30-character literal: exactly fills capacity (CAPACITY-1 == 30).
    constexpr const char* k30 = "012345678901234567890123456789"; // strlen == 30
    // 31-character literal: one over capacity -> constructor silently yields empty.
    constexpr const char* k31 = "0123456789012345678901234567890"; // strlen == 31
} // namespace

TEST_CASE("String construction", "[string][ctor]") {
    SECTION("default constructor yields an empty, null-terminated string") {
        String s;
        REQUIRE(s.size() == 0);
        REQUIRE(s.empty());
        REQUIRE_FALSE(s.full());
        REQUIRE(s.c_str()[0] == '\0');
        REQUIRE(s.data()[0] == '\0');
    }
    SECTION("from empty C-string") {
        String s("");
        REQUIRE(s.size() == 0);
        REQUIRE(s.empty());
        REQUIRE(s.c_str()[0] == '\0');
    }
    SECTION("from non-empty C-string copies bytes and null terminator") {
        String s("abc");
        REQUIRE(s.size() == 3);
        REQUIRE_FALSE(s.empty());
        REQUIRE(std::memcmp(s.c_str(), "abc", 4) == 0);
        REQUIRE(s.c_str()[s.size()] == '\0');
    }
    SECTION("from nullptr is silently empty") {
        String s(nullptr);
        REQUIRE(s.size() == 0);
        REQUIRE(s.empty());
        REQUIRE(s.c_str()[0] == '\0');
    }
    SECTION("exactly at capacity (30 chars) succeeds and is full") {
        REQUIRE(std::strlen(k30) == 30);
        String s(k30);
        REQUIRE(s.size() == 30);
        REQUIRE(s.full());
        REQUIRE_FALSE(s.empty());
        REQUIRE(std::memcmp(s.c_str(), k30, 31) == 0);
        REQUIRE(s.c_str()[30] == '\0');
    }
    SECTION("over capacity (31 chars) silently truncates to empty") {
        REQUIRE(std::strlen(k31) == 31);
        String s(k31);
        REQUIRE(s.size() == 0);
        REQUIRE(s.empty());
        REQUIRE_FALSE(s.full());
    }
    SECTION("construction fron C-string and size") {
        String s("str_some_garbage", 3);
        REQUIRE(s == "str");
        REQUIRE(s.size() == 3);
        REQUIRE_FALSE(s.empty());
        REQUIRE_FALSE(s.full());
        REQUIRE(s.c_str()[3] == '\0');
        REQUIRE(s.data()[3] == '\0');
    }
}

TEST_CASE("String accessors", "[string][accessors]") {
    REQUIRE(String::capacity() == 30);

    String s;
    REQUIRE(s.size() == 0);
    REQUIRE(s.empty());
    REQUIRE_FALSE(s.full());

    while (!s.full())
        REQUIRE(s.append_checked('x'));

    REQUIRE(s.size() == 30);
    REQUIRE(s.full());
    REQUIRE_FALSE(s.empty());
}

TEST_CASE("String append", "[string][append]") {
    SECTION("append_cheched grows, writes content and null terminator") {
        String s;
        REQUIRE(s.append_checked('a'));
        REQUIRE(s.append_checked('b'));
        REQUIRE(s.append_checked('c'));
        REQUIRE(s.size() == 3);
        REQUIRE(std::memcmp(s.c_str(), "abc", 4) == 0);
        REQUIRE(s.c_str()[3] == '\0');
    }
    SECTION("append_cheched fills exactly to capacity") {
        String s;
        for (int i = 0; i < String::capacity(); ++i)
            REQUIRE(s.append_checked('a'));
        REQUIRE(s.size() == 30);
        REQUIRE(s.full());
        REQUIRE(s.c_str()[30] == '\0');
    }
    SECTION("append_cheched returns false when full and leaves state unchanged") {
        String s;
        for (int i = 0; i < String::capacity(); ++i)
            REQUIRE(s.append_checked('a'));
        REQUIRE_FALSE(s.append_checked('b'));
        REQUIRE(s.size() == 30);
        REQUIRE(s.c_str()[30] == '\0');
        for (uint8_t i = 0; i < s.size(); ++i)
            REQUIRE(s.c_str()[i] == 'a');
    }
    SECTION("append_unsafe within precondition writes correctly") {
        String s("ab");
        s.append_unsafe('c');
        REQUIRE(s.size() == 3);
        REQUIRE(std::memcmp(s.c_str(), "abc", 4) == 0);
        REQUIRE(s.c_str()[3] == '\0');
    }
}

TEST_CASE("String pop_back", "[string][pop]") {
    SECTION("pop_back_checked removes the last character") {
        String s("abc");
        REQUIRE(s.pop_back_checked());
        REQUIRE(s.size() == 2);
        REQUIRE(std::memcmp(s.c_str(), "ab", 3) == 0);
        REQUIRE(s.c_str()[2] == '\0');
    }
    SECTION("pop_back_checked drains down to empty") {
        String s("abc");
        REQUIRE(s.pop_back_checked());
        REQUIRE(s.pop_back_checked());
        REQUIRE(s.pop_back_checked());
        REQUIRE(s.empty());
        REQUIRE(s.size() == 0);
        REQUIRE(s.c_str()[0] == '\0');
    }
    SECTION("pop_back_checked on empty returns false and is a no-op") {
        String s;
        REQUIRE_FALSE(s.pop_back_checked());
        REQUIRE(s.empty());
        REQUIRE(s.size() == 0);
        REQUIRE(s.c_str()[0] == '\0');
    }
    SECTION("pop_back_unsafe within precondition removes correctly") {
        String s("ab");
        s.pop_back_unsafe();
        REQUIRE(s.size() == 1);
        REQUIRE(std::memcmp(s.c_str(), "a", 2) == 0);
        REQUIRE(s.c_str()[1] == '\0');
    }
}

TEST_CASE("String clear", "[string][clear]") {
    String s("abc");
    s.clear();
    REQUIRE(s.empty());
    REQUIRE(s.size() == 0);
    REQUIRE(s.c_str()[0] == '\0');
}

TEST_CASE("String iteration", "[string][iter]") {
    String s("abc");
    SECTION("begin/end pair spans exactly size() chars") {
        std::string collected;
        for (const char* p = s.begin(); p != s.end(); ++p)
            collected.push_back(*p);
        REQUIRE(collected == "abc");
    }
    SECTION("range-for over a non-const String visits all chars") {
        std::string collected;
        for (char c : s)
            collected.push_back(c);
        REQUIRE(collected == "abc");
    }
    SECTION("empty String yields an empty range") {
        String e;
        std::size_t n = 0;
        for (char c : e) { (void)c; ++n; }
        REQUIRE(n == 0);
        REQUIRE(e.begin() == e.end());
    }
}

TEST_CASE("String equality with String", "[string][eq][string-eq]") {
    REQUIRE(String("abc") == String("abc"));
    REQUIRE_FALSE(String("abc") == String("abcd")); // different sizes
    REQUIRE_FALSE(String("abc") == String("abd"));  // same size, diff content
    REQUIRE_FALSE(String("abc") == String(""));     // non-empty vs empty
    REQUIRE_FALSE(String("abc") == String("ABC"));  // case sensitive
    REQUIRE(String("") == String(""));
}

TEST_CASE("String equality with const char*", "[string][eq][cstr-eq]") {
    SECTION("basic equality and inequality") {
        REQUIRE(String("abc") == "abc");
        REQUIRE_FALSE(String("abc") == "ABC");
        REQUIRE_FALSE(String("abc") == "abX");   // same length, diff content
        REQUIRE(String("") == "");
    }
    SECTION("cStr longer than String must NOT compare equal") {
        REQUIRE_FALSE(String("abc") == "abcd");
        REQUIRE_FALSE(String("abc") == "abcX");
    }
    SECTION("cStr shorter than String must NOT compare equal") {
        REQUIRE_FALSE(String("abc") == "ab");
        REQUIRE_FALSE(String("abc") == "");
    }
    SECTION("reversed operands via C++20 rewritten candidates") {
        REQUIRE("abc" == String("abc"));
        REQUIRE_FALSE("abcd" == String("abc"));
        REQUIRE_FALSE("ab" == String("abc"));
    }
    SECTION("nullptr handling") {
        REQUIRE(String() == nullptr);
        REQUIRE_FALSE(String("x") == nullptr);
    }
}

TEST_CASE("String invariants hold across mixed operations", "[string][invariant]") {
    String s;
    auto check = [&]() {
        REQUIRE(s.size() <= String::capacity());
        REQUIRE(s.c_str()[s.size()] == '\0');
        REQUIRE(std::strlen(s.c_str()) == s.size());
        };
    check();
    for (int i = 0; i < String::capacity(); ++i) {
        REQUIRE(s.append_checked(static_cast<char>('a' + (i % 26))));
        check();
    }
    REQUIRE(s.full());
    while (!s.empty()) {
        REQUIRE(s.pop_back_checked());
        check();
    }
    REQUIRE(s.append_checked('Z'));
    check();
    s.clear();
    check();
    REQUIRE(s.append_checked('Y'));
    check();
}

// The constexpr test case requires P2338 (constexpr <cstring>), i.e. a library
// where std::strlen / std::memcpy / std::memcmp are usable in constant
// expressions. The header itself is valid C++23; this is gated on the library
// feature-test macro so the suite still builds on toolchains that predate it
// (e.g. GCC 14 / libstdc++ 14) and verifies constexpr-ness where supported
// (GCC 15+ / Clang 18+ / MSVC 19.40+).
#if defined(__cpp_lib_constexpr_cstring)
TEST_CASE("String constexpr usage", "[string][constexpr]") {
    constexpr String s("abc");
    static_assert(s.size() == 3);
    static_assert(!s.empty());
    static_assert(!s.full());
    static_assert(s.c_str()[0] == 'a');
    static_assert(s.c_str()[3] == '\0');

    constexpr bool eq_same = (s == String("abc"));
    static_assert(eq_same);

    constexpr bool eq_diff = (s == String("abd"));
    static_assert(!eq_diff);

    constexpr bool eq_cstr = (s == "abc");
    static_assert(eq_cstr);

    constexpr bool ne_cstr_long = (s == "abcd");
    static_assert(!ne_cstr_long);

    constexpr String empty;
    static_assert(empty.size() == 0);
    static_assert(empty == "");
    static_assert(empty == nullptr);
}
#else
TEST_CASE("String constexpr usage (skipped: no constexpr <cstring>)", "[string][constexpr]") {
    // __cpp_lib_constexpr_cstring is not defined on this toolchain, so the
    // constexpr String constructor / comparisons cannot be exercised at compile
    // time here. Re-enable by building with GCC 15+ / Clang 18+ / libstdc++ 15+.
    SUCCEED("Skipped: __cpp_lib_constexpr_cstring not defined on this toolchain.");
}
#endif

TEST_CASE("String layout", "[string][layout]") {
    // 1 byte (m_size) + 31 bytes (m_data) == 32, already a multiple of alignas(32).
    REQUIRE(sizeof(String) == 32);
    REQUIRE(alignof(String) >= 32);
}
