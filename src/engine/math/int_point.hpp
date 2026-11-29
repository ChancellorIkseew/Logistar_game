#pragma once

struct alignas(sizeof(int) * 2) IntPoint {
    int x = 0, y = 0;

    constexpr IntPoint(const int x, const int y) noexcept : x(x), y(y) {}
    constexpr IntPoint() noexcept = default;

    constexpr bool operator==(const IntPoint rhs) const noexcept {
        return x == rhs.x && y == rhs.y;
    }

    constexpr IntPoint operator+(const IntPoint rhs) const noexcept {
        return { x + rhs.x, y + rhs.y };
    }
    constexpr IntPoint operator-(const IntPoint rhs) const noexcept {
        return { x - rhs.x, y - rhs.y };
    }
    constexpr IntPoint operator*(const int value) const noexcept {
        return { x * value, y * value };
    }
    constexpr IntPoint operator/(const int value) const noexcept {
        return { x / value, y / value };
    }

    constexpr IntPoint& operator+=(const IntPoint rhs) noexcept {
        x += rhs.x; y += rhs.y; return *this;
    }
    constexpr IntPoint& operator-=(const IntPoint rhs) noexcept {
        x -= rhs.x; y -= rhs.y; return *this;
    }
    constexpr IntPoint& operator*=(const int value) noexcept {
        x *= value; y *= value; return *this;
    }
    constexpr IntPoint& operator/=(const int value) noexcept {
        x /= value; y /= value; return *this;
    }
};
