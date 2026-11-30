#include "ui/notepad/xp_editor.h"

#include <godot_cpp/classes/h_scroll_bar.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/memory.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>

#include "ui/core/ui.h"
#include "ui/core/xp_accessibility.h"
#include "ui/core/xp_draw.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_metrics.h"
#include "ui/theme/xp_theme.h"

namespace godot {

XpEditor::XpEditor() {
	_corner = memnew(Control);
	_document_bar = memnew(VScrollBar);
	_document_bar_id = ObjectID(_document_bar->get_instance_id());
	set_clip_contents(true);
	_corner->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	_corner->set_visible(false);
	Ui::anchor(_corner, Vector4(1, 1, 1, 1), Vector4(-18, -18, -1, -1));
	_corner->connect("draw", callable_mp(this, &XpEditor::_draw_corner));
	add_child(_corner);
}

XpEditor::~XpEditor() {
	// Without a text control the document bar is never added to the frame, so it is freed
	// here. (The GDScript version left it as an orphan node.) Once added, the frame's children
	// are freed by the engine before this runs.
	if (ObjectDB::get_instance(_document_bar_id) != nullptr && _document_bar->get_parent() == nullptr) {
		memdelete(_document_bar);
	}
}

XpEditor *XpEditor::create(XpTextEdit *p_control) {
	XpEditor *editor = memnew(XpEditor);
	editor->_attach(p_control);
	return editor;
}

// What the GDScript constructor did with its control, before it added the corner box: the
// corner is moved back behind the controls added here, so the children keep their order.
void XpEditor::_attach(XpTextEdit *p_control) {
	text_edit = p_control;
	if (text_edit == nullptr) {
		return;
	}
	text_edit->set_focus_mode(Control::FOCUS_ALL);
	Ui::anchor(text_edit, Vector4(0, 0, 1, 1), Vector4(1, 1, -1, -1));
	add_child(text_edit);
	VScrollBar *vertical = text_edit->get_v_scroll_bar();
	HScrollBar *horizontal = text_edit->get_h_scroll_bar();
	vertical->connect("visibility_changed", callable_mp(this, &XpEditor::_update_corner));
	horizontal->connect("visibility_changed", callable_mp(this, &XpEditor::_update_corner));
	text_edit->connect("windowed_changed", callable_mp(this, &XpEditor::_on_windowed_changed));
	text_edit->connect("document_changed", callable_mp(this, &XpEditor::_sync_document_bar));
	_document_bar->set_theme(XpTheme::shared());
	_document_bar->set_step(1.0);
	_document_bar->set_visible(false);
	Ui::anchor(_document_bar, Vector4(1, 0, 1, 1), Vector4(-1.0 - XpMetrics::scrollbar(), 1, -1, -1));
	_document_bar->connect("value_changed", callable_mp(this, &XpEditor::_on_document_bar_changed));
	add_child(_document_bar);
	_on_windowed_changed(text_edit->is_windowed());
	move_child(_corner, -1);
}

void XpEditor::_draw_corner() {
	_corner->draw_rect(Rect2(Vector2(), _corner->get_size()), XpColors::face());
}

void XpEditor::xp_theme_changed() {
	queue_redraw();
	_corner->queue_redraw();
}

Dictionary XpEditor::accessibility_info() {
	Dictionary info;
	info["role"] = "group";
	info["name"] = "";
	return info;
}

void XpEditor::_notification(int p_what) {
	if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		XpAccessibility::apply(this, accessibility_info());
	} else if (p_what == NOTIFICATION_ACCESSIBILITY_INVALIDATE) {
		XpAccessibility::release(this);
	}
}

void XpEditor::_update_corner() {
	if (text_edit == nullptr) {
		return;
	}
	const bool across = text_edit->get_h_scroll_bar()->is_visible();
	_corner->set_visible(text_edit->get_v_scroll_bar()->is_visible() && across);
	// The bar of a large document stops above the horizontal bar, as the control's own would.
	_document_bar->set_offset(SIDE_BOTTOM, -1.0 - (across ? XpMetrics::scrollbar() : 0.0));
}

// A large document hides the control's own vertical bar, which reaches only its window, and
// shows one for the whole document.
void XpEditor::_on_windowed_changed(bool p_active) {
	VScrollBar *own = text_edit->get_v_scroll_bar();
	own->set_modulate(Color(1, 1, 1, p_active ? 0.0 : 1.0));
	own->set_mouse_filter(p_active ? Control::MOUSE_FILTER_IGNORE : Control::MOUSE_FILTER_STOP);
	_document_bar->set_visible(p_active);
	_update_corner();
	_sync_document_bar();
}

void XpEditor::_sync_document_bar() {
	const Ref<LargeDocument> document = text_edit->large_document();
	if (document.is_null()) {
		return;
	}
	const Dictionary state = document->scroll_state();
	_updating_bar = true;
	_document_bar->set_max(state["max"]);
	_document_bar->set_page(state["page"]);
	_document_bar->set_value_no_signal(state["value"]);
	_updating_bar = false;
}

void XpEditor::_on_document_bar_changed(double p_value) {
	if (_updating_bar) {
		return;
	}
	const Ref<LargeDocument> document = text_edit->large_document();
	if (document.is_valid()) {
		document->scroll_to((int64_t)p_value);
	}
}

void XpEditor::_draw() {
	draw_rect(Rect2(Vector2(), get_size()), XpColors::paper());
	XpDraw::border(this, Rect2(Vector2(), get_size()), XpColors::edit_border());
}

void XpEditor::_bind_methods() {
	ClassDB::bind_static_method("XpEditor", D_METHOD("create", "control"), &XpEditor::create, DEFVAL(Variant()));
	ClassDB::bind_method(D_METHOD("get_text_edit"), &XpEditor::get_text_edit);
	ClassDB::bind_method(D_METHOD("set_text_edit", "value"), &XpEditor::set_text_edit);
	ClassDB::bind_method(D_METHOD("xp_theme_changed"), &XpEditor::xp_theme_changed);
	ClassDB::bind_method(D_METHOD("accessibility_info"), &XpEditor::accessibility_info);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "text_edit", PROPERTY_HINT_NODE_TYPE, "XpTextEdit"), "set_text_edit", "get_text_edit");
}

} // namespace godot
