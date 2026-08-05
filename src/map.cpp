#include "map.hpp"

void Map::loadStars(std::vector<StarHotData> generated_stars) {
    m_stars = std::move(generated_stars);

    if (m_stars.empty()) {
        m_chunk_offsets.fill(0);
        return;
    }

    // 1. Сортируем звезды: сначала по номеру чанка, затем внутри чанка по X и Y
    std::sort(m_stars.begin(), m_stars.end(), [this](const StarHotData& first_star, const StarHotData& second_star) {
        uint32_t first_chunk_index = calculateChunkIndexByWorldPosition(first_star.x, first_star.y);
        uint32_t second_chunk_index = calculateChunkIndexByWorldPosition(second_star.x, second_star.y);

        if (first_chunk_index != second_chunk_index) {
            return first_chunk_index < second_chunk_index;
        }
        if (first_star.x != second_star.x) {
            return first_star.x < second_star.x;
        }
        return first_star.y < second_star.y;
        });

    // 2. Назначаем каждой звезде ее финальный сквозной индекс в векторе
    for (uint16_t star_index = 0; star_index < static_cast<uint16_t>(m_stars.size()); ++star_index) {
        m_stars[star_index].index = star_index;
    }

    // 3. Заполняем массив смещений чанков (CSR формат)
    m_chunk_offsets.fill(0);

    // Подсчитываем количество звезд в каждом чанке
    for (const StarHotData& star : m_stars) {
        uint32_t chunk_index = calculateChunkIndexByWorldPosition(star.x, star.y);
        ++m_chunk_offsets[chunk_index + 1];
    }

    // Вычисляем накопительные суммы смещений
    for (size_t chunk_index = 1; chunk_index <= TOTAL_CHUNKS_COUNT; ++chunk_index) {
        m_chunk_offsets[chunk_index] += m_chunk_offsets[chunk_index - 1];
    }
}
