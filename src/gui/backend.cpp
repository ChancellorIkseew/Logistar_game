#include "global.hpp"
//
#include "engine/math/math.hpp"
#include "engine/render/renderer.hpp"
#include "engine/render/text.hpp"

static constexpr FloatPoint ORIGIN = FloatPoint(0, 0);
namespace pwb = pw::backend;
namespace pwg = pw::global;

void pwb::drawRect(IntPoint pos, IntPoint size, uint32_t color) {
	pwg::renderer->drawRect(FloatPoint(pos.x, pos.y), FloatPoint(size.x, size.y), ORIGIN, 0.f, color);
}
void pwb::drawTexture(TextureRect rect, Texture2D* texture, IntPoint pos, IntPoint size, uint32_t color) {
	FloatPoint floatPos(pos.x, pos.y);
	FloatPoint floatSize(size.x, size.y);
	if (!texture)  pwg::renderer->draw(rect, floatPos, floatSize, ORIGIN, 0.f, color);
	else pwg::renderer->draw(*texture, rect, floatPos, floatSize, ORIGIN, 0.f, color);
}
void pwb::drawString(std::string_view str, IntPoint pos, IntPoint glyphSize, uint32_t color) {
	text::drawString(*pwg::renderer, str, FloatPoint(pos.x, pos.y), color);
}

bool pwb::hovered(IntPoint pos, IntPoint size) {
	return mh::contains(pos, pos + size, pwg::mousePosition);
}
bool pwb::clicked(IntPoint pos, IntPoint size) {
	return pwg::mouseClicked && hovered(pos, size);
}
