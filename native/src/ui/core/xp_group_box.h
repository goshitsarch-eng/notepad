#pragma once

#include <godot_cpp/classes/container.hpp>
#include <godot_cpp/variant/dictionary.hpp>

namespace godot {

// A titled frame round a group of controls, as XP's group boxes are drawn. The legend is
// centred on the top border, so the box has room above it, and the content starts below it.
class XpGroupBox : public Container {
	GDCLASS(XpGroupBox, Container)

public:
	XpGroupBox();
	// GDScript: XpGroupBox.create(legend, content) (was XpGroupBox.new(...)).
	static XpGroupBox *create(const String &p_group_legend = "", Control *p_content = nullptr);

	String get_legend() const { return legend; }
	void set_legend(const String &p_value) { legend = p_value; }

	Dictionary accessibility_info();
	void xp_theme_changed();

	Vector2 _get_minimum_size() const override;
	void _draw() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

private:
	String legend;
	ObjectID _content;

	Control *_content_control() const;
};

} // namespace godot
