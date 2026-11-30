#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/callable.hpp>

namespace godot {

// One row of a popup menu, or a separator line.
class XpMenuItem : public RefCounted {
	GDCLASS(XpMenuItem, RefCounted)

public:
	String label;
	String shortcut;
	bool enabled = true;
	bool checked = false;
	// True for an item that has a check mark state, such as Word Wrap.
	bool checkable = false;
	Callable on_selected;
	bool is_separator = false;

	static Ref<XpMenuItem> make(const String &p_item_label, const String &p_item_shortcut = "", bool p_item_enabled = true,
			bool p_item_checked = false, bool p_item_checkable = false, const Callable &p_selected = Callable());
	static Ref<XpMenuItem> separator();

	String get_label() const { return label; }
	void set_label(const String &p_value) { label = p_value; }
	String get_shortcut() const { return shortcut; }
	void set_shortcut(const String &p_value) { shortcut = p_value; }
	bool get_enabled() const { return enabled; }
	void set_enabled(bool p_value) { enabled = p_value; }
	bool get_checked() const { return checked; }
	void set_checked(bool p_value) { checked = p_value; }
	bool get_checkable() const { return checkable; }
	void set_checkable(bool p_value) { checkable = p_value; }
	Callable get_on_selected() const { return on_selected; }
	void set_on_selected(const Callable &p_value) { on_selected = p_value; }
	bool get_is_separator() const { return is_separator; }
	void set_is_separator(bool p_value) { is_separator = p_value; }

protected:
	static void _bind_methods();
};

} // namespace godot
