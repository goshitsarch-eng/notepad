#pragma once

#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/core/object_id.hpp>
#include <godot_cpp/variant/rect2i.hpp>

#include "data/window_service.h"

namespace godot {

// WindowService backed by Godot's main window. Sizes are in logical pixels: the window's
// own size divided by its content scale, which follows the screen's scale.
class GodotWindowService : public WindowService {
	GDCLASS(GodotWindowService, WindowService)

public:
	// GDScript: GodotWindowService.create(window); GodotWindowService.new() has no window.
	static Ref<GodotWindowService> create(Window *p_window = nullptr);

	// Determines the HiDPI scale factor for [p_screen]. Uses [p_override_scale] when set
	// (0.5 to 4.0). Otherwise reads the OS screen scale (supported natively on macOS and Wayland),
	// falling back on Windows to the monitor DPI divided by 96, and on Linux X11 to GDK/Qt scale
	// environment variables or Xft DPI when > 96.
	static double detect_scale(int64_t p_screen = -1, double p_override_scale = 0.0, const String &p_os_name = "",
			double p_native_scale = -1.0, int64_t p_dpi = -1, const Variant &p_environment = Variant());
	// Keeps a restored window position within the screen's usable area so a window saved on a
	// monitor that has since been disconnected never opens off-screen.
	static Vector2i clamp_to_usable_screen(const Vector2i &p_pos, const Vector2i &p_window_size, int64_t p_screen = -1,
			const Rect2i &p_usable_override = Rect2i());

	double configure_scale(double p_override_scale = 0.0);

	// Set by NotepadMain and tools/shoot.gd before the window settles.
	double get_ui_scale_override() const { return _ui_scale_override; }
	void set_ui_scale_override(double p_v) { _ui_scale_override = p_v; }

protected:
	static void _bind_methods();

	Vector2 _native_current_size() override;
	bool _native_has_position() override;
	Vector2i _native_current_position() override;
	void _native_set_position(const Vector2i &p_pos) override;
	bool _native_is_maximized() override;
	void _native_set_size(double p_width, double p_height) override;
	void _native_set_title(const String &p_title) override;
	void _native_set_prevent_close(bool p_prevent) override;
	void _native_start_dragging() override;
	void _native_start_resizing(int64_t p_direction) override;
	void _native_minimize() override;
	void _native_toggle_maximize() override;
	void _native_close_window() override;

private:
	ObjectID _window_id;
	bool _was_maximized = false;
	double _ui_scale_override = 0.0;

	Window *_window() const;
	void _apply_scale(double p_scale);
	double _scale() const;
	void _on_close_requested();
	void _on_focus_entered();
	void _on_focus_exited();
	void _on_size_changed();
	void _on_files_dropped(const PackedStringArray &p_files);
};

} // namespace godot
