#pragma once
#include "config.hpp"
#include "engine/coords/math.hpp"

class Input;

class Camera {
    PixelCoord m_cameraUpperLeftCorner, m_cameraCenter;
    PixelCoord m_movingStartMouseCoord;
    const PixelCoord m_mapSize;
    float m_mapScale;
    PixelCoord m_start;
    PixelCoord m_end;
public:
    Camera(const PixelCoord mapSize);

    void update(const PixelCoord windowSize);
    void move(const Input& input);
    void moveByMouse(const Input& input);
    void scale(const Input& input);
    void setCenter(const PixelCoord position) { m_cameraCenter = position; }

    PixelCoord getStart() const noexcept { return m_start; }
    PixelCoord getEnd() const noexcept { return m_end; }
    PixelCoord getRealCenter() const noexcept { return m_cameraCenter; }
    float getMapScale() const noexcept { return m_mapScale; }

    PixelCoord fromMapToScreen(const PixelCoord mapCoord) const noexcept;
    PixelCoord fromScreenToMap(const PixelCoord screenCoord) const noexcept;
    PixelCoord getTranslation() const noexcept;

    t1_finline bool contains(const PixelCoord position) const noexcept {
        return t1::contains(m_start, m_end, position);
    }
private:
    void avoidEscapeFromMap();
    void resize(const PixelCoord windowSize);
    void updateMapRegion(const PixelCoord windowSize);
};
