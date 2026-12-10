#pragma once
#include <array>
#include <cstdint>
#include <span>
#include <vector>
#include "engine/math/math.hpp"
#include "map.hpp"

class HSpaceGrid;

class HSpaceGraph {
public:
    using StarId = uint16_t; // Совпадает с индексом в Map::getStarByIndex()
    using HubId  = uint16_t;

    static constexpr StarId INVALID_STAR = 0xFFFF;
    static constexpr HubId  INVALID_HUB  = 0xFFFF;
    static constexpr size_t NUM_LAYERS   = 7;
    static constexpr size_t TOTAL_CHUNKS = Map::CHUNKS_COUNT; // 25x25 = 625

    static constexpr size_t selectLayer(uint8_t hdPower) noexcept {
        if (hdPower >= 64) return 0; // minBonus = 1
        if (hdPower >= 32) return 1; // minBonus = 2
        if (hdPower >= 16) return 2; // minBonus = 4
        if (hdPower >= 8)  return 3; // minBonus = 8
        if (hdPower >= 4)  return 4; // minBonus = 16
        if (hdPower >= 2)  return 5; // minBonus = 32
        return 6;                    // minBonus = 64
    }

    static constexpr uint8_t layerThresholdHdPower(size_t layer) noexcept {
        constexpr std::array<uint8_t, NUM_LAYERS> HD_POWERS = { 64, 32, 16, 8, 4, 2, 1 };
        return HD_POWERS[layer];
    }

    struct ChunkHubRange {
        uint16_t hubOffset = 0;
        uint8_t  hubCount  = 0;
    };

    struct HubNode {
        StarId     starId;
        uint16_t   chunkIdx;
        FloatPoint pos;
    };

    struct HubEdge {
        HubId    targetHub;
        uint16_t pathOffset;
        uint8_t  pathLen;
        uint8_t  _pad = 0;
        uint32_t sumInvBonus; // Σ(1/bonus) в 16.16 fixed-point
    };

    struct GraphLayer {
        std::vector<uint32_t> edgeOffsets;
        std::vector<HubEdge>  edges;
        std::vector<StarId>   edgePaths;

        std::span<const HubEdge> getEdges(HubId hub) const noexcept {
            const uint32_t begin = edgeOffsets[hub];
            const uint32_t end   = edgeOffsets[hub + 1];
            return { edges.data() + begin, end - begin };
        }

        std::span<const StarId> getEdgePath(const HubEdge& edge) const noexcept {
            return { edgePaths.data() + edge.pathOffset, edge.pathLen };
        }
    };

    struct SearchResult {
        bool     found       = false;
        uint32_t travelTicks = 0;
    };

    struct HubLinkMeta {
        HubId    hub;
        uint16_t chainOffset;
        uint16_t chainLen;
        uint32_t ticks;
    };

    struct HeapNode {
        uint32_t ticks;
        uint32_t index;
        static constexpr bool cmp(const HeapNode& a, const HeapNode& b) noexcept {
            return a.ticks > b.ticks;
        }
    };

    struct AStarNode {
        uint32_t f;
        uint32_t g;
        HubId    hub;
        static constexpr bool cmp(const AStarNode& a, const AStarNode& b) noexcept {
            return a.f > b.f;
        }
    };

    // Буферы для zero-allocation поиска пути между вызовами findPath
    struct SearchWorkspace {
        // 1. Буферы для локального Дейкстры (окно 3x3 чанка)
        std::vector<StarId>   localStars;
        std::vector<HubId>    localHubs;
        std::vector<uint32_t> localDistTicks;
        std::vector<uint64_t> localDistSumInv;
        std::vector<int32_t>  localParent;
        std::vector<HeapNode> localPq;

        // 2. Плоское хранение входных и выходных связок (вместо vector<vector<StarId>>)
        std::vector<HubLinkMeta> startLinks;
        std::vector<StarId>      startLinkChains;
        std::vector<HubLinkMeta> goalLinks;
        std::vector<StarId>      goalLinkChains;

        // 3. Буферы глобального A* по хабам (со счётчиком поколений)
        std::vector<uint32_t>  gScore;
        std::vector<HubId>     parentHub;
        std::vector<uint32_t>  parentEdgeIdx;
        std::vector<int32_t>   startLinkIdx;
        std::vector<uint32_t>  goalHubCost;
        std::vector<int32_t>   goalLinkIdx;
        std::vector<uint16_t>  visitedGen;
        std::vector<AStarNode> openSet;
        uint16_t               generation = 0;

        // 4. Буферы восстановления пути и String Pulling
        std::vector<HubId>    hubSequence;
        std::vector<StarId>   rawPath;
        std::vector<uint64_t> prefixSumInv;
    };

    void build(const Map& map, const HSpaceGrid& grid);

    // Предварительное выделение памяти в SearchWorkspace (вызывать после build)
    void prepareWorkspace(SearchWorkspace& ws) const;

    SearchResult findPath(const Map& map, const HSpaceGrid& grid,
        StarId start, StarId goal, uint8_t hdPower,
        std::vector<StarId>& outPath, SearchWorkspace& ws) const;

    // Удобная перегрузка без внешнего SearchWorkspace
    SearchResult findPath(const Map& map, const HSpaceGrid& grid,
        StarId start, StarId goal, uint8_t hdPower,
        std::vector<StarId>& outPath) const {
        SearchWorkspace ws;
        return findPath(map, grid, start, goal, hdPower, outPath, ws);
    }

    std::span<const HubNode> getHubs() const noexcept { return m_hubs; }
    const GraphLayer& getLayer(uint8_t hdPower) const noexcept {
        return m_layers[selectLayer(hdPower)];
    }
    std::span<const HubId> getChunkHubs(IntPoint chunk) const noexcept {
        if (chunk.x < 0 || chunk.x >= Map::GRID_SIZE.x ||
            chunk.y < 0 || chunk.y >= Map::GRID_SIZE.y) {
            return {};
        }
        const uint32_t idx = uint32_t(chunk.x + chunk.y * Map::GRID_SIZE.x);
        const auto& range = m_chunkHubs[idx];
        return { m_chunkHubIds.data() + range.hubOffset, range.hubCount };
    }

private:
    void cacheStarPositions(const Map& map);
    void selectHubs(const Map& map, const HSpaceGrid& grid);
    void buildLayer(size_t layerIdx, const Map& map, const HSpaceGrid& grid);

    std::vector<FloatPoint> m_starPositions;
    std::array<ChunkHubRange, TOTAL_CHUNKS> m_chunkHubs{};
    std::vector<HubId>   m_chunkHubIds;
    std::vector<HubNode> m_hubs;
    std::array<GraphLayer, NUM_LAYERS> m_layers{};
};
