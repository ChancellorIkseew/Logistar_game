#include <vector>
#include <cmath>
#include <random>
#include <cstdint>

// 1. Компактная структура звезды (DOD-friendly)
enum class SpectralClass : uint8_t {
    Class_O = 0, // Голубой гигант
    Class_B,     // Бело-голубой
    Class_A,     // Белый
    Class_F,     // Жёлто-белый
    Class_G,     // Жёлтый (как Солнце)
    Class_K,     // Оранжевый
    Class_M,     // Красный карлик
    Class_WhiteDwarf   // Белый карлик
};

struct RGBA {
    uint8_t r, g, b, a;
};

struct StarHotData {
    float x, y, z;               // Координаты в пространстве
    float mass;                  // Масса в массах Солнца (M_sun)
    SpectralClass spectral_class; // Спектральный класс
    uint32_t color;                  // Готовый цвет для отрисовки движком
};

constexpr uint32_t PackRGBA(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
    return (static_cast<uint32_t>(r) << 24) |
        (static_cast<uint32_t>(g) << 16) |
        (static_cast<uint32_t>(b) << 8) |
        static_cast<uint32_t>(a);
}

// 2. Параметры генератора
struct GalaxyConfig {
    size_t star_count = 10000;

    // Размеры (в условных единицах или световых годах)
    float galaxy_radius = 1000.0f;
    float core_radius = 150.0f;

    // Параметры бара (перемычки)
    bool has_bar = true;
    float bar_length = 350.0f;
    float bar_width = 80.0f;
    float bar_angle_deg = 45.0f; // Угол наклона перемычки

    // Параметры спиральных рукавов
    size_t arm_count = 2;
    float spiral_tightness = 0.5f; // Насколько круто закручены рукава
    float arm_width = 70.0f;        // Размытие/толщина рукава
};

class GalaxyGenerator {
public:
    static std::vector<StarHotData> Generate(uint32_t seed, const GalaxyConfig& config) {
        std::vector<StarHotData> stars;
        stars.reserve(config.star_count);

        std::mt19937 rng(seed);
        std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
        std::uniform_real_distribution<float> dist_sym(-1.0f, 1.0f);
        std::normal_distribution<float> gauss(0.0f, 1.0f);

        const float bar_angle_rad = config.bar_angle_deg * (3.14159265f / 180.0f);

        while (stars.size() < config.star_count) {
            // --- ШАГ 1: Генерация случайной точки в пределах диска ---
            float rx = dist_sym(rng) * config.galaxy_radius;
            float ry = dist_sym(rng) * config.galaxy_radius;
            float r = std::sqrt(rx * rx + ry * ry);

            if (r > config.galaxy_radius) continue;

            // --- ШАГ 2: Расчёт карты плотности (Density Grid on-the-fly) ---

            // A. Базовый дисковый спад плотности
            float density_disc = std::exp(-r / (config.galaxy_radius * 0.4f));

            // B. Плотность Сферического Ядра (Bulge)
            float density_core = (r < config.core_radius) ? std::exp(-r / (config.core_radius * 0.3f)) * 2.0f : 0.0f;

            // C. Плотность Перемычки (Bar)
            float density_bar = 0.0f;
            if (config.has_bar) {
                // Поворачиваем координаты относительно угла бара
                float rot_x = rx * std::cos(-bar_angle_rad) - ry * std::sin(-bar_angle_rad);
                float rot_y = rx * std::sin(-bar_angle_rad) + ry * std::cos(-bar_angle_rad);

                if (std::abs(rot_x) < config.bar_length && std::abs(rot_y) < config.bar_width) {
                    float factor_x = 1.0f - (std::abs(rot_x) / config.bar_length);
                    float factor_y = 1.0f - (std::abs(rot_y) / config.bar_width);
                    density_bar = factor_x * factor_y * 2.5f;
                }
            }

            // D. Плотность Спиральных Рукавов
            float density_arms = 0.0f;
            if (r > config.core_radius * 0.5f) {
                float angle = std::atan2(ry, rx);

                // Логарифмическая спираль: theta = ln(r / a) / b
                float expected_angle = std::log(r / config.core_radius) / config.spiral_tightness;

                // Минимальное расстояние по углу до ближайшего рукава
                float min_angle_diff = 100.0f;
                for (size_t i = 0; i < config.arm_count; ++i) {
                    float arm_offset = i * (2.0f * 3.14159265f / config.arm_count);
                    float diff = std::fmod(angle - expected_angle - arm_offset + 5.0f * 3.14159265f, 2.0f * 3.14159265f) - 3.14159265f;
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
            if (dist01(rng) > spawn_probability) {
                continue; // Точка отброшена, плотность слишком мала
            }

            // Добавляем немного нормального шума/сдвига координаты (гауссиана)
            float final_x = rx + gauss(rng) * 5.0f;
            float final_y = ry + gauss(rng) * 5.0f;
            float final_z = gauss(rng) * (30.0f * (1.0f - r / config.galaxy_radius)); // Диск уплощается к краям

            // --- ШАГ 4: Назначение спектрального класса, массы и цвета ---
            StarHotData star;
            star.x = final_x;
            star.y = final_y;
            star.z = final_z;

            AssignPhysicalProperties(star, total_density, r / config.galaxy_radius, dist01(rng));

            stars.push_back(star);
        }

        return stars;
    }

private:
    static void AssignPhysicalProperties(StarHotData& star, float local_density, float norm_radius, float roll) {
        // В рукавах (высокая плотность) шанс получить O/B гигант сильно выше!
        float o_b_modifier = (local_density > 1.5f) ? 3.0f : 0.2f;

        if (roll < 0.005f * o_b_modifier) { // Класс O (Очень редкий, голубой)
            star.spectral_class = SpectralClass::Class_O;
            star.mass = 20.0f + roll * 1000.0f;
            star.color = PackRGBA(155, 176, 255, 255);
        }
        else if (roll < 0.03f * o_b_modifier) { // Класс B (Бело-голубой)
            star.spectral_class = SpectralClass::Class_B;
            star.mass = 6.0f + roll * 100.0f;
            star.color = PackRGBA(170, 191, 255, 255);
        }
        else if (roll < 0.10f) { // Класс A/F (Белый)
            star.spectral_class = SpectralClass::Class_A;
            star.mass = 1.8f + roll * 10.0f;
            star.color = PackRGBA(248, 247, 255, 255);
        }
        else if (roll < 0.25f) { // Класс G (Жёлтый, как Солнце)
            star.spectral_class = SpectralClass::Class_G;
            star.mass = 0.9f + roll * 1.0f;
            star.color = PackRGBA(255, 244, 214, 255);
        }
        else if (roll < 0.50f) { // Класс K (Оранжевый)
            star.spectral_class = SpectralClass::Class_K;
            star.mass = 0.6f + roll * 0.5f;
            star.color = PackRGBA(255, 210, 161, 255);
        }
        else if (roll < 0.92f) { // Класс M (Красный карлик - самый частый)
            star.spectral_class = SpectralClass::Class_M;
            star.mass = 0.1f + roll * 0.4f;
            star.color = PackRGBA(255, 120, 90, 255);
        }
        else { // Белый карлик (Старые остатки в ядре)
            star.spectral_class = SpectralClass::Class_WhiteDwarf;
            star.mass = 0.6f + roll * 0.3f;
            star.color = PackRGBA(200, 220, 255, 200); // Слегка прозрачный
        }
    }
};
