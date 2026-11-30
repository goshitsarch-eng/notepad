#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "ui/core/xp_menu.h"

namespace godot {

// The Luna menu bar: a 19px face-coloured strip of labels.
class XpMenuBar : public Control {
	GDCLASS(XpMenuBar, Control)

public:
	XpMenuBar();

	TypedArray<XpMenu> get_menus() const { return menus; }
	// The property is a plain field, as in GDScript; set_menus() also redraws.
	void _set_menus_field(const TypedArray<XpMenu> &p_value) { menus = p_value; }
	int get_open_index() const { return open_index; }
	void set_open_index(int p_value);
	bool get_show_mnemonics() const { return show_mnemonics; }
	void set_show_mnemonics(bool p_value);

	void set_menus(const TypedArray<XpMenu> &p_new_menus);
	void xp_theme_changed();
	// The left edge of the label at p_index, and its width.
	Vector2 label_span(int p_index) const;
	Dictionary accessibility_info();

	void _gui_input(const Ref<InputEvent> &p_event) override;
	void _draw() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	TypedArray<XpMenu> menus;
	int open_index = -1;
	bool show_mnemonics = false;
	int _hover_index = -1;

	String _menu_label(int64_t p_index) const;
	int _index_at(double p_x) const;
	void _accessibility_press(const Variant &p_data, int p_index);
};

} // namespace godot
