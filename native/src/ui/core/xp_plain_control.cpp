#include "ui/core/xp_plain_control.h"

#include "ui/core/xp_accessibility.h"

namespace godot {

void XpPlainControl::_notification(int p_what) {
	if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE && !info.is_empty()) {
		XpAccessibility::apply(this, info);
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_INVALIDATE) {
		XpAccessibility::release(this);
	}
}

void XpPlainControl::_draw() {
	if (drawer.is_valid()) {
		drawer.call();
	}
}

void XpPlainControl::_bind_methods() {
	ClassDB::bind_method(D_METHOD("accessibility_info"), &XpPlainControl::accessibility_info);
	ClassDB::bind_method(D_METHOD("get_drawer"), &XpPlainControl::get_drawer);
	ClassDB::bind_method(D_METHOD("set_drawer", "value"), &XpPlainControl::set_drawer);
	ClassDB::bind_method(D_METHOD("get_info"), &XpPlainControl::get_info);
	ClassDB::bind_method(D_METHOD("set_info", "value"), &XpPlainControl::set_info);
	ADD_PROPERTY(PropertyInfo(Variant::CALLABLE, "drawer"), "set_drawer", "get_drawer");
	ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "info"), "set_info", "get_info");
}

} // namespace godot
