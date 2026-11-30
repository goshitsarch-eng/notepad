#include "ui/core/xp_menu.h"

namespace godot {

Ref<XpMenu> XpMenu::create(const String &p_menu_label, const TypedArray<XpMenuItem> &p_menu_items) {
	Ref<XpMenu> menu;
	menu.instantiate();
	menu->label = p_menu_label;
	menu->items = p_menu_items;
	return menu;
}

void XpMenu::_bind_methods() {
	ClassDB::bind_static_method("XpMenu", D_METHOD("create", "menu_label", "menu_items"), &XpMenu::create, DEFVAL(""), DEFVAL(TypedArray<XpMenuItem>()));
	ClassDB::bind_method(D_METHOD("get_label"), &XpMenu::get_label);
	ClassDB::bind_method(D_METHOD("set_label", "value"), &XpMenu::set_label);
	ClassDB::bind_method(D_METHOD("get_items"), &XpMenu::get_items);
	ClassDB::bind_method(D_METHOD("set_items", "value"), &XpMenu::set_items);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "label"), "set_label", "get_label");
	ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "items", PROPERTY_HINT_ARRAY_TYPE, "XpMenuItem"), "set_items", "get_items");
}

} // namespace godot
