#include "common.hpp"
#include "global.hpp"

#include "engine/math/math.hpp"
#include "engine/render/renderer.hpp"
#include "engine/render/text.hpp"
#include <MINGUI/utfcpp/utf8.h>

static constexpr FloatPoint ORIGIN = FloatPoint(0, 0);

static void drawRect(IntPoint pos, IntPoint size, uint32_t color) {
	pw::global::renderer->drawRect(FloatPoint(pos.x, pos.y), FloatPoint(size.x, size.y), ORIGIN, 0.f, color);
}
static void drawTexture(TextureRect rect, Texture2D* texture, IntPoint pos, IntPoint size, uint32_t color) {
	FloatPoint floatPos(pos.x, pos.y);
	FloatPoint floatSize(size.x, size.y);
	if (!texture)  pw::global::renderer->draw(rect, floatPos, floatSize, ORIGIN, 0.f, color);
	else pw::global::renderer->draw(*texture, rect, floatPos, floatSize, ORIGIN, 0.f, color);
}
static void drawString(std::string_view str, IntPoint pos, uint32_t color) {
	text::drawString(*pw::global::renderer, str, FloatPoint(pos.x, pos.y), color);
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

pw::Canvas::Canvas(Props props, int padding, int margin) :
	m_size(props.size), m_margin(margin) {
	const uint32_t color = (props.color == INVALID_COLOR) ? global::palette.nonInteractive : props.color;
	if (props.pos.x < 0) props.pos.x += global::windowSize.x;
	if (props.pos.y < 0) props.pos.y += global::windowSize.y;
	m_cursor = IntPoint(padding, padding) + props.pos;
	drawRect(props.pos, m_size, color);
}

void pw::icon(Canvas& c, TextureRect rect, Texture2D* texture, Props props) {
	const uint32_t color = (props.color == pw::INVALID_COLOR) ? 0xFF'FF'FF'FF : props.color;
	const IntPoint size = getSize(props, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.setCursor(IntPoint(pos.x, pos.y + size.y + c.getMargin()));
	}

	drawTexture(rect, texture, pos, size, color);
}

bool pw::iconButton(Canvas& c, TextureRect rect, Texture2D* texture, Props props) {
	const uint32_t color = (props.color == pw::INVALID_COLOR) ? 0xFF'FF'FF'FF : props.color;
	const IntPoint size = getSize(props, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.setCursor(IntPoint(pos.x, pos.y + size.y + c.getMargin()));
	}

	drawTexture(rect, texture, pos, size, color);
	return clicked(pos, size);
}

void pw::label(Canvas& c, std::string_view str, Props props) {
	uint32_t color = (props.color == pw::INVALID_COLOR) ? global::palette.text : props.color;
	const int distance = utf8::distance(str.cbegin(), str.cend());
	const IntPoint textSize(distance * 8, 16);

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.setCursor(IntPoint(pos.x, pos.y + textSize.y + c.getMargin()));
	}

	drawString(str, pos, color);
}

bool pw::button(Canvas& c, std::string_view str, Props props) {
	const uint32_t color = (props.color == pw::INVALID_COLOR) ? global::DEFAULT_PALETTE.idle : props.color;
	const int distance = utf8::distance(str.cbegin(), str.cend());
	const IntPoint textSize(distance * 8, 16);
	const IntPoint margin(4, 4);

	const IntPoint size = getSize(props, textSize + margin);

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.setCursor(IntPoint(pos.x, pos.y + size.y + c.getMargin()));
	}

	drawRect(pos, size, color);
	drawString(str, pos + margin / 2, 0xFF'FF'FF'FF);
	return clicked(pos, size);
}

bool pw::checkbox(Canvas& c, bool& flag, Props props) {
	const uint32_t color = (props.color == pw::INVALID_COLOR) ? global::DEFAULT_PALETTE.idle : props.color;
	const IntPoint size = getSize(props, global::defautlCheckboxSize);

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.setCursor(IntPoint(pos.x, pos.y + size.y + c.getMargin()));
	}

	drawRect(pos, size, color);
	if (clicked(pos, size)) flag = !flag;
	return flag;
}

bool pw::iconCheckbox(Canvas& c, bool& flag, TextureRect rect, Texture2D* texture, Props props) {
	const uint32_t color = (props.color == pw::INVALID_COLOR) ? 0xFF'FF'FF'FF : props.color;
	const IntPoint size = getSize(props, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.setCursor(IntPoint(pos.x, pos.y + size.y + c.getMargin()));
	}

	drawTexture(rect, texture, pos, size, color);
	if (clicked(pos, size)) flag = !flag;
	return flag;
}
