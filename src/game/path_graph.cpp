#include "path_graph.hpp"
//
#include <algorithm>
#include <array>
#include <ranges>
#include "hspace_grid.hpp"
#include "transit.hpp"

// Допустимая эвристика A* (ИНВАРИАНТ 3): максимальный бонус 255 -> invBonus=257.
static constexpr uint32_t heuristicTicks(FloatPoint a, FloatPoint b, uint8_t hdPower) noexcept {
    if (hdPower == 0) return 0;
    const FloatPoint d = b - a;
    const double dist = std::sqrt(double(d.x) * double(d.x) + double(d.y) * double(d.y));
    const double minSumInv = (dist / double(HSpaceGrid::TILE)) * 257.0;
    const double den = 65536.0 * double(hdPower);
    const double num = double(HSpaceGrid::TILE) * double(transit::INV_BASE_HYPERSPEED) * minSumInv;
    return uint32_t(num / den);
}

// Перевод sumInvBonus в тики для произвольного hdPower (ИНВАРИАНТ 1).
static constexpr uint32_t ticksFromSumInv(uint64_t sumInv, uint8_t hdPower) noexcept {
    if (hdPower == 0) return 0;
    constexpr uint64_t TILE_INT = uint64_t(HSpaceGrid::TILE);
    constexpr uint64_t INV_BONUS_ONE = 1ull << 16;
    return uint32_t((TILE_INT * transit::INV_BASE_HYPERSPEED * sumInv)
        / (INV_BONUS_ONE * uint64_t(hdPower)));
}

// Ленивый сброс узла через счётчик поколений: O(1) вместо memset.
static inline void ensureGen(PathGraph::SearchWorkspace& ws,
    PathGraph::StarId s, uint16_t gen) noexcept {
    if (ws.generation[s] != gen) {
        ws.generation[s] = gen;
        ws.gScore[s] = 0xFFFFFFFFu;
        ws.parent[s] = PathGraph::INVALID_STAR;
    }
}

using OpenNode = PathGraph::SearchWorkspace::OpenNode;
static inline bool openLess(const OpenNode& a, const OpenNode& b) noexcept {
    return a.f > b.f; // max-heap -> pop min
}

// Определение индекса октанта (0..7) по вектору направления без тригонометрии.
static constexpr uint8_t getOctant(FloatPoint d) noexcept {
    const bool sx = d.x < 0.0f;
    const bool sy = d.y < 0.0f;
    const bool steep = std::abs(d.y) > std::abs(d.x);
    return uint8_t((uint8_t(sx) << 2) | (uint8_t(sy) << 1) | uint8_t(steep));
}

PathGraph::SearchResult PathGraph::findPath(const HSpaceGrid& grid,
    Query q, std::vector<StarId>& outPath, SearchWorkspace& ws) const {
    outPath.clear();
    const size_t n = m_starPositions.size();
    if (q.hdPower == 0 || q.start >= n || q.goal >= n) return { false, 0 };
    if (q.start == q.goal) { outPath.push_back(q.start); return { true, 0 }; }

    // Шаг 1: прямой прыжок start -> goal как верхняя граница отсечения.
    SearchResult bestResult{ false, 0xFFFFFFFFu };
    const auto direct = transit::computePathTransital(
        grid, m_starPositions[q.start], m_starPositions[q.goal], q.hdPower);
    if (direct.transital) {
        bestResult = { true, direct.travelTicks };
        outPath = { q.start, q.goal };
    }

    // Шаг 2: A* по секторальному k-NN графу звёзд.
    ++ws.generationCounter;
    if (ws.generationCounter == 0) {
        std::ranges::fill(ws.generation, uint16_t(0));
        ws.generationCounter = 1;
    }
    const uint16_t gen = ws.generationCounter;
    ws.openSet.clear();

    ensureGen(ws, q.start, gen);
    ensureGen(ws, q.goal, gen);
    ws.gScore[q.start] = 0;

    const uint32_t h0 = heuristicTicks(m_starPositions[q.start], m_starPositions[q.goal], q.hdPower);
    ws.openSet.push_back({ h0, 0, q.start });

    uint32_t bestExitCost = bestResult.travelTicks; // верхняя граница A*

    while (!ws.openSet.empty()) {
        std::ranges::pop_heap(ws.openSet, openLess);
        const auto [f, g, u] = ws.openSet.back();
        ws.openSet.pop_back();

        if (g > ws.gScore[u]) continue; // устаревшая запись
        if (f >= bestExitCost) break;   // отсечение по верхней границе

        if (u == q.goal) {
            bestExitCost = g;
            break;
        }

        const uint32_t begin = m_edgeOffsets[u];
        const uint32_t end = m_edgeOffsets[u + 1];
        for (uint32_t i = begin; i < end; ++i) {
            const Edge& e = m_edges[i];
            if (uint16_t(q.hdPower) * uint16_t(e.minBonus) < PASS_THRESHOLD) continue;
            ensureGen(ws, e.targetStar, gen);
            const uint32_t ng = g + ticksFromSumInv(e.sumInvBonus, q.hdPower);
            if (ng >= ws.gScore[e.targetStar] || ng >= bestExitCost) continue;
            ws.gScore[e.targetStar] = ng;
            ws.parent[e.targetStar] = u;
            const uint32_t h = heuristicTicks(m_starPositions[e.targetStar],
                m_starPositions[q.goal], q.hdPower);
            ws.openSet.push_back({ ng + h, ng, e.targetStar });
            std::ranges::push_heap(ws.openSet, openLess);
        }
    }

    // Шаг 3: восстановление и спрямление пути, если A* нашёл маршрут быстрее прямого прыжка.
    if (ws.gScore[q.goal] < bestResult.travelTicks) {
        ws.rawPath.clear();
        const size_t maxSteps = n;
        for (StarId cur = q.goal; cur != INVALID_STAR && ws.rawPath.size() <= maxSteps; cur = ws.parent[cur]) {
            ws.rawPath.push_back(cur);
            if (cur == q.start) break;
        }
        std::ranges::reverse(ws.rawPath);
        const uint32_t smoothedTicks = smoothPath(grid, q.hdPower, outPath, ws);
        bestResult = { true, smoothedTicks };
    }
    return bestResult;
}

