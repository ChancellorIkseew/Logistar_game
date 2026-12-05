#pragma once
#include <cstdint>
#include "config.hpp"
#include "engine/math/math.hpp"

class Input;

class Camera {
    FloatPoint m_cameraUpperLeftCorner, m_realCenter, m_targetCenter;
    FloatPoint m_movingStartMouseCoord;
    const FloatPoint m_mapSize;
    float m_mapScale;
    bool m_inertia;
    FloatPoint m_start, m_end;
public:
    Camera(const FloatPoint mapSize, const bool inertia);

    void update(const FloatPoint windowSize, const uint64_t frameDelayNs);
    void move(const Input& input);
    
    void moveTo(const FloatPoint pos) { m_targetCenter = pos; }
    void teleport(const FloatPoint pos) { m_realCenter = m_targetCenter = pos; }
    void toggleInertia(const bool flag) { m_inertia = flag; }

    FloatPoint getStart() const noexcept { return m_start; }
    FloatPoint getEnd() const noexcept { return m_end; }
    FloatPoint getRealCenter() const noexcept { return m_realCenter; }
    float getMapScale() const noexcept { return m_mapScale; }

    FloatPoint fromMapToScreen(const FloatPoint mapCoord) const noexcept;
    FloatPoint fromScreenToMap(const FloatPoint screenCoord) const noexcept;
    FloatPoint getTranslation() const noexcept;

    t1_finline bool contains(const FloatPoint position) const noexcept {
        return mh::contains(m_start, m_end, position);
    }
private:
    void moveByWASD(const Input& input);
    void moveByMouse(const Input& input);
    void scale(const Input& input);
    void resize(const FloatPoint windowSize);
    void updateMapRegion(const FloatPoint windowSize);
};
