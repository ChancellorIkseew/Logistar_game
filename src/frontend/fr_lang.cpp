#include "frontend.hpp"
//
#include "engine/settings/settings.hpp"
#include "engine/io/folders.hpp"
#include "engine/io/parser/tin_parser.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "localization/localization.hpp"

static auto loadLangs() {
    auto langs = io::folders::getContents(io::folders::LANG, io::folders::ContentsType::file);
    for (auto& lang : langs) {
        const size_t dot = lang.find(".tin", 4);
        if (dot != std::string::npos)
            lang.resize(dot);
    }
    return langs;
}

void frontend::drawLang(Engine& engine) {
    static io::folders::Contents langs = loadLangs();

    constexpr IntPoint BTN_SIZE(200, 40);

    pw::CanvasProps canvas;
    canvas.size = canvas.sizeFromSameWidgets(BTN_SIZE, langs.size() + 1);
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::Canvas c(canvas);
    for (const auto& lang : langs) {
        pw::ButtonProps btn;
        btn.size = BTN_SIZE;
        if (lang == Settings::gui.lang) {
            btn.colorIdle = pw::cl::CHECKED;
            btn.colorHover = pw::cl::CHECKED;
        }

        if (pw::button(c, lang, btn)) {
            Settings::gui.lang = lang;
            Settings::applySettings(engine);
            Settings::writeSettings();

            const tin::Data data = tin::read(io::folders::LANG / fmt("{}.tin", lang));
            FlatHashMap<String, std::string> dict(data.size());
            for (auto& [key, value] : data) {
                dict.emplace(String(key.data(), key.size()), std::move(value));
            }
            Localization::load(std::move(dict));
        }
    }

    pw::ButtonProps back;
    back.size = BTN_SIZE;
    if (pw::button(c, tr("Back"), back)) frontend::closeTopmost();
}
