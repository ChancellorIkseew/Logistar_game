#pragma once
#include <cstdint>
#include <vector>
#include "star.hpp"

// В этом модуле используется snake_case для переменных
// из-за обилия сложных терминов, чтение которых в camelCase
// было бы затруднительно.

// Параметры генератора галактики
struct GalaxyConfig {
    uint16_t star_count = 10000;

    // Размеры (в условных единицах или световых годах)
    float galaxy_radius_ly = 1000.0f;
    float core_radius_ly = 150.0f;

    // Параметры бара (перемычки)
    bool has_bar = true;
    float bar_length_ly = 350.0f;
    float bar_width_ly = 80.0f;
    float bar_angle_deg = 45.0f; // Угол наклона перемычки

    // Параметры спиральных рукавов
    uint16_t arm_count = 2;
    float spiral_tightness = 0.5f; // Насколько круто закручены рукава
    float arm_width = 70.0f;       // Размытие/толщина рукава
};

namespace galaxy_generator {
    std::vector<Star> generate(uint32_t seed, const GalaxyConfig& config, FloatPoint mapCenter);
}
