#include "camera.hpp"
//
#include "engine/math/math.hpp"
#include "engine/window/input/bindnames.hpp"

constexpr float MIN_MAP_SCALE = 0.25f, MAX_MAP_SCALE = 5.0f;
constexpr float SCALE_FACTOR = 1.2f;
constexpr float MOTION_SPEED = 25.0f;

Camera::Camera(const FloatPoint mapSize) :
    m_mapScale(MIN_MAP_SCALE), m_mapSize(mapSize) { }

bool Camera::scaleMaximized() const noexcept {
    return m_mapScale >= MAX_MAP_SCALE;
}
bool Camera::scaleMinimized() const noexcept {
    return m_mapScale <= MIN_MAP_SCALE;
}

void Camera::update(const FloatPoint windowSize, const uint64_t frameDelayNs, const bool inertia) {
    m_targetCenter.x = mh::clamp(m_targetCenter.x, 0.f, m_mapSize.x);
    m_targetCenter.y = mh::clamp(m_targetCenter.y, 0.f, m_mapSize.y);

    if (inertia) {
        constexpr float SMOOTH_FACTOR = 6.0f;
        const float deltaTime = static_cast<float>(frameDelayNs) / 1'000'000'000;
        const float interpolationFactor = 1.0f - std::exp(-SMOOTH_FACTOR * deltaTime);
        m_realCenter += (m_targetCenter - m_realCenter) * interpolationFactor;
    }
    else
        m_realCenter = m_targetCenter;

    resize(windowSize);
    updateMapRegion(windowSize);
}

void Camera::move(const Input& input) {
    scale(input);
    moveByMouse(input);
    moveByWASD(input);
}

void Camera::moveByMouse(const Input& input) {
    if (input.jactive(Drag_camera))
        m_movingStartMouseCoord = input.getMouseCoord();
    else if (input.active(Drag_camera)) {
        const FloatPoint mouseScreenCoord = input.getMouseCoord();
        m_targetCenter += (m_movingStartMouseCoord - mouseScreenCoord) / m_mapScale;
        m_movingStartMouseCoord = mouseScreenCoord;
    }
}

void Camera::moveByWASD(const Input& input) {
    FloatPoint delta;

    if (input.active(Move_up))
        delta.y -= 1.0f;
    if (input.active(Move_left))
        delta.x -= 1.0f;
    if (input.active(Move_down))
        delta.y += 1.0f;
    if (input.active(Move_right))
        delta.x += 1.0f;

    if (delta != FloatPoint(0.0f, 0.0f))
        m_targetCenter += delta * (MOTION_SPEED / m_mapScale);
}

void Camera::scale(const Input& input) {
    switch (input.getMouseWheelScroll()) {
    case MouseWheelScroll::none:
        return;
    case MouseWheelScroll::up:
        m_mapScale /= SCALE_FACTOR;
        break;
    case MouseWheelScroll::down:
        m_mapScale *= SCALE_FACTOR;
        break;
    }
    m_mapScale = mh::clamp(m_mapScale, MIN_MAP_SCALE, MAX_MAP_SCALE);
}

void Camera::resize(const FloatPoint windowSize) {
    m_cameraUpperLeftCorner = m_realCenter - windowSize / 2.f / m_mapScale;
}

void Camera::updateMapRegion(const FloatPoint windowSize) {
    //TODO: update for new coords system
    m_end = fromScreenToMap(windowSize);
    m_start = fromScreenToMap(FloatPoint(0.0f, 0.0f));

    m_start.x = mh::max(m_start.x, 0.f);
    m_start.y = mh::max(m_start.y, 0.f);
    m_end.x = mh::min(m_end.x, m_mapSize.x);
    m_end.y = mh::min(m_end.y, m_mapSize.y);
}

FloatPoint Camera::fromMapToScreen(const FloatPoint mapCoord) const noexcept {
    return (mapCoord - m_cameraUpperLeftCorner) * m_mapScale;
}
FloatPoint Camera::fromScreenToMap(const FloatPoint screenCoord) const noexcept {
    return m_cameraUpperLeftCorner + screenCoord / m_mapScale;
}

FloatPoint Camera::getTranslation() const noexcept {
    //constexpr float VISUAL_ARTIFACTS_START_SCALE = 0.68f;
    //if (m_mapScale > VISUAL_ARTIFACTS_START_SCALE)
        //return m_cameraUpperLeftCorner;
    return mh::floor(m_cameraUpperLeftCorner * m_mapScale) / m_mapScale;
}