static constexpr uint8_t SMOOTH_MIN_BONUS = 4;  // Мин. бонус коридора, при котором разрешено спрямление
static constexpr size_t  SMOOTH_LOOKAHEAD = 20; // Макс. число шагов вперёд при спрямлении

// Облегчённый String Pulling по порогу minBonus (без предварительного подсчёта prefixSumInv).
uint32_t PathGraph::smoothPath(const HSpaceGrid& grid, uint8_t hdPower,
    std::vector<StarId>& outPath, const SearchWorkspace& ws) const {
    outPath.clear();
    const size_t pathSize = ws.rawPath.size();
    if (pathSize == 0) return 0;

    outPath.push_back(ws.rawPath[0]);
    if (pathSize == 1) return 0;

    uint64_t totalSumInv = 0;
    size_t currIdx = 0;

    while (currIdx + 1 < pathSize) {
        size_t bestNext = currIdx + 1;
        uint64_t bestSegSumInv = 0;
        const size_t maxProbe = std::min(pathSize - 1, currIdx + SMOOTH_LOOKAHEAD);

        for (size_t probe = maxProbe; probe > currIdx + 1; --probe) {
            const auto shortcut = transit::computePathTransital(
                grid, m_starPositions[ws.rawPath[currIdx]], m_starPositions[ws.rawPath[probe]], hdPower);

            if (shortcut.transital && shortcut.minBonus >= SMOOTH_MIN_BONUS) {
                bestNext = probe;
                bestSegSumInv = shortcut.sumInvBonus;
                break;
            }
        }

        if (bestNext == currIdx + 1) {
            const auto step = transit::computePathTransital(
                grid, m_starPositions[ws.rawPath[currIdx]], m_starPositions[ws.rawPath[bestNext]], hdPower);
            bestSegSumInv = step.sumInvBonus;
        }

        outPath.push_back(ws.rawPath[bestNext]);
        totalSumInv += bestSegSumInv;
        currIdx = bestNext;
    }

    return ticksFromSumInv(totalSumInv, hdPower);
}

void PathGraph::prepareWorkspace(SearchWorkspace& ws) const {
    const size_t n = m_starPositions.size();
    ws.gScore.assign(n, 0xFFFFFFFFu);
    ws.parent.assign(n, INVALID_STAR);
    ws.generation.assign(n, 0);
    ws.openSet.reserve(n);
    ws.rawPath.reserve(512);
    ws.generationCounter = 0;
}

void PathGraph::cachePositions(const Map& map) {
    m_starPositions.resize(map.allStars().size());
    for (size_t i = 0; i < map.allStars().size(); ++i)
        m_starPositions[i] = map.allStars()[i].pos;
}

