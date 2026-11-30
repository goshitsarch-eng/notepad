#include "ui/core/xp_dialog_window.h"

#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/classes/style_box_empty.hpp>
#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "ui/core/xp_accessibility.h"
#include "ui/core/xp_window_frame.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_fonts.h"
#include "ui/theme/xp_gradients.h"
#include "ui/theme/xp_metrics.h"

namespace godot {

XpDialogWindow::XpDialogWindow() {
	set_mouse_filter(Control::MOUSE_FILTER_STOP);
	_title_bar = memnew(Control);
	_title_bar->set_mouse_filter(Control::MOUSE_FILTER_STOP);
	_title_bar->connect("draw", callable_mp(this, &XpDialogWindow::_draw_title_bar));
	_title_bar->connect("gui_input", callable_mp(this, &XpDialogWindow::_on_title_input));
	add_child(_title_bar);
	_title_label = memnew(Label);
	_title_label->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	_title_label->set_text(title);
	_title_label->set_text_overrun_behavior(TextServer::OVERRUN_TRIM_ELLIPSIS);
	_title_label->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
	Ref<StyleBoxEmpty> empty;
	empty.instantiate();
	_title_label->add_theme_stylebox_override("normal", empty);
	_title_bar->add_child(_title_label);
	_add_close_button();
	_style_title();
}

void XpDialogWindow::_add_close_button() {
	_close_button = XpCaptionButton::create(XpCaptionButton::CLOSE);
	_close_button->connect("pressed", callable_mp(this, &XpDialogWindow::_on_close_pressed));
	_title_bar->add_child(_close_button);
}

XpDialogWindow *XpDialogWindow::create(const String &p_dialog_title, double p_width, bool p_closable) {
	XpDialogWindow *dialog = memnew(XpDialogWindow);
	dialog->init_dialog(p_dialog_title, p_width, p_closable);
	return dialog;
}

void XpDialogWindow::init_dialog(const String &p_dialog_title, double p_width, bool p_closable) {
	title = p_dialog_title;
	dialog_width = p_width;
	_closable = p_closable;
	_title_label->set_text(title);
	if (!p_closable && _close_button != nullptr) {
		_title_bar->remove_child(_close_button);
		memdelete(_close_button);
		_close_button = nullptr;
	} else if (p_closable && _close_button == nullptr) {
		_add_close_button();
	}
}

void XpDialogWindow::_on_close_pressed() {
	emit_signal("close_requested");
}

Control *XpDialogWindow::get_content() const {
	if (content.is_null()) {
		return nullptr;
	}
	return Object::cast_to<Control>(ObjectDB::get_instance(content));
}

void XpDialogWindow::_set_content_field(Control *p_value) {
	content = p_value != nullptr ? ObjectID(p_value->get_instance_id()) : ObjectID();
}

void XpDialogWindow::set_content(Control *p_body) {
	Control *old = get_content();
	if (old != nullptr) {
		old->queue_free();
	}
	_set_content_field(p_body);
	add_child(p_body);
	update_minimum_size();
}

void XpDialogWindow::xp_theme_changed() {
	_style_title();
	queue_redraw();
	_title_bar->queue_redraw();
}

void XpDialogWindow::_style_title() {
	_title_label->add_theme_font_override("font", XpFonts::title());
	_title_label->add_theme_font_size_override("font_size", XpFonts::title_size());
	_title_label->add_theme_color_override("font_color", Color(1, 1, 1, 1));
	_title_label->add_theme_color_override("font_shadow_color", XpColors::title_shadow());
	_title_label->add_theme_constant_override("shadow_offset_x", 1);
	_title_label->add_theme_constant_override("shadow_offset_y", 1);
}

Vector2 XpDialogWindow::_get_minimum_size() const {
	const Control *body = get_content();
	const Vector2 inner = body != nullptr ? body->get_combined_minimum_size() : Vector2();
	const double w = _effective_width > 0.0 ? _effective_width : dialog_width;
	// 11px of padding at the sides and above, and 8px above the 4px bottom frame.
	return Vector2(Math::max(w, (double)inner.x + 22.0),
			XpMetrics::DIALOG_TITLE_HEIGHT + 11.0 + (double)inner.y + 8.0 + XpMetrics::FRAME);
}

Dictionary XpDialogWindow::accessibility_info() {
	Dictionary info;
	info["role"] = "dialog";
	info["name"] = title;
	info["modal"] = !modeless;
	info["alert"] = alert;
	return info;
}

void XpDialogWindow::_notification(int p_what) {
	if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		XpAccessibility::apply(this, accessibility_info());
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_INVALIDATE) {
		XpAccessibility::release(this);
	} else if (p_what == NOTIFICATION_SORT_CHILDREN) {
		const Vector2 size = get_size();
		fit_child_in_rect(_title_bar, Rect2(0, 0, size.x, XpMetrics::DIALOG_TITLE_HEIGHT));
		_title_label->set_position(Vector2(6, 0));
		_title_label->set_size(Vector2(Math::max((double)size.x - 6 - 26, 0.0), XpMetrics::DIALOG_TITLE_HEIGHT));
		if (_close_button != nullptr) {
			_close_button->set_position(Vector2((double)size.x - 3 - 21, 2));
		}
		Control *body = get_content();
		if (body != nullptr) {
			fit_child_in_rect(body, Rect2(
											11, XpMetrics::DIALOG_TITLE_HEIGHT + 11,
											(double)size.x - 22, (double)size.y - XpMetrics::DIALOG_TITLE_HEIGHT - 11 - 8 - XpMetrics::FRAME));
		}
	}
}

