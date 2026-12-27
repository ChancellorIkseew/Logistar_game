#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

class alignas(32) String {
    static constexpr uint8_t CAPACITY = 31; // 30 sym + '\0'
    uint8_t m_size = 0;
    char    m_data[CAPACITY] = {};
public:
    String(std::nullptr_t) = delete;
    constexpr String() noexcept = default;
    explicit constexpr String(std::string_view sv) noexcept {
        if (sv.size() >= CAPACITY)
            return;
        m_size = static_cast<uint8_t>(sv.size());
        std::char_traits<char>::copy(m_data, sv.data(), m_size);
    }

    static constexpr uint8_t capacity() noexcept { return CAPACITY - 1; }

    constexpr uint8_t     size()  const noexcept { return m_size; }
    constexpr bool        full()  const noexcept { return m_size >= String::capacity(); }
    constexpr bool        empty() const noexcept { return m_size == 0; }
    constexpr const char* c_str() const noexcept { return m_data; }
    constexpr const char* data()  const noexcept { return m_data; }
    constexpr char*       data()        noexcept { return m_data; }

    constexpr const char* cbegin() const noexcept { return m_data; }
    constexpr const char* begin()  const noexcept { return m_data; }
    constexpr       char* begin()        noexcept { return m_data; }
    constexpr const char* cend()   const noexcept { return m_data + m_size; }
    constexpr const char* end()    const noexcept { return m_data + m_size; }
    constexpr       char* end()          noexcept { return m_data + m_size; }

    // UB if String is full
    constexpr void append_unsafe(char symbol) noexcept {
        m_data[m_size] = symbol;
        m_data[++m_size] = '\0';
    }
    constexpr bool append_checked(char symbol) noexcept {
        if (String::full())
            return false;
        append_unsafe(symbol);
        return true;
    }

    constexpr size_t append_clamped(std::string_view sv) noexcept {
        const uint8_t space = String::capacity() - m_size;
        const size_t count = sv.size() < space ? sv.size() : space;
        if (count > 0) {
            std::char_traits<char>::copy(m_data + m_size, sv.data(), count);
            m_size += static_cast<uint8_t>(count);
            m_data[m_size] = '\0';
        }
        return count;
    }

    // UB if String is empty
    constexpr void pop_back_unsafe() noexcept {
        m_data[--m_size] = '\0';
    }
    constexpr bool pop_back_checked() noexcept {
        if (String::empty())
            return false;
        pop_back_unsafe();
        return true;
    }

    constexpr operator std::string_view() const noexcept { return view(); }
    constexpr std::string_view view() const noexcept {
        return std::string_view(m_data, m_size);
    }

    constexpr void clear() noexcept { m_size = 0; m_data[0] = '\0'; }

    constexpr bool operator==(const String& other) const noexcept {
        return String::view() == other.view();
    }
    constexpr bool operator==(std::string_view sv) const noexcept {
        return String::view() == sv;
    }
    constexpr bool operator<(const String& other) const noexcept {
        return String::view() < other.view();
    }
};

template<>
struct std::hash<String> {
    size_t operator()(const String& s) const noexcept {
        return std::hash<std::string_view>{}(s.view());
    }
};
