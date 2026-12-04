#pragma once
#include <array>
#include <cstddef>
#include <utility>

// === minimal InplaceVetor, replace with std::inplace_vector in C++26 ===

template<class T>
concept Trivial = std::is_trivially_copyable_v<T> && std::is_trivially_destructible_v<T>;

template<Trivial T, size_t CAPACITY>
class InplaceVector {
    std::array<T, CAPACITY> m_storage{};
    size_t m_count = 0;
public:
    // === construction ===
    constexpr InplaceVector() = default;

    // === mutation ===
    constexpr bool push_back(const T& value) noexcept {
        if (full()) return false;
        m_storage[m_count++] = value;
        return true;
    }
    constexpr bool push_back(T&& value) noexcept {
        if (full()) return false;
        m_storage[m_count++] = std::move(value);
        return true;
    }

    constexpr void pop_back() noexcept { if (m_count > 0) --m_count; }
    constexpr void clear()    noexcept { m_count = 0; }

    constexpr void swap_and_pop(size_t i) noexcept {
        if (i < m_count) m_storage[i] = std::move(back());
        --m_count;
    }

    // === access ===
    constexpr T&       operator[](size_t i)       { return m_storage[i]; }
    constexpr const T& operator[](size_t i) const { return m_storage[i]; }
    constexpr T*       data()                     { return m_storage.data(); }
    constexpr const T* data()               const { return m_storage.data(); }
    constexpr       T& back()                     { return m_storage[m_count - 1]; }
    constexpr const T& back()               const { return m_storage[m_count - 1]; }

    // === status ===
    constexpr size_t size()     const noexcept { return m_count; }
    constexpr size_t capacity() const noexcept { return CAPACITY; }
    constexpr bool   empty()    const noexcept { return m_count == 0; }
    constexpr bool   full()     const noexcept { return m_count >= CAPACITY; }

    // === iteration (range-based for) ===
    constexpr T*       begin()        { return m_storage.data(); }
    constexpr T*       end()          { return m_storage.data() + m_count; }
    constexpr const T* begin()  const { return m_storage.data(); }
    constexpr const T* end()    const { return m_storage.data() + m_count; }
    constexpr const T* cbegin() const { return m_storage.data(); }
    constexpr const T* cend()   const { return m_storage.data() + m_count; }
};
