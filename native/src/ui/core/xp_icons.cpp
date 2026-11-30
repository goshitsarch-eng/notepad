#include "ui/core/xp_icons.h"

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>

#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_fonts.h"

namespace godot {

namespace {
// Held on the heap so it is released before the engine shuts down.
struct IconState {
	Ref<Texture2D> app_icon_resource;
	bool app_icon_loaded = false;
	Dictionary app_icon_cache;
};

IconState *icon_state = nullptr;

IconState &state() {
	if (icon_state == nullptr) {
		icon_state = new IconState();
	}
	return *icon_state;
}

const Color WHITE = Color(1, 1, 1, 1);
} // namespace

void XpIcons::release_statics() {
	delete icon_state;
	icon_state = nullptr;
}

Ref<Texture2D> XpIcons::app_icon_texture(int p_pixel_size) {
	IconState &s = state();
	const int target = Math::max(16, p_pixel_size);
	if (s.app_icon_cache.has(target)) {
		return s.app_icon_cache[target];
	}
	// GDScript preloaded the icon; it is loaded the first time it is needed instead.
	if (!s.app_icon_loaded) {
		s.app_icon_loaded = true;
		s.app_icon_resource = ResourceLoader::get_singleton()->load("res://icon.svg");
	}
	const Ref<Texture2D> tex = s.app_icon_resource;
	if (tex.is_null()) {
		return Ref<Texture2D>();
	}
	Ref<Image> image = tex->get_image();
	if (image.is_null() || image->is_empty()) {
		return tex;
	}
	// Crop the outer transparent icon-grid padding so the 32x32 About icon fills its box.
	if (image->get_width() >= 256 && image->get_height() >= 256) {
		image = image->get_region(Rect2i(20, 24, 216, 216));
	}
	image->resize(target, target, Image::INTERPOLATE_LANCZOS);
	Ref<ImageTexture> scaled = ImageTexture::create_from_image(image);
	s.app_icon_cache[target] = scaled;
	return scaled;
}

void XpIcons::draw_app_icon(CanvasItem *p_canvas, const Vector2 &p_origin, double p_size) {
	const Ref<Texture2D> tex = app_icon_texture((int)Math::round(p_size));
	if (tex.is_valid()) {
		p_canvas->draw_set_transform(Vector2(), 0.0, Vector2(1, 1));
		p_canvas->draw_texture_rect(tex, Rect2(p_origin, Vector2(p_size, p_size)), false);
		return;
	}
	draw_notepad(p_canvas, p_origin, p_size);
}

void XpIcons::draw_notepad(CanvasItem *p_canvas, const Vector2 &p_origin, double p_size) {
	p_canvas->draw_set_transform(p_origin, 0.0, Vector2(p_size / 16.0, p_size / 16.0));
	p_canvas->draw_rect(Rect2(2, 1, 12, 14), WHITE);
	p_canvas->draw_rect(Rect2(2.5, 1.5, 11, 13), XpColors::argb(0xFF5A7DBF), false, 1.0);
	p_canvas->draw_rect(Rect2(2, 1, 12, 3), XpColors::argb(0xFF2B5FD1));
	for (double y : { 7.0, 9.0, 11.0, 13.0 }) {
		p_canvas->draw_rect(Rect2(4, y, 8, 1), XpColors::argb(0xFF9DB6E4));
	}
	p_canvas->draw_set_transform(Vector2(), 0.0, Vector2(1, 1));
}

void XpIcons::draw_folder(CanvasItem *p_canvas, const Vector2 &p_origin, double p_size) {
	p_canvas->draw_set_transform(p_origin, 0.0, Vector2(p_size / 16.0, p_size / 16.0));
	p_canvas->draw_rect(Rect2(1, 3, 6, 3), XpColors::argb(0xFFE2B94C));
	p_canvas->draw_rect(Rect2(1, 5, 14, 9), XpColors::argb(0xFFF7DA7A));
	p_canvas->draw_rect(Rect2(1.5, 5.5, 13, 8), XpColors::argb(0xFFC29A37), false, 1.0);
	p_canvas->draw_set_transform(Vector2(), 0.0, Vector2(1, 1));
}

void XpIcons::draw_document(CanvasItem *p_canvas, const Vector2 &p_origin, double p_size) {
	p_canvas->draw_set_transform(p_origin, 0.0, Vector2(p_size / 16.0, p_size / 16.0));
	PackedVector2Array page;
	page.push_back(Vector2(3, 1));
	page.push_back(Vector2(10, 1));
	page.push_back(Vector2(13, 4));
	page.push_back(Vector2(13, 15));
	page.push_back(Vector2(3, 15));
	p_canvas->draw_colored_polygon(page, WHITE);
	PackedVector2Array outline = page.duplicate();
	outline.push_back(page[0]);
	p_canvas->draw_polyline(outline, XpColors::argb(0xFF7F9DB9), 1.0);
	for (double y : { 7.0, 9.0, 11.0 }) {
		p_canvas->draw_rect(Rect2(5, y, 6, 1), XpColors::argb(0xFF9DB6E4));
	}
	p_canvas->draw_set_transform(Vector2(), 0.0, Vector2(1, 1));
}

void XpIcons::draw_message(CanvasItem *p_canvas, const Vector2 &p_origin, int p_kind) {
	p_canvas->draw_set_transform(p_origin, 0.0, Vector2(1, 1));
	switch (p_kind) {
		case MESSAGE_INFORMATION: {
			p_canvas->draw_circle(Vector2(16, 16), 14.0, XpColors::argb(0xFF2A6BD6), true, -1.0, true);
			const Ref<Font> font = XpFonts::ui_bold();
			const double width = font->get_string_size("i", HORIZONTAL_ALIGNMENT_LEFT, -1, 22).x;
			p_canvas->draw_string(font,
					Vector2(16.0 - width / 2.0, 16.0 + (double)font->get_ascent(22) - (double)font->get_height(22) / 2.0),
					"i", HORIZONTAL_ALIGNMENT_LEFT, -1, 22, WHITE);
		} break;
		case MESSAGE_WARNING: {
			PackedVector2Array triangle;
			triangle.push_back(Vector2(16, 2));
			triangle.push_back(Vector2(31, 29));
			triangle.push_back(Vector2(1, 29));
			p_canvas->draw_colored_polygon(triangle, XpColors::argb(0xFFF2C12E));
			PackedVector2Array outline = triangle.duplicate();
			outline.push_back(triangle[0]);
			p_canvas->draw_polyline(outline, XpColors::argb(0xFF8A6A12), 1.0, true);
			p_canvas->draw_rect(Rect2(14.5, 10, 3, 11), XpColors::argb(0xFF1B1B1B));
			p_canvas->draw_rect(Rect2(14.5, 23, 3, 3), XpColors::argb(0xFF1B1B1B));
		} break;
		case MESSAGE_ERROR: {
			p_canvas->draw_circle(Vector2(16, 16), 14.0, XpColors::argb(0xFFD62F2F), true, -1.0, true);
			p_canvas->draw_line(Vector2(10, 10), Vector2(22, 22), WHITE, 4.0, true);
			p_canvas->draw_line(Vector2(22, 10), Vector2(10, 22), WHITE, 4.0, true);
		} break;
		default:
			break;
	}
	p_canvas->draw_set_transform(Vector2(), 0.0, Vector2(1, 1));
}

void XpIcons::draw_size_grip(CanvasItem *p_canvas, const Vector2 &p_origin) {
	for (double offset : { 0.0, 4.0, 8.0 }) {
		p_canvas->draw_line(p_origin + Vector2(12 - offset, 1), p_origin + Vector2(1, 12 - offset), XpColors::rule_dark(), 1.0);
		p_canvas->draw_line(p_origin + Vector2(13 - offset, 2), p_origin + Vector2(2, 13 - offset), XpColors::rule_light(), 1.0);
	}
}

void XpIcons::_bind_methods() {
	const StringName c = "XpIcons";
	ClassDB::bind_integer_constant(c, _gde_constant_get_enum_name(MESSAGE_INFORMATION, "INFORMATION"), "INFORMATION", MESSAGE_INFORMATION);
	ClassDB::bind_integer_constant(c, _gde_constant_get_enum_name(MESSAGE_WARNING, "WARNING"), "WARNING", MESSAGE_WARNING);
	ClassDB::bind_integer_constant(c, _gde_constant_get_enum_name(MESSAGE_ERROR, "ERROR"), "ERROR", MESSAGE_ERROR);
	ClassDB::bind_static_method(c, D_METHOD("app_icon_texture", "pixel_size"), &XpIcons::app_icon_texture, DEFVAL(32));
	ClassDB::bind_static_method(c, D_METHOD("draw_app_icon", "canvas", "origin", "size"), &XpIcons::draw_app_icon, DEFVAL(32.0));
	ClassDB::bind_static_method(c, D_METHOD("draw_notepad", "canvas", "origin", "size"), &XpIcons::draw_notepad);
	ClassDB::bind_static_method(c, D_METHOD("draw_folder", "canvas", "origin", "size"), &XpIcons::draw_folder, DEFVAL(16.0));
	ClassDB::bind_static_method(c, D_METHOD("draw_document", "canvas", "origin", "size"), &XpIcons::draw_document, DEFVAL(16.0));
	ClassDB::bind_static_method(c, D_METHOD("draw_message", "canvas", "origin", "kind"), &XpIcons::draw_message);
	ClassDB::bind_static_method(c, D_METHOD("draw_size_grip", "canvas", "origin"), &XpIcons::draw_size_grip);
}

} // namespace godot
