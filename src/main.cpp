#include "engine.hpp"
#include "engine/debug/logger.hpp"
#include "engine/settings/settings.hpp"
#include "engine/window/input/controls.hpp"
#include "engine/render/load_png.hpp"

#include "frontend/localization/localization.hpp"
#include "engine/io/parser/tin_parser.hpp"

static debug::Logger logger("main");

int main() {
    try {
        debug::Logger::init("latest_log.txt");
        Settings::readSettings();
        Controls::readBindings();
        {
            const tin::Data data = tin::read("res/lang/ru_RU.tin");
            FlatHashMap<String, std::string> dict(data.size());
            for (auto& [key, value] : data) {
                dict.emplace(String(key.data(), key.size()), std::move(value));
            }
            Localization::load(std::move(dict));
        }
        Engine engine("Logistar_demo", IntPoint(720, 480));
        engine.getWindow().setIcon(png::load("res/icon.png"));
        Settings::applySettings(engine);
        engine.run();
    }
    catch (const std::exception& e) {
        logger.error(e.what());
    }

    return 0;
}
