// test_transit.cpp
#include "catch2/catch_amalgamated.hpp"
#include "game/transit.hpp"
#include "game/hspace_grid.hpp"
#include "game/star.hpp"
#include <memory>
#include <random>
#include <span>

// isPassable(64, 1) = 64 >= 64 -> passable -> transital
static constexpr uint8_t HDP = 64;

static std::unique_ptr<HSpaceGrid> generateGrid() {
    auto hsGrid = std::make_unique<HSpaceGrid>();
    hsGrid->generate(std::span<Star>()); //defaul bonus = 1;
    return hsGrid;
}

static std::unique_ptr<HSpaceGrid> grid = generateGrid();

TEST_CASE("A->A does not crash, returns sane travelTicks", "[transit]") {
    FloatPoint a(1000.f, 1000.f);
    auto result = transit::computePathTransital(*grid, a, a, HDP);
    
    REQUIRE(result.transital == true);

    // single cell, bonus=1, hdPower=64:
    // sumInvBonus = INV_BONUS_TABLE[1] = 65536
    // num = 200 * 65536 = 13107200
    // den = 65536 * 64 = 4194304
    // travelTicks = 13107200 / 4194304 = 3
    REQUIRE(result.travelTicks == 3);
}

static void testEquals(FloatPoint a, FloatPoint b) {
    auto ab = transit::computePathTransital(*grid, a, b, HDP);
    auto ba = transit::computePathTransital(*grid, b, a, HDP);
    REQUIRE(ab.transital == ba.transital);
    REQUIRE(ab.travelTicks == ba.travelTicks);
}

TEST_CASE("A->B always equals B->A", "[transit]") {
    // [15.f...1985.f]
    testEquals(FloatPoint(1000.f, 1000.f), FloatPoint(500.f, 500.f));
    testEquals(FloatPoint(15.f, 15.f), FloatPoint(1985.f, 1985.f));
    testEquals(FloatPoint(15.f, 1985.f), FloatPoint(1985.f, 1985.f));
    testEquals(FloatPoint(20.999'999f, 20.999'999f), FloatPoint(20.999'999f, 170.999'999f));
}

TEST_CASE("No integer division by zero", "[transit]") {
    // 1. Пограничные значения float на стыке тайлов (20.0f — граница 9-й и 10-й ячеек)
    testEquals(FloatPoint(19.999'998f, 100.f), FloatPoint(20.000'002f, 100.f));
    testEquals(FloatPoint(20.0f, 100.f), FloatPoint(19.999'999f, 100.f));
    // 2. Максимальное сближение внутри соседних тайлов (qA = 10*512 - 1, qB = 10*512)
    // Проверяет случай |qEnd - qStart| == 1 (минимальный ненулевой знаменатель absDd)
    testEquals(FloatPoint(19.996094f, 50.f), FloatPoint(20.0f, 50.f));
}

TEST_CASE("No segfault with supercover", "[transit]") {
    // 3. Идеальная диагональ (угол 45 градусов) — гарантированно активирует supercover на каждом шаге
    testEquals(FloatPoint(16.0f, 16.0f), FloatPoint(1984.0f, 1984.0f));
    testEquals(FloatPoint(16.0f, 1984.0f), FloatPoint(1984.0f, 16.0f));
    // 4. Диагональ со сдвигом (проверка tie-breaking при разных пропорциях)
    testEquals(FloatPoint(20.5f, 20.5f), FloatPoint(120.5f, 70.5f)); // dx = 100, dy = 50 (соотношение 2:1)
    // 5. Минимальный диагональный переход (1x1 тайл) с supercover вплотную к границам [15..1985]
    testEquals(FloatPoint(15.0f, 15.0f), FloatPoint(17.0f, 17.0f));
    testEquals(FloatPoint(1983.0f, 1983.0f), FloatPoint(1985.0f, 1985.0f));
}

TEST_CASE("Motion in one tile", "[transit]") {
    // 6. Разные точки внутри ОДНОГО тайла (cStart == cEnd, но qStart != qEnd)
    testEquals(FloatPoint(20.1f, 20.1f), FloatPoint(21.9f, 21.9f));
}

TEST_CASE("Motion by one axis", "[transit]") {
    // 7. Строго горизонтальный и вертикальный проход через всю карту
    testEquals(FloatPoint(15.0f, 1000.0f), FloatPoint(1985.0f, 1000.0f));
    testEquals(FloatPoint(1000.0f, 15.0f), FloatPoint(1000.0f, 1985.0f));
}

TEST_CASE("Out of bounds safety", "[transit]") {
    // 8. Выход за пределы рабочего диапазона (проверка безопасности clampCell)
    testEquals(FloatPoint(0.0f, 0.0f), FloatPoint(2000.0f, 2000.0f));
    testEquals(FloatPoint(-100.0f, 500.0f), FloatPoint(2500.0f, 500.0f));
}

static std::unique_ptr<HSpaceGrid> generateRandomizedGrid() {
    std::mt19937 rng(123456); // не принимает все виды char в шаблон
    std::uniform_int_distribution<uint16_t> dist(1, 255);
    std::vector<uint8_t> randVals(1'000'000);
    for (auto& val : randVals) {
        val = dist(rng);
    }
    auto hsGrid = std::make_unique<HSpaceGrid>();
    hsGrid->fill(randVals);
    return hsGrid;
}

static std::unique_ptr<HSpaceGrid> randomizedGrid = generateRandomizedGrid();

static void testEqualsOnRand(FloatPoint a, FloatPoint b) {
    auto ab = transit::computePathTransital(*randomizedGrid, a, b, HDP);
    auto ba = transit::computePathTransital(*randomizedGrid, b, a, HDP);
    REQUIRE(ab.transital == ba.transital);
    REQUIRE(ab.travelTicks == ba.travelTicks);
}

TEST_CASE("1000 random transits", "[transit]") {
    std::mt19937 rng(123456);
    std::uniform_real_distribution<float> dist(0.f, 2000.f);
    for (int i = 0; i < 1000; ++i) {
        testEqualsOnRand(FloatPoint(dist(rng), dist(rng)), FloatPoint(dist(rng), dist(rng)));
    }
}
