#include "frontend.hpp"
//
#include <algorithm>
#include <ranges>
#include "engine.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "localization/localization.hpp"
#include "engine/custom_stl/inplace_vector.hpp"
#include "engine/math/math.hpp"

enum class GunType : uint8_t {
    laser, rail, torpedo
};

struct GunCategory {
    GunType type = GunType::laser;
    uint8_t techLevel = 1;
    uint8_t calibr = 1;
    uint8_t count = 1;
    std::string_view typeStr() const noexcept {
        if (type == GunType::laser) return "laser";
        if (type == GunType::rail) return "rail";
        return "torpedo";
    }
    constexpr bool operator==(const GunCategory b) const noexcept {
        return type == b.type && techLevel == b.techLevel && calibr == b.calibr;
    }
    static constexpr bool cmp(const GunCategory a, const GunCategory b) noexcept {
        if (a.type == b.type && a.techLevel == b.techLevel) return a.calibr < b.calibr;
        if (a.type == b.type) return a.techLevel < b.techLevel;
        return a.type < b.type;
    }

    void dec() {
        count = mh::max<int>(0, count - 1); //signed
    }
    void inc() {
        count = mh::min<uint8_t>(32, count + 1);
    }
};

struct Project {
    InplaceVector<GunCategory, 8> gunCats;
};

static GunType nextType(GunType t) noexcept {
    return (t == GunType::torpedo) ? GunType::laser : GunType(uint8_t(t) + 1);
}

static void cleanUp(InplaceVector<GunCategory, 8>& cats, std::optional<size_t>& selected) noexcept {
    std::optional<GunCategory> current;
    if (selected && *selected < cats.size()) current = cats[*selected];

    bool changed = true;
    while (changed) {
        changed = false;
        for (size_t i = 0; i < cats.size(); ) {
            if (cats[i].count == 0) { cats.swap_and_pop(i); changed = true; }
            else ++i;
        }
        std::ranges::sort(cats, GunCategory::cmp);
        for (size_t i = 1; i < cats.size(); ) {
            if (cats[i] == cats[i - 1]) {
                const int sum = int(cats[i - 1].count) + int(cats[i].count);
                cats[i - 1].count = uint8_t(std::min(sum, 255));
                cats.swap_and_pop(i);
                changed = true;
                continue;
            }
            ++i;
        }
    }

    if (current) {
        for (size_t i = 0; i < cats.size(); ++i) {
            if (cats[i] == *current) { selected = i; return; }
        }
    }
    selected.reset();
}

static void drawGunOptions(GunCategory& gun, IntPoint pos,
    InplaceVector<GunCategory, 8>& cats, std::optional<size_t>& selected) {
    constexpr IntPoint BTN_SIZE(100, 20);
    constexpr IntPoint TYPE_LBL(50, 20);
    constexpr IntPoint SL_SIZE(160, 20);

    pw::SliderProps sl;
    sl.size = SL_SIZE;
    sl.min = 1.f;
    sl.max = 8.f;

    pw::CanvasProps canvas;
    canvas.size.x = SL_SIZE.x + canvas.padding * 2;
    canvas.size.y = BTN_SIZE.y * 5 + canvas.margin * 4 + canvas.padding * 2;
    canvas.pos = pos;
    pw::Canvas c(canvas);

    pw::Row row(c);
    pw::label(row, tr("type"), { .size = TYPE_LBL });
    if (pw::button(row, tr(gun.typeStr()), { .size = BTN_SIZE })) {
        gun.type = nextType(gun.type);
        cleanUp(cats, selected);
    }
    row.end();
    pw::label(c, tr("tech level: {}", gun.techLevel));
    pw::slider(c, gun.techLevel, sl);
    pw::label(c, tr("calibr: {}", gun.calibr));
    pw::slider(c, gun.calibr, sl);
}

void frontend::drawShipBuilder(Level& level) {
    constexpr IntPoint BTN_SIZE(130, 20);
    constexpr IntPoint PM_SIZE(20, 20);
    constexpr IntPoint CNT_SIZE(30, 20);

    static Project project;
    static std::optional<size_t> selected;

    // Cleanup один раз за кадр, ДО отрисовки.
    cleanUp(project.gunCats, selected);

    const int rows = int(project.gunCats.size()) + 1;
    const int rowW = CNT_SIZE.x + PM_SIZE.x + PM_SIZE.x + BTN_SIZE.x + 3 * 5;

    pw::CanvasProps canvas;
    canvas.size.x = rowW + canvas.padding * 2;
    canvas.size.y = BTN_SIZE.y * rows + canvas.margin * (rows - 1) + canvas.padding * 2;
    canvas.pos = IntPoint(0, 0);
    pw::Canvas c(canvas);

    pw::ButtonProps addBtn{ .size = IntPoint(rowW, BTN_SIZE.y) };
    if (pw::button(c, tr("add category"), addBtn)) {
        if (!project.gunCats.full()) {
            project.gunCats.push_back(GunCategory());
            cleanUp(project.gunCats, selected);   // сразу смержить дубликат
        }
    }

    for (size_t i = 0; i < project.gunCats.size(); ++i) {
        auto& cat = project.gunCats[i];
        pw::Row row(c);
        if (pw::button(row, "-", { .size = PM_SIZE })) { cat.dec(); cleanUp(project.gunCats, selected); }
        if (pw::button(row, "+", { .size = PM_SIZE }))   cat.inc();

        pw::ButtonProps catBtn{ .size = BTN_SIZE };
        if (selected && *selected == i) {
            catBtn.colorIdle = pw::cl::CHECKED;
            catBtn.colorHover = pw::cl::CHECKED;
        }
        if (pw::button(row, fmt("x{} {};t{};c{}", cat.count, tr(cat.typeStr()), cat.techLevel, cat.calibr), catBtn))
            selected = (selected && *selected == i) ? std::nullopt : std::optional<size_t>(i);
    }

    if (selected && *selected < project.gunCats.size())
        drawGunOptions(project.gunCats[*selected], IntPoint(canvas.size.x + 5, 0), project.gunCats, selected);
    else
        selected.reset();
}
