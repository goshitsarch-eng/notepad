#include "ui/theme/xp_theme.h"

#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/style_box_texture.hpp>

#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_gradients.h"
#include "ui/theme/xp_images.h"

namespace godot {

namespace {
// A pointer, so the Theme is released before the engine shuts down, not by a static
// destructor after it.
Ref<Theme> *shared_theme = nullptr;
} // namespace

void XpTheme::release_statics() {
	delete shared_theme;
	shared_theme = nullptr;
}

Ref<Theme> XpTheme::shared() {
	if (shared_theme == nullptr) {
		shared_theme = new Ref<Theme>();
	}
	if (shared_theme->is_null()) {
		shared_theme->instantiate();
		_fill(*shared_theme);
	}
	return *shared_theme;
}

void XpTheme::refresh() {
	if (shared_theme != nullptr && shared_theme->is_valid()) {
		(*shared_theme)->clear();
		_fill(*shared_theme);
	}
}

void XpTheme::_fill(const Ref<Theme> &p_theme) {
	_add_scroll_bar(p_theme, "VScrollBar", true);
	_add_scroll_bar(p_theme, "HScrollBar", false);
}

void XpTheme::_add_scroll_bar(const Ref<Theme> &p_theme, const String &p_type, bool p_vertical) {
	Ref<StyleBoxFlat> track;
	track.instantiate();
	track->set_bg_color(XpColors::scroll_track());
	track->set_content_margin_all(0);
	p_theme->set_stylebox("scroll", p_type, track);
	p_theme->set_stylebox("scroll_focus", p_type, track);

	Ref<Image> thumb_image = XpImages::rounded_gradient(
			Vector2i(17, 17),
			3.0, XpColors::thumb_border(), XpGradients::scroll_thumb(), p_vertical);
	Ref<StyleBoxTexture> thumb;
	thumb.instantiate();
	thumb->set_texture(ImageTexture::create_from_image(thumb_image));
	// The corners are kept, and the middle is stretched along the bar.
	thumb->set_texture_margin_all(5);
	thumb->set_h_axis_stretch_mode(StyleBoxTexture::AXIS_STRETCH_MODE_STRETCH);
	thumb->set_v_axis_stretch_mode(StyleBoxTexture::AXIS_STRETCH_MODE_STRETCH);
	// A thumb is never shorter than 15 pixels along the bar.
	if (p_vertical) {
		thumb->set_content_margin(SIDE_TOP, 7.5);
		thumb->set_content_margin(SIDE_BOTTOM, 7.5);
		thumb->set_content_margin(SIDE_LEFT, 0);
		thumb->set_content_margin(SIDE_RIGHT, 0);
	} else {
		thumb->set_content_margin(SIDE_LEFT, 7.5);
		thumb->set_content_margin(SIDE_RIGHT, 7.5);
		thumb->set_content_margin(SIDE_TOP, 0);
		thumb->set_content_margin(SIDE_BOTTOM, 0);
	}
	p_theme->set_stylebox("grabber", p_type, thumb);
	p_theme->set_stylebox("grabber_highlight", p_type, thumb);
	p_theme->set_stylebox("grabber_pressed", p_type, thumb);

	const Vector2i decrement_direction = p_vertical ? Vector2i(0, -1) : Vector2i(-1, 0);
	const Vector2i increment_direction = p_vertical ? Vector2i(0, 1) : Vector2i(1, 0);
	Ref<ImageTexture> decrement = ImageTexture::create_from_image(
			XpImages::scroll_button(decrement_direction, XpColors::scroll_button(), XpColors::scroll_arrow()));
	Ref<ImageTexture> increment = ImageTexture::create_from_image(
			XpImages::scroll_button(increment_direction, XpColors::scroll_button(), XpColors::scroll_arrow()));
	for (const char *name : { "decrement", "decrement_highlight", "decrement_pressed" }) {
		p_theme->set_icon(name, p_type, decrement);
	}
	for (const char *name : { "increment", "increment_highlight", "increment_pressed" }) {
		p_theme->set_icon(name, p_type, increment);
	}
	// The bar has no extra padding round its parts.
	p_theme->set_constant("h_separation", p_type, 0);
}

void XpTheme::_bind_methods() {
	ClassDB::bind_static_method("XpTheme", D_METHOD("shared"), &XpTheme::shared);
	ClassDB::bind_static_method("XpTheme", D_METHOD("refresh"), &XpTheme::refresh);
}

} // namespace godot
