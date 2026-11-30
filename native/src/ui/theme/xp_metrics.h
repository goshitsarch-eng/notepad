#pragma once

#include <godot_cpp/classes/ref_counted.hpp>

namespace godot {

// Sizes measured from Luna Notepad at 96 DPI, in logical pixels. GDScript reads them as
// XpMetrics.frame(), XpMetrics.caption_height() and so on (they were float constants).
class XpMetrics : public RefCounted {
	GDCLASS(XpMetrics, RefCounted)

public:
	static constexpr double FRAME = 4.0;
	static constexpr double CAPTION_HEIGHT = 30.0;
	static constexpr double MENU_BAR_HEIGHT = 19.0;
	static constexpr double STATUS_BAR_HEIGHT = 19.0;
	static constexpr double SCROLLBAR = 17.0;
	static constexpr double DIALOG_TITLE_HEIGHT = 25.0;
	static constexpr double MENU_ROW_HEIGHT = 21.0;
	static constexpr double FIELD_HEIGHT = 21.0;
	static constexpr double BUTTON_WIDTH = 75.0;
	static constexpr double BUTTON_HEIGHT = 23.0;

	static double frame() { return FRAME; }
	static double caption_height() { return CAPTION_HEIGHT; }
	static double menu_bar_height() { return MENU_BAR_HEIGHT; }
	static double status_bar_height() { return STATUS_BAR_HEIGHT; }
	static double scrollbar() { return SCROLLBAR; }
	static double dialog_title_height() { return DIALOG_TITLE_HEIGHT; }
	static double menu_row_height() { return MENU_ROW_HEIGHT; }
	static double field_height() { return FIELD_HEIGHT; }
	static double button_width() { return BUTTON_WIDTH; }
	static double button_height() { return BUTTON_HEIGHT; }

protected:
	static void _bind_methods();
};

} // namespace godot