void PathGraph::build(const Map& map, const HSpaceGrid& grid) {
    cachePositions(map);
    buildAtRadius(map, grid);
}

static constexpr uint8_t OCTANTS_COUNT = 8;
static constexpr uint8_t PER_OCTANT_LIMIT = 2; // Макс. 16 рёбер на звезду во все стороны

void PathGraph::buildAtRadius(const Map& map, const HSpaceGrid& grid) {
    const size_t n = m_starPositions.size();
    m_edgeOffsets.assign(n + 1, 0);
    m_edges.clear();
    m_edges.reserve(n * OCTANTS_COUNT * PER_OCTANT_LIMIT);

    for (StarId src = 0; src < n; ++src) {
        m_edgeOffsets[src] = uint32_t(m_edges.size());
        fillEdgesForStar(map, grid, src);
    }
    m_edgeOffsets[n] = uint32_t(m_edges.size());
}

static constexpr uint8_t PRE_TRACE_LIMIT = 4; // Сколько ближних кандидатов проверять лучом в октанте
static constexpr float   MAX_EDGE_DIST2 = 85.0f * 85.0f;

void PathGraph::fillEdgesForStar(const Map& map, const HSpaceGrid& grid, StarId src) {
    struct Cand { float d2; StarId sid; };
    struct TracedCand { uint8_t minBonus; uint32_t sumInvBonus; StarId sid; };
    // Грязно, но допустимо переработать позже
    static thread_local std::array<std::vector<Cand>, OCTANTS_COUNT> octants;
    static thread_local std::vector<TracedCand> traced;
    for (auto& bucket : octants) bucket.clear();

    const FloatPoint posSrc = m_starPositions[src];
    const IntPoint center = Map::fromWorldToChunkCoords(posSrc);
    constexpr int32_t WINDOW_RADIUS = 1; // Окна 3x3 (до 113 св. лет) достаточно для шага 85 св. лет

    for (int32_t dy = -WINDOW_RADIUS; dy <= WINDOW_RADIUS; ++dy) {
        const int32_t cy = center.y + dy;
        if (cy < 0 || cy >= Map::GRID_SIZE.y) continue;
        for (int32_t dx = -WINDOW_RADIUS; dx <= WINDOW_RADIUS; ++dx) {
            const int32_t cx = center.x + dx;
            if (cx < 0 || cx >= Map::GRID_SIZE.x) continue;
            const Chunk chunk = map.getChunk({ cx, cy });
            if (chunk.empty()) continue;
            const StarId base = map.getStarAbsoluteIndex(chunk[0]);
            for (uint16_t i = 0; i < chunk.size(); ++i) {
                const StarId sid = base + i;
                if (sid == src) continue;

                const FloatPoint d = m_starPositions[sid] - posSrc;
                const float d2 = d.x * d.x + d.y * d.y;
                if (d2 > MAX_EDGE_DIST2) continue;

                octants[getOctant(d)].push_back({ d2, sid });
            }
        }
    }

    for (auto& bucket : octants) {
        if (bucket.size() > PRE_TRACE_LIMIT) {
            std::nth_element(bucket.begin(), bucket.begin() + PRE_TRACE_LIMIT, bucket.end(),
                [](const Cand& a, const Cand& b) noexcept { return a.d2 < b.d2; });
            bucket.resize(PRE_TRACE_LIMIT);
        }

        traced.clear();
        for (const Cand& cand : bucket) {
            const auto seg = transit::computePathTransital(grid, posSrc, m_starPositions[cand.sid], 255);
            if (!seg.transital) continue;
            traced.push_back({ seg.minBonus, seg.sumInvBonus, cand.sid });
        }

        // Оставляем до PER_OCTANT_LIMIT лучших по проходимости (макс. minBonus, затем мин. sumInvBonus)
        if (traced.size() > PER_OCTANT_LIMIT) {
            std::nth_element(traced.begin(), traced.begin() + PER_OCTANT_LIMIT, traced.end(),
                [](const TracedCand& a, const TracedCand& b) noexcept {
                    if (a.minBonus != b.minBonus) return a.minBonus > b.minBonus;
                    return a.sumInvBonus < b.sumInvBonus;
                });
            traced.resize(PER_OCTANT_LIMIT);
        }

        for (const TracedCand& t : traced) {
            m_edges.emplace_back(t.sid, t.minBonus, t.sumInvBonus);
        }
    }
}
