#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "ui/core/xp_menu_item.h"

namespace godot {

// A popup menu under a menu-bar label. Rows highlight on hover or keyboard movement.
class XpMenuPopup : public Control {
	GDCLASS(XpMenuPopup, Control)

public:
	XpMenuPopup();
	// GDScript: XpMenuPopup.create(items) (was XpMenuPopup.new(items)).
	static XpMenuPopup *create(const TypedArray<XpMenuItem> &p_menu_items = TypedArray<XpMenuItem>());

	TypedArray<XpMenuItem> get_items() const { return items; }
	// The property is a plain field, as in GDScript; set_items() also sizes and redraws.
	void _set_items_field(const TypedArray<XpMenuItem> &p_value) { items = p_value; }
	int get_highlight() const { return highlight; }
	void set_highlight(int p_value);
	bool get_show_mnemonics() const { return show_mnemonics; }
	void set_show_mnemonics(bool p_value);

	void set_items(const TypedArray<XpMenuItem> &p_menu_items);
	void xp_theme_changed();
	Dictionary accessibility_info();

	void _gui_input(const Ref<InputEvent> &p_event) override;
	void _draw() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	TypedArray<XpMenuItem> items;
	int highlight = -1;
	bool show_mnemonics = false;

	Ref<XpMenuItem> _item(int64_t p_index) const { return items[p_index]; }
	// The row under p_y, counted from the top of the popup, or -1.
	int _row_at(double p_y) const;
	void _accessibility_activate(const Variant &p_data, int p_index);
};

} // namespace godot
