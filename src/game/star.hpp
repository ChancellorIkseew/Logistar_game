#pragma once
#include <cstdint>
#include "engine/math/float_point.hpp"

enum class SpectralClass : uint8_t {
    class_O = 0, // Голубой гигант
    class_B,     // Бело-голубой
    class_A_F,   // Белый, Жёлто-белый
    class_G,     // Жёлтый (как Солнце)
    class_K,     // Оранжевый
    class_M,     // Красный карлик
    white_dwarf,
    neutron_star,
    black_hole,
    galaxy_center
};

struct Star {
    FloatPoint pos;               // Координаты в пространстве
    float mass;                   // Масса в массах Солнца (M_sun)
    SpectralClass spectral_class; // Спектральный класс
    uint16_t index_in_chunk;
    uint32_t color;               // Готовый цвет для отрисовки движком
};
