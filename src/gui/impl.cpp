#include "common.hpp"
#include "global.hpp"

#include "engine/math/math.hpp"
#include "engine/render/renderer.hpp"
#include "engine/render/text.hpp"

static constexpr FloatPoint ORIGIN = FloatPoint(0, 0);

pw::Canvas::Canvas(Props props, int padding, int margin) :
	m_size(props.size), m_margin(margin) {
	const uint32_t color = (props.color == INVALID_COLOR) ? global::palette.nonInteractive : props.color;
	if (props.pos.x < 0) props.pos.x += global::windowSize.x;
	if (props.pos.y < 0) props.pos.y += global::windowSize.y;
	m_cursor = IntPoint(padding, padding) + props.pos;
	global::renderer->drawRect(FloatPoint(props.pos.x, props.pos.y), FloatPoint(m_size.x, m_size.y), ORIGIN, 0.f, color);
}

static bool hovered(IntPoint pos, IntPoint size) {
	return mh::contains(pos, pos + size, pw::global::mousePosition);
}
static bool clicked(IntPoint pos, IntPoint size) {
	return pw::global::mouseClicked && hovered(pos, size);
}

static constexpr IntPoint getSize(const pw::Props& props, IntPoint alt) {
	return (props.size == pw::INVALID_POINT) ? alt : props.size;
}

void pw::icon(Canvas& c, TextureRect rect, Texture2D* texture, Props props) {
	const uint32_t color = (props.color == pw::INVALID_COLOR) ? 0xFF'FF'FF'FF : props.color;
	const IntPoint size = getSize(props, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));
	FloatPoint floatSize(size.x, size.y);

	FloatPoint floatPos(props.pos.x, props.pos.y);
	if (props.pos == INVALID_POINT) {
		IntPoint pos = c.getCursor();
		c.setCursor(IntPoint(pos.x + floatSize.x, pos.y + floatSize.x + c.getMargin()));
		floatPos = FloatPoint(pos.x, pos.y);
	}

	if (!texture)  global::renderer->draw(rect, floatPos, floatSize, ORIGIN, 0.f, color);
	else global::renderer->draw(*texture, rect, floatPos, floatSize, ORIGIN, 0.f, color);
}

bool pw::iconButton(Canvas& c, TextureRect rect, Texture2D* texture, Props props) {
	pw::icon(c, rect, texture, props);
	FloatPoint pos;
	const IntPoint size = getSize(props, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));
	return false; //clicked(pos, size);
}

void pw::label(Canvas& c, std::string_view str, Props props) {
	uint32_t color = (props.color == pw::INVALID_COLOR) ? global::palette.text : props.color;

	FloatPoint floatPos(props.pos.x, props.pos.y);
	if (props.pos == INVALID_POINT) {
		IntPoint pos = c.getCursor();
		c.setCursor(IntPoint(pos.x, pos.y + 16 + c.getMargin()));
		floatPos = FloatPoint(pos.x, pos.y);
	}

	text::drawString(*global::renderer, str, floatPos, color);
}

bool pw::button(Canvas& c, std::string_view str, Props props) {
	pw::label(c, str, props);
	FloatPoint pos;
	FloatPoint size;
	return false;// clicked(pos, size);
}

bool pw::iconCheckbox(Canvas& c, bool& flag, TextureRect rect, Texture2D* texture, Props props) {
	const uint32_t color = (props.color == pw::INVALID_COLOR) ? 0xFF'FF'FF'FF : props.color;
	const IntPoint size = getSize(props, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));
	FloatPoint floatSize(size.x, size.y);

	FloatPoint floatPos(props.pos.x, props.pos.y);
	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.setCursor(IntPoint(pos.x + floatSize.x, pos.y + floatSize.x + c.getMargin()));
		floatPos = FloatPoint(pos.x, pos.y);
	}

	if (!texture)  global::renderer->draw(rect, floatPos, floatSize, ORIGIN, 0.f, color);
	else global::renderer->draw(*texture, rect, floatPos, floatSize, ORIGIN, 0.f, color);
	if (clicked(pos, size)) flag = !flag;
	return flag;
}
