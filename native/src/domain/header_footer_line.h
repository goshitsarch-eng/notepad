#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

namespace godot {

// A header or footer line after its codes are filled in, split by alignment.
class HeaderFooterLine : public RefCounted {
	GDCLASS(HeaderFooterLine, RefCounted)

public:
	String left;
	String center;
	String right;

	// GDScript: HeaderFooterLine.create(left, center, right).
	static Ref<HeaderFooterLine> create(const String &p_left = "", const String &p_center = "", const String &p_right = "");

	bool is_empty() const { return left.is_empty() && center.is_empty() && right.is_empty(); }

	String get_left() const { return left; }
	void set_left(const String &p_v) { left = p_v; }
	String get_center() const { return center; }
	void set_center(const String &p_v) { center = p_v; }
	String get_right() const { return right; }
	void set_right(const String &p_v) { right = p_v; }

protected:
	static void _bind_methods();
};

} // namespace godot
