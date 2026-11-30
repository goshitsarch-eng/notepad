#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/gdvirtual.gen.inc>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector2i.hpp>

namespace godot {

// Borderless window control. XP draws its own caption, so the OS frame is removed. This
// base class does nothing and is the fake the tests build on (overriding the underscored
// virtual methods); GodotWindowService is the real one.
//
// Signals: close_requested, active_changed(active), maximized_changed(maximized),
// resized (on Linux this arrives continuously while an edge is dragged, so the handler should
// wait for the resize to settle before it acts) and files_dropped(files), for files dragged
// from the desktop or file manager and dropped onto the window.
class WindowService : public RefCounted {
	GDCLASS(WindowService, RefCounted)

public:
	// Edges and corners the user can drag to resize the borderless window.
	enum Direction {
		TOP,
		LEFT,
		RIGHT,
		BOTTOM,
		TOP_LEFT,
		TOP_RIGHT,
		BOTTOM_LEFT,
		BOTTOM_RIGHT,
	};

	// The window's size in logical pixels.
	Vector2 current_size();
	// Whether this window tracks a screen position that should be remembered across runs.
	bool has_position();
	// The window's top-left screen position in device pixels.
	Vector2i current_position();
	void set_position(const Vector2i &p_pos);
	bool is_maximized();
	void set_size(double p_width, double p_height);
	void set_title(const String &p_title);
	void set_prevent_close(bool p_prevent);
	void start_dragging();
	void start_resizing(int64_t p_direction);
	void minimize();
	void toggle_maximize();
	void close_window();

	GDVIRTUAL0R(Vector2, _current_size)
	GDVIRTUAL0R(bool, _has_position)
	GDVIRTUAL0R(Vector2i, _current_position)
	GDVIRTUAL1(_set_position, Vector2i)
	GDVIRTUAL0R(bool, _is_maximized)
	GDVIRTUAL2(_set_size, double, double)
	GDVIRTUAL1(_set_title, String)
	GDVIRTUAL1(_set_prevent_close, bool)
	GDVIRTUAL0(_start_dragging)
	GDVIRTUAL1(_start_resizing, int64_t)
	GDVIRTUAL0(_minimize)
	GDVIRTUAL0(_toggle_maximize)
	GDVIRTUAL0(_close_window)

protected:
	static void _bind_methods();

	// What a C++ subclass does; a GDScript subclass overrides the virtual methods instead.
	virtual Vector2 _native_current_size() { return Vector2(600, 404); }
	virtual bool _native_has_position() { return false; }
	virtual Vector2i _native_current_position() { return Vector2i(); }
	virtual void _native_set_position(const Vector2i &) {}
	virtual bool _native_is_maximized() { return false; }
	virtual void _native_set_size(double, double) {}
	virtual void _native_set_title(const String &) {}
	virtual void _native_set_prevent_close(bool) {}
	virtual void _native_start_dragging() {}
	virtual void _native_start_resizing(int64_t) {}
	virtual void _native_minimize() {}
	virtual void _native_toggle_maximize() {}
	virtual void _native_close_window() {}
};

} // namespace godot

VARIANT_ENUM_CAST(WindowService::Direction);
