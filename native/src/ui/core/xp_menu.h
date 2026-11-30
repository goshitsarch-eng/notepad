#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "ui/core/xp_menu_item.h"

namespace godot {

// A top-level menu: its label and the rows of its popup.
class XpMenu : public RefCounted {
	GDCLASS(XpMenu, RefCounted)

public:
	String label;
	TypedArray<XpMenuItem> items;

	// GDScript: XpMenu.create(label, items) (was XpMenu.new(label, items)).
	static Ref<XpMenu> create(const String &p_menu_label = "", const TypedArray<XpMenuItem> &p_menu_items = TypedArray<XpMenuItem>());

	String get_label() const { return label; }
	void set_label(const String &p_value) { label = p_value; }
	TypedArray<XpMenuItem> get_items() const { return items; }
	void set_items(const TypedArray<XpMenuItem> &p_value) { items = p_value; }

protected:
	static void _bind_methods();
};

} // namespace godot
