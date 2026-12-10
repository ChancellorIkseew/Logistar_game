#include "hspace_graph.hpp"
//
#include <algorithm>
#include <cmath>
#include <limits>
#include <ranges>
#include "engine/custom_stl/flat_hash_map.hpp"
#include "hspace_grid.hpp"
#include "transit.hpp"

void HSpaceGraph::cacheStarPositions(const Map& map) {
    const auto allStars = map.allStars();
    m_starPositions.resize(allStars.size());
    for (size_t i = 0; i < allStars.size(); ++i) {
        m_starPositions[i] = allStars[i].pos;
    }
}

void HSpaceGraph::selectHubs(const Map& map, const HSpaceGrid& grid) {
    m_hubs.clear();
    m_chunkHubIds.clear();
    m_chunkHubs.fill({});
    m_hubs.reserve(TOTAL_CHUNKS * 2);
    m_chunkHubIds.reserve(TOTAL_CHUNKS * 2);

    // Минимальный квадрат расстояния между хабами внутри одного чанка 80x80 св. лет
    constexpr float MIN_HUB_SEP2 = 20.0f * 20.0f;

    for (int32_t cy = 0; cy < Map::GRID_SIZE.y; ++cy) {
        for (int32_t cx = 0; cx < Map::GRID_SIZE.x; ++cx) {
            const uint16_t chunkIdx = uint16_t(cx + cy * Map::GRID_SIZE.x);
            auto& range = m_chunkHubs[chunkIdx];
            range.hubOffset = uint16_t(m_chunkHubIds.size());
            range.hubCount = 0;

            const Chunk chunkStars = map.getChunk({ cx, cy });
            if (chunkStars.empty()) continue;

            // Первый индекс звезды этого чанка в глобальном массиве Map
            const StarId baseStarId = map.getStarAbsoluteIndex(chunkStars[0]);
            const uint16_t count = uint16_t(chunkStars.size());

            auto addHub = [&](StarId sid) {
                const HubId hid = HubId(m_hubs.size());
                m_hubs.push_back({ sid, chunkIdx, m_starPositions[sid] });
                m_chunkHubIds.push_back(hid);
                range.hubCount++;
            };

            // Хаб №1: звезда с максимальным бонусом проходимости (гравитационный центр чанка)
            StarId bestStar = baseStarId;
            uint8_t bestBonus = 0;
            for (uint16_t i = 0; i < count; ++i) {
                const StarId sid = baseStarId + i;
                const IntPoint cell = HSpaceGrid::worldToCell(m_starPositions[sid]);
                const uint8_t bonus = grid.at(cell.x, cell.y);
                if (bonus > bestBonus) {
                    bestBonus = bonus;
                    bestStar = sid;
                }
            }
            addHub(bestStar);

            if (count == 1) continue;

            // Хаб №2: звезда, максимально удалённая от Хаба №1 (ловит выход на соседние сектора)
            StarId secondStar = INVALID_STAR;
            float maxDist2 = 0.0f;
            const FloatPoint p1 = m_starPositions[bestStar];

            for (uint16_t i = 0; i < count; ++i) {
                const StarId sid = baseStarId + i;
                if (sid == bestStar) continue;
                const FloatPoint d = m_starPositions[sid] - p1;
                const float d2 = d.x * d.x + d.y * d.y;
                if (d2 > maxDist2) {
                    maxDist2 = d2;
                    secondStar = sid;
                }
            }
            if (secondStar != INVALID_STAR && maxDist2 > MIN_HUB_SEP2) {
                addHub(secondStar);
            }

            // Хаб №3: звезда, максимизирующая произведение расстояний до Хаба №1 и Хаба №2
            if (range.hubCount == 2 && count >= 3) {
                StarId thirdStar = INVALID_STAR;
                float maxScore = 0.0f;
                const FloatPoint p2 = m_starPositions[secondStar];

                for (uint16_t i = 0; i < count; ++i) {
                    const StarId sid = baseStarId + i;
                    if (sid == bestStar || sid == secondStar) continue;
                    const FloatPoint d1 = m_starPositions[sid] - p1;
                    const FloatPoint d2 = m_starPositions[sid] - p2;
                    const float score = (d1.x * d1.x + d1.y * d1.y) * (d2.x * d2.x + d2.y * d2.y);
                    if (score > maxScore) {
                        maxScore = score;
                        thirdStar = sid;
                    }
                }
                if (thirdStar != INVALID_STAR && maxScore > MIN_HUB_SEP2 * MIN_HUB_SEP2) {
                    addHub(thirdStar);
                }
            }
        }
    }
}

