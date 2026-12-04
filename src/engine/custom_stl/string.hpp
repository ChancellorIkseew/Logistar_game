#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

class alignas(32) String {
    static constexpr uint8_t CAPACITY = 31; // 30 sym + '\0'
    uint8_t m_size = 0;
    char    m_data[CAPACITY] = {};
public:
    constexpr String() noexcept = default;
    explicit constexpr String(const char* str) noexcept {
        if (!str)
            return;
        const size_t len = std::strlen(str);
        if (len >= CAPACITY)
            return;
        m_size = static_cast<uint8_t>(len);
        std::memcpy(m_data, str, len + 1);
    }
    explicit constexpr String(const char* str, const size_t len) noexcept {
        if (!str || len >= CAPACITY)
            return;
        m_size = static_cast<uint8_t>(len);
        std::memcpy(m_data, str, len);
    }

    static constexpr uint8_t capacity() noexcept { return CAPACITY - 1; }

    constexpr uint8_t     size()  const noexcept { return m_size; }
    constexpr bool        full()  const noexcept { return m_size == String::capacity(); }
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
        if (m_size >= String::capacity())
            return false;
        append_unsafe(symbol);
        return true;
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

    constexpr void clear() noexcept { m_size = 0; m_data[0] = '\0'; }

    constexpr bool operator==(const String& other) const noexcept {
        return m_size == other.m_size && std::memcmp(m_data, other.m_data, m_size) == 0;
    }
    constexpr bool operator==(const char* str) const noexcept {
        if (!str)
            return m_size == 0;
        const size_t len = std::strlen(str);
        if (len != m_size)
            return false;
        return std::memcmp(m_data, str, m_size) == 0;
    }
};
