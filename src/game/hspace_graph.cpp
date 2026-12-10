#include "hspace_graph.hpp"
//
#include <algorithm>
#include <queue>
#include "hspace_grid.hpp"
#include "transit.hpp"

void HSpaceGraph::buildSectors(std::span<const Star> stars) {
    m_sectors.fill({});
    const size_t starCount = stars.size();
    m_sectorStars.resize(starCount);

    // 1. Подсчёт звёзд в каждом секторе
    for (size_t i = 0; i < starCount; ++i) {
        const uint16_t sIdx = flatSectorIdx(worldToSector(stars[i].pos));
        m_sectors[sIdx].starCount++;
    }

    // 2. Вычисление смещений (prefix sum)
    uint16_t offset = 0;
    for (auto& sec : m_sectors) {
        sec.starOffset = offset;
        offset += sec.starCount;
        sec.starCount = 0; // Временно обнуляем для заполнения
    }

    // 3. Заполнение m_sectorStars
    for (size_t i = 0; i < starCount; ++i) {
        const uint16_t sIdx = flatSectorIdx(worldToSector(stars[i].pos));
        auto& sec = m_sectors[sIdx];
        m_sectorStars[sec.starOffset + sec.starCount++] = StarId(i);
    }
}

void HSpaceGraph::selectHubs(std::span<const Star> stars, const HSpaceGrid& grid) {
    m_hubs.clear();
    m_sectorHubs.clear();
    m_hubs.reserve(TOTAL_SECTORS * 2);
    m_sectorHubs.reserve(TOTAL_SECTORS * 2);

    for (uint16_t sIdx = 0; sIdx < TOTAL_SECTORS; ++sIdx) {
        auto& sec = m_sectors[sIdx];
        sec.hubOffset = uint16_t(m_sectorHubs.size());
        sec.hubCount = 0;

        if (sec.starCount == 0) continue;

        const std::span<const StarId> localStars(
            m_sectorStars.data() + sec.starOffset, sec.starCount);

        auto addHub = [&](StarId sid) {
            const HubId hid = HubId(m_hubs.size());
            m_hubs.push_back({ sid, sIdx, stars[sid].pos });
            m_sectorHubs.push_back(hid);
            sec.hubCount++;
            };

        // Хаб №1: звезда с максимальным бонусом проходимости в секторе
        StarId bestStar = localStars[0];
        uint8_t bestBonus = 0;
        for (StarId sid : localStars) {
            const IntPoint cell = HSpaceGrid::worldToCell(stars[sid].pos);
            const uint8_t bonus = grid.at(cell.x, cell.y);
            if (bonus > bestBonus) {
                bestBonus = bonus;
                bestStar = sid;
            }
        }
        addHub(bestStar);

        if (localStars.size() == 1) continue;

        // Хаб №2: звезда, максимально удалённая от Хаба №1 (ловит выход на мосты/границы)
        StarId secondStar = INVALID_STAR;
        float maxDist2 = 0.0f;
        const FloatPoint p1 = stars[bestStar].pos;
        for (StarId sid : localStars) {
            if (sid == bestStar) continue;
            const FloatPoint d = stars[sid].pos - p1;
            const float d2 = d.x * d.x + d.y * d.y;
            if (d2 > maxDist2) {
                maxDist2 = d2;
                secondStar = sid;
            }
        }
        // Добавляем второй хаб, только если он заметно смещён (> 15 св. лет)
        if (secondStar != INVALID_STAR && maxDist2 > 15.0f * 15.0f) {
            addHub(secondStar);
        }

        // Хаб №3: звезда, максимизирующая произведение расстояний до Хаба №1 и Хаба №2
        if (sec.hubCount == 2 && localStars.size() >= 3) {
            StarId thirdStar = INVALID_STAR;
            float maxScore = 0.0f;
            const FloatPoint p2 = stars[secondStar].pos;
            for (StarId sid : localStars) {
                if (sid == bestStar || sid == secondStar) continue;
                const FloatPoint d1 = stars[sid].pos - p1;
                const FloatPoint d2 = stars[sid].pos - p2;
                const float score = (d1.x * d1.x + d1.y * d1.y) * (d2.x * d2.x + d2.y * d2.y);
                if (score > maxScore) {
                    maxScore = score;
                    thirdStar = sid;
                }
            }
            if (thirdStar != INVALID_STAR && maxScore > (15.0f * 15.0f) * (15.0f * 15.0f)) {
                addHub(thirdStar);
            }
        }
    }
}

