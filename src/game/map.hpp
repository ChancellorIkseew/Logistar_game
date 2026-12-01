#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <cstdint>
#include <vector>
#include "engine/math/int_point.hpp"
#include "star.hpp"

// Чанк теперь является стандартным std::span
using Chunk = std::span<const Star>;

class Map {
public:
    static constexpr float CHUNK_SIZE_IN_LIGHT_YEARS = 100.0f;

    // Сетка 20x20 чанков (покрывает область 2000x2000 световых лет)
    static constexpr int32_t GRID_WIDTH_CHUNKS = 20;
    static constexpr int32_t GRID_HEIGHT_CHUNKS = 20;
    static constexpr size_t TOTAL_CHUNKS_COUNT = GRID_WIDTH_CHUNKS * GRID_HEIGHT_CHUNKS;

    // Смещение координат, чтобы точка (0,0) была ровно в центре сетки чанков
    static constexpr int32_t HALF_GRID_WIDTH_CHUNKS = GRID_WIDTH_CHUNKS / 2;
    static constexpr int32_t HALF_GRID_HEIGHT_CHUNKS = GRID_HEIGHT_CHUNKS / 2;

    // Передача сгенерированных звезд, их сортировка, присвоение индексов и построение сетки
    void loadStars(std::vector<Star> generatedStars);

    // Получение чанка по целочисленным координатам чанка (chunk_x, chunk_y)
    Chunk getChunk(IntPoint chunk) const {
        if (m_stars.empty())
            return Chunk();

        uint32_t flat_chunk_index = calculateFlatChunkIndex(chunk);
        uint32_t start_star_index = m_chunkOffsets[flat_chunk_index];
        uint32_t end_star_index = m_chunkOffsets[flat_chunk_index + 1];

        uint32_t stars_count_in_chunk = end_star_index - start_star_index;

        return Chunk(m_stars.data() + start_star_index, stars_count_in_chunk);
    }

    // Получение чанка напрямую по плавающим мировым координатам (world_x, world_y)
    Chunk getChunkByWorldPosition(FloatPoint worldPos) const {
        return getChunk(convertWorldToChunkCoordinates(worldPos));
    }

    // Доступ к конкретной звезде по ее сквозному индексу за O(1)
    const Star& getStarByIndex(uint16_t index) const {
        return m_stars[index];
    }

    // Полный доступ ко всем звездам карты (для итерации или рендеринга всей галактики)
    std::span<const Star> allStars() const {
        return m_stars;
    }

    // Перевод мировых float-координат в целочисленные координаты чанка
    static IntPoint convertWorldToChunkCoordinates(FloatPoint point) {
        int x = static_cast<int32_t>(std::floor(point.x / CHUNK_SIZE_IN_LIGHT_YEARS));
        int y = static_cast<int32_t>(std::floor(point.y / CHUNK_SIZE_IN_LIGHT_YEARS));
        return IntPoint(x, y);
    }

    // nullptr on no star in 4 nerest chunks
    const Star* findNearestStar(FloatPoint worldPos) const;

    uint16_t getStarAbsoluteIndex(const Star& star) {
        return star.index_in_chunk + m_chunkOffsets[calculateChunkIndexByWorldPosition(star.pos)];
    }

private:
    std::vector<Star> m_stars;
    std::array<uint32_t, TOTAL_CHUNKS_COUNT + 1> m_chunkOffsets{};

    // Расчет плоского индекса массива [0...399] с ограничением по границам (std::clamp)
    static uint32_t calculateFlatChunkIndex(IntPoint chunk) {
        int32_t localChunkX = std::clamp(chunk.x + HALF_GRID_WIDTH_CHUNKS, 0, GRID_WIDTH_CHUNKS - 1);
        int32_t localChunkY = std::clamp(chunk.y + HALF_GRID_HEIGHT_CHUNKS, 0, GRID_HEIGHT_CHUNKS - 1);

        return static_cast<uint32_t>(localChunkX + localChunkY * GRID_WIDTH_CHUNKS);
    }

    uint32_t calculateChunkIndexByWorldPosition(FloatPoint worldPos) const {
        return calculateFlatChunkIndex(convertWorldToChunkCoordinates(worldPos));
    }
};
