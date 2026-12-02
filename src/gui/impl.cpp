#include "common.hpp"
#include "global.hpp"

#include "engine/math/math.hpp"
#include "engine/render/renderer.hpp"
#include "engine/render/text.hpp"

pw::Canvas::Canvas(IntPoint size, Props props, int padding, int margin) :
	m_size(size), m_margin(margin) {
	FloatPoint pos;
	FloatPoint floatSize(size.x, size.y);
	FloatPoint origin;
	uint32_t color = (props.color == INVALID_COLOR) ? global::palette.nonInteractive : props.color;

	m_cursor = IntPoint(padding, padding);
	global::renderer->drawRect(pos, floatSize, origin, 0.f, color);
}

static bool hovered(IntPoint pos, IntPoint size) {
	return mh::contains(pos, pos + size, pw::global::mousePosition);
}

static bool clicked(IntPoint pos, IntPoint size) {
	return pw::global::mouseClicked && hovered(pos, size);
}

void pw::icon(Canvas& c, TextureRect rect, Texture2D* texture, Props props) {
	FloatPoint pos;
	FloatPoint size;
	FloatPoint origin;
	uint32_t color = 0xFF'FF'FF'FF;

	if (!texture)  global::renderer->draw(rect, pos, size, origin, 0.f, color);
	else global::renderer->draw(*texture, rect, pos, size, origin, 0.f, color);
}

bool pw::iconButton(Canvas& c, TextureRect rect, Texture2D* texture, Props props) {
	pw::icon(c, rect, texture, props);
	FloatPoint pos;
	FloatPoint size;
	return false; //clicked(pos, size);
}

void pw::label(Canvas& c, std::string_view str, Props props) {
	uint32_t color = (props.color == INVALID_COLOR) ? global::palette.text : props.color;

	FloatPoint floatPos(props.pos.x, props.pos.y);
	if (props.pos == INVALID_POINT) {
		IntPoint pos = c.getCursor();
		c.setCursor(IntPoint(pos.x, pos.y + 8 + c.getMargin()));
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

