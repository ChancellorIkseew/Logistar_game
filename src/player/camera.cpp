#include "camera.hpp"
//
#include <algorithm>
#include "engine/coords/transforms.hpp"
#include "engine/window/input/bindnames.hpp"

constexpr float MIN_MAP_SCALE = 0.25f, MAX_MAP_SCALE = 5.0f;
constexpr float SCALE_FACTOR = 1.2f;
constexpr float MOTION_SPEED = 20.0f;

Camera::Camera(const PixelCoord mapSize) : m_mapScale(MIN_MAP_SCALE), m_mapSize(mapSize) { }

void Camera::update(const PixelCoord windowSize) {
    //avoidEscapeFromMap();
    resize(windowSize);
    updateMapRegion(windowSize);
}

void Camera::moveByMouse(const Input& input) {
    if (input.jactive(Drag_camera))
        m_movingStartMouseCoord = fromScreenToMap(input.getMouseCoord());
    else if (input.active(Drag_camera)) {
        const PixelCoord delta = m_movingStartMouseCoord - fromScreenToMap(input.getMouseCoord());
        m_cameraCenter += delta;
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
        m_cameraCenter += (delta * MOTION_SPEED / m_mapScale);
}

void Camera::avoidEscapeFromMap() {
    //TODO: update for new coords system
    m_cameraCenter.x = std::clamp(m_cameraCenter.x, 0.0f, m_mapSize.x);
    m_cameraCenter.y = std::clamp(m_cameraCenter.y, 0.0f, m_mapSize.y);
}

void Camera::scale(const Input& input) {
    float newScale = m_mapScale;
    switch (input.getMouseWheelScroll()) {
    case MouseWheelScroll::none:
        return;
    case MouseWheelScroll::up:
        newScale /= SCALE_FACTOR;
        break;
    case MouseWheelScroll::down:
        newScale *= SCALE_FACTOR;
        break;
    }
    newScale = std::clamp(newScale, MIN_MAP_SCALE, MAX_MAP_SCALE);
    const PixelCoord mouseMapBefore = fromScreenToMap(input.getMouseCoord());
    m_cameraCenter = mouseMapBefore - (mouseMapBefore - m_cameraCenter) * (m_mapScale / newScale);
    m_mapScale = newScale;
}

void Camera::resize(const PixelCoord windowSize) {
    m_cameraUpperLeftCorner = m_cameraCenter - windowSize / 2.0f / m_mapScale;
}

void Camera::updateMapRegion(const PixelCoord windowSize) {
    //TODO: update for new coords system
    m_end = fromScreenToMap(windowSize);
    m_start = fromScreenToMap(PixelCoord(0.0f, 0.0f));

    m_start.x = std::max(m_start.x, 0.f);
    m_start.y = std::max(m_start.y, 0.f);
    m_end.x = std::min(m_end.x, m_mapSize.x);
    m_end.y = std::min(m_end.y, m_mapSize.y);
}

PixelCoord Camera::fromMapToScreen(const PixelCoord mapCoord) const noexcept {
    return (mapCoord - m_cameraUpperLeftCorner) * m_mapScale;
}
PixelCoord Camera::fromScreenToMap(const PixelCoord screenCoord) const noexcept {
    return m_cameraUpperLeftCorner + screenCoord / m_mapScale;
}

PixelCoord Camera::getTranslation() const noexcept {
    constexpr float VISUAL_ARTIFACTS_START_SCALE = 0.68f;
    if (m_mapScale > VISUAL_ARTIFACTS_START_SCALE)
        return m_cameraUpperLeftCorner;
    return t1::floor(m_cameraUpperLeftCorner * m_mapScale) / m_mapScale;
}