void HSpaceGraph::buildLayer(size_t layerIdx, const Map& map, const HSpaceGrid& grid) {
    GraphLayer& layer = m_layers[layerIdx];
    const uint8_t hdPower = layerThresholdHdPower(layerIdx);
    const size_t numHubs = m_hubs.size();
    const size_t numStars = m_starPositions.size();

    layer.edgeOffsets.assign(numHubs + 1, 0);
    layer.edges.clear();
    layer.edgePaths.clear();

    if (numHubs == 0 || numStars == 0) return;

    // Карта StarId -> HubId (INVALID_HUB, если звезда не является хабом)
    std::vector<HubId> starToHub(numStars, INVALID_HUB);
    for (HubId h = 0; h < numHubs; ++h) {
        starToHub[m_hubs[h].starId] = h;
    }

    // Рабочие буферы локального Дейкстры (переиспользуются между всеми хабами)
    constexpr uint32_t INF = std::numeric_limits<uint32_t>::max();
    std::vector<uint32_t> distTicks(numStars, INF);
    std::vector<uint64_t> distSumInv(numStars, 0);
    std::vector<StarId>   parentStar(numStars, INVALID_STAR);
    std::vector<uint8_t>  settled(numStars, 0);
    std::vector<StarId>   visitedStars;
    visitedStars.reserve(512);

    std::vector<HeapNode> pq;
    pq.reserve(512);

    struct NeighborCand {
        float  dist2;
        StarId star;
    };
    std::vector<NeighborCand> neighbors;
    neighbors.reserve(64);

    std::vector<StarId> localCandidates;
    std::vector<StarId> targetHubStars;
    std::vector<StarId> tempPath;

    // Кэш трассировки пар (u, v) в рамках одного слоя: ключ = (min(u, v) << 16) | max(u, v)
    FlatHashMap<uint32_t, transit::PathResult> pairCache;
    pairCache.reserve(numStars * 16);

    auto querySegment = [&](StarId a, StarId b) -> transit::PathResult {
        const uint32_t lo = mh::min(a, b);
        const uint32_t hi = mh::max(a, b);
        const uint32_t key = (lo << 16) | hi;

        const auto it = pairCache.find(key);
        if (it != pairCache.end()) {
            return it->second;
        }
        const auto result = transit::computePathTransital(
            grid, m_starPositions[a], m_starPositions[b], hdPower);
        pairCache.emplace(key, result);
        return result;
    };

    // Радиус одного шага: 115 св. лет (чуть больше диагонали чанка 80 * sqrt(2) ≈ 113.1)
    constexpr float  MAX_STEP_DIST2 = 115.0f * 115.0f;
    constexpr size_t MAX_NEIGHBORS = 24;

    for (HubId srcHub = 0; srcHub < numHubs; ++srcHub) {
        layer.edgeOffsets[srcHub] = uint32_t(layer.edges.size());

        const HubNode& srcNode = m_hubs[srcHub];
        const IntPoint centerChunk(
            srcNode.chunkIdx % Map::GRID_SIZE.x,
            srcNode.chunkIdx / Map::GRID_SIZE.x);

        // 1. Собираем звёзды и целевые хабы в окне 3x3 чанка (-1..1) напрямую из Map
        localCandidates.clear();
        targetHubStars.clear();

        for (int32_t dy = -1; dy <= 1; ++dy) {
            const int32_t cy = centerChunk.y + dy;
            if (cy < 0 || cy >= Map::GRID_SIZE.y) continue;

            for (int32_t dx = -1; dx <= 1; ++dx) {
                const int32_t cx = centerChunk.x + dx;
                if (cx < 0 || cx >= Map::GRID_SIZE.x) continue;

                const Chunk chunkStars = map.getChunk({ cx, cy });
                if (chunkStars.empty()) continue;

                const StarId baseSid = map.getStarAbsoluteIndex(chunkStars[0]);
                const uint16_t count = uint16_t(chunkStars.size());

                for (uint16_t i = 0; i < count; ++i) {
                    const StarId sid = baseSid + i;
                    localCandidates.push_back(sid);

                    const HubId hid = starToHub[sid];
                    if (hid != INVALID_HUB && hid != srcHub) {
                        targetHubStars.push_back(sid);
                    }
                }
            }
        }

        if (targetHubStars.empty()) continue;

        // 2. Очищаем только затронутые на прошлой итерации вершины
        for (StarId s : visitedStars) {
            distTicks[s] = INF;
            parentStar[s] = INVALID_STAR;
            settled[s] = 0;
        }
        visitedStars.clear();
        pq.clear();

        distTicks[srcNode.starId] = 0;
        distSumInv[srcNode.starId] = 0;
        visitedStars.push_back(srcNode.starId);
        pq.push_back({ 0, srcNode.starId });

        size_t remainingHubs = targetHubStars.size();

        // 3. Локальный Дейкстра с отсечением по MAX_NEIGHBORS и ранним выходом
        while (!pq.empty() && remainingHubs > 0) {
            std::ranges::pop_heap(pq, HeapNode::cmp);
            const auto [currTicks, u] = pq.back();
            pq.pop_back();

            if (settled[u]) continue;
            settled[u] = 1;

            if (u != srcNode.starId && starToHub[u] != INVALID_HUB) {
                --remainingHubs;
                if (remainingHubs == 0) break;
            }

            const FloatPoint posU = m_starPositions[u];

            neighbors.clear();
            for (StarId v : localCandidates) {
                if (v == u || settled[v]) continue;
                const FloatPoint d = m_starPositions[v] - posU;
                const float d2 = d.x * d.x + d.y * d.y;
                if (d2 <= MAX_STEP_DIST2) {
                    neighbors.push_back({ d2, v });
                }
            }

            if (neighbors.size() > MAX_NEIGHBORS) {
                std::nth_element(neighbors.begin(), neighbors.begin() + MAX_NEIGHBORS, neighbors.end(),
                    [](const NeighborCand& a, const NeighborCand& b) noexcept { return a.dist2 < b.dist2; });
                neighbors.resize(MAX_NEIGHBORS);
            }

            for (const auto& nb : neighbors) {
                const StarId v = nb.star;
                const auto res = querySegment(u, v);
                if (!res.transital) continue;

                const uint32_t newTicks = currTicks + res.travelTicks;
                if (newTicks < distTicks[v]) {
                    if (distTicks[v] == INF) {
                        visitedStars.push_back(v);
                    }
                    distTicks[v] = newTicks;
                    distSumInv[v] = distSumInv[u] + res.sumInvBonus;
                    parentStar[v] = u;
                    pq.push_back({ newTicks, v });
                    std::ranges::push_heap(pq, HeapNode::cmp);
                }
            }
        }

        // 4. Записываем рёбра до всех достигнутых хабов
        for (StarId cand : targetHubStars) {
            if (distTicks[cand] == INF) continue;

            tempPath.clear();
            for (StarId curr = cand; curr != srcNode.starId && curr != INVALID_STAR; curr = parentStar[curr]) {
                tempPath.push_back(curr);
            }
            if (tempPath.size() > 255) continue;

            std::ranges::reverse(tempPath);

            HubEdge edge{};
            edge.targetHub = starToHub[cand];
            edge.pathOffset = uint16_t(layer.edgePaths.size());
            edge.pathLen = uint8_t(tempPath.size());
            edge.sumInvBonus = uint32_t(distSumInv[cand]);

            layer.edgePaths.insert(layer.edgePaths.end(), tempPath.begin(), tempPath.end());
            layer.edges.push_back(edge);
        }
    }

    layer.edgeOffsets[numHubs] = uint32_t(layer.edges.size());
}

