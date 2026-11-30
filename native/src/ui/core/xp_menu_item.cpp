#include "ui/core/xp_menu_item.h"

namespace godot {

Ref<XpMenuItem> XpMenuItem::make(const String &p_item_label, const String &p_item_shortcut, bool p_item_enabled,
		bool p_item_checked, bool p_item_checkable, const Callable &p_selected) {
	Ref<XpMenuItem> item;
	item.instantiate();
	item->label = p_item_label;
	item->shortcut = p_item_shortcut;
	item->enabled = p_item_enabled;
	item->checked = p_item_checked;
	item->checkable = p_item_checkable;
	item->on_selected = p_selected;
	return item;
}

Ref<XpMenuItem> XpMenuItem::separator() {
	Ref<XpMenuItem> item;
	item.instantiate();
	item->is_separator = true;
	item->enabled = false;
	return item;
}

void XpMenuItem::_bind_methods() {
	ClassDB::bind_static_method("XpMenuItem", D_METHOD("make", "item_label", "item_shortcut", "item_enabled", "item_checked", "item_checkable", "selected"),
			&XpMenuItem::make, DEFVAL(""), DEFVAL(true), DEFVAL(false), DEFVAL(false), DEFVAL(Callable()));
	ClassDB::bind_static_method("XpMenuItem", D_METHOD("separator"), &XpMenuItem::separator);
	ClassDB::bind_method(D_METHOD("get_label"), &XpMenuItem::get_label);
	ClassDB::bind_method(D_METHOD("set_label", "value"), &XpMenuItem::set_label);
	ClassDB::bind_method(D_METHOD("get_shortcut"), &XpMenuItem::get_shortcut);
	ClassDB::bind_method(D_METHOD("set_shortcut", "value"), &XpMenuItem::set_shortcut);
	ClassDB::bind_method(D_METHOD("get_enabled"), &XpMenuItem::get_enabled);
	ClassDB::bind_method(D_METHOD("set_enabled", "value"), &XpMenuItem::set_enabled);
	ClassDB::bind_method(D_METHOD("get_checked"), &XpMenuItem::get_checked);
	ClassDB::bind_method(D_METHOD("set_checked", "value"), &XpMenuItem::set_checked);
	ClassDB::bind_method(D_METHOD("get_checkable"), &XpMenuItem::get_checkable);
	ClassDB::bind_method(D_METHOD("set_checkable", "value"), &XpMenuItem::set_checkable);
	ClassDB::bind_method(D_METHOD("get_on_selected"), &XpMenuItem::get_on_selected);
	ClassDB::bind_method(D_METHOD("set_on_selected", "value"), &XpMenuItem::set_on_selected);
	ClassDB::bind_method(D_METHOD("get_is_separator"), &XpMenuItem::get_is_separator);
	ClassDB::bind_method(D_METHOD("set_is_separator", "value"), &XpMenuItem::set_is_separator);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "label"), "set_label", "get_label");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "shortcut"), "set_shortcut", "get_shortcut");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "enabled"), "set_enabled", "get_enabled");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "checked"), "set_checked", "get_checked");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "checkable"), "set_checkable", "get_checkable");
	ADD_PROPERTY(PropertyInfo(Variant::CALLABLE, "on_selected"), "set_on_selected", "get_on_selected");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "is_separator"), "set_is_separator", "get_is_separator");
}

} // namespace godot
