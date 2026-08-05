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

const StarHotData* Map::findNearestStar(float world_position_x, float world_position_y) const {
    if (m_stars.empty())
        return nullptr;

    // 1. Находим базовый чанк, в который попадает точка
    int32_t base_chunk_x = 0;
    int32_t base_chunk_y = 0;
    convertWorldToChunkCoordinates(world_position_x, world_position_y, base_chunk_x, base_chunk_y);

    // 2. Вычисляем локальные координаты точки внутри чанка в диапазоне [0, CHUNK_SIZE]
    float local_x = world_position_x - static_cast<float>(base_chunk_x) * CHUNK_SIZE_IN_LIGHT_YEARS;
    float local_y = world_position_y - static_cast<float>(base_chunk_y) * CHUNK_SIZE_IN_LIGHT_YEARS;

    // 3. Определяем направление смещения для захвата четырех чанков (квадрат 2x2)
    int32_t offset_x = (local_x < CHUNK_SIZE_IN_LIGHT_YEARS * 0.5f) ? -1 : 1;
    int32_t offset_y = (local_y < CHUNK_SIZE_IN_LIGHT_YEARS * 0.5f) ? -1 : 1;

    // Формируем массив из 4 релевантных чанков для проверки
    std::array<Chunk, 4> chunks_to_check = {
        getChunk(base_chunk_x, base_chunk_y),
        getChunk(base_chunk_x + offset_x, base_chunk_y),
        getChunk(base_chunk_x, base_chunk_y + offset_y),
        getChunk(base_chunk_x + offset_x, base_chunk_y + offset_y)
    };

    uint16_t best_star_index = 0;
    float min_distance_squared = std::numeric_limits<float>::max();
    bool star_found = false;

    // 4. Ищем минимальное расстояние среди звезд выбранных чанков
    for (const Chunk& chunk : chunks_to_check) {
        for (const StarHotData& star : chunk) {
            float delta_x = star.x - world_position_x;
            float delta_y = star.y - world_position_y;
            float distance_squared = (delta_x * delta_x) + (delta_y * delta_y);

            if (distance_squared < min_distance_squared) {
                min_distance_squared = distance_squared;
                best_star_index = star.index;
                star_found = true;
            }
        }
    }

    return &m_stars[best_star_index];
}
