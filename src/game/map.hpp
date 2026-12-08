#pragma once
#include <array>
#include <cassert>
#include <cstdint>
#include <span>
#include <vector>
#include "engine/math/math.hpp"
#include "star.hpp"

using Chunk = std::span<const Star>;

class Map {
public:
    static constexpr float CHUNK_SIZE_LIGHT_YEARS = 100.0f;

    // Сетка 20x20 чанков (покрывает область [0, 2000] световых лет)
    // INVARIANT: все Star::pos должны быть в [0, MAP_SIZE). См. star.hpp.
    static constexpr FloatPoint MAP_SIZE = FloatPoint(2000, 2000);
    static constexpr FloatPoint MAP_CENTER = MAP_SIZE * 0.5f;
    static constexpr IntPoint GRID_SIZE = mh::toInt(MAP_SIZE / CHUNK_SIZE_LIGHT_YEARS);
    static constexpr size_t CHUNKS_COUNT = GRID_SIZE.x * GRID_SIZE.y;

    Map() = default;
    // Передача сгенерированных звезд, их сортировка, присвоение индексов и построение сетки
    void loadStars(std::vector<Star>&& generatedStars);
    // Возвращает nullptr, если в 4 ближайших чанках нет звёзд
    const Star* findNearestStar(FloatPoint worldPos) const noexcept;

    // Получение чанка по целочисленным координатам чанка (chunk_x, chunk_y)
    Chunk getChunk(IntPoint chunk) const noexcept {
        if (m_stars.empty() || !isChunkInBounds(chunk))
            return Chunk();

        uint32_t flatChunkIndex = calculateFlatChunkIndex(chunk);
        uint32_t startStarIndex = m_chunkOffsets[flatChunkIndex];
        uint32_t endStarIndex = m_chunkOffsets[flatChunkIndex + 1];

        return Chunk(m_stars.data() + startStarIndex, endStarIndex - startStarIndex);
    }

    Chunk getChunkByWorldPos(FloatPoint worldPos) const noexcept {
        return getChunk(fromWorldToChunkCoords(worldPos));
    }

    const Star& getStarByIndex(uint16_t index) const noexcept {
        return m_stars[index];
    }

    std::span<const Star> allStars() const noexcept {
        return m_stars;
    }

    uint16_t getStarAbsoluteIndex(const Star& star) const noexcept {
        return star.index_in_chunk + m_chunkOffsets[calculateChunkIndexByWorldPos(star.pos)];
    }

    static constexpr IntPoint fromWorldToChunkCoords(FloatPoint worldPos) noexcept {
        return mh::toInt(worldPos / CHUNK_SIZE_LIGHT_YEARS);
    }

    static constexpr bool isWorldPosInBounds(FloatPoint pos) noexcept {
        return pos.x >= 0.0f && pos.x < MAP_SIZE.x && pos.y >= 0.0f && pos.y < MAP_SIZE.y;
    }
private:
    std::vector<Star> m_stars;
    std::array<uint32_t, CHUNKS_COUNT + 1> m_chunkOffsets{};

    static constexpr bool isChunkInBounds(IntPoint chunk) noexcept {
        return chunk.x >= 0 && chunk.x < GRID_SIZE.x && chunk.y >= 0 && chunk.y < GRID_SIZE.y;
    }

    static constexpr uint32_t calculateFlatChunkIndex(IntPoint chunk) noexcept {
        assert(isChunkInBounds(chunk));
        return static_cast<uint32_t>(chunk.x + chunk.y * GRID_SIZE.x);
    }

    static constexpr uint32_t calculateChunkIndexByWorldPos(FloatPoint worldPos) noexcept {
        return calculateFlatChunkIndex(fromWorldToChunkCoords(worldPos));
    }
};
