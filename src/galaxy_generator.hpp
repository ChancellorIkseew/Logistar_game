#pragma once
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>
#include "engine/coords/math.hpp"

// 1. Компактная структура звезды (DOD-friendly)
enum class SpectralClass : uint8_t {
    Class_O = 0, // Голубой гигант
    Class_B,     // Бело-голубой
    Class_A_F,   // Белый, Жёлто-белый
    Class_G,     // Жёлтый (как Солнце)
    Class_K,     // Оранжевый
    Class_M,     // Красный карлик
    Class_white_dwarf,   // Белый карлик
    Class_newtron_star,
    Class_black_hole
};

struct StarHotData {
    float x, y;                   // Координаты в пространстве
    float mass;                   // Масса в массах Солнца (M_sun)
    SpectralClass spectral_class; // Спектральный класс
    uint16_t index;
    uint32_t color;               // Готовый цвет для отрисовки движком
};

// 2. Параметры генератора
struct GalaxyConfig {
    size_t star_count = 10000;

    // Размеры (в условных единицах или световых годах)
    float galaxy_radius_ly = 1000.0f;
    float core_radius_ly = 150.0f;

    // Параметры бара (перемычки)
    bool has_bar = true;
    float bar_length_ly = 350.0f;
    float bar_width_ly = 80.0f;
    float bar_angle_deg = 45.0f; // Угол наклона перемычки

    // Параметры спиральных рукавов
    size_t arm_count = 2;
    float spiral_tightness = 0.5f; // Насколько круто закручены рукава
    float arm_width = 70.0f;        // Размытие/толщина рукава
};

