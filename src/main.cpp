#include "engine.hpp"
#include "engine/debug/logger.hpp"
#include "engine/settings/settings.hpp"
#include "engine/window/input/controls.hpp"

int main() {
    debug::Logger::init("latest_log.txt");
    Settings::readSettings();
    Controls::readBindings();
    Engine engine("Logistar_demo", PixelCoord(720, 480));
    Settings::applySettings(engine);
    engine.run();
}