void XpDialogWindow::_draw() {
	XpWindowFrame::draw(this, get_size(), true, XpColors::face());
}

void XpDialogWindow::_draw_title_bar() {
	XpGradients::fill_vertical(_title_bar, Rect2(Vector2(), _title_bar->get_size()), XpGradients::title_active());
}

// ---- Placing and dragging ----

void XpDialogWindow::place(const Vector2 &p_area) {
	_effective_width = p_area.x > 0.0 ? Math::min(dialog_width, (double)p_area.x) : dialog_width;
	update_minimum_size();
	set_size(get_combined_minimum_size());
	_offset = clamp_offset(_offset, p_area);
	const Vector2 centre = (p_area - get_size()) / 2.0;
	set_position(centre + _offset);
}

XpButton *XpDialogWindow::_find_default_button(Node *p_node) const {
	XpButton *button = Object::cast_to<XpButton>(p_node);
	if (button != nullptr) {
		if (button->get_is_default() && button->is_visible() && !button->get_disabled()) {
			return button;
		}
	}
	const TypedArray<Node> children = p_node->get_children();
	for (int64_t index = 0; index < children.size(); index++) {
		XpButton *found = _find_default_button(Object::cast_to<Node>(children[index]));
		if (found != nullptr) {
			return found;
		}
	}
	return nullptr;
}

bool XpDialogWindow::activate_default_button() {
	Control *body = get_content();
	if (body == nullptr) {
		return false;
	}
	XpButton *button = _find_default_button(body);
	if (button == nullptr) {
		return false;
	}
	button->emit_signal("pressed");
	return true;
}

Vector2 XpDialogWindow::clamp_offset(const Vector2 &p_offset, const Vector2 &p_area) const {
	const Vector2 size = get_size();
	const Vector2 centre = (p_area - size) / 2.0;
	const double min_x = Math::min(GRAB - (double)size.x, (double)p_area.x - GRAB);
	const double max_x = Math::max(GRAB - (double)size.x, (double)p_area.x - GRAB);
	const double max_y = Math::max(0.0, (double)p_area.y - XpMetrics::DIALOG_TITLE_HEIGHT);
	return Vector2(
			Math::clamp((double)centre.x + (double)p_offset.x, min_x, max_x) - (double)centre.x,
			Math::clamp((double)centre.y + (double)p_offset.y, 0.0, max_y) - (double)centre.y);
}