void HSpaceGraph::build(const Map& map, const HSpaceGrid& grid) {
    cacheStarPositions(map);
    selectHubs(map, grid);
    for (size_t layer = 0; layer < NUM_LAYERS; ++layer) {
        buildLayer(layer, map, grid);
    }
}

void HSpaceGraph::prepareWorkspace(SearchWorkspace& ws) const {
    const size_t numHubs = m_hubs.size();
    constexpr uint32_t INF = std::numeric_limits<uint32_t>::max();

    ws.localStars.reserve(1024);
    ws.localHubs.reserve(32);
    ws.localDistTicks.reserve(1024);
    ws.localDistSumInv.reserve(1024);
    ws.localParent.reserve(1024);
    ws.localPq.reserve(1024);

    ws.startLinks.reserve(32);
    ws.startLinkChains.reserve(256);
    ws.goalLinks.reserve(32);
    ws.goalLinkChains.reserve(256);

    ws.gScore.assign(numHubs, INF);
    ws.parentHub.assign(numHubs, INVALID_HUB);
    ws.parentEdgeIdx.assign(numHubs, 0);
    ws.startLinkIdx.assign(numHubs, -1);
    ws.goalHubCost.assign(numHubs, INF);
    ws.goalLinkIdx.assign(numHubs, -1);
    ws.visitedGen.assign(numHubs, 0);
    ws.openSet.reserve(numHubs);
    ws.generation = 0;

    ws.hubSequence.reserve(128);
    ws.rawPath.reserve(512);
    ws.prefixSumInv.reserve(512);
}

