#include "ui/core/xp_menu_layout.h"

#include <godot_cpp/core/math.hpp>

#include "ui/core/menu_label.h"
#include "ui/theme/xp_fonts.h"
#include "ui/theme/xp_metrics.h"

namespace godot {

double XpMenuLayout::bar_label_width(const String &p_label) {
	return XpFonts::measure_ui(MenuLabel::parse(p_label)->text) + LABEL_PADDING;
}

double XpMenuLayout::popup_height(const TypedArray<XpMenuItem> &p_items) {
	double height = FRAME_HEIGHT;
	for (int64_t index = 0; index < p_items.size(); index++) {
		const Ref<XpMenuItem> item = p_items[index];
		height += item->is_separator ? SEPARATOR_HEIGHT : XpMetrics::MENU_ROW_HEIGHT;
	}
	return height;
}

double XpMenuLayout::popup_width(const TypedArray<XpMenuItem> &p_items) {
	double width = MIN_WIDTH;
	for (int64_t index = 0; index < p_items.size(); index++) {
		const Ref<XpMenuItem> item = p_items[index];
		if (item->is_separator) {
			continue;
		}
		const double label_width = XpFonts::measure_ui(MenuLabel::parse(item->label)->text);
		double shortcut_width = 0.0;
		if (!item->shortcut.is_empty()) {
			shortcut_width = SHORTCUT_GAP + XpFonts::measure_ui(item->shortcut);
		}
		width = Math::max(width, ROW_LEFT_INSET + label_width + shortcut_width + ROW_RIGHT_INSET);
	}
	return width;
}

void XpMenuLayout::_bind_methods() {
	const StringName c = "XpMenuLayout";
	ClassDB::bind_static_method(c, D_METHOD("separator_height"), &XpMenuLayout::separator_height);
	ClassDB::bind_static_method(c, D_METHOD("bar_label_width", "label"), &XpMenuLayout::bar_label_width);
	ClassDB::bind_static_method(c, D_METHOD("popup_height", "items"), &XpMenuLayout::popup_height);
	ClassDB::bind_static_method(c, D_METHOD("popup_width", "items"), &XpMenuLayout::popup_width);
}

} // namespace godot
