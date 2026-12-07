#include "galaxy_generator.hpp"
//
#include <random>
#include "engine/math/math.hpp"

namespace priv {
    static void assignPhysicalProperties(Star& star, float local_density, float roll);
    static void updateAge(std::vector<Star>& galaxy, const GalaxyConfig& config);
    static Star createGalaxyCenter();
}

std::vector<Star> galaxy_generator::generate(uint32_t seed, const GalaxyConfig& config) {
    std::vector<Star> stars;
    stars.reserve(config.star_count);
    stars.push_back(priv::createGalaxyCenter());

    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
    std::uniform_real_distribution<float> dist_sym(-1.0f, 1.0f);
    std::normal_distribution<float> gauss(0.0f, 1.0f);

    constexpr float PI_F = 3.14159265f;
    const float bar_angle_rad = config.bar_angle_deg * (PI_F / 180.0f);

    while (stars.size() < config.star_count) {
        // --- ШАГ 1: Генерация случайной точки в пределах диска ---
        float rx = dist_sym(rng) * config.galaxy_radius_ly;
        float ry = dist_sym(rng) * config.galaxy_radius_ly;
        float r = std::sqrt(rx * rx + ry * ry);

        if (r > config.galaxy_radius_ly)
            continue;

        // --- ШАГ 2: Аналитический расчёт плотности в точке (rx, ry) ---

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

            // Логарифмическая спираль: theta = ln(r / core_radius) / spiral_tightness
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
        float spawn_probability = mh::min(total_density / 3.5f, 1.0f);

        // --- ШАГ 3: Rejection Sampling (Отбор) ---
        if (dist01(rng) > spawn_probability)
            continue; // Точка отброшена, плотность слишком мала

        // Добавляем небольшой гауссовский сдвиг (5 св. лет) для естественного рассеивания
        float final_x = rx + gauss(rng) * 5.0f;
        float final_y = ry + gauss(rng) * 5.0f;
        float final_r2 = mh::pow2f(final_x) + mh::pow2f(final_y);
        
        // Отбрасываем точку, если шум вытолкнул её за пределы радиуса галактики
        if (final_r2 > mh::pow2f(config.galaxy_radius_ly))
            continue;

        Star star{};
        star.pos = FloatPoint(final_x, final_y);
        priv::assignPhysicalProperties(star, total_density, dist01(rng));
        stars.push_back(star);
    }

    priv::updateAge(stars, config);
    // Расчёты требующие систему координат с [0; 0] в центре завершены.
    // Сдвигаем систему координат, чтобы оставить только положительные.
    for (Star& star : stars) {
        star.pos += FloatPoint(config.galaxy_radius_ly, config.galaxy_radius_ly);
    }

    return stars;
}

static void priv::assignPhysicalProperties(Star& star, float local_density, float roll) {
    // В рукавах (высокая плотность) шанс получить O/B гигант сильно выше!
    float o_b_modifier = (local_density > 1.5f) ? 3.0f : 0.2f;

    if (roll < 0.005f * o_b_modifier) {
        star.spectral_class = SpectralClass::class_O;
        star.mass = 20.0f + roll * 1000.0f;
        star.color = 0x98'B0'FF'FF;
    }
    else if (roll < 0.03f * o_b_modifier) {
        star.spectral_class = SpectralClass::class_B;
        star.mass = 6.0f + roll * 100.0f;
        star.color = 0xAA'BF'FF'FF;
    }
    else if (roll < 0.10f) {
        star.spectral_class = SpectralClass::class_A_F;
        star.mass = 1.8f + roll * 10.0f;
        star.color = 0xF8'F7'FF'FF;
    }
    else if (roll < 0.25f) {
        star.spectral_class = SpectralClass::class_G;
        star.mass = 0.9f + roll * 1.0f;
        star.color = 0xFF'F4'D6'FF;
    }
    else if (roll < 0.50f) {
        star.spectral_class = SpectralClass::class_K;
        star.mass = 0.6f + roll * 0.5f;
        star.color = 0xFF'D2'A1'FF;
    }
    else if (roll < 0.92f) {
        star.spectral_class = SpectralClass::class_M;
        star.mass = 0.1f + roll * 0.4f;
        star.color = 0xFF'78'5A'FF;
    }
    else {
        star.spectral_class = SpectralClass::white_dwarf;
        star.mass = 0.6f + roll * 0.3f;
        star.color = 0xC8'DC'FF'C8;
    }
}

static void priv::updateAge(std::vector<Star>& galaxy, const GalaxyConfig& config) {
    const float sqCoreRadius = mh::pow2f(config.core_radius_ly);
    for (auto& star : galaxy) {
        float sqDistance = mh::pow2f(star.pos.x) + mh::pow2f(star.pos.y);

        if (sqDistance < sqCoreRadius) {
            if (star.spectral_class == SpectralClass::class_O) {
                star.spectral_class = SpectralClass::black_hole;
                star.color = 0x59'59'6D'FF;
            }
            else if (star.spectral_class == SpectralClass::class_B) {
                star.spectral_class = SpectralClass::neutron_star;
                star.color = 0xB0'9E'C5'FF;
            }
        }
    }
}

static Star priv::createGalaxyCenter() {
    Star star;
    star.spectral_class = SpectralClass::galaxy_center;
    star.mass = 800.f;
    star.pos = FloatPoint(0, 0);
    star.color = 0x59'59'6D'FF;
    return star;
}