static constexpr uint32_t calcTicksFromSumInv(uint64_t sumInvBonus, uint8_t hdPower) noexcept {
    if (hdPower == 0) return 0;
    constexpr uint64_t TILE_INT = uint64_t(HSpaceGrid::TILE);
    constexpr uint64_t INV_BONUS_ONE = 1ull << 16;
    const uint64_t den = INV_BONUS_ONE * uint64_t(hdPower);
    const uint64_t num = TILE_INT * transit::INV_BASE_HYPERSPEED * sumInvBonus;
    return uint32_t(num / den);
}

static uint32_t heuristicTicks(FloatPoint a, FloatPoint b, uint8_t hdPower) noexcept {
    if (hdPower == 0) return 0;
    const FloatPoint d = b - a;
    const float dist = std::sqrt(d.x * d.x + d.y * d.y);
    // Оптимистичная оценка: 1 тайл на шаг при максимальном бонусе 255 (INV_BONUS_TABLE[255] = 257)
    const double cells = double(dist) / double(HSpaceGrid::TILE);
    const double minSumInv = cells * 257.0;
    const double den = 65536.0 * double(hdPower);
    const double num = double(HSpaceGrid::TILE) * double(transit::INV_BASE_HYPERSPEED) * minSumInv;
    return uint32_t(num / den);
}

