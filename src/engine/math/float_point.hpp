#pragma once

struct alignas(sizeof(float) * 2) FloatPoint {
    float x = 0.0f, y = 0.0f;

    constexpr FloatPoint(const int x, const int y) noexcept : x(static_cast<float>(x)), y(static_cast<float>(y)) {}
    constexpr FloatPoint(const float x, const float y) noexcept : x(x), y(y) {}
    constexpr FloatPoint() noexcept = default;

    constexpr auto operator==(const FloatPoint rhs) const noexcept {
        return x == rhs.x && y == rhs.y;
    }

    constexpr FloatPoint operator+(const FloatPoint rhs) const noexcept {
        return { x + rhs.x, y + rhs.y };
    }
    constexpr FloatPoint operator-(const FloatPoint rhs) const noexcept {
        return { x - rhs.x, y - rhs.y };
    }
    constexpr FloatPoint operator*(const float value) const noexcept {
        return { x * value, y * value };
    }
    constexpr FloatPoint operator/(const float value) const noexcept {
        return { x / value, y / value };
    }

    constexpr FloatPoint& operator+=(const FloatPoint rhs) noexcept {
        x += rhs.x; y += rhs.y; return *this;
    }
    constexpr FloatPoint& operator-=(const FloatPoint rhs) noexcept {
        x -= rhs.x; y -= rhs.y; return *this;
    }
    constexpr FloatPoint& operator*=(const float value) noexcept {
        x *= value; y *= value; return *this;
    }
    constexpr FloatPoint& operator/=(const float value) noexcept {
        x /= value; y /= value; return *this;
    }
};
