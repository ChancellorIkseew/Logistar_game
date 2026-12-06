#pragma once
#include <cmath>
#include "float_point.hpp"
#include "int_point.hpp"

namespace mh {
    constexpr float PI = 3.1415927f;
    constexpr float TAU = PI / 2.f;

    template<class T>
    constexpr T min(const T a, const T b) noexcept {
        return a < b ? a : b;
    }
    template<class T>
    constexpr T max(const T a, const T b) noexcept {
        return a > b ? a : b;
    }

    template<class T>
    constexpr T clamp(const T val, const T min, const T max) noexcept {
        return (val < min) ? min : (val > max) ? max : val;
    }

    constexpr int pow2i(const int value) noexcept {
        return value * value;
    }
    constexpr float pow2f(const float value) noexcept {
        return value * value;
    }

    constexpr FloatPoint ceil(const FloatPoint value) noexcept {
        return FloatPoint(std::ceil(value.x), std::ceil(value.y));
    }
    constexpr FloatPoint floor(const FloatPoint value) noexcept {
        return FloatPoint(std::floor(value.x), std::floor(value.y));
    }

    constexpr float atan(const FloatPoint value) noexcept {
        return std::atan2(value.y, value.x);
    }

    constexpr int squareDistance(const IntPoint first, const IntPoint second) noexcept {
        return pow2i(first.x - second.x) + pow2i(first.y - second.y);
    }
    constexpr float squareDistance(const FloatPoint first, const FloatPoint second) noexcept {
        return pow2f(first.x - second.x) + pow2f(first.y - second.y);
    }
    inline bool areCloserCircle(const FloatPoint first, const FloatPoint second, const float distance) noexcept {
        return pow2f(distance) > squareDistance(first, second);
    }
    inline bool areCloserRect(const FloatPoint first, const FloatPoint second, const float distance) noexcept {
        return std::abs(first.x - second.x) < distance && std::abs(first.y - second.y) < distance; // abs is not cxpr
    }

    constexpr bool contains(const IntPoint start, const IntPoint end, const IntPoint target) noexcept {
        return target.x >= start.x && target.x <= end.x &&
            target.y >= start.y && target.y <= end.y;
    }
    constexpr bool contains(const FloatPoint start, const FloatPoint end, const FloatPoint target) noexcept {
        return target.x >= start.x && target.x <= end.x &&
            target.y >= start.y && target.y <= end.y;
    }

    constexpr bool containsUnordered(const IntPoint a, const IntPoint b, const IntPoint target) noexcept {
        return contains(IntPoint(min(a.x, b.x), min(a.y, b.y)), IntPoint(max(a.x, b.x), max(a.y, b.y)), target);
    }
    constexpr bool containsUnordered(const FloatPoint a, const FloatPoint b, const FloatPoint target) noexcept {
        return contains(FloatPoint(min(a.x, b.x), min(a.y, b.y)), FloatPoint(max(a.x, b.x), max(a.y, b.y)), target);
    }

    constexpr IntPoint toInt(const FloatPoint point) noexcept {
        return IntPoint(int(point.x), int(point.y));
    }
    constexpr FloatPoint toFloat(const IntPoint point) noexcept {
        return FloatPoint(point.x, point.y);
    }
}
