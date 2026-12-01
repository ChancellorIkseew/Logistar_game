#pragma once
#include "config.hpp"
#include "engine/math/math.hpp"

class Input;

class Camera {
    FloatPoint m_cameraUpperLeftCorner, m_cameraCenter;
    FloatPoint m_movingStartMouseCoord;
    const FloatPoint m_mapSize;
    float m_mapScale;
    FloatPoint m_start;
    FloatPoint m_end;
public:
    Camera(const FloatPoint mapSize);

    void update(const FloatPoint windowSize);
    void move(const Input& input);
    void moveByMouse(const Input& input);
    void scale(const Input& input);
    void setCenter(const FloatPoint position) { m_cameraCenter = position; }

    FloatPoint getStart() const noexcept { return m_start; }
    FloatPoint getEnd() const noexcept { return m_end; }
    FloatPoint getRealCenter() const noexcept { return m_cameraCenter; }
    float getMapScale() const noexcept { return m_mapScale; }

    FloatPoint fromMapToScreen(const FloatPoint mapCoord) const noexcept;
    FloatPoint fromScreenToMap(const FloatPoint screenCoord) const noexcept;
    FloatPoint getTranslation() const noexcept;

    t1_finline bool contains(const FloatPoint position) const noexcept {
        return mh::contains(m_start, m_end, position);
    }
private:
    void avoidEscapeFromMap();
    void resize(const FloatPoint windowSize);
    void updateMapRegion(const FloatPoint windowSize);
};
