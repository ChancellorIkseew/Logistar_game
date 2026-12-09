#include "hspace_grid.hpp"
//
#include "engine/render/image.hpp"

// ===== Формула бонуса =====
// bonus = starMass * MASS_COEF / radius^2
// Эффекты от нескольких звёзд для одной клетки складываются.
// Нет ограничения максимального радиуса влияния.
// Сверхмассивные объекты должны просчитываться честно.
static constexpr float MASS_COEF = 80.f;
static constexpr float MIN_CONTRIBUTION = 0.5f; // шумовой порог; ниже не пишем
static constexpr float MIN_RADIUS_TILES = 0.5f; // защита от сингулярности в центре звезды (в плитках)

void HSpaceGrid::generate(std::span<const Star> stars) {
    m_cells.fill(1); // все ячейки должны быть проходимыми

    for (const Star& star : stars) {
        const IntPoint center = worldToCell(star.pos);
        const float mass = float(star.mass);

        // Радиус влияния: где contribution = MIN_CONTRIBUTION.
        const float maxR_world = std::sqrt(mass * MASS_COEF / MIN_CONTRIBUTION);
        const int influenceR = int(maxR_world / TILE) + 1;

        const int x0 = mh::max(0, center.x - influenceR);
        const int x1 = mh::min(LINE - 1, center.x + influenceR);
        const int y0 = mh::max(0, center.y - influenceR);
        const int y1 = mh::min(LINE - 1, center.y + influenceR);

        const float minR2 = mh::pow2f(MIN_RADIUS_TILES * TILE);

        for (int y = y0; y <= y1; ++y) {
            for (int x = x0; x <= x1; ++x) {
                const FloatPoint delta = cellCenterToWorld(x, y) - star.pos;
                float r2 = mh::pow2f(delta.x) + mh::pow2f(delta.y);
                r2 = mh::max(r2, minR2);

                const float contribution = mass * MASS_COEF / r2;
                if (contribution < MIN_CONTRIBUTION) continue;

                const size_t idx = indexOf(x, y);
                const int sum = int(m_cells[idx]) + int(contribution + 0.5f);
                m_cells[idx] = uint8_t(mh::min(sum, 255));
            }
        }
    }
}

void HSpaceGrid::fill(std::span<const uint8_t> vals) {
    if (vals.size() == m_cells.size())
        std::memcpy(m_cells.data(), vals.data(), vals.size());
}

Image HSpaceGrid::toImage() const {
    std::vector<uint8_t> imageData(LINE * LINE);
    for (int y = 0; y < LINE; ++y) {
        for (int x = 0; x < LINE; ++x) {
            imageData[size_t(y) * LINE + size_t(x)] = m_cells[indexOf(x, y)];
        }
    }
    return Image(LINE, LINE, 1, std::move(imageData));
}
