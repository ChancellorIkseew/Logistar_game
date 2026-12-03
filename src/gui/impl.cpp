#include "common.hpp"
#include "global.hpp"
#include <MINGUI/utfcpp/utf8.h>

static constexpr IntPoint getSize(const pw::Props& props, IntPoint alt) {
	return (props.size == pw::INVALID_POINT) ? alt : props.size;
}

pw::Canvas::Canvas(Props props, int padding, int margin) :
	m_size(props.size), m_margin(margin) {
	const uint32_t color = (props.color == INVALID_COLOR) ? global::palette.nonInteractive : props.color;
	if (props.pos.x < 0) props.pos.x += global::windowSize.x;
	if (props.pos.y < 0) props.pos.y += global::windowSize.y;
	m_cursor = IntPoint(padding, padding) + props.pos;
	backend::drawRect(props.pos, m_size, color);
}

void pw::Canvas::moveCursor(IntPoint widgetSize) noexcept {
	m_cursor.y += widgetSize.y + m_margin;   //vret
	//m_cursor.x += widgetSize.x + m_margin; //hor
}

void pw::icon(Canvas& c, TextureRect rect, Texture2D* texture, Props props) {
	const uint32_t color = (props.color == pw::INVALID_COLOR) ? 0xFF'FF'FF'FF : props.color;
	const IntPoint size = getSize(props, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.moveCursor(size);
	}

	pw::backend::drawTexture(rect, texture, pos, size, color);
}

bool pw::iconButton(Canvas& c, TextureRect rect, Texture2D* texture, Props props) {
	const uint32_t color = (props.color == pw::INVALID_COLOR) ? 0xFF'FF'FF'FF : props.color;
	const IntPoint size = getSize(props, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.moveCursor(size);
	}

	pw::backend::drawTexture(rect, texture, pos, size, color);
	return pw::backend::clicked(pos, size);
}

void pw::label(Canvas& c, std::string_view str, Props props) {
	uint32_t color = (props.color == pw::INVALID_COLOR) ? global::palette.text : props.color;
	const int distance = utf8::distance(str.cbegin(), str.cend());
	const IntPoint size = getSize(props, IntPoint(distance * 8, 16));

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.moveCursor(size);
	}

	pw::backend::drawString(str, pos, color);
}

bool pw::button(Canvas& c, std::string_view str, Props props) {
	const uint32_t color = (props.color == pw::INVALID_COLOR) ? global::DEFAULT_PALETTE.idle : props.color;
	const int distance = utf8::distance(str.cbegin(), str.cend());
	const IntPoint textSize(distance * 8, 16);
	const IntPoint MIN_MARGIN(4, 4);

	const IntPoint size = getSize(props, textSize + MIN_MARGIN);
	const IntPoint margin = (size - textSize) / 2;

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.moveCursor(size);
	}

	pw::backend::drawRect(pos, size, color);
	pw::backend::drawString(str, pos + margin, 0xFF'FF'FF'FF);
	return pw::backend::clicked(pos, size);
}

bool pw::checkbox(Canvas& c, bool& flag, Props props) {
	const uint32_t color = (props.color == pw::INVALID_COLOR) ? global::DEFAULT_PALETTE.idle : props.color;
	const IntPoint size = getSize(props, global::defautlCheckboxSize);

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.moveCursor(size);
	}

	pw::backend::drawRect(pos, size, color);
	if (pw::backend::clicked(pos, size)) flag = !flag;
	return flag;
}

bool pw::iconCheckbox(Canvas& c, bool& flag, TextureRect rect, Texture2D* texture, Props props) {
	const uint32_t color = (props.color == pw::INVALID_COLOR) ? 0xFF'FF'FF'FF : props.color;
	const IntPoint size = getSize(props, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.moveCursor(size);
	}

	pw::backend::drawTexture(rect, texture, pos, size, color);
	if (pw::backend::clicked(pos, size)) flag = !flag;
	return flag;
}
