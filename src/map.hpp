#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <cstdint>
#include <vector>
#include "galaxy_generator.hpp"

// Чанк теперь является стандартным std::span
using Chunk = std::span<const StarHotData>;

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
    void loadStars(std::vector<StarHotData> generated_stars);

    // Получение чанка по целочисленным координатам чанка (chunk_x, chunk_y)
    Chunk getChunk(int32_t chunk_x, int32_t chunk_y) const {
        if (m_stars.empty())
            return Chunk();

        uint32_t flat_chunk_index = calculateFlatChunkIndex(chunk_x, chunk_y);
        uint32_t start_star_index = m_chunk_offsets[flat_chunk_index];
        uint32_t end_star_index = m_chunk_offsets[flat_chunk_index + 1];

        uint32_t stars_count_in_chunk = end_star_index - start_star_index;

        return Chunk(m_stars.data() + start_star_index, stars_count_in_chunk);
    }

    // Получение чанка напрямую по плавающим мировым координатам (world_x, world_y)
    Chunk getChunkByWorldPosition(float world_position_x, float world_position_y) const {
        int32_t chunk_x = 0, chunk_y = 0;
        convertWorldToChunkCoordinates(world_position_x, world_position_y, chunk_x, chunk_y);
        return getChunk(chunk_x, chunk_y);
    }

    // Доступ к конкретной звезде по ее сквозному индексу за O(1)
    const StarHotData& getStarByIndex(uint16_t star_index) const {
        return m_stars[star_index];
    }

    // Полный доступ ко всем звездам карты (для итерации или рендеринга всей галактики)
    std::span<const StarHotData> allStars() const {
        return m_stars;
    }

    // Перевод мировых float-координат в целочисленные координаты чанка
    static void convertWorldToChunkCoordinates(float world_position_x, float world_position_y,
        int32_t& out_chunk_x, int32_t& out_chunk_y) {
        out_chunk_x = static_cast<int32_t>(std::floor(world_position_x / CHUNK_SIZE_IN_LIGHT_YEARS));
        out_chunk_y = static_cast<int32_t>(std::floor(world_position_y / CHUNK_SIZE_IN_LIGHT_YEARS));
    }

    const StarHotData* findNearestStar(float world_position_x, float world_position_y) const;

private:
    std::vector<StarHotData> m_stars;
    std::array<uint32_t, TOTAL_CHUNKS_COUNT + 1> m_chunk_offsets{};

    // Расчет плоского индекса массива [0...399] с ограничением по границам (std::clamp)
    static uint32_t calculateFlatChunkIndex(int32_t chunk_x, int32_t chunk_y) {
        int32_t local_chunk_x = std::clamp(chunk_x + HALF_GRID_WIDTH_CHUNKS, 0, GRID_WIDTH_CHUNKS - 1);
        int32_t local_chunk_y = std::clamp(chunk_y + HALF_GRID_HEIGHT_CHUNKS, 0, GRID_HEIGHT_CHUNKS - 1);

        return static_cast<uint32_t>(local_chunk_y * GRID_WIDTH_CHUNKS + local_chunk_x);
    }

    uint32_t calculateChunkIndexByWorldPosition(float world_position_x, float world_position_y) const {
        int32_t chunk_x = 0, chunk_y = 0;
        convertWorldToChunkCoordinates(world_position_x, world_position_y, chunk_x, chunk_y);
        return calculateFlatChunkIndex(chunk_x, chunk_y);
    }
};
