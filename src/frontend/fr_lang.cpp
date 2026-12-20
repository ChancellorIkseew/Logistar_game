#include "frontend.hpp"
//
#include "engine/settings/settings.hpp"
#include "engine/io/folders.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "localization/localization.hpp"

static std::vector<std::string> loadLangs() {
    std::vector<std::string> langs;
    for (auto& entry : io::getFilesRecursive("res/lang")) {
        langs.push_back(entry.path().stem().string());
    }
    return langs;
}

void frontend::drawLang(Engine& engine) {
    static auto langs = loadLangs();

    constexpr pw::ButtonProps BTN{ .size = IntPoint(200, 40) };

    pw::CanvasProps canvas;
    canvas.size = canvas.sizeFromSameWidgets(BTN.size, langs.size() + 1);
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::Canvas c(canvas);
    for (const auto& lang : langs) {
        const bool checked = lang == Settings::gui.lang;
        if (pw::button(c, lang, BTN, checked)) {
            Settings::gui.lang = lang;
            Settings::applySettings(engine);
            Settings::writeSettings();
            Localization::load(lang);
        }
    }

    if (pw::button(c, tr("Back"), BTN)) frontend::closeTopmost();
}
