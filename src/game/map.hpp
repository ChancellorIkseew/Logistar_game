#pragma once
#include <array>
#include <cstdint>
#include <span>
#include <vector>
#include "engine/math/math.hpp"
#include "star.hpp"

using Chunk = std::span<const Star>;

class Map {
public:
    static constexpr float CHUNK_SIZE_LIGHT_YEARS = 100.0f;

    // Сетка 20x20 чанков (покрывает область 2000x2000 световых лет)
    static constexpr IntPoint GRID_SIZE = IntPoint(20, 20);
    static constexpr size_t CHUNKS_COUNT = GRID_SIZE.x * GRID_SIZE.y;

    // Смещение координат, чтобы точка (0,0) была ровно в центре сетки чанков
    static constexpr IntPoint HALF_GRID_SIZE = GRID_SIZE / 2;

    // Передача сгенерированных звезд, их сортировка, присвоение индексов и построение сетки
    void loadStars(std::vector<Star> generatedStars);

    // Получение чанка по целочисленным координатам чанка (chunk_x, chunk_y)
    Chunk getChunk(IntPoint chunk) const noexcept {
        if (m_stars.empty())
            return Chunk();

        uint32_t flat_chunk_index = calculateFlatChunkIndex(chunk);
        uint32_t start_star_index = m_chunkOffsets[flat_chunk_index];
        uint32_t end_star_index = m_chunkOffsets[flat_chunk_index + 1];

        uint32_t stars_count_in_chunk = end_star_index - start_star_index;

        return Chunk(m_stars.data() + start_star_index, stars_count_in_chunk);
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

    static IntPoint fromWorldToChunkCoords(FloatPoint worldPos) noexcept {
        int x = static_cast<int32_t>(std::floor(worldPos.x / CHUNK_SIZE_LIGHT_YEARS));
        int y = static_cast<int32_t>(std::floor(worldPos.y / CHUNK_SIZE_LIGHT_YEARS));
        return IntPoint(x, y);
    }

    // nullptr on no star in 4 nerest chunks
    const Star* findNearestStar(FloatPoint worldPos) const noexcept;

    uint16_t getStarAbsoluteIndex(const Star& star) const noexcept {
        return star.index_in_chunk + m_chunkOffsets[calculateChunkIndexByWorldPos(star.pos)];
    }

private:
    std::vector<Star> m_stars;
    std::array<uint32_t, CHUNKS_COUNT + 1> m_chunkOffsets{};

    static uint32_t calculateFlatChunkIndex(IntPoint chunk) noexcept {
        int32_t localChunkX = mh::clamp(chunk.x + HALF_GRID_SIZE.x, 0, GRID_SIZE.x - 1);
        int32_t localChunkY = mh::clamp(chunk.y + HALF_GRID_SIZE.y, 0, GRID_SIZE.y - 1);
        return static_cast<uint32_t>(localChunkX + localChunkY * GRID_SIZE.x);
    }

    static uint32_t calculateChunkIndexByWorldPos(FloatPoint worldPos) noexcept {
        return calculateFlatChunkIndex(fromWorldToChunkCoords(worldPos));
    }
};
