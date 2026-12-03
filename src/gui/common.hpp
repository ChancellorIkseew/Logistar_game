#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include "engine/math/int_point.hpp"
#include "engine/render/texture_rect.hpp"

struct Texture2D;

namespace pw {
	inline constexpr uint32_t INVALID_COLOR = 0xFF'FF'FF'00;
	inline constexpr IntPoint INVALID_POINT = IntPoint(INT_MIN, INT_MIN);

	struct Props {
		IntPoint size = INVALID_POINT;
		IntPoint pos =  INVALID_POINT;
		uint32_t color = INVALID_COLOR;
		// later different props types for different widgets
	};

	class Canvas {
		IntPoint m_size, m_cursor;
		int m_margin;
	public:
		Canvas(Props props, int padding = 3, int margin = 5);
		//
		void moveCursor(IntPoint widgetSize) noexcept;
		void setCursor(IntPoint cursor) noexcept { m_cursor = cursor; };
		//
		IntPoint getCursor() const noexcept { return m_cursor; }
		IntPoint getSize()   const noexcept { return m_size; }
		int      getMargin() const noexcept { return m_margin; }
	};

	void label(Canvas& c, std::string_view str, Props props = {});
	bool button(Canvas& c, std::string_view str, Props props = {});
	void icon(Canvas& c, TextureRect rect, Texture2D* texture = nullptr, Props props = {});
	bool iconButton(Canvas& c, TextureRect rect, Texture2D* texture = nullptr, Props props = {});

	// both return and change in_flag
	bool checkbox(Canvas& c, bool& flag, Props props = {});
	bool iconCheckbox(Canvas& c, bool& flag, TextureRect rect, Texture2D* texture = nullptr, Props props = {});
	void slider(Canvas& c, int& value, Props props = {});
	void form(Canvas& c, std::string& str, Props props = {});
}