void HSpaceGraph::buildLayer(size_t layerIdx, std::span<const Star> stars, const HSpaceGrid& grid) {
    GraphLayer& layer = m_layers[layerIdx];
    const uint8_t hdPower = layerThresholdHdPower(layerIdx);
    const size_t numHubs = m_hubs.size();

    layer.edgeOffsets.assign(numHubs + 1, 0);
    layer.edges.clear();
    layer.edgePaths.clear();

    std::vector<HubId> starToHub(stars.size(), INVALID_HUB);
    for (HubId h = 0; h < numHubs; ++h) {
        starToHub[m_hubs[h].starId] = h;
    }

    std::vector<uint32_t> distTicks(stars.size(), std::numeric_limits<uint32_t>::max());
    std::vector<uint64_t> distSumInv(stars.size(), 0);
    std::vector<StarId>   parentStar(stars.size(), INVALID_STAR);
    std::vector<uint8_t>  settled(stars.size(), 0);
    std::vector<StarId>   visitedStars;
    visitedStars.reserve(512);

    struct QNode {
        uint32_t ticks;
        StarId   star;
        bool operator>(const QNode& other) const noexcept { return ticks > other.ticks; }
    };
    std::vector<QNode> pq;
    pq.reserve(512);
    auto pqCmp = [](const QNode& a, const QNode& b) noexcept { return a.ticks > b.ticks; };

    std::vector<StarId> localCandidates;
    std::vector<StarId> targetHubStars;
    std::vector<StarId> tempPath;

    // Буфер для сортировки ближайших соседей в сверхплотном ядре
    struct NeighborCand {
        float  dist2;
        StarId star;
    };
    std::vector<NeighborCand> neighbors;

    for (HubId srcHub = 0; srcHub < numHubs; ++srcHub) {
        layer.edgeOffsets[srcHub] = uint32_t(layer.edges.size());

        const HubNode& srcNode = m_hubs[srcHub];
        const IntPoint centerSec(srcNode.sectorIdx % SECTOR_GRID_DIM, srcNode.sectorIdx / SECTOR_GRID_DIM);

        // 1. Окно 3x3 сектора (-1..1)
        localCandidates.clear();
        targetHubStars.clear();
        for (int32_t dy = -1; dy <= 1; ++dy) {
            const int32_t sy = centerSec.y + dy;
            if (sy < 0 || sy >= SECTOR_GRID_DIM) continue;
            for (int32_t dx = -1; dx <= 1; ++dx) {
                const int32_t sx = centerSec.x + dx;
                if (sx < 0 || sx >= SECTOR_GRID_DIM) continue;
                const auto& sec = m_sectors[flatSectorIdx({ sx, sy })];
                for (uint16_t i = 0; i < sec.starCount; ++i) {
                    const StarId sid = m_sectorStars[sec.starOffset + i];
                    localCandidates.push_back(sid);
                    const HubId hid = starToHub[sid];
                    if (hid != INVALID_HUB && hid != srcHub) {
                        targetHubStars.push_back(sid);
                    }
                }
            }
        }

        if (targetHubStars.empty()) continue;

        // 2. Сброс только посещённых вершин
        for (StarId s : visitedStars) {
            distTicks[s] = std::numeric_limits<uint32_t>::max();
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
        constexpr float MAX_STEP_DIST2 = 85.0f * 85.0f;
        constexpr size_t MAX_NEIGHBORS = 24;

        // 3. Локальный Дейкстра с ранним выходом
        while (!pq.empty() && remainingHubs > 0) {
            std::pop_heap(pq.begin(), pq.end(), pqCmp);
            const auto [currTicks, u] = pq.back();
            pq.pop_back();

            if (settled[u]) continue;
            settled[u] = 1;

            if (u != srcNode.starId && starToHub[u] != INVALID_HUB) {
                --remainingHubs;
                if (remainingHubs == 0) break;
            }

            const FloatPoint posU = stars[u].pos;

            // Отбираем до MAX_NEIGHBORS ближайших кандидатов в радиусе 85 св. лет
            neighbors.clear();
            for (StarId v : localCandidates) {
                if (v == u || settled[v]) continue;
                const FloatPoint d = stars[v].pos - posU;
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
                const auto res = transit::computePathTransital(grid, posU, stars[v].pos, hdPower);
                if (!res.transital) continue;

                const uint32_t newTicks = currTicks + res.travelTicks;
                if (newTicks < distTicks[v]) {
                    if (distTicks[v] == std::numeric_limits<uint32_t>::max()) {
                        visitedStars.push_back(v);
                    }
                    distTicks[v] = newTicks;
                    distSumInv[v] = distSumInv[u] + res.sumInvBonus;
                    parentStar[v] = u;
                    pq.push_back({ newTicks, v });
                    std::push_heap(pq.begin(), pq.end(), pqCmp);
                }
            }
        }

        // 4. Сохраняем рёбра до достигнутых хабов
        for (StarId cand : targetHubStars) {
            if (distTicks[cand] == std::numeric_limits<uint32_t>::max()) continue;

            tempPath.clear();
            for (StarId curr = cand; curr != srcNode.starId && curr != INVALID_STAR; curr = parentStar[curr]) {
                tempPath.push_back(curr);
            }
            if (tempPath.size() > 255) continue;

            std::reverse(tempPath.begin(), tempPath.end());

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

void HSpaceGraph::build(std::span<const Star> stars, const HSpaceGrid& grid) {
    buildSectors(stars);
    selectHubs(stars, grid);
    for (size_t layer = 0; layer < NUM_LAYERS; ++layer) {
        buildLayer(layer, stars, grid);
    }
}

// Вычисление точных тиков из предрасчитанной sumInvBonus (аналог finalizeResult из transit.cpp)
static constexpr uint32_t calcTicksFromSumInv(uint64_t sumInvBonus, uint8_t hdPower) noexcept {
    if (hdPower == 0) return 0;
    constexpr uint64_t TILE_INT = uint64_t(HSpaceGrid::TILE);
    constexpr uint64_t INV_BONUS_ONE = 1ull << 16;
    const uint64_t den = INV_BONUS_ONE * uint64_t(hdPower);
    const uint64_t num = TILE_INT * transit::INV_BASE_HYPERSPEED * sumInvBonus;
    return uint32_t(num / den);
}

// Допустимая (никогда не переоценивающая) эвристика времени полёта между двумя точками
static uint32_t heuristicTicks(FloatPoint a, FloatPoint b, uint8_t hdPower) noexcept {
    if (hdPower == 0) return 0;
    const FloatPoint d = b - a;
    const float dist = std::sqrt(d.x * d.x + d.y * d.y);
    // Минимальный шаг = 1 тайл с максимальным бонусом 255 (INV_BONUS_TABLE[255] = 65536 / 255 = 257)
    const double cells = double(dist) / double(HSpaceGrid::TILE);
    const double minSumInv = cells * 257.0;
    const double den = 65536.0 * double(hdPower);
    const double num = double(HSpaceGrid::TILE) * double(transit::INV_BASE_HYPERSPEED) * minSumInv;
    return uint32_t(num / den);
}

HSpaceGraph::SearchResult HSpaceGraph::findPath(
    std::span<const Star> stars, const HSpaceGrid& grid,
    StarId start, StarId goal, uint8_t hdPower, std::vector<StarId>& outPath) const {
    outPath.clear();
    if (hdPower == 0 || start >= stars.size() || goal >= stars.size()) {
        return { false, 0 };
    }
    if (start == goal) {
        outPath.push_back(start);
        return { true, 0 };
    }

    const FloatPoint posStart = stars[start].pos;
    const FloatPoint posGoal = stars[goal].pos;

    // 1. Проверяем прямой прыжок start -> goal.
    // Даже если он возможен, путь через цепочку высокобонусных звёзд может быть быстрее,
    // поэтому запоминаем прямой прыжок как базовый кандидат (upper bound).
    SearchResult bestResult{ false, std::numeric_limits<uint32_t>::max() };
    const auto directRes = transit::computePathTransital(grid, posStart, posGoal, hdPower);
    if (directRes.transital) {
        bestResult = { true, directRes.travelTicks };
        outPath = { start, goal };
    }

    const size_t numHubs = m_hubs.size();
    if (numHubs == 0) return bestResult;

    const GraphLayer& layer = m_layers[selectLayer(hdPower)];

    // Вспомогательная лямбда: локальный поиск от произвольной звезды до всех хабов в окне 3x3 секторов
    struct HubLink {
        HubId    hub;
        uint32_t ticks;
        std::vector<StarId> chain; // От anchorStar до hub (не включая anchorStar)
    };

    auto collectLocalHubLinks = [&](StarId anchorStar) -> std::vector<HubLink> {
        std::vector<HubLink> links;
        const IntPoint centerSec = worldToSector(stars[anchorStar].pos);

        std::vector<StarId> localStars;
        std::vector<HubId>  localHubs;
        for (int32_t dy = -1; dy <= 1; ++dy) {
            const int32_t sy = centerSec.y + dy;
            if (sy < 0 || sy >= SECTOR_GRID_DIM) continue;
            for (int32_t dx = -1; dx <= 1; ++dx) {
                const int32_t sx = centerSec.x + dx;
                if (sx < 0 || sx >= SECTOR_GRID_DIM) continue;
                const auto& sec = m_sectors[flatSectorIdx({ sx, sy })];
                localStars.insert(localStars.end(),
                    m_sectorStars.begin() + sec.starOffset,
                    m_sectorStars.begin() + sec.starOffset + sec.starCount);
                for (uint8_t h = 0; h < sec.hubCount; ++h) {
                    localHubs.push_back(m_sectorHubs[sec.hubOffset + h]);
                }
            }
        }

        if (localHubs.empty()) return links;

        // Локальный Дейкстра внутри окна 3x3
        const size_t n = localStars.size();
        std::vector<uint32_t> dist(n, std::numeric_limits<uint32_t>::max());
        std::vector<int32_t>  parent(n, -1);

        int32_t startIdx = -1;
        for (size_t i = 0; i < n; ++i) {
            if (localStars[i] == anchorStar) { startIdx = int32_t(i); break; }
        }
        if (startIdx < 0) return links;

        struct Node { uint32_t d; int32_t idx; };
        std::vector<Node> pq;
        auto cmp = [](const Node& a, const Node& b) noexcept { return a.d > b.d; };

        dist[startIdx] = 0;
        pq.push_back({ 0, startIdx });

        constexpr float MAX_STEP_D2 = 95.0f * 95.0f;

        while (!pq.empty()) {
            std::pop_heap(pq.begin(), pq.end(), cmp);
            const auto [d, u] = pq.back();
            pq.pop_back();
            if (d > dist[u]) continue;

            const FloatPoint posU = stars[localStars[u]].pos;
            for (size_t v = 0; v < n; ++v) {
                if (int32_t(v) == u) continue;
                const FloatPoint delta = stars[localStars[v]].pos - posU;
                if (delta.x * delta.x + delta.y * delta.y > MAX_STEP_D2) continue;

                const auto res = transit::computePathTransital(grid, posU, stars[localStars[v]].pos, hdPower);
                if (!res.transital) continue;

                const uint32_t nd = d + res.travelTicks;
                if (nd < dist[v]) {
                    dist[v] = nd;
                    parent[v] = u;
                    pq.push_back({ nd, int32_t(v) });
                    std::push_heap(pq.begin(), pq.end(), cmp);
                }
            }
        }

        for (HubId hid : localHubs) {
            const StarId targetSid = m_hubs[hid].starId;
            for (size_t i = 0; i < n; ++i) {
                if (localStars[i] == targetSid && dist[i] != std::numeric_limits<uint32_t>::max()) {
                    HubLink link{ hid, dist[i],{} };
                    for (int32_t cur = int32_t(i); cur != startIdx && cur != -1; cur = parent[cur]) {
                        link.chain.push_back(localStars[cur]);
                    }
                    std::reverse(link.chain.begin(), link.chain.end());
                    links.push_back(std::move(link));
                    break;
                }
            }
        }
        return links;
        };

    // 2. Собираем входные (от start) и выходные (от goal) связки с хабами
    const auto startLinks = collectLocalHubLinks(start);
    const auto goalLinks = collectLocalHubLinks(goal);
    if (startLinks.empty() || goalLinks.empty()) {
        return bestResult;
    }

    // Таблица стоимости выхода из конечных хабов к goal
    std::vector<uint32_t> goalHubCost(numHubs, std::numeric_limits<uint32_t>::max());
    std::vector<int32_t>  goalLinkIdx(numHubs, -1);
    for (size_t i = 0; i < goalLinks.size(); ++i) {
        goalHubCost[goalLinks[i].hub] = goalLinks[i].ticks;
        goalLinkIdx[goalLinks[i].hub] = int32_t(i);
    }

    // 3. Глобальный A* по слою хабов
    constexpr uint32_t INF = std::numeric_limits<uint32_t>::max();
    std::vector<uint32_t> gScore(numHubs, INF);
    std::vector<HubId>    parentHub(numHubs, INVALID_HUB);
    std::vector<uint32_t> parentEdgeIdx(numHubs, 0);
    std::vector<int32_t>  startLinkIdx(numHubs, -1);

    struct AStarNode {
        uint32_t f;
        uint32_t g;
        HubId    hub;
    };
    std::vector<AStarNode> openSet;
    auto astarCmp = [](const AStarNode& a, const AStarNode& b) noexcept { return a.f > b.f; };

    for (size_t i = 0; i < startLinks.size(); ++i) {
        const HubId h = startLinks[i].hub;
        const uint32_t g = startLinks[i].ticks;
        if (g < gScore[h]) {
            gScore[h] = g;
            startLinkIdx[h] = int32_t(i);
            const uint32_t hVal = heuristicTicks(m_hubs[h].pos, posGoal, hdPower);
            openSet.push_back({ g + hVal, g, h });
            std::push_heap(openSet.begin(), openSet.end(), astarCmp);
        }
    }

    uint32_t bestTotalTicks = bestResult.travelTicks;
    HubId    bestExitHub = INVALID_HUB;

    while (!openSet.empty()) {
        std::pop_heap(openSet.begin(), openSet.end(), astarCmp);
        const auto [f, g, u] = openSet.back();
        openSet.pop_back();

        if (g > gScore[u]) continue;
        if (f >= bestTotalTicks) break; // Все оставшиеся пути заведомо хуже найденного

        // Проверяем, является ли u выходным хабом к цели
        if (goalHubCost[u] != INF) {
            const uint32_t total = g + goalHubCost[u];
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
            const uint32_t edgeTicks = calcTicksFromSumInv(edge.sumInvBonus, hdPower);
            const uint32_t ng = g + edgeTicks;

            if (ng < gScore[v] && ng < bestTotalTicks) {
                gScore[v] = ng;
                parentHub[v] = u;
                parentEdgeIdx[v] = baseEdgeOffset + i;
                const uint32_t hVal = heuristicTicks(m_hubs[v].pos, posGoal, hdPower);
                openSet.push_back({ ng + hVal, ng, v });
                std::push_heap(openSet.begin(), openSet.end(), astarCmp);
            }
        }
    }

    // Если путь через хабы не улучшил прямой прыжок
    if (bestExitHub == INVALID_HUB) {
        return bestResult;
    }

    // 4. Восстановление полной цепочки звёзд
    std::vector<HubId> hubSequence;
    for (HubId cur = bestExitHub; cur != INVALID_HUB; cur = parentHub[cur]) {
        hubSequence.push_back(cur);
    }
    std::reverse(hubSequence.begin(), hubSequence.end());

    std::vector<StarId> rawPath;
    rawPath.push_back(start);

    // Входной участок: start -> первый хаб
    const auto& entryLink = startLinks[startLinkIdx[hubSequence.front()]];
    rawPath.insert(rawPath.end(), entryLink.chain.begin(), entryLink.chain.end());
    // Магистральный участок по рёбрам хабов
    for (size_t i = 1; i < hubSequence.size(); ++i) {
        const HubEdge& edge = layer.edges[parentEdgeIdx[hubSequence[i]]];
        const auto subPath = layer.getEdgePath(edge);
        rawPath.insert(rawPath.end(), subPath.begin(), subPath.end());
    }
    // Выходной участок: последний хаб -> goal (goalLinks построен от goal к хабу, поэтому идём с конца)
    const auto& exitLink = goalLinks[goalLinkIdx[bestExitHub]];
    for (auto it = exitLink.chain.rbegin(); it != exitLink.chain.rend(); ++it) {
        if (*it != bestExitHub) { // Хаб уже добавлен последним элементом магистрали
            rawPath.push_back(*it);
        }
    }
    if (rawPath.back() != goal) {
        rawPath.push_back(goal);
    }
    // 5. Спрямление пути (String Pulling) с проверкой времени полёта
    outPath.clear();
    outPath.push_back(rawPath[0]);
    uint32_t finalTicks = 0;
    // Предрассчитаем префиксные суммы тиков вдоль rawPath, чтобы быстро сравнивать срез
    std::vector<uint32_t> prefixTicks(rawPath.size(), 0);
    for (size_t i = 1; i < rawPath.size(); ++i) {
        const auto seg = transit::computePathTransital(
            grid, stars[rawPath[i - 1]].pos, stars[rawPath[i]].pos, hdPower);
        prefixTicks[i] = prefixTicks[i - 1] + seg.travelTicks;
    }
    size_t currIdx = 0;
    while (currIdx + 1 < rawPath.size()) {
        size_t bestNext = currIdx + 1;
        uint32_t bestSegTicks = prefixTicks[currIdx + 1] - prefixTicks[currIdx];
        // Пробуем прыгнуть как можно дальше вперёд по цепочке
        for (size_t probe = rawPath.size() - 1; probe > currIdx + 1; --probe) {
            const uint32_t chainTicks = prefixTicks[probe] - prefixTicks[currIdx];
            const auto shortcut = transit::computePathTransital(
                grid, stars[rawPath[currIdx]].pos, stars[rawPath[probe]].pos, hdPower);
            if (shortcut.transital && shortcut.travelTicks <= chainTicks) {
                bestNext = probe;
                bestSegTicks = shortcut.travelTicks;
                break;
            }
        }
        outPath.push_back(rawPath[bestNext]);
        finalTicks += bestSegTicks;
        currIdx = bestNext;
    }
    return { true, finalTicks };
}