void XpDialogWindow::drag_by(const Vector2 &p_delta, const Vector2 &p_area) {
	// Clamped as it is stored, so a drag past the edge does not have to be dragged back
	// before the dialog moves again.
	_offset = clamp_offset(_offset + p_delta, p_area);
	place(p_area);
}

void XpDialogWindow::_on_title_input(const Ref<InputEvent> &p_event) {
	const Ref<InputEventMouseButton> mouse = p_event;
	const Ref<InputEventMouseMotion> motion = p_event;
	if (mouse.is_valid() && mouse->get_button_index() == MOUSE_BUTTON_LEFT) {
		_dragging = mouse->is_pressed();
		_drag_from = mouse->get_global_position();
		_title_bar->accept_event();
	} else if (motion.is_valid() && _dragging) {
		const Vector2 area = _area_size();
		drag_by(motion->get_global_position() - _drag_from, area);
		_drag_from = motion->get_global_position();
		_title_bar->accept_event();
	}
}

Vector2 XpDialogWindow::_area_size() const {
	const Control *parent = Object::cast_to<Control>(get_parent());
	return parent != nullptr ? parent->get_size() : get_viewport_rect().size;
}

void XpDialogWindow::_bind_methods() {
	ClassDB::bind_static_method("XpDialogWindow", D_METHOD("create", "dialog_title", "width", "closable"), &XpDialogWindow::create, DEFVAL(""), DEFVAL(300.0), DEFVAL(true));
	ClassDB::bind_method(D_METHOD("init_dialog", "dialog_title", "width", "closable"), &XpDialogWindow::init_dialog, DEFVAL(""), DEFVAL(300.0), DEFVAL(true));
	ClassDB::bind_method(D_METHOD("get_title"), &XpDialogWindow::get_title);
	ClassDB::bind_method(D_METHOD("set_title", "value"), &XpDialogWindow::set_title);
	ClassDB::bind_method(D_METHOD("get_dialog_width"), &XpDialogWindow::get_dialog_width);
	ClassDB::bind_method(D_METHOD("set_dialog_width", "value"), &XpDialogWindow::set_dialog_width);
	ClassDB::bind_method(D_METHOD("get_alert"), &XpDialogWindow::get_alert);
	ClassDB::bind_method(D_METHOD("set_alert", "value"), &XpDialogWindow::set_alert);
	ClassDB::bind_method(D_METHOD("get_modeless"), &XpDialogWindow::get_modeless);
	ClassDB::bind_method(D_METHOD("set_modeless", "value"), &XpDialogWindow::set_modeless);
	ClassDB::bind_method(D_METHOD("get_content"), &XpDialogWindow::get_content);
	ClassDB::bind_method(D_METHOD("_set_content_field", "value"), &XpDialogWindow::_set_content_field);
	ClassDB::bind_method(D_METHOD("set_content", "body"), &XpDialogWindow::set_content);
	ClassDB::bind_method(D_METHOD("title_bar"), &XpDialogWindow::title_bar);
	ClassDB::bind_method(D_METHOD("close_button"), &XpDialogWindow::close_button);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpDialogWindow::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("accessibility_info"), &XpDialogWindow::accessibility_info);
	ClassDB::bind_method(D_METHOD("place", "area"), &XpDialogWindow::place);
	ClassDB::bind_method(D_METHOD("activate_default_button"), &XpDialogWindow::activate_default_button);
	ClassDB::bind_method(D_METHOD("clamp_offset", "offset", "area"), &XpDialogWindow::clamp_offset);
	ClassDB::bind_method(D_METHOD("drag_by", "delta", "area"), &XpDialogWindow::drag_by);
	ClassDB::bind_method(D_METHOD("_area_size"), &XpDialogWindow::_area_size);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "title"), "set_title", "get_title");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "dialog_width"), "set_dialog_width", "get_dialog_width");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "alert"), "set_alert", "get_alert");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "modeless"), "set_modeless", "get_modeless");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "content", PROPERTY_HINT_NODE_TYPE, "Control", PROPERTY_USAGE_NONE), "_set_content_field", "get_content");
	ADD_SIGNAL(MethodInfo("close_requested"));
}

} // namespace godot
