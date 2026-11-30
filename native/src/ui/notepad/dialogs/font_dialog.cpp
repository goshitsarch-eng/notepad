#include "ui/notepad/dialogs/font_dialog.h"

#include <godot_cpp/classes/box_container.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "domain/editor_font.h"
#include "domain/font_face_style.h"
#include "ui/core/ui.h"
#include "ui/core/xp_button.h"
#include "ui/core/xp_group_box.h"
#include "ui/theme/xp_colors.h"
#include "ui/theme/xp_fonts.h"

namespace godot {

FontDialog *FontDialog::create(const Ref<FontRequest> &p_font_request) {
	FontDialog *dialog = memnew(FontDialog);
	dialog->init_dialog("Font", 500.0);
	dialog->request = p_font_request;
	dialog->connect("close_requested", callable_mp(dialog, &FontDialog::cancel));
	dialog->_family = p_font_request->initial->family;
	dialog->_style = p_font_request->initial->style;
	dialog->_size = p_font_request->initial->size_points;

	const TypedArray<String> families = EditorFont::families();
	PackedStringArray family_labels;
	for (int64_t index = 0; index < families.size(); index++) {
		family_labels.push_back(families[index]);
	}
	XpListBox *family_list = XpListBox::create(family_labels, 150.0);
	dialog->family_list = family_list;
	family_list->set_accessible_name("Font");
	family_list->set_selected((int)families.find(dialog->_family));
	family_list->connect("changed", callable_mp(dialog, &FontDialog::_on_family_changed));
	family_list->connect("activated", callable_mp(dialog, &FontDialog::_on_activated));

	const TypedArray<int> styles = FontFaceStyle::all();
	PackedStringArray style_labels;
	for (int64_t index = 0; index < styles.size(); index++) {
		style_labels.append(FontFaceStyle::label(styles[index]));
	}
	XpListBox *style_list = XpListBox::create(style_labels, 150.0);
	dialog->style_list = style_list;
	style_list->set_accessible_name("Font style");
	style_list->set_selected((int)styles.find(dialog->_style));
	style_list->connect("changed", callable_mp(dialog, &FontDialog::_on_style_changed));
	style_list->connect("activated", callable_mp(dialog, &FontDialog::_on_activated));

	const TypedArray<int> sizes = EditorFont::sizes();
	PackedStringArray size_labels;
	for (int64_t index = 0; index < sizes.size(); index++) {
		size_labels.append(UtilityFunctions::str(sizes[index]));
	}
	XpListBox *size_list = XpListBox::create(size_labels, 150.0);
	dialog->size_list = size_list;
	size_list->set_accessible_name("Size");
	size_list->set_selected(dialog->_size_index(dialog->_size));
	size_list->connect("changed", callable_mp(dialog, &FontDialog::_on_size_changed));
	size_list->connect("activated", callable_mp(dialog, &FontDialog::_on_activated));

	XpTextBox *size_box = XpTextBox::create("0123456789.");
	dialog->size_box = size_box;
	size_box->set_accessible_name("Size");
	size_box->set_text(_format(dialog->_size));
	size_box->connect("text_submitted", callable_mp(dialog, &FontDialog::_typed_size));

	Control *family_column = Ui::expand(Ui::captioned("Font:", family_list), 7.0);
	Control *style_column = Ui::expand(Ui::captioned("Font style:", style_list), 5.0);
	Control *size_column = Ui::expand(Ui::vbox(children({
											  Ui::label("Size:"), Ui::spacer(0, 4), size_box, Ui::spacer(0, 4), size_list })),
			3.0);
	XpButton *ok = XpButton::create("OK", true);
	ok->connect("pressed", callable_mp(dialog, &FontDialog::submit));
	XpButton *cancel_button = XpButton::create("Cancel");
	cancel_button->connect("pressed", callable_mp(dialog, &FontDialog::cancel));
	VBoxContainer *buttons = Ui::vbox(children({ ok, Ui::spacer(0, 6), cancel_button }));
	HBoxContainer *lists = Ui::hbox(children({
			family_column, Ui::spacer(12), style_column, Ui::spacer(12), size_column, Ui::spacer(12), buttons }));

	Control *sample = memnew(Control);
	dialog->sample = sample;
	sample->set_custom_minimum_size(Vector2(0, 40));
	sample->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	sample->set_clip_contents(true);
	sample->connect("draw", callable_mp(dialog, &FontDialog::_draw_sample));
	Control *sample_group = Ui::expand(XpGroupBox::create("Sample", sample));

	// The editor draws every font the same way and has no character set to pick, so the box
	// shows the one script and cannot be opened.
	PackedStringArray scripts;
	scripts.push_back("Western");
	XpComboBox *script_combo = XpComboBox::create(scripts, 120.0);
	dialog->script_combo = script_combo;
	script_combo->set_enabled(false);
	script_combo->set_accessible_name("Script");
	VBoxContainer *script_column = Ui::vbox(children({ Ui::label("Script:"), Ui::spacer(0, 4), script_combo }));
	script_column->set_custom_minimum_size(Vector2(120, 0));
	HBoxContainer *bottom = Ui::hbox(children({ sample_group, Ui::spacer(12), script_column }));
	bottom->set_alignment(BoxContainer::ALIGNMENT_BEGIN);

	dialog->error_label = Ui::label("");
	dialog->error_label->set_visible(false);
	dialog->set_content(Ui::vbox(children({ lists, Ui::spacer(0, 10), bottom, Ui::spacer(0, 8), dialog->error_label })));
	return dialog;
}

void FontDialog::_on_family_changed(int p_index) {
	_family = EditorFont::families()[p_index];
	sample->queue_redraw();
}

void FontDialog::_on_style_changed(int p_index) {
	_style = FontFaceStyle::all()[p_index];
	sample->queue_redraw();
}

void FontDialog::_on_size_changed(int p_index) {
	_pick_size((double)(int64_t)EditorFont::sizes()[p_index]);
}

void FontDialog::_on_activated(int p_index) {
	submit();
}

void FontDialog::_ready() {
	family_list->center_selection();
	style_list->center_selection();
	size_list->center_selection();
}

int FontDialog::_size_index(double p_points) const {
	const TypedArray<int> sizes = EditorFont::sizes();
	for (int64_t index = 0; index < sizes.size(); index++) {
		if ((double)(int64_t)sizes[index] == p_points) {
			return (int)index;
		}
	}
	return -1;
}

String FontDialog::_format(double p_points) {
	return p_points == Math::round(p_points) ? vformat("%d", (int64_t)p_points) : UtilityFunctions::str(p_points);
}

String FontDialog::_range_message() const {
	return vformat("Enter a size from %d to %d points.",
			(int64_t)EditorFont::minimum_size_points(), (int64_t)EditorFont::maximum_size_points());
}

double FontDialog::_parse_size(const String &p_text) const {
	const String trimmed = p_text.strip_edges();
	if (!trimmed.is_valid_float()) {
		return -1.0;
	}
	const double parsed = trimmed.to_float();
	if (parsed < EditorFont::minimum_size_points() || parsed > EditorFont::maximum_size_points()) {
		return -1.0;
	}
	return parsed;
}

void FontDialog::_typed_size(const String &p_text) {
	const double parsed = _parse_size(p_text);
	if (parsed < 0.0) {
		_show_error(_range_message());
		return;
	}
	_size = parsed;
	size_list->set_selected(_size_index(_size));
	_clear_error();
	sample->queue_redraw();
}

void FontDialog::_pick_size(double p_points) {
	_size = p_points;
	size_box->set_text(_format(p_points));
	_clear_error();
	sample->queue_redraw();
}

void FontDialog::submit() {
	const double parsed = _parse_size(size_box->get_text());
	if (parsed < 0.0) {
		_show_error(_range_message());
		size_box->grab_focus();
		return;
	}
	request->complete(EditorFont::create(_family, parsed, _style));
}

void FontDialog::cancel() {
	request->complete(Variant());
}

void FontDialog::_show_error(const String &p_message) {
	error_label->set_text(p_message);
	error_label->set_visible(true);
	update_minimum_size();
	place(_area_size());
}

void FontDialog::_clear_error() {
	error_label->set_visible(false);
	update_minimum_size();
}

Control *FontDialog::focus_target() const {
	// The family list opens with focus, so the arrow keys work at once.
	return family_list;
}

void FontDialog::_draw_sample() {
	const Ref<EditorFont> font = EditorFont::create(_family, _size, _style);
	const Ref<Font> face = XpFonts::editor(font);
	const int pixels = Math::min(XpFonts::editor_size(font), 64);
	const double width = face->get_string_size("AaBbYyZz", HORIZONTAL_ALIGNMENT_LEFT, -1, pixels).x;
	const double height = face->get_height(pixels);
	const Vector2 box = sample->get_size();
	const Vector2 origin(Math::floor(((double)box.x - width) / 2.0),
			Math::floor(((double)box.y - height) / 2.0) + (double)face->get_ascent(pixels));
	sample->draw_string(face, origin, "AaBbYyZz", HORIZONTAL_ALIGNMENT_LEFT, -1, pixels, XpColors::text());
}

void FontDialog::_bind_methods() {
	ClassDB::bind_static_method("FontDialog", D_METHOD("create", "font_request"), &FontDialog::create);
	BIND_DIALOG_FIELD(FontDialog, request, OBJECT_INFO(request, FontRequest));
	BIND_DIALOG_FIELD(FontDialog, family_list, OBJECT_INFO(family_list, XpListBox));
	BIND_DIALOG_FIELD(FontDialog, style_list, OBJECT_INFO(style_list, XpListBox));
	BIND_DIALOG_FIELD(FontDialog, size_list, OBJECT_INFO(size_list, XpListBox));
	BIND_DIALOG_FIELD(FontDialog, size_box, OBJECT_INFO(size_box, XpTextBox));
	BIND_DIALOG_FIELD(FontDialog, script_combo, OBJECT_INFO(script_combo, XpComboBox));
	BIND_DIALOG_FIELD(FontDialog, error_label, OBJECT_INFO(error_label, XpLabel));
	BIND_DIALOG_FIELD(FontDialog, sample, OBJECT_INFO(sample, Control));
	ClassDB::bind_method(D_METHOD("submit"), &FontDialog::submit);
	ClassDB::bind_method(D_METHOD("cancel"), &FontDialog::cancel);
	ClassDB::bind_method(D_METHOD("focus_target"), &FontDialog::focus_target);
}

} // namespace godot
