#include "localization.hpp"
//
#include <array>
#include <cassert>
#include <iterator>

static std::array<char, 1024> s_buffer;
static Localization::MapType s_dictionary;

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


void Localization::load(MapType&& dictionary) {
    s_dictionary = std::move(dictionary);
}

std::string_view Localization::get(std::string_view key) {
    assert(key.size() > String::capacity);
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
