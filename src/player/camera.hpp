#pragma once
#include "config.hpp"
#include "engine/coords/math.hpp"

class Input;

class Camera {
    static constexpr float VISUAL_ARTIFACTS_START_SCALE = 0.68f;
    PixelCoord cameraUpperLeftCorner, cameraCenter;
    PixelCoord movingStartMouseCoord;
    const PixelCoord mapSize;
    float mapScale;
    PixelCoord start;
    PixelCoord end;
public:
    Camera(const PixelCoord mapSize);

    void update(const PixelCoord windowSize);
    void move(const Input& input);
    void moveByMouse(const Input& input);
    void scale(const Input& input);
    void setCenter(const PixelCoord position) { cameraCenter = position; }

    PixelCoord getStart() const noexcept { return start; }
    PixelCoord getEnd() const noexcept { return end; }
    PixelCoord getRealCenter() const noexcept { return cameraCenter; }
    float getMapScale() const noexcept { return mapScale; }

    PixelCoord fromMapToScreen(const PixelCoord mapCoord) const noexcept;
    PixelCoord fromScreenToMap(const PixelCoord screenCoord) const noexcept;

    t1_finline bool contains(const PixelCoord position) const noexcept {
        return t1::contains(start, end, position);
    }
    t1_finline PixelCoord getTranslation() const noexcept {
        if (mapScale > VISUAL_ARTIFACTS_START_SCALE)
            return cameraUpperLeftCorner;
        return t1::floor(cameraUpperLeftCorner * mapScale) / mapScale;
    }
private:
    void avoidEscapeFromMap();
    void resize(const PixelCoord windowSize);
    void updateMapRegion(const PixelCoord windowSize);
};
