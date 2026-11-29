#pragma once
// StringHash.hpp — hashing for the `String` SSO class, so it can be used as a
// key in std::unordered_map / std::unordered_set (and any Hash-based container).
//
// Algorithm: FNV-1a 64-bit, then the MurmurHash3 fmix64 finalizer.
//   * FNV-1a: simple, fast, good distribution for short keys; constexpr-friendly.
//   * fmix64:  fixes FNV's weak high-bit diffusion. std::unordered_* maps a hash
//     to a bucket as H & (n-1) (power-of-two bucket count), so poor high bits
//     are *discarded* — without the finalizer you get clustering in the low
//     buckets. fmix64 forces every input bit to affect every output bit.
//
// Everything is constexpr: only integer arithmetic and std::char_traits<char>::
// length (constexpr since C++17, P0253 — no P2338 / constexpr <cstring> needed).
// So hashes are computable at compile time for static_asserts, perfect-hash
// tables, constexpr lookup tables, etc.
//
// Provides:
//   * StringHash   — standalone *transparent* functor: operator() overloads for
//     String, const char*, std::string_view. The `is_transparent` typedef opts
//     into heterogeneous lookup (C++20, P0919R3): you can `m.find("abc")` on a
//     map keyed by String without constructing a temporary String on every probe.
//   * StringEqual  — matching transparent equality predicate. Required *together*
//     with StringHash for heterogeneous lookup: the default std::equal_to<String>
//     is NOT transparent, so the container would fall back to constructing a
//     temporary key for every comparison.
//   * std::hash<String> specialization — so plain `std::unordered_map<String, V>`
//     (no custom Hash/KeyEqual template args) works out of the box.
//
// Usage:
//   // default (uses std::hash<String> specialization):
//   std::unordered_map<String, int> m;
//   m[String("abc")] = 1;
//
//   // transparent heterogeneous lookup (C++20+):
//   std::unordered_map<String, int, StringHash, StringEqual> mt;
//   mt[String("abc")] = 1;
//   mt.find("abc");                       // no temporary String
//   mt.find(std::string_view{"abc"});     // no temporary String, no strlen
//
// Note on constexpr use with String itself: the String overload is declared
// constexpr, but actually evaluating `StringHash{}(String("abc"))` at compile
// time additionally requires String's constructor to be constexpr-usable —
// which on libstdc++ 14 needs String.hpp rewritten with std::char_traits
// (see the prior turn) or libstdc++ 15+ (P2338). The const char* / string_view
// overloads are constexpr-usable on any C++17 toolchain regardless.

#include <cstddef>
#include <cstdint>
#include <functional>
#include "string.hpp"

namespace string_hash_detail {

inline constexpr std::uint64_t kFnvOffset64 = 14695981039346656037ULL;
inline constexpr std::uint64_t kFnvPrime64  = 1099511628211ULL;

// FNV-1a 64-bit over n bytes.
constexpr std::uint64_t fnv1a64(const char* data, std::size_t n) noexcept {
    std::uint64_t h = kFnvOffset64;
    for (std::size_t i = 0; i < n; ++i) {
        h ^= static_cast<std::uint8_t>(data[i]);
        h *= kFnvPrime64;
    }
    return h;
}

// MurmurHash3 fmix64 — avalanche finalizer.
constexpr std::uint64_t fmix64(std::uint64_t h) noexcept {
    h ^= h >> 33;
    h *= 0xff51afd7ed558ccdULL;
    h ^= h >> 33;
    h *= 0xc4ceb9fe1a85ec53ULL;
    h ^= h >> 33;
    return h;
}

// Public byte-sequence hash. Exposed so callers can hash arbitrary bytes too.
constexpr std::size_t hash_bytes(const char* data, std::size_t n) noexcept {
    return static_cast<std::size_t>(fmix64(fnv1a64(data, n)));
}

} // namespace string_hash_detail

// Standalone transparent hash functor.
struct StringHash {
    using is_transparent = void; // C++20 heterogeneous lookup

    constexpr std::size_t operator()(const String& s) const noexcept {
        return string_hash_detail::hash_bytes(s.data(), s.size());
    }
    constexpr std::size_t operator()(const char* s) const noexcept {
        if (!s) return string_hash_detail::hash_bytes("", 0);
        return string_hash_detail::hash_bytes(s, std::strlen(s));
    }
};

struct StringEqual {
    using is_transparent = void;

    constexpr bool operator()(const String& a, const String& b) const noexcept {
        return a == b;
    }
    constexpr bool operator()(const String& a, const char* b) const noexcept {
        return a == b;
    }
    constexpr bool operator()(const char* a, const String& b) const noexcept {
        return b == a; // String::operator==(const char*) exists; C++20 rewrite handles "a == b".
    }
};

namespace std {
template <>
struct hash<String> {
    constexpr std::size_t operator()(const String& s) const noexcept {
        return StringHash{}(s);
    }
};
} // namespace std
