#pragma once
#include <cstdint>
#include "engine/math/float_point.hpp"

enum class SpectralClass : uint8_t {
    Class_O = 0, // Голубой гигант
    Class_B,     // Бело-голубой
    Class_A_F,   // Белый, Жёлто-белый
    Class_G,     // Жёлтый (как Солнце)
    Class_K,     // Оранжевый
    Class_M,     // Красный карлик
    Class_white_dwarf,   // Белый карлик
    Class_newtron_star,
    Class_black_hole,
    Class_galaxy_center
};

struct Star {
    FloatPoint pos;                   // Координаты в пространстве
    float mass;                   // Масса в массах Солнца (M_sun)
    SpectralClass spectral_class; // Спектральный класс
    uint16_t index_in_chunk;
    uint32_t color;               // Готовый цвет для отрисовки движком
};