class GalaxyGenerator {
    static constexpr float PI_F = 3.14159265f;
public:
    static std::vector<StarHotData> generate(uint32_t seed, const GalaxyConfig& config) {
        std::vector<StarHotData> stars;
        stars.reserve(config.star_count);

        std::mt19937 rng(seed);
        std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
        std::uniform_real_distribution<float> dist_sym(-1.0f, 1.0f);
        std::normal_distribution<float> gauss(0.0f, 1.0f);

        const float bar_angle_rad = config.bar_angle_deg * (PI_F / 180.0f);

        while (stars.size() < config.star_count) {
            // --- ШАГ 1: Генерация случайной точки в пределах диска ---
            float rx = dist_sym(rng) * config.galaxy_radius_ly;
            float ry = dist_sym(rng) * config.galaxy_radius_ly;
            float r = std::sqrt(rx * rx + ry * ry);

            if (r > config.galaxy_radius_ly)
                continue;

            // --- ШАГ 2: Расчёт карты плотности (Density Grid on-the-fly) ---

            // A. Базовый дисковый спад плотности
            float density_disc = std::exp(-r / (config.galaxy_radius_ly * 0.4f));

            // B. Плотность Сферического Ядра (Bulge)
            float density_core = (r < config.core_radius_ly) ? std::exp(-r / (config.core_radius_ly * 0.3f)) * 2.0f : 0.0f;

            // C. Плотность Перемычки (Bar)
            float density_bar = 0.0f;
            if (config.has_bar) {
                // Поворачиваем координаты относительно угла бара
                float rot_x = rx * std::cos(-bar_angle_rad) - ry * std::sin(-bar_angle_rad);
                float rot_y = rx * std::sin(-bar_angle_rad) + ry * std::cos(-bar_angle_rad);

                if (std::abs(rot_x) < config.bar_length_ly && std::abs(rot_y) < config.bar_width_ly) {
                    float factor_x = 1.0f - (std::abs(rot_x) / config.bar_length_ly);
                    float factor_y = 1.0f - (std::abs(rot_y) / config.bar_width_ly);
                    density_bar = factor_x * factor_y * 2.5f;
                }
            }

            // D. Плотность Спиральных Рукавов
            float density_arms = 0.0f;
            if (r > config.core_radius_ly * 0.5f) {
                float angle = std::atan2(ry, rx);

                // Логарифмическая спираль: theta = ln(r / a) / b
                float expected_angle = std::log(r / config.core_radius_ly) / config.spiral_tightness;

                // Минимальное расстояние по углу до ближайшего рукава
                float min_angle_diff = 100.0f;
                for (size_t i = 0; i < config.arm_count; ++i) {
                    float arm_offset = i * (2.0f * PI_F / config.arm_count);
                    float diff = std::fmod(angle - expected_angle - arm_offset + 5.0f * PI_F, 2.0f * PI_F) - PI_F;
                    if (std::abs(diff) < std::abs(min_angle_diff)) {
                        min_angle_diff = diff;
                    }
                }

                // Переводим угловое отклонение в физическое расстояние
                float dist_to_arm = std::abs(min_angle_diff) * r;
                density_arms = std::exp(-(dist_to_arm * dist_to_arm) / (2.0f * config.arm_width * config.arm_width)) * 2.0f;
            }

            // Итоговая суммарная плотность в точке
            float total_density = density_disc + density_core + density_bar + density_arms;

            // Нормализация плотности для Rejection Sampling
            float spawn_probability = std::min(total_density / 3.5f, 1.0f);

            // --- ШАГ 3: Rejection Sampling (Отбор) ---
            if (dist01(rng) > spawn_probability)
                continue; // Точка отброшена, плотность слишком мала

            StarHotData star{};
            // Добавляем немного нормального шума/сдвига координаты (гауссиана)
            star.x = rx + gauss(rng) * 5.0f;
            star.y = ry + gauss(rng) * 5.0f;
            star.index = stars.size();

            assignPhysicalProperties(star, total_density, r / config.galaxy_radius_ly, dist01(rng));

            stars.push_back(star);
        }

        updateAge(stars, config);
        return stars;
    }

private:
    static void assignPhysicalProperties(StarHotData& star, float local_density, float norm_radius, float roll) {
        // В рукавах (высокая плотность) шанс получить O/B гигант сильно выше!
        float o_b_modifier = (local_density > 1.5f) ? 3.0f : 0.2f;

        if (roll < 0.005f * o_b_modifier) {
            star.spectral_class = SpectralClass::Class_O;
            star.mass = 20.0f + roll * 1000.0f;
            star.color = 0x98'B0'FF'FF;
        }
        else if (roll < 0.03f * o_b_modifier) {
            star.spectral_class = SpectralClass::Class_B;
            star.mass = 6.0f + roll * 100.0f;
            star.color = 0xAA'BF'FF'FF;
        }
        else if (roll < 0.10f) {
            star.spectral_class = SpectralClass::Class_A_F;
            star.mass = 1.8f + roll * 10.0f;
            star.color = 0xF8'F7'FF'FF;
        }
        else if (roll < 0.25f) {
            star.spectral_class = SpectralClass::Class_G;
            star.mass = 0.9f + roll * 1.0f;
            star.color = 0xFF'F4'D6'FF;
        }
        else if (roll < 0.50f) {
            star.spectral_class = SpectralClass::Class_K;
            star.mass = 0.6f + roll * 0.5f;
            star.color = 0xFF'D2'A1'FF;
        }
        else if (roll < 0.92f) {
            star.spectral_class = SpectralClass::Class_M;
            star.mass = 0.1f + roll * 0.4f;
            star.color = 0xFF'78'5A'FF;
        }
        else {
            star.spectral_class = SpectralClass::Class_white_dwarf;
            star.mass = 0.6f + roll * 0.3f;
            star.color = 0xC8'DC'FF'C8;
        }
    }

    static void updateAge(std::vector<StarHotData>& galaxy, const GalaxyConfig& config) {
        const float sqCoreRadius = t1::pow2f(config.core_radius_ly);
        for (auto& star : galaxy) {
            float sqDistance = t1::pow2f(star.x) + t1::pow2f(star.y);

            if (sqDistance < sqCoreRadius) {
                if (star.spectral_class == SpectralClass::Class_O) {
                    star.spectral_class = SpectralClass::Class_black_hole;
                    star.color = 0x59'59'6D'FF;
                }
                else if (star.spectral_class == SpectralClass::Class_B) {
                    star.spectral_class = SpectralClass::Class_newtron_star;
                    star.color = 0xB0'9E'C5'FF;
                }
            }
        }
    }
};
