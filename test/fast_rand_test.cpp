#include "catch2/catch_amalgamated.hpp"
#include "engine/math/fast_rand.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <numeric>
#include <vector>

template <typename Func>
double calculateChiSquare(Func generator, size_t sampleCount, size_t numBins, float minVal, float maxVal) {
    std::vector<size_t> bins(numBins, 0);
    const float range = maxVal - minVal;

    for (uint32_t i = 0; i < sampleCount; ++i) {
        float val = generator(i);
        // Проверка выхода за границы
        REQUIRE(val >= minVal);
        REQUIRE(val <= maxVal);
        // Определяем индекс корзины
        size_t binIdx = static_cast<size_t>(((val - minVal) / range) * numBins);
        if (binIdx >= numBins)
            binIdx = numBins - 1; // На случай точного попадания в maxVal (1.0f)
        bins[binIdx]++;
    }

    const double expected = static_cast<double>(sampleCount) / numBins;
    double chiSquare = 0.0;
    for (size_t count : bins) {
        double diff = static_cast<double>(count) - expected;
        chiSquare += (diff * diff) / expected;
    }

    return chiSquare;
}

TEST_CASE("PRNG Uniformity and Distribution Tests", "[util][rng]") {
    constexpr size_t SAMPLE_COUNT = 1'000'000;
    constexpr size_t NUM_BINS = 100;
    // Для 99 степеней свободы (NUM_BINS - 1) критическое значение хи-квадрат
    // при уровне значимости p = 0.001 составляет ~148.23.
    // Если значение меньше, распределение считается равномерным.
    constexpr double CHI_SQUARE_CRITICAL_99_DOF = 148.23;

    SECTION("randNormalized [0, 1] uniformity") {
        double chi2 = calculateChiSquare(mh::randNormalized, SAMPLE_COUNT, NUM_BINS, 0.0f, 1.0f);
        INFO("Chi-square value: " << chi2);
        CHECK(chi2 < CHI_SQUARE_CRITICAL_99_DOF);

        // Проверка среднего (ожидается 0.5) и дисперсии (ожидается 1/12 ≈ 0.08333)
        double sum = 0.0;
        double sumSq = 0.0;
        for (uint32_t i = 0; i < SAMPLE_COUNT; ++i) {
            double v = mh::randNormalized(i);
            sum += v;
            sumSq += v * v;
        }
        double mean = sum / SAMPLE_COUNT;
        double variance = (sumSq / SAMPLE_COUNT) - (mean * mean);

        CHECK_THAT(mean, Catch::Matchers::WithinAbs(0.5, 0.002));
        CHECK_THAT(variance, Catch::Matchers::WithinAbs(1.0 / 12.0, 0.002));
    }

    SECTION("randMunus1to1 [-1, 1] uniformity") {
        double chi2 = calculateChiSquare(mh::randMunus1to1, SAMPLE_COUNT, NUM_BINS, -1.0f, 1.0f);
        INFO("Chi-square value: " << chi2);
        CHECK(chi2 < CHI_SQUARE_CRITICAL_99_DOF);
    }

    SECTION("randAngleRad [0, 2*PI] uniformity") {
        constexpr float TWO_PI = 3.1415926535f * 2.f;
        double chi2 = calculateChiSquare(mh::randAngleRad, SAMPLE_COUNT, NUM_BINS, 0.0f, TWO_PI);
        INFO("Chi-square value: " << chi2);
        CHECK(chi2 < CHI_SQUARE_CRITICAL_99_DOF);
    }
}
