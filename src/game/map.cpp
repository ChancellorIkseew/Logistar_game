#include "map.hpp"
//
#include <algorithm>
#include <limits>
#include <ranges>
#include "engine/math/math.hpp"

void Map::loadStars(std::vector<Star>&& generatedStars) {
    m_stars = std::move(generatedStars);

    if (m_stars.empty()) {
        m_chunkOffsets.fill(0);
        return;
    }
    for (const Star& star : m_stars) {
        assert(Map::isWorldPosInBounds(star.pos));
    }

    // Сортируем звезды: сначала по номеру чанка, затем внутри чанка по Y и X
    std::ranges::sort(m_stars, [](const Star& first, const Star& second) {
        uint32_t firstChunkIndex = calculateChunkIndexByWorldPos(first.pos);
        uint32_t secondChunkIndex = calculateChunkIndexByWorldPos(second.pos);

        if (firstChunkIndex != secondChunkIndex)
            return firstChunkIndex < secondChunkIndex;
        if (first.pos.y != second.pos.y)
            return first.pos.y < second.pos.y;
        return first.pos.x < second.pos.x;
        });

    // Заполняем массив смещений чанков (CSR формат)
    m_chunkOffsets.fill(0);

    // Подсчитываем количество звезд в каждом чанке
    for (const Star& star : m_stars) {
        uint32_t chunkIndex = calculateChunkIndexByWorldPos(star.pos);
        ++m_chunkOffsets[chunkIndex + 1];
    }

    // Вычисляем накопительные суммы смещений
    for (size_t chunk_index = 1; chunk_index <= CHUNKS_COUNT; ++chunk_index) {
        m_chunkOffsets[chunk_index] += m_chunkOffsets[chunk_index - 1];
    }

    // Присваиваем локальные индексы звёздам внутри их чанков
    for (size_t i = 0; i < CHUNKS_COUNT; ++i) {
        const uint32_t chunkStart = m_chunkOffsets[i];
        const uint32_t chunkSize = m_chunkOffsets[i + 1] - chunkStart;
        std::span<Star> chunk(m_stars.data() + chunkStart, chunkSize);

        for (auto&& [index_in_chunk, star] : std::views::enumerate(chunk)) {
            star.index_in_chunk = static_cast<uint16_t>(index_in_chunk);
        }
    }
}

const Star* Map::findNearestStar(FloatPoint worldPos) const noexcept {
    if (m_stars.empty())
        return nullptr;

    const IntPoint baseChunk = fromWorldToChunkCoords(worldPos);

    // Вычисляем локальные координаты точки внутри чанка в диапазоне [0, CHUNK_SIZE]
    float localX = worldPos.x - static_cast<float>(baseChunk.x) * CHUNK_SIZE_LIGHT_YEARS;
    float localY = worldPos.y - static_cast<float>(baseChunk.y) * CHUNK_SIZE_LIGHT_YEARS;

    // Определяем направление смещения для захвата четырех чанков (квадрат 2x2)
    int32_t offsetX = (localX < CHUNK_SIZE_LIGHT_YEARS * 0.5f) ? -1 : 1;
    int32_t offsetY = (localY < CHUNK_SIZE_LIGHT_YEARS * 0.5f) ? -1 : 1;

    // Формируем массив из 4 релевантных чанков для проверки (вышедшие за границы вернут пустой span)
    std::array<Chunk, 4> chunksToCheck = {
        getChunk(baseChunk),
        getChunk(IntPoint(baseChunk.x + offsetX, baseChunk.y)),
        getChunk(IntPoint(baseChunk.x, baseChunk.y + offsetY)),
        getChunk(IntPoint(baseChunk.x + offsetX, baseChunk.y + offsetY))
    };

    const Star* bestStar = nullptr;
    float minDistanceSquared = std::numeric_limits<float>::max();

    // Ищем минимальное расстояние среди звезд выбранных чанков
    for (const Chunk& chunk : chunksToCheck) {
        for (const Star& star : chunk) {
            const FloatPoint delta = star.pos - worldPos;
            float distanceSquared = mh::pow2f(delta.x) + mh::pow2f(delta.y);

            if (distanceSquared < minDistanceSquared) {
                minDistanceSquared = distanceSquared;
                bestStar = &star;
            }
        }
    }

    return bestStar;
}
