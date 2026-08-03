#include "camera.hpp"
//
#include <algorithm>
#include "engine/coords/transforms.hpp"
#include "engine/window/input/input.hpp"

constexpr float MIN_MAP_SCALE = 0.25f, MAX_MAP_SCALE = 5.0f;
constexpr float SCALE_FACTOR = 1.2f;
constexpr float MOTION_SPEED = 20.0f;
constexpr TileCoord MAX_MAP_STRUCTURE_SIZE(6, 6);

Camera::Camera(const PixelCoord mapSize) : mapScale(MIN_MAP_SCALE), mapSize(mapSize) { }

void Camera::update(const PixelCoord windowSize) {
    //avoidEscapeFromMap();
    resize(windowSize);
    updateMapRegion(windowSize);
}

void Camera::moveByMouse(const Input& input) {
    if (input.jactive(Drag_camera))
        movingStartMouseCoord = fromScreenToMap(input.getMouseCoord());
    else if (input.active(Drag_camera)) {
        const PixelCoord delta = movingStartMouseCoord - fromScreenToMap(input.getMouseCoord());
        cameraCenter += delta;
    }
}

void Camera::move(const Input& input) {
    PixelCoord delta;

    if (input.active(Move_up))
        delta.y -= 1.0f;
    if (input.active(Move_left))
        delta.x -= 1.0f;
    if (input.active(Move_down))
        delta.y += 1.0f;
    if (input.active(Move_right))
        delta.x += 1.0f;

    if (delta != PixelCoord(0.0f, 0.0f))
        cameraCenter += (delta * MOTION_SPEED / mapScale);
}

void Camera::avoidEscapeFromMap() {
    cameraCenter.x = std::clamp(cameraCenter.x, 0.0f, mapSize.x);
    cameraCenter.y = std::clamp(cameraCenter.y, 0.0f, mapSize.y);
}

void Camera::scale(const Input& input) {
    switch (input.getMouseWheelScroll()) {
    case MouseWheelScroll::none:
        return;
    case MouseWheelScroll::up:
        if (mapScale >= MIN_MAP_SCALE)
            mapScale /= SCALE_FACTOR;
        break;
    case MouseWheelScroll::down:
        if (mapScale <= MAX_MAP_SCALE)
            mapScale *= SCALE_FACTOR;
        break;
    }
    mapScale = std::clamp(mapScale, MIN_MAP_SCALE, MAX_MAP_SCALE);
}

void Camera::resize(const PixelCoord windowSize) {
    cameraUpperLeftCorner = cameraCenter - windowSize / 2.0f / mapScale;
}

void Camera::updateMapRegion(const PixelCoord windowSize) {
    end = fromScreenToMap(windowSize);
    start = fromScreenToMap(PixelCoord(0.0f, 0.0f));

    start.x = std::max(start.x, 0.f);
    start.y = std::max(start.y, 0.f);
    end.x = std::min(end.x, mapSize.x);
    end.y = std::min(end.y, mapSize.y);
}

PixelCoord Camera::fromMapToScreen(const PixelCoord mapCoord) const noexcept {
    return (mapCoord - cameraUpperLeftCorner) * mapScale;
}
PixelCoord Camera::fromScreenToMap(const PixelCoord screenCoord) const noexcept {
    return cameraUpperLeftCorner + screenCoord / mapScale;
}
