#include "map.hpp"
//
#include <algorithm>
#include <ranges>
#include "engine/math/math.hpp"

void Map::loadStars(std::vector<Star> generatedStars) {
    m_stars = std::move(generatedStars);

    if (m_stars.empty()) {
        m_chunkOffsets.fill(0);
        return;
    }

    // 1. Сортируем звезды: сначала по номеру чанка, затем внутри чанка по X и Y
    std::sort(m_stars.begin(), m_stars.end(), [this](const Star& first, const Star& second) {
        uint32_t first_chunk_index = calculateChunkIndexByWorldPosition(first.pos);
        uint32_t second_chunk_index = calculateChunkIndexByWorldPosition(second.pos);

        if (first_chunk_index != second_chunk_index)
            return first_chunk_index < second_chunk_index;
        if (first.pos.y != second.pos.y)
            return first.pos.y < second.pos.y;
        return first.pos.x < second.pos.x;
        });

    // 3. Заполняем массив смещений чанков (CSR формат)
    m_chunkOffsets.fill(0);

    // Подсчитываем количество звезд в каждом чанке
    for (const Star& star : m_stars) {
        uint32_t chunkIndex = calculateChunkIndexByWorldPosition(star.pos);
        ++m_chunkOffsets[chunkIndex + 1];
    }

    // Вычисляем накопительные суммы смещений
    for (size_t chunk_index = 1; chunk_index <= TOTAL_CHUNKS_COUNT; ++chunk_index) {
        m_chunkOffsets[chunk_index] += m_chunkOffsets[chunk_index - 1];
    }

    for (size_t i = 0; i < TOTAL_CHUNKS_COUNT; ++i) {
        const uint32_t chunkStart = m_chunkOffsets[i];
        const uint32_t chunkSize = m_chunkOffsets[i + 1] - chunkStart;
        std::span<Star> chunk(m_stars.data() + chunkStart, chunkSize);
        for (auto&& [index_in_chunk, star] : std::views::enumerate(chunk)) {
            star.index_in_chunk = index_in_chunk;
        }
    }
}

const Star* Map::findNearestStar(FloatPoint worldPos) const {
    if (m_stars.empty())
        return nullptr;

    const IntPoint baseChunk = convertWorldToChunkCoordinates(worldPos);

    // 2. Вычисляем локальные координаты точки внутри чанка в диапазоне [0, CHUNK_SIZE]
    float localX = worldPos.x - static_cast<float>(baseChunk.x) * CHUNK_SIZE_IN_LIGHT_YEARS;
    float localY = worldPos.y - static_cast<float>(baseChunk.y) * CHUNK_SIZE_IN_LIGHT_YEARS;

    // 3. Определяем направление смещения для захвата четырех чанков (квадрат 2x2)
    int32_t offsetX = (localX < CHUNK_SIZE_IN_LIGHT_YEARS * 0.5f) ? -1 : 1;
    int32_t offsetY = (localY < CHUNK_SIZE_IN_LIGHT_YEARS * 0.5f) ? -1 : 1;

    // Формируем массив из 4 релевантных чанков для проверки
    std::array<Chunk, 4> chunksToCheck = {
        getChunk(baseChunk),
        getChunk(IntPoint(baseChunk.x + offsetX, baseChunk.y)),
        getChunk(IntPoint(baseChunk.x, baseChunk.y + offsetY)),
        getChunk(IntPoint(baseChunk.x + offsetX, baseChunk.y + offsetY))
    };

    const Star* bestStar = nullptr;
    float minDistanceSquared = std::numeric_limits<float>::max();
    bool starFound = false;

    // 4. Ищем минимальное расстояние среди звезд выбранных чанков
    for (const Chunk& chunk : chunksToCheck) {
        for (const Star& star : chunk) {
            const FloatPoint delta = star.pos - worldPos;
            float distanceSquared = mh::pow2f(delta.x) + mh::pow2f(delta.y);

            if (distanceSquared < minDistanceSquared) {
                minDistanceSquared = distanceSquared;
                bestStar = &star;
                starFound = true;
            }
        }
    }

    return bestStar;
}
