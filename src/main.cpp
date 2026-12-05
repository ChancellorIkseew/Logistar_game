#include "engine.hpp"
#include "engine/debug/logger.hpp"
#include "engine/settings/settings.hpp"
#include "engine/window/input/controls.hpp"
#include "engine/render/load_png.hpp"
#include "engine/util/platform/platform.hpp"
#include "frontend/localization/localization.hpp"

static debug::Logger logger("main");

int main() {
    try {
        debug::Logger::init("latest_log.txt");
        Settings::readSettings();
        {
            //Console apears here. Logs before it are written only in log file;
            debug::Logger::LockGuard guard;
            util::platform::Console::setVisible(Settings::gui.showConsole);
        }
        Controls::readBindings();
        Localization::load(Settings::gui.lang);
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
