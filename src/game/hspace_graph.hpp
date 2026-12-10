#pragma once
#include <array>
#include <cstdint>
#include <span>
#include <vector>
#include "engine/math/math.hpp"
#include "star.hpp"

class HSpaceGrid;

class HSpaceGraph {
public:
    using StarId = uint16_t;
    using HubId = uint16_t;

    static constexpr StarId  INVALID_STAR = 0xFFFF;
    static constexpr HubId   INVALID_HUB = 0xFFFF;
    static constexpr size_t  NUM_LAYERS = 7;
    static constexpr int32_t SECTOR_GRID_DIM = 32; // Сектор 62.5 x 62.5 св. лет
    static constexpr size_t  TOTAL_SECTORS = SECTOR_GRID_DIM * SECTOR_GRID_DIM;
    static constexpr float   SECTOR_SIZE = 2000.0f / float(SECTOR_GRID_DIM);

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

    struct SectorInfo {
        uint16_t starOffset = 0;
        uint16_t starCount = 0;
        uint16_t hubOffset = 0;
        uint8_t  hubCount = 0;
    };

    struct HubNode {
        StarId     starId;
        uint16_t   sectorIdx;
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
            const uint32_t end = edgeOffsets[hub + 1];
            return { edges.data() + begin, end - begin };
        }

        std::span<const StarId> getEdgePath(const HubEdge& edge) const noexcept {
            return { edgePaths.data() + edge.pathOffset, edge.pathLen };
        }
    };

    struct SearchResult {
        bool     found = false;
        uint32_t travelTicks = 0;
    };

    // Построение всех секторов, хабов и 7 слоёв рёбер
    void build(std::span<const Star> stars, const HSpaceGrid& grid);
    void buildSectors(std::span<const Star> stars);
    void selectHubs(std::span<const Star> stars, const HSpaceGrid& grid);
    void buildLayer(size_t layerIdx, std::span<const Star> stars, const HSpaceGrid& grid);

    // Поиск пути между звёздами. Результат записывается в outPath (включая start и goal)
    SearchResult findPath(std::span<const Star> stars, const HSpaceGrid& grid,
        StarId start, StarId goal, uint8_t hdPower, std::vector<StarId>& outPath) const;

    static constexpr IntPoint worldToSector(FloatPoint pos) noexcept {
        int32_t sx = int32_t(pos.x / SECTOR_SIZE);
        int32_t sy = int32_t(pos.y / SECTOR_SIZE);
        if (sx < 0) sx = 0;
        if (sx >= SECTOR_GRID_DIM) sx = SECTOR_GRID_DIM - 1;
        if (sy < 0) sy = 0;
        if (sy >= SECTOR_GRID_DIM) sy = SECTOR_GRID_DIM - 1;
        return { sx, sy };
    }

    static constexpr uint16_t flatSectorIdx(IntPoint s) noexcept {
        return uint16_t(s.x + s.y * SECTOR_GRID_DIM);
    }

    std::span<const HubNode> getHubs() const noexcept { return m_hubs; }
    const GraphLayer& getLayer(uint8_t hdPower) const noexcept {
        return m_layers[selectLayer(hdPower)];
    }
private:
    std::array<SectorInfo, TOTAL_SECTORS> m_sectors{};
    std::vector<StarId> m_sectorStars;
    std::vector<HubId>  m_sectorHubs;
    std::vector<HubNode> m_hubs;
    std::array<GraphLayer, NUM_LAYERS> m_layers{};
};
