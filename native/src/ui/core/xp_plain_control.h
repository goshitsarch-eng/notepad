#pragma once

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/dictionary.hpp>

namespace godot {

// A control that is drawn by a callable and described by a dictionary, for the small parts of
// the window that are not controls of their own, such as the icon of the title bar.
class XpPlainControl : public Control {
	GDCLASS(XpPlainControl, Control)

public:
	Callable drawer;
	Dictionary info;

	Dictionary accessibility_info() const { return info; }

	void _draw() override;

	Callable get_drawer() const { return drawer; }
	void set_drawer(const Callable &p_value) { drawer = p_value; }
	Dictionary get_info() const { return info; }
	void set_info(const Dictionary &p_value) { info = p_value; }

protected:
	static void _bind_methods();
	void _notification(int p_what);
};

} // namespace godot
