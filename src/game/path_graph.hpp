#pragma once
#include <cstdint>
#include <span>
#include <vector>
#include "engine/math/math.hpp"
#include "map.hpp"

class HSpaceGrid;

// Лёгкий граф звёзд: однослойный секторальный k-NN с фильтрацией проходимости в рантайме.
// Одно ребро обслуживает все 7 порогов hdPower: проходимость проверяется одной
// операцией hdPower * edge.minBonus >= 64, стоимость считается из sumInvBonus.
class PathGraph {
public:
    using StarId = uint16_t;
    static constexpr StarId INVALID_STAR = 0xFFFF;
    static constexpr uint16_t PASS_THRESHOLD = 64; // hdPower * minBonus >= 64

    struct Edge {
        StarId   targetStar;
        uint8_t  minBonus;
        uint32_t sumInvBonus;
    };

    struct SearchResult {
        bool     found = false;
        uint32_t travelTicks = 0;
    };

    struct Query {
        StarId  start;
        StarId  goal;
        uint8_t hdPower;
    };

    // Буферы для zero-allocation поиска. Поля — деталь реализации.
    struct SearchWorkspace {
        std::vector<uint32_t> gScore;
        std::vector<StarId>   parent;
        std::vector<uint16_t> generation;
        struct OpenNode { uint32_t f; uint32_t g; StarId star; };
        std::vector<OpenNode> openSet;
        std::vector<StarId>   rawPath;
        uint16_t generationCounter = 0;
    };

    void build(const Map& map, const HSpaceGrid& grid);
    // Вызывать после build
    void prepareWorkspace(SearchWorkspace& ws) const;

    // Поиск пути. Zero-allocation при прогретом workspace.
    SearchResult findPath(const HSpaceGrid& grid, Query q,
        std::vector<StarId>& outPath, SearchWorkspace& ws) const;
private:
    void cachePositions(const Map& map);
    void buildAtRadius(const Map& map, const HSpaceGrid& grid);
    void fillEdgesForStar(const Map& map, const HSpaceGrid& grid, StarId src);
    uint32_t smoothPath(const HSpaceGrid& grid, uint8_t hdPower,
        std::vector<StarId>& outPath, const SearchWorkspace& ws) const;

    std::vector<FloatPoint> m_starPositions;
    std::vector<uint32_t>   m_edgeOffsets;
    std::vector<Edge>       m_edges;
};
