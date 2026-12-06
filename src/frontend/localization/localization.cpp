#include "localization.hpp"
//
#include <array>
#include <cassert>
#include <iterator>
#include "engine/custom_stl/flat_hash_map.hpp"
#include "engine/custom_stl/string_hash.hpp"
#include "engine/io/parser/tin_parser.hpp"

static std::array<char, 1024> s_buffer;
static FlatHashMap<String, std::string> s_dictionary;

struct BoundedIterator {
    char* ptr;
    char* end;
    using difference_type = std::ptrdiff_t;

    BoundedIterator& operator=(char c) {
        if (ptr < end) *ptr++ = c;
        return *this;
    }
    BoundedIterator& operator*()    { return *this; }
    BoundedIterator& operator++()   { return *this; }
    BoundedIterator operator++(int) { return *this; }
};

void Localization::load(std::string_view langName) {
    const tin::Data data = tin::read(fmt("res/lang/{}.tin", langName));
    s_dictionary.clear();
    s_dictionary.reserve(data.size());
    for (auto& [key, value] : data) {
        s_dictionary.emplace(String(key.data(), key.size()), std::move(value));
    }
}

std::string_view Localization::get(std::string_view key) {
    assert(key.size() <= String::capacity());
    const auto it = s_dictionary.find(String(key.data(), key.size()));
    if (it != s_dictionary.end())
        return it->second;
    return key;
}

std::string_view Localization::formatNoAlloc(std::string_view fmt, std::format_args args) {
    BoundedIterator iter(s_buffer.data(), s_buffer.data() + s_buffer.size());
    auto res = std::vformat_to(iter, fmt, args);
    const size_t strViewSize = std::distance(s_buffer.data(), res.ptr);
    return std::string_view(s_buffer.data(), strViewSize);
}

std::string_view tr(std::string_view key) {
    return Localization::get(key);
}
