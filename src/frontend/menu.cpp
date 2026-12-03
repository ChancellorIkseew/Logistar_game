#include "frontend.hpp"
//
#include "engine.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"

struct GUI_ {
	bool showMenu = false;
	bool showSettings = false;
};

GUI_ gui;

void frontend::drawMenu(Engine& engine) {
	if (pw::global::input->jactive(Escape)) gui.showMenu = !gui.showMenu;
	if (!gui.showMenu) return;
	if (gui.showSettings) return frontend::drawSettings(engine);

	pw::ButtonProps btn;
	btn.size = IntPoint(200, 50);

	pw::CanvasProps canvas;
	canvas.size = canvas.sizeFromSameWidgets(btn.size, 2);
	canvas.pos = (pw::global::windowSize - canvas.size) / 2;

	pw::Canvas c(canvas);
	if (pw::button(c, "Settings", btn)) gui.showSettings = true;
	if (pw::button(c, "Exit game", btn)) engine.getWindow().close();
}

void frontend::drawSettings(Engine& engine) {
	pw::ButtonProps btn;
	btn.size = IntPoint(200, 50);

	pw::CanvasProps canvas;
	canvas.size = canvas.sizeFromSameWidgets(btn.size, 6);
	canvas.pos = (pw::global::windowSize - canvas.size) / 2;

	pw::Canvas c(canvas);
	if (pw::button(c, "Gameplay", btn)) { /**/ }
	if (pw::button(c, "Controls", btn)) { /**/ }
	if (pw::button(c, "Graphicks", btn)) { /**/ }
	if (pw::button(c, "Audio", btn)) { /**/ }
	if (pw::button(c, "GUI", btn)) { /**/ }
	if (pw::button(c, "Language", btn)) { /**/ }
}

#include "engine/settings/settings.hpp"

struct Draft {
	bool fullscreen;
};

void loadDraft(Draft& draft) {
	draft.fullscreen = Settings::display.fullscreen;
}

void applyDraft(Draft& draft) {

}

static Draft draft;
static bool draftValid = true;

void drawGraphics(Engine& engine) {
	constexpr IntPoint BTN_SIZE(200, 50);
	constexpr pw::ButtonProps props = { .size = BTN_SIZE };

	pw::Canvas c({ .size = { 200, 200 }, .pos = { 0, -200 } });

	pw::checkbox(c, draft.fullscreen);

	if (pw::button(c, "Back", props)) loadDraft(draft);
	if (pw::button(c, "Apply", props)) applyDraft(draft);
}
