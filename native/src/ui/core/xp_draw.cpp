#include "ui/core/xp_draw.h"

#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/core/math.hpp>

#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_fonts.h"
#include "ui/theme/xp_gradients.h"
#include "ui/theme/xp_images.h"

namespace godot {

namespace {
bool keyboard_is_active = true;
// One texture for each of square and circle, in light and in dark mode. Held on the heap so
// they are released before the engine shuts down.
Ref<Texture2D> *box_textures = nullptr;
} // namespace

bool XpDraw::get_keyboard_active() {
	return keyboard_is_active;
}

void XpDraw::set_keyboard_active(bool p_value) {
	keyboard_is_active = p_value;
}

void XpDraw::release_statics() {
	delete[] box_textures;
	box_textures = nullptr;
}

void XpDraw::text(CanvasItem *p_canvas, const Vector2 &p_top_left, const String &p_content, const Color &p_color,
		const Ref<Font> &p_font, int p_size) {
	const Ref<Font> used_font = p_font.is_valid() ? p_font : XpFonts::ui();
	const int used_size = p_size > 0 ? p_size : XpFonts::ui_size();
	const double baseline = (double)p_top_left.y + (double)used_font->get_ascent(used_size);
	p_canvas->draw_string(used_font, Vector2(p_top_left.x, Math::floor(baseline)), p_content,
			HORIZONTAL_ALIGNMENT_LEFT, -1, used_size, p_color);
}

void XpDraw::text_in(CanvasItem *p_canvas, const Rect2 &p_box, const String &p_content, const Color &p_color,
		const Ref<Font> &p_font, int p_size, int p_align_x) {
	const Ref<Font> used_font = p_font.is_valid() ? p_font : XpFonts::ui();
	const int used_size = p_size > 0 ? p_size : XpFonts::ui_size();
	const double width = used_font->get_string_size(p_content, HORIZONTAL_ALIGNMENT_LEFT, -1, used_size).x;
	double x = p_box.position.x;
	if (p_align_x == HORIZONTAL_ALIGNMENT_CENTER) {
		x = (double)p_box.position.x + Math::floor(((double)p_box.size.x - width) / 2.0);
	} else if (p_align_x == HORIZONTAL_ALIGNMENT_RIGHT) {
		x = (double)p_box.position.x + (double)p_box.size.x - width;
	}
	const double height = used_font->get_height(used_size);
	const double top = (double)p_box.position.y + Math::floor(((double)p_box.size.y - height) / 2.0);
	text(p_canvas, Vector2(x, top), p_content, p_color, used_font, used_size);
}

double XpDraw::text_width(const String &p_content, const Ref<Font> &p_font, int p_size) {
	const Ref<Font> used_font = p_font.is_valid() ? p_font : XpFonts::ui();
	const int used_size = p_size > 0 ? p_size : XpFonts::ui_size();
	return used_font->get_string_size(p_content, HORIZONTAL_ALIGNMENT_LEFT, -1, used_size).x;
}

String XpDraw::fit(const String &p_content, double p_width, const Ref<Font> &p_font, int p_size) {
	if (text_width(p_content, p_font, p_size) <= p_width) {
		return p_content;
	}
	int64_t low = 0;
	int64_t high = p_content.length();
	while (low < high) {
		const int64_t middle = (low + high + 1) / 2;
		if (text_width(p_content.substr(0, middle) + "...", p_font, p_size) <= p_width) {
			low = middle;
		} else {
			high = middle - 1;
		}
	}
	return p_content.substr(0, low) + "...";
}

void XpDraw::border(CanvasItem *p_canvas, const Rect2 &p_rect, const Color &p_color) {
	const Vector2 end = p_rect.get_end();
	p_canvas->draw_rect(Rect2(p_rect.position.x, p_rect.position.y, p_rect.size.x, 1), p_color);
	p_canvas->draw_rect(Rect2(p_rect.position.x, (double)end.y - 1, p_rect.size.x, 1), p_color);
	p_canvas->draw_rect(Rect2(p_rect.position.x, (double)p_rect.position.y + 1, 1, (double)p_rect.size.y - 2), p_color);
	p_canvas->draw_rect(Rect2((double)end.x - 1, (double)p_rect.position.y + 1, 1, (double)p_rect.size.y - 2), p_color);
}

void XpDraw::gradient_box(CanvasItem *p_canvas, const Rect2 &p_rect, int p_radius, const Color &p_border_color, const Array &p_gradient) {
	Ref<StyleBoxFlat> box;
	box.instantiate();
	box->set_bg_color(XpGradients::sample(p_gradient, 0.5));
	box->set_border_color(p_border_color);
	box->set_border_width_all(1);
	box->set_corner_radius_all(p_radius);
	box->set_anti_aliased(true);
	p_canvas->draw_style_box(box, p_rect);
	// The gradient fills the inside, a row at a time, with the corners trimmed to the curve.
	const Rect2 inner = p_rect.grow(-1.0);
	const int64_t rows = Math::max((int64_t)1, (int64_t)Math::round((double)inner.size.y));
	const int inner_radius = Math::max(p_radius - 1, 0);
	for (int64_t row = 0; row < rows; row++) {
		double inset = 0.0;
		const double from_top = (double)row;
		const double from_bottom = (double)(rows - 1 - row);
		const double nearest = Math::min(from_top, from_bottom);
		if (inner_radius > 0 && nearest < (double)inner_radius) {
			const double dy = (double)inner_radius - nearest - 0.5;
			inset = (double)inner_radius - Math::sqrt(Math::max((double)(inner_radius * inner_radius) - dy * dy, 0.0));
			inset = Math::round(inset);
		}
		const double t = ((double)row + 0.5) / (double)rows;
		p_canvas->draw_rect(Rect2(
									(double)inner.position.x + inset, (double)inner.position.y + row, (double)inner.size.x - 2.0 * inset, 1.0),
				XpGradients::sample(p_gradient, t));
	}
}

void XpDraw::focus_cue(CanvasItem *p_canvas, const Rect2 &p_box, const Color &p_color) {
	const Rect2 outer = p_box.grow(1.0);
	const Vector2 end = outer.get_end();
	double x = outer.position.x;
	while (x < (double)end.x) {
		p_canvas->draw_rect(Rect2(x, outer.position.y, 1, 1), p_color);
		p_canvas->draw_rect(Rect2(x, (double)end.y - 1, 1, 1), p_color);
		x += 2.0;
	}
	double y = outer.position.y;
	while (y < (double)end.y) {
		p_canvas->draw_rect(Rect2(outer.position.x, y, 1, 1), p_color);
		p_canvas->draw_rect(Rect2((double)end.x - 1, y, 1, 1), p_color);
		y += 2.0;
	}
}

Ref<Texture2D> XpDraw::box_texture(bool p_circle) {
	if (box_textures == nullptr) {
		box_textures = new Ref<Texture2D>[4];
	}
	const int key = (p_circle ? 2 : 0) + (XpColors::get_dark() ? 1 : 0);
	if (box_textures[key].is_valid()) {
		return box_textures[key];
	}
	const Array gradient = XpGradients::check_box();
	Ref<Image> image = Image::create(13, 13, false, Image::FORMAT_RGBA8);
	for (int y = 0; y < 13; y++) {
		for (int x = 0; x < 13; x++) {
			double coverage;
			double inner;
			if (p_circle) {
				const double distance = Vector2(x + 0.5, y + 0.5).distance_to(Vector2(6.5, 6.5));
				coverage = Math::clamp(6.5 - distance + 0.5, 0.0, 1.0);
				inner = Math::clamp(5.5 - distance + 0.5, 0.0, 1.0);
			} else {
				coverage = XpImages::_coverage(Vector2(x + 0.5, y + 0.5), Vector2(13, 13), 2.0, 0.0);
				inner = XpImages::_coverage(Vector2(x + 0.5, y + 0.5), Vector2(13, 13), 2.0, 1.0);
			}
			if (coverage <= 0.0) {
				continue;
			}
			// Corner to corner, so the gradient is read along the diagonal.
			const double t = ((double)x + (double)y) / 24.0;
			Color color = XpColors::box_border().lerp(XpGradients::sample(gradient, t), (float)inner);
			color.a = (float)coverage;
			image->set_pixel(x, y, color);
		}
	}
	Ref<ImageTexture> texture = ImageTexture::create_from_image(image);
	box_textures[key] = texture;
	return texture;
}

void XpDraw::_bind_methods() {
	const StringName c = "XpDraw";
	ClassDB::bind_static_method(c, D_METHOD("get_keyboard_active"), &XpDraw::get_keyboard_active);
	ClassDB::bind_static_method(c, D_METHOD("set_keyboard_active", "value"), &XpDraw::set_keyboard_active);
	ClassDB::bind_static_method(c, D_METHOD("text", "canvas", "top_left", "content", "color", "font", "size"), &XpDraw::text, DEFVAL(Ref<Font>()), DEFVAL(0));
	ClassDB::bind_static_method(c, D_METHOD("text_in", "canvas", "box", "content", "color", "font", "size", "align_x"), &XpDraw::text_in, DEFVAL(Ref<Font>()), DEFVAL(0), DEFVAL((int)HORIZONTAL_ALIGNMENT_LEFT));
	ClassDB::bind_static_method(c, D_METHOD("text_width", "content", "font", "size"), &XpDraw::text_width, DEFVAL(Ref<Font>()), DEFVAL(0));
	ClassDB::bind_static_method(c, D_METHOD("fit", "content", "width", "font", "size"), &XpDraw::fit, DEFVAL(Ref<Font>()), DEFVAL(0));
	ClassDB::bind_static_method(c, D_METHOD("border", "canvas", "rect", "color"), &XpDraw::border);
	ClassDB::bind_static_method(c, D_METHOD("gradient_box", "canvas", "rect", "radius", "border_color", "gradient"), &XpDraw::gradient_box);
	ClassDB::bind_static_method(c, D_METHOD("focus_cue", "canvas", "box", "color"), &XpDraw::focus_cue);
	ClassDB::bind_static_method(c, D_METHOD("box_texture", "circle"), &XpDraw::box_texture);
}

} // namespace godot
