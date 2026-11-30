#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "ui/core/xp_menu_item.h"

namespace godot {

// Widths that Luna menus reserve, measured from the Luna menu metrics.
class XpMenuLayout : public RefCounted {
	GDCLASS(XpMenuLayout, RefCounted)

public:
	static constexpr double LABEL_PADDING = 11.0;
	static constexpr double ROW_LEFT_INSET = 22.0;
	static constexpr double ROW_RIGHT_INSET = 20.0;
	static constexpr double SHORTCUT_GAP = 24.0;
	static constexpr double MIN_WIDTH = 168.0;
	static constexpr double SEPARATOR_HEIGHT = 6.0;
	// The popup's border, one pixel on each side, and two pixels of padding above and below.
	static constexpr double FRAME_HEIGHT = 6.0;

	// GDScript: XpMenuLayout.separator_height() (was the SEPARATOR_HEIGHT constant).
	static double separator_height() { return SEPARATOR_HEIGHT; }
	// Width of a menu-bar label, including its 5.5px padding on each side.
	static double bar_label_width(const String &p_label);
	// Height of a popup: a row for each item and a thin row for each separator, inside the
	// border and padding.
	static double popup_height(const TypedArray<XpMenuItem> &p_items);
	static double popup_width(const TypedArray<XpMenuItem> &p_items);

protected:
	static void _bind_methods();
};

} // namespace godot
