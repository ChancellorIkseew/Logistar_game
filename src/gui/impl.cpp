#include "common.hpp"
#include "global.hpp"
#include <MINGUI/utfcpp/utf8.h>

namespace pwb = pw::backend;

static constexpr IntPoint countSize(IntPoint sizeProp, IntPoint alt) {
	return (sizeProp == pw::INVALID_POINT) ? alt : sizeProp;
}
static constexpr uint32_t countColor(uint32_t colorProp, uint32_t alt) {
	return (colorProp == pw::INVALID_COLOR) ? alt : colorProp;
}

pw::Canvas::Canvas(CanvasProps props, int padding, int margin) :
	m_size(props.size), m_margin(margin) {
	if (props.pos.x < 0) props.pos.x += global::windowSize.x;
	if (props.pos.y < 0) props.pos.y += global::windowSize.y;
	m_cursor = IntPoint(padding, padding) + props.pos;
	pwb::drawRect(props.pos, m_size, props.color);
}

void pw::Canvas::moveCursor(IntPoint widgetSize) noexcept {
	m_cursor.y += widgetSize.y + m_margin;   //vret
	//m_cursor.x += widgetSize.x + m_margin; //hor
}

void pw::icon(Canvas& c, TextureRect rect, Texture2D* texture, IconProps props) {
	const IntPoint size = countSize(props.size, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.moveCursor(size);
	}

	pwb::drawTexture(rect, texture, pos, size, props.color);
}

bool pw::iconButton(Canvas& c, TextureRect rect, Texture2D* texture, IconButtonProps props) {
	const IntPoint size = countSize(props.size, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.moveCursor(size);
	}

	const uint32_t color = pwb::hovered(pos, size) ? props.colorHover : props.colorIdle;
	pwb::drawTexture(rect, texture, pos, size, color);
	return pwb::clicked(pos, size);
}

void pw::label(Canvas& c, std::string_view str, LabelProps props) {
	const int distance = utf8::distance(str.cbegin(), str.cend());
	const IntPoint size(distance * 8, 16);

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.moveCursor(size);
	}

	pwb::drawString(str, pos, props.glyphSize, props.color);
}

bool pw::button(Canvas& c, std::string_view str, ButtonProps props) {
	const int distance = utf8::distance(str.cbegin(), str.cend());
	const IntPoint textSize(distance * 8, 16);
	const IntPoint MIN_MARGIN(4, 4);

	const IntPoint size = countSize(props.size, textSize + MIN_MARGIN);
	const IntPoint margin = (size - textSize) / 2;

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.moveCursor(size);
	}

	pwb::drawRect(pos, size, pwb::hovered(pos, size) ? props.colorHover : props.colorIdle);
	pwb::drawString(str, pos + margin, props.glyphSize, props.colorText);
	return pwb::clicked(pos, size);
}

bool pw::checkbox(Canvas& c, bool& flag, CheckboxProps props) {
	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.moveCursor(props.size);
	}

	uint32_t color = props.colorIdle;
	if (pwb::hovered(pos, props.size))
		color = props.colorHover;
	if (flag)
		color = props.colorChecked;

	pwb::drawRect(pos, props.size, color);
	if (pwb::clicked(pos, props.size)) flag = !flag;
	return flag;
}

bool pw::iconCheckbox(Canvas& c, bool& flag, TextureRect rect, Texture2D* texture, IconCheckboxProps props) {
	const IntPoint size = countSize(props.size, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));

	IntPoint pos = props.pos;
	if (props.pos == INVALID_POINT) {
		pos = c.getCursor();
		c.moveCursor(size);
	}

	//mb change color logic later
	uint32_t color = props.colorIdle;
	if (pwb::hovered(pos, props.size))
		color = props.colorHover;
	if (flag)
		color = props.colorChecked;

	pwb::drawRect(pos, size, color);
	pwb::drawTexture(rect, texture, pos, size, color);
	if (pwb::clicked(pos, size)) flag = !flag;
	return flag;
}