HSpaceGraph::SearchResult HSpaceGraph::findPath(
    const Map& map, const HSpaceGrid& grid,
    StarId start, StarId goal, uint8_t hdPower,
    std::vector<StarId>& outPath, SearchWorkspace& ws) const
{
    outPath.clear();
    const size_t numStars = m_starPositions.size();
    if (hdPower == 0 || start >= numStars || goal >= numStars)
        return { false, 0 };
    if (start == goal) {
        outPath.push_back(start);
        return { true, 0 };
    }

    const FloatPoint posStart = m_starPositions[start];
    const FloatPoint posGoal = m_starPositions[goal];

    // 1. Проверяем прямой прыжок start -> goal как базовую верхнюю границу (upper bound)
    SearchResult bestResult{ false, std::numeric_limits<uint32_t>::max() };
    const auto directRes = transit::computePathTransital(grid, posStart, posGoal, hdPower);
    if (directRes.transital) {
        bestResult = { true, directRes.travelTicks };
        outPath.push_back(start);
        outPath.push_back(goal);
    }

    const size_t numHubs = m_hubs.size();
    if (numHubs == 0) return bestResult;

    const GraphLayer& layer = m_layers[selectLayer(hdPower)];

    // 2. Zero-allocation локальный поиск путей до хабов в окне 3x3 чанка
    auto collectLocalHubLinks = [&](StarId anchorStar,
        std::vector<HubLinkMeta>& outLinks,
        std::vector<StarId>& outChains)
    {
        outLinks.clear();
        outChains.clear();
        ws.localStars.clear();
        ws.localHubs.clear();

        const IntPoint centerChunk = Map::fromWorldToChunkCoords(m_starPositions[anchorStar]);

        for (int32_t dy = -1; dy <= 1; ++dy) {
            const int32_t cy = centerChunk.y + dy;
            if (cy < 0 || cy >= Map::GRID_SIZE.y) continue;
            for (int32_t dx = -1; dx <= 1; ++dx) {
                const int32_t cx = centerChunk.x + dx;
                if (cx < 0 || cx >= Map::GRID_SIZE.x) continue;

                const Chunk chunkStars = map.getChunk({ cx, cy });
                if (!chunkStars.empty()) {
                    const StarId baseSid = map.getStarAbsoluteIndex(chunkStars[0]);
                    const uint16_t count = uint16_t(chunkStars.size());
                    for (uint16_t i = 0; i < count; ++i) {
                        ws.localStars.push_back(baseSid + i);
                    }
                }

                const auto chunkHubs = getChunkHubs({ cx, cy });
                ws.localHubs.insert(ws.localHubs.end(), chunkHubs.begin(), chunkHubs.end());
            }
        }

        if (ws.localHubs.empty()) return;

        const size_t n = ws.localStars.size();
        int32_t startIdx = -1;
        for (size_t i = 0; i < n; ++i) {
            if (ws.localStars[i] == anchorStar) {
                startIdx = int32_t(i);
                break;
            }
        }
        if (startIdx < 0) return;

        constexpr uint32_t INF = std::numeric_limits<uint32_t>::max();
        ws.localDistTicks.assign(n, INF);
        ws.localDistSumInv.assign(n, 0);
        ws.localParent.assign(n, -1);
        ws.localPq.clear();

        ws.localDistTicks[startIdx] = 0;
        ws.localDistSumInv[startIdx] = 0;
        ws.localPq.push_back({ 0, uint32_t(startIdx) });

        constexpr float MAX_STEP_D2 = 115.0f * 115.0f;

        while (!ws.localPq.empty()) {
            std::ranges::pop_heap(ws.localPq, HeapNode::cmp);
            const auto [d, u] = ws.localPq.back();
            ws.localPq.pop_back();
            if (d > ws.localDistTicks[u]) continue;

            const FloatPoint posU = m_starPositions[ws.localStars[u]];
            for (size_t v = 0; v < n; ++v) {
                if (int32_t(v) == u) continue;
                const FloatPoint delta = m_starPositions[ws.localStars[v]] - posU;
                if (delta.x * delta.x + delta.y * delta.y > MAX_STEP_D2) continue;

                const auto res = transit::computePathTransital(
                    grid, posU, m_starPositions[ws.localStars[v]], hdPower);
                if (!res.transital) continue;

                const uint64_t nextSumInv = ws.localDistSumInv[u] + res.sumInvBonus;
                const uint32_t nextTicks = calcTicksFromSumInv(nextSumInv, hdPower);

                if (nextTicks < ws.localDistTicks[v]) {
                    ws.localDistTicks[v] = nextTicks;
                    ws.localDistSumInv[v] = nextSumInv;
                    ws.localParent[v] = int32_t(u);
                    ws.localPq.push_back({ nextTicks, uint32_t(v) });
                    std::ranges::push_heap(ws.localPq, HeapNode::cmp);
                }
            }
        }

        for (HubId hid : ws.localHubs) {
            const StarId targetSid = m_hubs[hid].starId;
            for (size_t i = 0; i < n; ++i) {
                if (ws.localStars[i] == targetSid && ws.localDistTicks[i] != INF) {
                    const uint16_t chainStart = uint16_t(outChains.size());
                    for (int32_t cur = int32_t(i); cur != startIdx && cur != -1; cur = ws.localParent[cur]) {
                        outChains.push_back(ws.localStars[cur]);
                    }
                    const uint16_t chainLen = uint16_t(outChains.size() - chainStart);
                    std::reverse(outChains.begin() + chainStart, outChains.end());

                    outLinks.push_back({ hid, chainStart, chainLen, ws.localDistTicks[i] });
                    break;
                }
            }
        }
    };

    collectLocalHubLinks(start, ws.startLinks, ws.startLinkChains);
    collectLocalHubLinks(goal, ws.goalLinks, ws.goalLinkChains);
    if (ws.startLinks.empty() || ws.goalLinks.empty()) {
        return bestResult;
    }

    // 3. Подготовка SearchWorkspace со счётчиком поколений (lazy reset)
    constexpr uint32_t INF = std::numeric_limits<uint32_t>::max();
    if (ws.visitedGen.size() < numHubs) {
        ws.gScore.resize(numHubs, INF);
        ws.parentHub.resize(numHubs, INVALID_HUB);
        ws.parentEdgeIdx.resize(numHubs, 0);
        ws.startLinkIdx.resize(numHubs, -1);
        ws.goalHubCost.resize(numHubs, INF);
        ws.goalLinkIdx.resize(numHubs, -1);
        ws.visitedGen.assign(numHubs, 0);
        ws.generation = 0;
    }

    ++ws.generation;
    if (ws.generation == 0) {
        std::ranges::fill(ws.visitedGen, uint16_t(0));
        ws.generation = 1;
    }
    const uint16_t gen = ws.generation;

    auto ensureHubInit = [&](HubId h) noexcept {
        if (ws.visitedGen[h] != gen) {
            ws.visitedGen[h] = gen;
            ws.gScore[h] = INF;
            ws.parentHub[h] = INVALID_HUB;
            ws.parentEdgeIdx[h] = 0;
            ws.startLinkIdx[h] = -1;
            ws.goalHubCost[h] = INF;
            ws.goalLinkIdx[h] = -1;
        }
    };

    for (size_t i = 0; i < ws.goalLinks.size(); ++i) {
        const HubId h = ws.goalLinks[i].hub;
        ensureHubInit(h);
        if (ws.goalLinks[i].ticks < ws.goalHubCost[h]) {
            ws.goalHubCost[h] = ws.goalLinks[i].ticks;
            ws.goalLinkIdx[h] = int32_t(i);
        }
    }

    // 4. Глобальный A* по слою хабов
    ws.openSet.clear();

    for (size_t i = 0; i < ws.startLinks.size(); ++i) {
        const HubId h = ws.startLinks[i].hub;
        ensureHubInit(h);
        const uint32_t g = ws.startLinks[i].ticks;
        if (g < ws.gScore[h]) {
            ws.gScore[h] = g;
            ws.startLinkIdx[h] = int32_t(i);
            const uint32_t hVal = heuristicTicks(m_hubs[h].pos, posGoal, hdPower);
            ws.openSet.push_back({ g + hVal, g, h });
            std::ranges::push_heap(ws.openSet, AStarNode::cmp);
        }
    }

    uint32_t bestTotalTicks = bestResult.travelTicks;
    HubId    bestExitHub = INVALID_HUB;

    while (!ws.openSet.empty()) {
        std::ranges::pop_heap(ws.openSet, AStarNode::cmp);
        const auto [f, g, u] = ws.openSet.back();
        ws.openSet.pop_back();

        if (g > ws.gScore[u]) continue;
        if (f >= bestTotalTicks) break;

        if (ws.goalHubCost[u] != INF) {
            const uint32_t total = g + ws.goalHubCost[u];
            if (total < bestTotalTicks) {
                bestTotalTicks = total;
                bestExitHub = u;
            }
        }

        const auto edges = layer.getEdges(u);
        const uint32_t baseEdgeOffset = layer.edgeOffsets[u];

        for (uint32_t i = 0; i < edges.size(); ++i) {
            const HubEdge& edge = edges[i];
            const HubId v = edge.targetHub;
            ensureHubInit(v);

            const uint32_t edgeTicks = calcTicksFromSumInv(edge.sumInvBonus, hdPower);
            const uint32_t ng = g + edgeTicks;
            if (ng < ws.gScore[v] && ng < bestTotalTicks) {
                ws.gScore[v] = ng;
                ws.parentHub[v] = u;
                ws.parentEdgeIdx[v] = baseEdgeOffset + i;
                const uint32_t hVal = heuristicTicks(m_hubs[v].pos, posGoal, hdPower);
                ws.openSet.push_back({ ng + hVal, ng, v });
                std::ranges::push_heap(ws.openSet, AStarNode::cmp);
            }
        }
    }

    if (bestExitHub == INVALID_HUB) {
        return bestResult;
    }

    // 5. Сборка полной цепочки звёзд (вход -> магистраль -> выход)
    ws.hubSequence.clear();
    for (HubId cur = bestExitHub; cur != INVALID_HUB; cur = ws.parentHub[cur]) {
        ws.hubSequence.push_back(cur);
    }
    std::ranges::reverse(ws.hubSequence);

    ws.rawPath.clear();
    ws.rawPath.push_back(start);

    const auto& entryLink = ws.startLinks[ws.startLinkIdx[ws.hubSequence.front()]];
    ws.rawPath.insert(ws.rawPath.end(),
        ws.startLinkChains.begin() + entryLink.chainOffset,
        ws.startLinkChains.begin() + entryLink.chainOffset + entryLink.chainLen);

    for (size_t i = 1; i < ws.hubSequence.size(); ++i) {
        const HubEdge& edge = layer.edges[ws.parentEdgeIdx[ws.hubSequence[i]]];
        const auto subPath = layer.getEdgePath(edge);
        ws.rawPath.insert(ws.rawPath.end(), subPath.begin(), subPath.end());
    }

    const auto& exitLink = ws.goalLinks[ws.goalLinkIdx[bestExitHub]];
    const StarId exitHubStar = m_hubs[bestExitHub].starId;
    const auto exitBegin = ws.goalLinkChains.begin() + exitLink.chainOffset;
    const auto exitEnd = exitBegin + exitLink.chainLen;
    for (auto it = std::make_reverse_iterator(exitEnd); it != std::make_reverse_iterator(exitBegin); ++it) {
        if (*it != exitHubStar) {
            ws.rawPath.push_back(*it);
        }
    }
    if (ws.rawPath.back() != goal) {
        ws.rawPath.push_back(goal);
    }

    // 6. Спрямление пути (String Pulling) со сквозным подсчётом sumInvBonus
    outPath.clear();
    outPath.push_back(ws.rawPath[0]);

    ws.prefixSumInv.assign(ws.rawPath.size(), 0);
    for (size_t i = 1; i < ws.rawPath.size(); ++i) {
        const auto seg = transit::computePathTransital(
            grid, m_starPositions[ws.rawPath[i - 1]], m_starPositions[ws.rawPath[i]], hdPower);
        ws.prefixSumInv[i] = ws.prefixSumInv[i - 1] + seg.sumInvBonus;
    }

    uint64_t finalSumInv = 0;
    size_t currIdx = 0;

    while (currIdx + 1 < ws.rawPath.size()) {
        size_t bestNext = currIdx + 1;
        uint64_t bestSegSumInv = ws.prefixSumInv[currIdx + 1] - ws.prefixSumInv[currIdx];

        for (size_t probe = ws.rawPath.size() - 1; probe > currIdx + 1; --probe) {
            const uint64_t chainSumInv = ws.prefixSumInv[probe] - ws.prefixSumInv[currIdx];
            const auto shortcut = transit::computePathTransital(
                grid, m_starPositions[ws.rawPath[currIdx]], m_starPositions[ws.rawPath[probe]], hdPower);

            if (shortcut.transital && shortcut.sumInvBonus <= chainSumInv) {
                bestNext = probe;
                bestSegSumInv = shortcut.sumInvBonus;
                break;
            }
        }

        outPath.push_back(ws.rawPath[bestNext]);
        finalSumInv += bestSegSumInv;
        currIdx = bestNext;
    }

    return { true, calcTicksFromSumInv(finalSumInv, hdPower) };
}
