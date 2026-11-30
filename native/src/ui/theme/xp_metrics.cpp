#include "ui/theme/xp_metrics.h"

namespace godot {

void XpMetrics::_bind_methods() {
	const StringName c = "XpMetrics";
	ClassDB::bind_static_method(c, D_METHOD("frame"), &XpMetrics::frame);
	ClassDB::bind_static_method(c, D_METHOD("caption_height"), &XpMetrics::caption_height);
	ClassDB::bind_static_method(c, D_METHOD("menu_bar_height"), &XpMetrics::menu_bar_height);
	ClassDB::bind_static_method(c, D_METHOD("status_bar_height"), &XpMetrics::status_bar_height);
	ClassDB::bind_static_method(c, D_METHOD("scrollbar"), &XpMetrics::scrollbar);
	ClassDB::bind_static_method(c, D_METHOD("dialog_title_height"), &XpMetrics::dialog_title_height);
	ClassDB::bind_static_method(c, D_METHOD("menu_row_height"), &XpMetrics::menu_row_height);
	ClassDB::bind_static_method(c, D_METHOD("field_height"), &XpMetrics::field_height);
	ClassDB::bind_static_method(c, D_METHOD("button_width"), &XpMetrics::button_width);
	ClassDB::bind_static_method(c, D_METHOD("button_height"), &XpMetrics::button_height);
}

} // namespace godot
